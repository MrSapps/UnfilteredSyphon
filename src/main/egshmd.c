#include "common.h"
#include "egsmisc.h"

#include "game.h"
#include "egsmath.h"
#include "egsframe.h"
#include "scratch.h"
#include "egsdisp.h"
#include "egshmd.h"
#include "egsmem.h"
#include "egsdebug.h"

#define ABS(x) ((x) >= 0 ? (x) : -(x))

/* This TU's .data/.sdata are defined below in original order (docs/data_layout.md). */


extern GsOT hmdOtbl[24];

/* .data */
VECTOR gNPCGouraudLight = { 0x960, 0, 0x960, 0 };
u8 gDLA_none[0xB4] = { 0 };
u8 gDLA_npc_gun_flash[0xB4] = {
    0x00, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x80, 0x0C, 0x40, 0x0B, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0x60, 0x04, 0xC0, 0x03, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x40, 0x06, 0x00, 0x00, 0x00, 0x00, 0xA0, 0x05, 0x00, 0x05, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x80, 0x0C, 0x40, 0x0B, 0x00, 0x00,
    0xC0, 0x0D, 0x00, 0x00, 0x00, 0x00, 0xE0, 0x0B, 0xA0, 0x0A, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x0A, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x08, 0x80, 0x07, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x0A, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x08, 0x80, 0x07, 0x00, 0x00,
    0x40, 0x06, 0x00, 0x00, 0x00, 0x00, 0xA0, 0x05, 0x00, 0x05, 0x00, 0x00,
};
/* GPU code (0x22: semi-transparent flat triangle) + colour of each infrared image layer (egsdisp) */
u32 gImageColors[6] = { 0x222D0209, 0x22621A05, 0x22956807, 0x22ABA500, 0x2296DC00, 0x2200FF48 };

/* .sdata */
void *gHMDDLA = gDLA_none;
void *gInfraredModel = NULL;
EGSAnim *gSnifferAnim = NULL;
s32 gGabeZ = 0;
u8 *gImageEnd = NULL;
s32 gGouraudLightLevel = 0;
void (*gHADoneCallback)(EGSAnim *anim) = NULL;
s32 gImagePtr = 0;
s32 gInfraredColorNormal = 0xFF00FF00;
s32 gInfraredColorSniffer = 0x360087F9;
s32 gInfraredModes[2] = { 0xFF00FF00, 0x360087F9 };
s32 gHMDSortCount = 0;
static u8 mInfraredReset = 1; /* reset the infrared images */
static char mIRErrorString[7] = "IR ERR"; /* SortHMDs (asm) still refers to it by name */

/* .rdata: __FILE__ of the asserts, named because SortHMDs (asm) also passes it */
static const char mEGSHMDSourceFile[] = "s/egshmd.c";

/* commons */
s32 gInfraredColor;


/* The original keeps a dead ret=0 in s2 but returns a literal 0 on both paths: s2 needs a use that survives
 * flow/global-alloc but emits no code. Tried (r5A..r9W): REG_EQUIV single-set ret, dead counters, in-loop
 * `ret = ret`, ret placed after the loop's first branch (not hoisted -> real addu), combine-folded uses
 * (`ret & count`, `ret != 0`: ret is set twice so combine's nonzero_bits is unknown). */
s32 EGSDisplayCalculateHMDTerrainLighting(EGSListNode *node, EGSAnim *anim, SVECTOR *out) {
    EGSPointSource acc;
    VECTOR p;
    EGSMasterAnim *model;
    EGSFrame *frame;
    s32 count;
    s32 ret;

    frame = anim->frame;
    acc.pos[0] = frame->matrix.t[0];
    acc.pos[1] = frame->matrix.t[1];
    acc.pos[2] = frame->matrix.t[2];
    acc.count = acc.sum[0] = acc.sum[1] = acc.sum[2] = 0;
    EGSFrameGetPosition(anim->frame, NULL, &p);
    ret = 0;
    for (; node != NULL; node = node->next) {
        ret = 0;
        model = ((EGSAnim *)node->data)->master;
        if ((model->flags & EGS_MASTER_NO_BOX) && p.vx > model->box.min.vx && p.vx < model->box.max.vx && p.vz > model->box.min.vz &&
            p.vz < model->box.max.vz) {
            EGSDisplayPointColor(model->model.sector, &acc);
        }
    }
    count = acc.count;
    if (count != 0) {
        out->vx = acc.sum[0] / count * 16;
        out->vy = acc.sum[1] / count * 16;
        out->vz = acc.sum[2] / count * 16;
        /* FAKE: an empty asm use of ret stands in for whatever kept ret (s2) live in the original;
         * the in-loop `ret = 0` is hoisted and turned into a no-op `s2 = s2` deleted in final. */
        __asm__("" : : "r"(ret));
        return 0;
    }
    out->vx = out->vy = out->vz = 450;
    return 0;
}

EGSAnim *EGSDisplayGetHMDSector(EGSAnim *anim) {
    VECTOR pos;

    pos.vx = anim->frame->matrix.t[0];
    pos.vy = anim->frame->matrix.t[1];
    pos.vz = anim->frame->matrix.t[2];
    pos.vy = -pos.vy;
    return EGSDisplayGetPointSector(&pos.vx);
}

s32 EGSDisplayHMDInActiveSector(EGSAnim *anim) {
    EGSAnim *sector = EGSDisplayGetHMDSector(anim);

    if (sector != NULL && sector->node[0] != NULL) {
        return 1;
    }
    return 0;
}

s16 EGSDisplayGetAnimSector(EGSAnim *anim) {
    EGSAnim *sector = EGSDisplayGetHMDSector(anim);

    if (sector != NULL && sector->node[0] != NULL) {
        return sector->master->model.sector->id;
    }
    return -1;
}

void EGSDisplayHAInterpolate(EGSAnim *anim, HAnimation *ha, s32 steps) {
    EGSAnim *a = anim;
    s32 count = a->master->model.hmd->numBlocks;
    s32 i;
    SVECTOR tmp;

    for (i = 0; i < count; i++) {
        ha->saved[i] = a->rot[i];
    }
    for (i = 0; i < steps; i++) {
        EGSDisplayHAnimate(anim, ha, 0);
    }
    for (i = 0; i < count; i++) {
        tmp = a->rot[i];
        a->rot[i] = ha->saved[i];
        ha->saved[i] = tmp;
    }
    ha->frame = 1;
    ha->cur = ha->data;
    ha->flags.all |= steps + 0x20000000;
}

void EGSDisplayHADoneCallback(void (*callback)()) {
    gHADoneCallback = callback;
}

s32 Fooble(s32 a, s32 b);

s32 HMDInitOT(void)
{
    int i;

    for (i = 0; i < 24; i++) {
        hmdOtbl[i].length = 8;
        hmdOtbl[i].org = EGSMemMalloc(0x400);
        GsClearOt(0, 0, &hmdOtbl[i]);
    }
    return 0x6000;
}

void EGSDisplayInfraredOn(EGSCamera *camera, s32 mode)
{
    u8 *area;
    int i;

    area = EGSDisplayPacketAreaMalloc(40000);
    if (area == NULL) {
        EGSDebugAssert(1, 0, mEGSHMDSourceFile, 261);
    }
    if (mode >= 2) {
        EGSDebugAssert(1, 0, mEGSHMDSourceFile, 262);
    }
    camera->flags |= EGS_CAMERA_INFRARED;
    gInfraredColor = gInfraredModes[mode];
    for (i = 0; i < EGS_IMAGE_MAX; i++) {
        gImages[i].packets = area;
        area += 8000;
        gImages[i].start = NULL;
        gImages[i].levels = 0;
    }
    gImagePtr = 0;
}

void EGSDisplayInfraredOff(EGSCamera *camera)
{
    camera->flags &= ~EGS_CAMERA_INFRARED;
    EGSDisplayPacketAreaFree();
}

extern HMDCacheList gGabeCache;
void egsDisplaySetupDamage(EGSHMDModel *hmd, EGSAnim *anim)
{
    s32 *dst = (s32 *)0x1F8000C0;
    HMDCacheList *cache = hmd->cache;
    HMDCacheEntry *entry;
    int i, j, n;

    if (anim == gCameraArray[0].refAnim) {
        cache = &gGabeCache;
    }
    if (cache != NULL) {
        for (i = 0; i < cache->count; i++) {
            entry = &cache->entries[i];
            if (entry->owner == anim) {
                n = entry->numDamage;
                for (j = 0; j < n; j++) {
                    *dst++ = entry->damage[j];
                }
                break;
            }
        }
    }
    *dst = 0;
}

s32 DoSortHMD(EGSHMDModel *hmd, s32 arg1, s32 arg2, EGSAnim *anim)
{
    VECTOR dir;
    MATRIX *coord;
    void *dla;
    u8 small = hmd->flags & 1;
    s32 ret;

    /* the original tests the flags as a word here (lw, not lbu) */
    if (*(u32 *)&anim->flags & (EGS_ANIM_FORCE_UPDATE | EGS_ANIM_UPDATE_FRAMES)) {
        EGSFrameUpdateHierarchy(anim->frame);
        anim->flags &= ~EGS_ANIM_FORCE_UPDATE;
    }
    if (anim->flags & (EGS_ANIM_UNPOSED | EGS_ANIM_SKIP_FRAME)) {
        if (anim->flags & EGS_ANIM_SKIP_FRAME) {
            anim->flags &= ~EGS_ANIM_SKIP_FRAME;
        }
        return 0;
    }
    if (anim->flags2 & EGS_ANIM2_GUN_FLASH) {
        coord = &anim->data.frames[0]->matrix;
        dla = anim->light->dla;
        dir.vx = coord->m[0][2];
        dir.vy = coord->m[1][2];
        dir.vz = coord->m[2][2];
        dir.vy = -dir.vy;
        if (dla == gDLA_npc_gun_flash) {
            dir.vx = -dir.vx;
            dir.vy = -dir.vy;
            dir.vz = -dir.vz;
        }
        gHMDDLA = dla;
        GsLIGHTWSMATRIX.m[0][0] = dir.vx;
        GsLIGHTWSMATRIX.m[0][1] = dir.vy;
        GsLIGHTWSMATRIX.m[0][2] = dir.vz;
    }
    egsDisplaySetupDamage(hmd, anim);
    if (small) {
        ret = EGSDisplaySortSmallHMD(hmd, arg1, arg2, anim);
    } else {
        ret = EGSDisplaySortHMD(hmd, arg1, arg2, anim);
    }
    anim->flags |= EGS_ANIM_DRAWN;
    gHMDDLA = gDLA_none;
    return ret;
}

void InitImages(void)
{
    int i;

    for (i = 0; i < EGS_IMAGE_MAX; i++) {
        gImages[i].start = NULL;
    }
    gImagePtr = 0;
}

typedef struct Str7 {
    char c[7];
} Str7;

extern EGSAnim *gHMDSortArray[];
extern VECTOR gPCGouraudLight;

void EGSDisplaySetupGTE(EGSFrame *frame);
s32 EGSDisplayOnScreen(s32 dist, s32 arg1);

/* GTE far (back) colour: RBK, GBK, BBK */
#define gte_SetBackColor(r, g, b) \
    __asm__ volatile("ctc2 %0, $13\n\tctc2 %1, $14\n\tctc2 %2, $15" : : "r"(r), "r"(g), "r"(b))

/* Four-argument call on the scratchpad stack (see scratch.h) */
#define SCRATCH_CALL4(fn, a, b, c, d)                                                    \
    __asm__ volatile(SCRATCH_ENTER "move $4, %0\n\tmove $5, %1\n\tmove $6, %2\n\tmove $7, %3\n\t" \
                     "jal " #fn "\n\t" SCRATCH_LEAVE                                     \
                     :                                                                   \
                     : "r"(a), "r"(b), "r"(c), "r"(d)                                    \
                     : SCRATCH_CLOBBERS)

#define SORT_MAX 6

#ifdef NON_MATCHING
/* register allocation: different pseudos spill and the reload registers are s0/s5/s7 instead of s3/s5/s7.
 * r11AC: the original's spill slots run 0x38 camera, 0x40 sortBuffer, 0x48 gabe, 0x50 count,
 * 0x58 index, 0x60 fogNear, 0x68 fogFar, 0x70 fogOn, 0x78 savedPacket, 0x80 infrared,
 * 0x88 sniffer, 0x90 snifferModel (pseudo = declaration order, now matched); fogRange lives in fp
 * and image in s6 there, ours spills fogRange (frame 0x120 vs 0x118). fogNear's initialiser goes
 * through a separate pseudo (andi -> 0xD8 slot -> copied to 0x60).
 * r12AD: 434 -> 274 by giving the first loop its own anim pointer (one pseudo spanning both loops
 * conflicted with everything). The 0xD8 slot is shared by the andi temp and the &sorted giv: both
 * were global-alloc'd to s3 and kicked out when reload took s3 as a spill reg (alter_reg reuses
 * spill_stack_slot[from_reg]), so the original's reload picks s3/s5/s7, ours s0/s5/s7. Tried with no
 * gain: splitting isSniffer/z/dist per loop, a distinct i/t/d in the later loops, gabe/count/index
 * assigned after the decls, (u16)/&= forms for fogNear. Forcing fogRange into $fp: 434 -> 365
 * before the split, but 274 -> 307 after it, so the fp/s6 choice is not the main remaining cost. */
void SortHMDs(EGSCamera *camera, EGSListNode *anims, s16 sortBuffer)
{
    EGSAnim *sorted[SORT_MAX];
    s16 depths[SORT_MAX];
    s32 slot = 0;
    EGSAnim *gabe = gPointSourceArray[0].anim;
    s32 count = 0;
    s32 index = camera->index;
    s32 fogNear = gTerrainFog & 0xFFFF;
    s32 fogFar;
    s32 fogRange;
    s32 fogOn;
    u8 *savedPacket;
    u8 infrared;
    u8 sniffer;
    EGSMasterAnim *snifferModel;
    EGSImage *image;
    EGSAnim *anim;
    EGSMasterAnim *model;
    EGSAnimLight *light;
    EGSHMDModel *hmd;
    u8 isSniffer;
    u8 isGabe;
    s16 bias;
    s16 z;
    s16 r, g, b;
    s32 dist;
    s32 flags;
    s32 ot;
    s32 i;
    s32 t;
    s32 level;
    s32 d;

    if (index) {
        fogNear += fogNear >> 3;
    }
    gHMDDLA = gDLA_none;
    savedPacket = NULL;
    infrared = 0;
    sniffer = 0;
    fogFar = fogNear + ((0x1000 - fogNear) >> (gTerrainFog >> 16));
    fogRange = fogFar - fogNear;
    fogOn = gFogFlag;
    image = NULL;
    gHMDSortCount = 0;
    snifferModel = gSnifferAnim->master;
    if (camera->flags & 0x10) {
        if (gInfraredColor == gInfraredColorSniffer) {
            sniffer = 1;
        } else {
            infrared = 1;
        }
    }
    if (anims != NULL && camera->index) {
        anims = gCameraArray[0].anims;
    }
    if (mInfraredReset) {
        mInfraredReset = 0;
        InitImages();
    }
    if (camera->flags & 0x10) {
        i = gImagePtr++;
        if (gImagePtr == EGS_IMAGE_MAX) {
            gImagePtr = 0;
        }
        image = &gImages[i];
        image->levels = 0;
    }

    for (; anims != NULL; anims = anims->next) {
        EGSAnim *a;

        a = anims->data;
        isSniffer = 0;
        if (sniffer) {
            isSniffer = a->master == snifferModel;
        }
        if ((a->master->flags & EGS_MASTER_HMD) && a->data.frames != NULL && a->rot != NULL &&
            (!(a->flags & EGS_ANIM_HIDDEN) || isSniffer) && (!(a->master->flags & EGS_MASTER_HMD_NOSHADE) || isSniffer)) {
            if (a->flags2 & EGS_ANIM2_NO_CULL) {
                dist = 20000;
            } else {
                dist = 4500;
            }
            EGSDisplaySetupGTE(a->frame);
            if (!index && !isSniffer) {
                EGSDisplayAnimateHMD(a);
            }
            z = EGSDisplayOnScreen(dist, 0xF0);
            if (z > 1000 && !index) {
                z = EGSDisplayOnScreen(dist, 0xCD);
            }
            if (a == gabe) {
                gGabeZ = z;
                if (index || (camera->flags & 0x10) || (gCameraArray[3].flags & 1)) {
                    goto next;
                }
            }
            if (z != 0) {
                if (count >= SORT_MAX) {
                    count = SORT_MAX - 1;
                }
                sorted[count++] = a;
                if (!isSniffer) {
                    depths[slot++] = z;
                } else {
                    depths[slot++] = 200;
                }
            } else {
                a->light->fog = 100;
            }
        }
    next:
        a->flags &= ~EGS_ANIM_DRAWN;
        a->lightAttr &= ~EGS_ANIM_LIGHT_TRANSLUCENT;
    }

    for (i = 0; i < count; i++) {
        anim = sorted[i];
        model = anim->master;
        light = anim->light;
        if (index) {
            ot = i * 4 + gCurrentDrawBuffer + 2;
        } else {
            ot = i * 4 + gCurrentDrawBuffer;
        }
        bias = 0;
        isSniffer = 0;
        hmd = model->model.hmd;
        z = depths[i];
        if (sniffer) {
            isSniffer = model == snifferModel;
        }
        isGabe = anim == gabe;
        flags = camera->flags;
        r = light->r;
        if (r >= 0x1000) {
            r = 0xFFF;
        }
        g = light->g;
        if (g >= 0x1000) {
            g = 0xFFF;
        }
        b = light->b;
        if (b >= 0x1000) {
            b = 0xFFF;
        }
        if (anim->flags3 & EGS_ANIM3_BEHIND_NEAR) {
            bias = -24;
        } else {
            d = 24;
            if (isGabe && !(anim->flags3 & 1)) {
                if (gabe->flags3 & EGS_ANIM3_ON_TRIANGLE) {
                    d = 18;
                } else {
                    d = 12;
                }
            }
            if (anim->side == 1) {
                bias = d;
            } else if (anim->side == -1) {
                bias = -d;
            }
        }
        light->fog = 0;
        gGouraudLightLevel = 0x600;
        if (infrared) {
            gte_SetBackColor(0, 3000, 0);
        } else {
            if (fogOn && fogFar < z && !index && !(anim->flags2 & EGS_ANIM2_GUN_FLASH)) {
                light->fog = 100;
                continue;
            }
            if (fogOn && fogNear < z) {
                t = fogFar - z;
                d = t * 100 / fogRange;
                level = t * 1536 / fogRange;
                r = r * t / fogRange;
                g = g * t / fogRange;
                light->fog = 100 - d;
                gGouraudLightLevel = level;
                gte_SetBackColor(r, g, b * t / fogRange);
            } else if (z >= 0x200 && model->detail.hmd != NULL) {
                level = 0x400 - z;
                if (level < 0) {
                    level = 0;
                }
                gGouraudLightLevel = level * 3;
                d = 0x600 - level * 3;
                if (d > 0) {
                    r = r + d < 0x1000 ? r + d : 0xFFF;
                    g = g + d < 0x1000 ? g + d : 0xFFF;
                    b = b + d < 0x1000 ? b + d : 0xFFF;
                }
                gte_SetBackColor(r, g, b);
            } else {
                gte_SetBackColor(r, g, b);
            }
        }
        GsClearOt(0, 0, &hmdOtbl[ot]);
        if (model->detail.hmd != NULL && !index && z >= 0x400) {
            hmd = model->detail.hmd;
        }
        if (flags & 0x10) {
            if (infrared || isSniffer) {
                savedPacket = GsOUT_PACKET_P;
                gImageEnd = image->packets + 8000;
                if (image->levels == 0) {
                    image->start = image->packets;
                    GsOUT_PACKET_P = image->packets;
                } else {
                    GsOUT_PACKET_P = image->end;
                }
                image->marks[image->levels] = GsOUT_PACKET_P;
                image->depths[image->levels++] = z >> 2;
                if (model != snifferModel) {
                    hmd = gInfraredModel;
                    if (hmd == NULL) {
                        EGSDebugAssert(1, 0, mEGSHMDSourceFile, 640);
                    }
                }
            } else {
                flags = (flags & ~0x10) | 0x8000;
            }
        }
        if (z < 70 && isGabe && !(anim->flags3 & EGS_ANIM3_BEHIND_NEAR)) {
            flags |= 0x8000;
            anim->lightAttr |= EGS_ANIM_LIGHT_TRANSLUCENT;
        }
        GsSetFlatLight(1, isGabe ? &gPCGouraudLight : &gNPCGouraudLight);
        if (isSniffer) {
            gte_SetBackColor(0, 0, 0xC00);
            DoSortHMD(hmd, 0x100000, (s32)gOtbl[sortBuffer].org, anim);
        } else if (index || !(gCameraArray[3].flags & 1)) {
            if (hmd->flags & 1) {
                DoSortHMD(hmd, (flags << 16) + z, (s32)hmdOtbl[ot].org + 0x200, anim);
            } else {
                SCRATCH_CALL4(DoSortHMD, hmd, (flags << 16) + z, (s32)hmdOtbl[ot].org + 0x200, anim);
            }
        }
        if (infrared || isSniffer) {
            image->end = GsOUT_PACKET_P;
            if (GsOUT_PACKET_P - image->start > 8000) {
                *(Str7 *)gErrorString = *(Str7 *)mIRErrorString;
            }
            GsOUT_PACKET_P = savedPacket;
            if (isSniffer) {
                continue;
            }
        }
        if (!index && !isGabe) {
            gHMDSortArray[gHMDSortCount++] = anim;
        }
        d = (z >> 2) + bias;
        if (d <= 0) {
            d = 1;
        }
        hmdOtbl[ot].point = d;
        GsSortOt(&hmdOtbl[ot], &gOtbl[sortBuffer]);
    }

    if (!index) {
        for (i = 0; i < gHMDSortCount; i++) {
            if (gPointSourceCount >= 10) {
                break;
            }
            gPointSourceArray[gPointSourceCount].anim = NULL;
            gPointSourceArray[gPointSourceCount++].anim2 = gHMDSortArray[i];
        }
    }
}
#else
INCLUDE_ASM("asm/main/nonmatchings/egshmd", SortHMDs);
#endif

void EGSDisplayRegisterInfraredModel(void *model)
{
    gInfraredModel = model;
}

void EGSDisplayRegisterSnifferAnim(void *anim)
{
    gSnifferAnim = anim;
}

void EGSDisplayAnimateHMD(EGSAnim *anim)
{
    EGSAnim *a = anim;
    EGSListNode *node = anim->haList;
    HAnimation *ha;

    if (anim->data.frames == NULL || anim->rot == NULL) {
        return;
    }
    while (node != NULL) {
        ha = node->data;
        node = node->next;
        if (ha->type == 0 || ha->type == 0x4000) {
            EGSDisplayHAnimate(anim, ha, 1);
        }
    }
    for (node = a->haList; node != NULL;) {
        ha = node->data;
        node = node->next;
        if (ha->type == 0x8000) {
            EGSDisplayHAnimate(anim, ha, 1);
        }
    }
    if (gHADoneCallback != NULL) {
        gHADoneCallback(anim);
    }
}

/* moves angle a a quarter of the way towards angle b (4096 units per turn) */
s32 Fooble(s32 a, s32 b)
{
    if (ABS(a - b) > 0x800) {
        if (a < 0) {
            b -= 0x1000;
        } else {
            a -= 0x1000;
        }
    }
    a += (b - a) >> 2;
    if (a < -0x800) {
        a += 0x1000;
    }
    if (a > 0x800) {
        a -= 0x1000;
    }
    return a;
}

/* s32 temps (and an s32 b3) keep the halfword sums out of HImode narrowing; otherwise the
 * add/or ties its result to the zero-extended byte operand and the vz stores of the four
 * delta-decode branches are not cross-jumped into one tail. */
void EGSDisplayHAnimate(EGSAnim *anim, HAnimation *ha, u8 apply)
{
    MATRIX mat;
    EGSAnim *a;
    EGSHMDModel *hmd;
    u8 blend;
    s32 code;
    u16 mask;
    u16 weight;
    EGSFrame **frames;
    u8 *data;
    u8 *start;
    SVECTOR *rot;
    EGSFrame *frame;
    EGSFrameNode *node;
    EGSFrameNode *cur;
    s32 b;
    s32 n;
    s32 i;

    weight = 0x7FFF;
    data = ha->cur;
    blend = (ha->flags.all >> 29) & 1;
    a = anim;
    frames = a->data.frames;
    hmd = a->master->model.hmd;
    if ((data[0] & 0xF0) != 0xF0) {
        return;
    }
    code = data[1];
    ha->frame = code;
    if (!blend) {
        if (code == 0xFC && (ha->flags.all & 0x10000000)) {
            data = ha->cur = ha->data;
            code = data[1];
            ha->frame = code;
        }
        if ((ha->callbackFlags & 0x04000000) && (ha->callbackFlags & 0xFF) == code && ha->callback != NULL) {
            start = ha->data;
            ha->callback(anim, code | 0x04000000, ha->callbackArg);
            if (ha->data != start) {
                return;
            }
        }
    } else {
        n = ha->flags.steps;
        if (code == 0xFC) {
            data = ha->cur = ha->data;
            code = data[1];
        }
        if (ha->type == 0x8000) {
            weight = 0x2B2D;
        } else if (ha->type == 0x4000) {
            weight = 0x54D2;
        }
        if (--n == 0) {
            ha->flags.all &= 0xDFFFFF00;
        } else {
            ha->flags.all = (ha->flags.all & ~0xFF) | n;
        }
    }
    data += 2;
    mask = (data[0] << 8) | data[1];
    data += 2;
    for (i = 0; i < hmd->numBlocks; i++, mask >>= 1) {
        b = data[0];
        rot = &a->rot[i];
        frame = frames[i];
        if (blend) {
            node = frame->node;
            if (weight & 1) {
                rot->vx = Fooble(rot->vx, ha->saved[i].vx);
                rot->vy = Fooble(rot->vy, ha->saved[i].vy);
                rot->vz = Fooble(rot->vz, ha->saved[i].vz);
                EGSRotMatYXZ(rot, &mat);
                mat.t[0] = node->local.t[0];
                mat.t[1] = node->local.t[1];
                mat.t[2] = node->local.t[2];
                frame->node->local = mat;
                frame->node->dirty = 1;
            }
            weight >>= 1;
        }
        if (mask & 1) {
            if (blend) {
                if (!(b & 0x80)) {
                    data += 2;
                } else if (b & 0x40) {
                    data += 4;
                } else if (!(b & 0x20)) {
                    data += 3;
                } else {
                    data += 6;
                }
                if (code == 1 || i == 0) {
                    data += 3;
                }
            } else {
                if (!(b & 0x80)) {
                    u8 b1 = data[1];
                    data += 2;
                    rot->vx += (s32)(b << 25) >> 27;
                    rot->vy += (s32)((b << 30) | ((b1 & 0xE0) << 22)) >> 27;
                    rot->vz += (s32)(b1 << 27) >> 27;
                } else if (b & 0x40) {
                    u8 b1 = data[1];
                    u8 b2 = data[2];
                    s32 b3 = data[3];
                    data += 4;
                    rot->vx += (s32)((b << 26) | ((b1 & 0xF0) << 18)) >> 22;
                    rot->vy += (s32)((b1 << 28) | ((b2 & 0xFC) << 20)) >> 22;
                    rot->vz += ((s32)(b2 << 30) >> 22) | b3;
                } else if (!(b & 0x20)) {
                    u8 b1 = data[1];
                    u8 b2 = data[2];
                    data += 3;
                    rot->vx += (s32)((b << 27) | ((b1 & 0xC0) << 19)) >> 25;
                    rot->vy += (s32)((b1 << 26) | ((b2 & 0x80) << 18)) >> 25;
                    rot->vz += (s32)(b2 << 25) >> 25;
                } else {
                    if (b & 0x10) {
                        b |= 0xE0;
                    } else {
                        b &= 0x1F;
                    }
                    { s32 t = ((u8)b << 8) + data[1]; rot->vx = t; }
                    { s32 t = (data[2] << 8) + data[3]; rot->vy = t; }
                    { s32 t = (data[4] << 8) + data[5]; rot->vz = t; }
                    data += 6;
                }
                if (code == 1) {
                    mat.t[0] = (s8)data[0];
                    mat.t[1] = -(data[1] << 24) >> 24;
                    mat.t[2] = (s8)data[2];
                    data += 3;
                } else {
                    cur = frame->node;
                    if (i == 0) {
                        data += 3;
                    }
                    mat.t[0] = cur->local.t[0];
                    mat.t[1] = cur->local.t[1];
                    mat.t[2] = cur->local.t[2];
                }
                if (apply) {
                    EGSRotMatYXZ(rot, &mat);
                    frame->node->local = mat;
                    frame->node->dirty = 1;
                }
            }
        }
    }
    ha->cur = data;
    if (!blend && data[1] == 0xFC) {
        if ((ha->flags.all & 0x10000000) && --ha->loops != 0) {
            if ((ha->callbackFlags & 0x10000000) && ha->callback != NULL) {
                ha->callback(anim, 0x10000000, ha->callbackArg);
            }
        } else {
            EGSDisplayHAStop(anim, ha->id);
        }
    }
}

