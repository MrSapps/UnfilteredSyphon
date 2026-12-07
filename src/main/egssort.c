#include "common.h"
#include "egsmisc.h"
#include "game.h"
#include "egsframe.h"
#include "scratch.h"
#include "egsanim.h"
#include "egsdisp.h"
#include "egsmath.h"
#include "egshmd.h"

/*
 * The terrain (EMD sector) sort: SortEMDs and the two passes it runs after the sectors,
 * between the hand-written egshmdgte.s and egsemda.s. cc1 output (gcc prologues, $v0/$v1
 * temps, no trapping adds); its .sdata is the three items below, which SortEMDs reaches
 * through $gp, and the commons gSubdivideCount/gGabeInCamera are $gp too.
 */

/* A terrain polygon queued by EGSDisplaySortSector for subdivision (gSubdividePolys). */
typedef struct EGSSubdividePoly {
    /* 0x00 */ void *poly;
    /* 0x04 */ s16 level; /* split into 4^level pieces */
    /* 0x06 */ u16 shade;
    /* 0x08 */ u32 info[2];
} EGSSubdividePoly; /* size 0x10 */

/* .sdata */
u8 gIndoorsOffset = 0x12; /* unreferenced */
s8 gSectorOffset = 0;     /* OT depth offset of the sector being sorted (EGSDisplaySortSector) */
static s32 mSortOddFrame = 0; /* counts terrain sorts; animated lights run on odd ones */

s32 gSubdivideCount; /* common, $gp: entries queued in gSubdividePolys */
u8 gGabeInCamera;    /* common, $gp: the player is drawn in this view */

extern EGSSubdividePoly gSubdividePolys[];
extern EGSDamagePoly gDamagePolys[DAMAGE_MAX];
extern EGSAnim *gGabeSectorAnim;
extern s32 gTerrainPolys;   /* terrain polygons sorted this frame */
extern s32 gCollisionPolys; /* collision faces gathered this frame */

/* Defined in egsemda.s */
void EGSDisplaySortDamage(EGSDamagePoly *dp, s32 infrared, u32 *ot, u32 *uv);
u8 EGSDisplaySubdivideEMDPoly(EGSSubdividePoly *p, u32 *ot);
void EGSDisplaySetupGTENoLight(void *m);
s32 EGSDisplaySectorOnScreen(EGSMasterAnim *master);
void EGSDisplaySortSector(EGSSectorModel *model, u32 flags, u32 *ot, EGSAnim *anim);
void EGSDisplayRunAnimatedLights(EGSSectorModel *model);

/* Sorts the damage decals into the current camera's OT. */
void SortDamage(s32 sortBuffer) {
    s32 i;

    for (i = 0; i < DAMAGE_MAX; i++) {
        EGSDamagePoly *dp = (EGSDamagePoly *)(i * sizeof(EGSDamagePoly) + (u32)gDamagePolys);

        if (dp->active) {
            EGSDisplaySortDamage(dp, gCameraArray[gCurrentCamera].flags & EGS_CAMERA_INFRARED,
                                 (u32 *)gOtbl[sortBuffer].org, dp->uv);
        }
    }
}

/* Subdivides the polygons EGSDisplaySortSector queued, while the packet area has room. */
void EGSDisplaySubdividePolys(s32 sortBuffer) {
    SVECTOR unused; /* never used; the original's frame has the 8 bytes */
    u32 i = 0;

    if (gSubdivideCount != 0) {
        do {
            EGSSubdividePoly *p = &gSubdividePolys[i];
            s32 size = 0;
            s32 piece = 0x34; /* sizeof(POLY_GT4) */
            s32 j;
            s32 pkt;
            s32 level = p->level;

            pkt = (s32)GsOUT_PACKET_P;
            for (j = 0; j < level; j++) {
                piece <<= 2;
                size += piece;
            }
            if (pkt + size >= (s32)gPacketAreaEnd) {
                gPacketAreaFull = 1;
                return;
            }
            if (!EGSDisplaySubdivideEMDPoly(p, (u32 *)gOtbl[sortBuffer].org)) {
                return;
            }
            i++;
        } while (i < gSubdivideCount);
    }
}

#define SORT_NO_SECTOR 666 /* the camera is in no sector */
#define SORT_MAX_LIT 19    /* sectors whose animated lights run */

/* Fog end for the terrain: start + (0x1000 - start) >> shift. */
#define FOG_END(start, shift) ((start) + ((0x1000 - (start)) >> (shift)))

/* Sorts the camera's terrain sector models (one EMD per sector) into the OT, then the
 * damage decals and the polygons queued for subdivision, then runs the animated lights. */
#ifdef NON_MATCHING
/* Not matching yet (39 differing words, all in the straight-line block between the fog
 * setup and the EGSDisplayGetPointSector call; the INCLUDE_ASM below is the build source).
 * Shape facts that are matched: `node` is the param itself, one skip duplicates
 * `node = node->next` (14 refs: node outranks nLit, s5 outweighs s4, so reload spills
 * s4/s7 and isIdentity lands at 0xA8), `visible` if/else, block-local `offset` (loop.c
 * hoists the 18, reload rematerializes it), `i` reused for the fog start (lives to the
 * lights loop: cse keeps it as the copy's canonical reg, global gives it $s0).
 * Left: the original schedules gabeSector's `lui $s0,2`/and early and loads frame->t[0]
 * once for both the 0x1F8003FC store and pos.vx; sched1 here boosts the single-set
 * gabeSector `and` to just before the call. A temp for t[0] gets one load but 0x7a8 size
 * (pos.vx's store floats above the 0x1F8003FC store, so the pos.vy loads fill the nops);
 * making the temp twice-set with an empty asm does not change that. */
void SortEMDs(EGSCamera *camera, EGSListNode *node, s32 sortBuffer) {
    EGSSectorModel *lit[20];
    VECTOR pos;
    s32 farEnd;
    u32 *ot;
    s32 gabeSector;
    s32 camSector;
    u8 isIdentity;
    EGSAnim *anim;
    EGSMasterAnim *master;
    EGSAnim *sector;
    u32 flags;
    s32 start;
    s32 shift;
    s32 nLit;
    s32 i;
    u8 first;
    u8 onScreen;
    s32 visible;

    first = 1;
    i = gTerrainFog & 0xFFFF;
    start = i;
    if (camera->index) {
        start = i + (i >> 3);
    }
    shift = gTerrainFog >> 16;
    farEnd = FOG_END(start, shift);
    nLit = 0;
    ot = (u32 *)gOtbl[sortBuffer].org;
    gabeSector = gGabeSectorAnim->master->flags & EGS_MASTER_SECTOR_O;
    *(s32 *)0x1F8003FC = camera->frame->matrix.t[0] + (camera->frame->matrix.t[2] << 16);
    pos.vx = camera->frame->matrix.t[0];
    pos.vy = camera->frame->matrix.t[1];
    pos.vz = camera->frame->matrix.t[2];
    pos.vy = -pos.vy;
    sector = EGSDisplayGetPointSector(&pos.vx);
    if (sector != NULL) {
        camSector = sector->master->flags & EGS_MASTER_SECTOR_O;
    } else {
        camSector = SORT_NO_SECTOR;
    }
    gSubdivideCount = 0;
    if (camera->index != 0 || (camera->refAnim != NULL && camera->refAnim->node[0] == NULL) ||
        (camera->flags & EGS_CAMERA_INFRARED) || (gCameraArray[3].flags & EGS_CAMERA_DISPLAYED)) {
        gGabeInCamera = 0;
    } else {
        gGabeInCamera = 1;
    }
    gFogEnd = gFogFlag != 0 ? FOG_END(start, shift) : 0x1000;
    farEnd += farEnd >> 1;
    if (camera->index == 0) {
        gTerrainPolys = 0;
        gCollisionPolys = 0;
        mSortOddFrame++;
        if (gFlashEffect > 0) {
            gFlashEffect--;
        }
    }
    while (node != NULL) {
        anim = node->data;
        master = anim->master;
        if (!(master->flags & EGS_MASTER_NO_BOX) || (anim->flags & EGS_ANIM_HIDDEN)) {
            goto next;
        }
        isIdentity = anim->frame == (EGSFrame *)&gEGSIdentityMatrix;
        camera->sectorsSorted++;
        gSectorOffset = 0;
        flags = 300;
        if (!isIdentity || gFlashlightList != NULL || first || gFlashEffect > 0) {
            if (first) {
                EGSDisplaySetupGTE(&gEGSIdentityMatrix);
                first = 0;
                SortDamage(sortBuffer);
            }
            EGSDisplaySetupGTENoLight(anim->frame);
            if (gFlashlightList != NULL && isIdentity) {
                flags |= 0x80000000;
            }
            if (gFlashEffect > 0) {
                flags |= 0x40000000;
            }
        }
        if (camera->flags & EGS_CAMERA_INFRARED) {
            flags = 0x200000C8;
        }
        if (master->flags & EGS_MASTER_SECTOR_9) {
            gFogFlag = 0x3FFF;
            gFogEnd = 0x2000;
        }
        if (camera->index == 0 && (gCameraArray[3].flags & EGS_CAMERA_DISPLAYED)) {
            gFogFlag = 0x20100;
            gFogEnd = 900;
            flags |= 0x10000000;
        }
        EGSDisplaySetupGTENoLight(anim->frame);
        if (!isIdentity) {
            if (!(anim->flags2 & EGS_ANIM2_FAR_VISIBLE)) {
                visible = EGSDisplayOnScreen(8000, 200);
            } else {
                visible = 1;
            }
            if (!visible) {
                node = node->next;
                continue;
            }
        } else if (camSector == gabeSector && camSector != SORT_NO_SECTOR &&
                   camSector != (master->flags & EGS_MASTER_SECTOR_O)) {
            s32 offset = 18;

            gOtbl[sortBuffer].org = ot + offset;
            gSectorOffset = offset;
        }
        if (nLit < SORT_MAX_LIT) {
            lit[nLit++] = master->model.sector;
        }
        onScreen = 0;
        if ((u32)gGameTick > 8) {
            onScreen = EGSDisplaySectorOnScreen(master) != 0;
        }
        EGSDisplaySortSector((anim->flags2 & EGS_ANIM2_DETAIL) ? master->detail.sector : master->model.sector,
                             flags, onScreen ? (u32 *)gOtbl[sortBuffer].org : NULL, anim);
        gOtbl[sortBuffer].org = ot;
        if (master->flags & EGS_MASTER_SECTOR_9) {
            gFogEnd = farEnd;
            gFogFlag = gTerrainFog;
        }
        if (!isIdentity) {
            EGSDisplaySetupGTENoLight(&gEGSIdentityMatrix);
        }
    next:
        node = node->next;
    }
    if (!first) {
        SCRATCH_CALL1(EGSDisplaySubdividePolys, sortBuffer);
    }
    if (camera->index == 0 && (mSortOddFrame & 1)) {
        for (i = 0; i < nLit; i++) {
            EGSDisplayRunAnimatedLights(lit[i]);
        }
    }
}
#else
INCLUDE_ASM("asm/main/nonmatchings/egssort", SortEMDs);
#endif
