#include "common.h"
#include "egsmisc.h"
#include "game.h"
#include "egsframe.h"
#include "scratch.h"
#include "egsanim.h"
#include "egsdev.h"
#include "egsdisp.h"
#include "egshmd.h"
#include "egsmath.h"
#include "movie.h"
#include "link.h"
#include "egsmem.h"
#include "terrain.h"
#include "egstex.h"
#include "egsgeom.h"

/* egsdisp.c's data is defined before the first function */

typedef struct TILE {
    /* 0x00 */ u8 addr[3];
    /* 0x03 */ u8 len;
    /* 0x04 */ u8 r0, g0, b0, code;
    /* 0x08 */ s16 x0, y0;
    /* 0x0C */ s16 w, h;
} TILE;

typedef struct DISPENV {
    /* 0x00 */ s16 dispX;
    /* 0x02 */ u8 dispY; /* low byte tested: 0 = upper field */
    /* 0x03 */ u8 dispYHi;
    /* 0x04 */ s16 dispW, dispH;
    /* 0x08 */ s16 screen[4];
    /* 0x10 */ u8 isinter, isrgb24, pad0, pad1;
} DISPENV;

typedef struct GsBOXF {
    /* 0x00 */ u32 attribute;
    /* 0x04 */ s16 x, y;
    /* 0x08 */ u16 w, h;
    /* 0x0C */ u8 r, g, b;
} GsBOXF;

typedef struct DR_AREA {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 code[2];
} DR_AREA;

typedef struct DR_TPAGE {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 code[1];
} DR_TPAGE;

typedef struct DR_MODE {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 code[2];
} DR_MODE;

#define POLY_W(p, o) (*(s32 *)((p) + (o)))
#define POLY_H(p, o) (*(u16 *)((p) + (o)))

/* POLY_FT4 behind the EGS prim header */
typedef struct PrimFT4 {
    /* 0x00 */ EGSListNode *node;
    /* 0x04 */ u32 pri; /* OT depth */
    /* 0x08 */ u32 tag;
    /* 0x0C */ u32 code;
    /* 0x10 */ u32 xy0;
    /* 0x14 */ u8 u0, v0;
    /* 0x16 */ u16 clut;
    /* 0x18 */ u32 xy1;
    /* 0x1C */ u8 u1, v1;
    /* 0x1E */ u16 tpage;
    /* 0x20 */ u32 xy2;
    /* 0x24 */ u8 u2, v2;
    /* 0x26 */ u16 pad1;
    /* 0x28 */ u32 xy3;
    /* 0x2C */ u8 u3, v3;
    /* 0x2E */ u16 pad2;
} PrimFT4;

/* POLY_GT4 behind the EGS prim header */
typedef struct PrimGT4 {
    /* 0x00 */ EGSListNode *node;
    /* 0x04 */ u32 pri; /* OT depth */
    /* 0x08 */ u32 tag;
    /* 0x0C */ u32 code;
    /* 0x10 */ u32 xy0;
    /* 0x14 */ u8 u0, v0;
    /* 0x16 */ u16 clut;
    /* 0x18 */ u32 c1;
    /* 0x1C */ u32 xy1;
    /* 0x20 */ u8 u1, v1;
    /* 0x22 */ u16 tpage;
    /* 0x24 */ u32 c2;
    /* 0x28 */ u32 xy2;
    /* 0x2C */ u8 u2, v2;
    /* 0x2E */ u16 pad1;
    /* 0x30 */ u32 c3;
    /* 0x34 */ u32 xy3;
    /* 0x38 */ u8 u3, v3;
    /* 0x3A */ u16 pad2;
} PrimGT4;

/* signed halving that rounds toward zero */
#define HALF(x) ((x) < 0 ? -(-(x) >> 1) : (x) >> 1)

extern DisplayInterrupt gDisplayInterruptArray[DISPLAY_IRQ_MAX];
extern EGSListNode *gDisplayInterruptList;
typedef struct DisplayInitFlags {
    /* 0x00 */ u8 clearIrqs; /* clear the interrupt array on the next queue */
    /* 0x01 */ u8 initFade; /* (re)build the fade prims */
} DisplayInitFlags;

/* deferred re-inits requested by EGSDisplayReinitCameras */
typedef struct DamageInitFlags {
    /* 0x00 */ u8 initGabe;
    /* 0x01 */ u8 initDamage;
} DamageInitFlags;
extern void *gFlashlightFrame;
extern u8 gFlashlightHeadFlag;
extern u8 gRearViewFlag;
s16 gHMDVertTriplets; /* common, $gp */
extern MATRIX gEGSIdentityMatrix;
extern MATRIX GsIDMATRIX2;
extern u8 *GsOUT_PACKET_P;
extern u8 gGabeInCamera;
typedef struct FLEntry {
    /* 0x00 */ s32 x, y, z;
    /* 0x0C */ u32 angle; /* bit 31: wide beam */
} FLEntry;
extern FLEntry gFLArray[];
s32 gFLCount; /* common, $gp */
extern s16 gCurrentCamera;
extern VECTOR gPCGouraudLight;
extern MATRIX gCameraWSMatrix;
u8 gRunFlag; /* common, $gp */
extern u32 gImageColors[6]; /* GPU code + colour word of each infrared image layer */
extern const VECTOR mDisplayUpVector; /* up vector */
s32 gSubsectorsSorted; /* common, $gp */
s32 gSubsectorPolysSorted; /* common, $gp */
extern s32 gGameTick;
extern s16 gSortBuffer;
extern u8 *gPacketAreaEnd;
extern s32 gPacketAreaFull;
typedef struct Str8 {
    char s[8];
} Str8;

/* Run on the scratchpad stack (old sp saved at 0x1F800000). */
s32 gPointSourceHMD; /* common, $gp */
extern EGSAnim gCameraAnim; /* the camera as an anim (point source 1, collision faces) */
extern GsCOORDINATE2 gGabeCoord;
extern struct GsVIEW2 { MATRIX view; GsCOORDINATE2 *super; } gGabeView;
extern MATRIX gInvWSMatrix;
extern MATRIX gGabeWSMatrix;
extern MATRIX GsWSMATRIX;
extern s32 dTicks;
extern GsOT gammaOT[2];
extern s16 gDisplayBuffer;
extern void *gInitHeap;
s16 gMaxPackets; /* common, $gp */
extern void *gSortInfo;
extern HAnimation gHAnimationArray[HANIM_MAX];
extern EGSDamagePoly gDamagePolys[DAMAGE_MAX];
extern GsOT gOtbl[];
extern s32 gPacketAreaSize;
extern s32 gPacketAreaSafeSize;
/* Packet area per draw buffer, (&gOutPacket)[buffer] (8 bytes in the original map). The
 * original reaches [1] absolutely, which aspsx only does for a symbol of unknown size:
 * gOutPacket[1] / gOutPacket + 4 both come out $gp-relative, hence the equate. */
u8 *gOutPacket; /* common, $gp */
extern u8 *D_80110234; /* (&gOutPacket)[1] */
extern EGSListNode *gTextureAnimationList;
extern EGSListNode *gPointSourceList;
extern EGSListNode *gFlashlightList;
extern void (*gFadeCallback)();
/* The player's HMD instance list: an HMDCacheList with the one entry gGabeCacheEntry. Like
 * gOutPacket, its second word is reached absolutely in the original: the equate below. */
s32 gGabeCache; /* common, $gp */
extern HMDCacheEntry *D_8011045C; /* ((HMDCacheList *)&gGabeCache)->entries */
extern HMDCacheEntry gGabeCacheEntry;
extern void *gDLA_npc_gun_flash[];
extern char mEGSDisplaySourceFile[];
extern const GsBOXF mVideoBorderBox; /* video-mode border box */
extern u16 gCameraID;
extern s32 gFlashEffect;
extern s32 gFlashIntensity;
extern s16 gFrameRate;
extern void *gSectorsCollidedArray;
extern u16 gLoadC;
extern u16 gLoadG;
extern u16 gLoadP;
char gErrorString[8]; /* common, $gp */
extern s32 gCollideXZ;
extern s32 gFineCollideXZ;
extern EGSFaceNode *gFaceCache;
extern s32 gDamagePolyPtr;
extern s16 gFadeRate;
extern s16 gFadeRGB;
extern void *gScrimModel;
void (*gHADoneCallback)(); /* egshmd.c defines it; a tentative definition here so aspsx reaches it through $gp */
s32 gpuTime; /* common, $gp */
struct EGSFogInfo *gFogInfo; /* common, $gp */
extern u8 gFogScrimFlag;
extern s32 gAmbientLight; /* 0x00BBGGRR */
extern s32 gFlashlightIntensity;
extern s32 gFlashlightShift;
extern s32 gEmergencyRA;

EGSListNode *EGSListAdd(EGSListNode **list, void *data);
void EGSListRemove(EGSListNode **list, EGSListNode *node);
void *EGSMemMalloc(u32 size);
void DrawSync(s32 mode);
s32 VSync(s32 mode);
void DrawSyncCallback(void (*func)());
void ResetGraph(s32 mode);
void GsSwapDispBuff(void);
void GsClearOt(u16 offset, u16 point, GsOT *ot);
s32 EGSDisplayClear();
s32 EGSDisplayFlush(void);
void EGSDisplayQueueInterrupt(void (*func)(), s32 delay, s32 arg);
EGSAnim *EGSDisplayGetHMDSector(EGSAnim *anim);
EGSAnim *EGSDisplayGetPointSector(s32 *point);
HAnimation *EGSDisplayHAStart3(EGSAnim *anim, s32 animId, s32 loop, s32 type, s32 speed);
void iEGSDisplayFromLetterbox(void (*done)());
void iEGSDisplayToLetterbox(void (*done)());
void EGSFaceListInit(EGSFaceNode *faces, s16 count);
HAnimation *EGSDisplayGetHA(EGSAnim *anim, s32 id);
s32 EGSDisplayHAStop(EGSAnim *anim, s32 id);
s32 EGSDisplayProjectionAngleToDistance(s32 angle, s32 *dist);
void EGSDeviceGraphicsGetResolution(u16 *w, u16 *h);
void ClearImage(RECT *rect, u8 r, u8 g, u8 b);
void GsSetProjection(u16 h);
void EGSDisplaySetupGTE();
void GsSetView2(void *view);
void EGSDisplayRegisterDamage();
int EGSFrameGetMatrix(EGSFrame *frame, EGSFrame *ref, MATRIX *out);
void MoveImage(RECT *rect, s32 x, s32 y);
void EGSListInit(void);
void GsSortClear(u8 r, u8 g, u8 b, GsOT *ot);
void EGSDeviceRender(void);
void EGSHAnimationInit(void);
void EGSDisplaySetupTransformLocalToScreen(EGSCamera *camera, MATRIX *m);
void EGSDisplayOnScreen();
void EGSListFlush(EGSListNode **list);
void EndFlash(EGSAnim *anim);
void GsSetFlatLight(s32 id, VECTOR *v);
void GsSetWorkBase(void *base);
void GsSetLightMode(s32 mode);
void GsSetFogParam(void *fog);
void EGSDisplaySetGTEAmbient(s32 r, s32 g, s32 b);
void EGSDisplayCheckInterruptQueue(u8 vsync);
void EGSDisplayRunTextureAnimations(void);
void DCallback(void);
void EGSDisplaySortFade(GsOT *ot);
void EGSDisplaySortFogScrim(GsOT *ot);
s32 iEGSDisplaySort(EGSCamera *camera, u8 sortHMDs, s32 tick);
void GsSortFastSprite(EGSSprite *sp, GsOT *ot, u16 pri);
void GsSortSprite(EGSSprite *sp, GsOT *ot, u16 pri);
void GsSortGLine(void *line, GsOT *ot, u16 pri);
void InitPointSources(void *anim);
void FinalizePointSources(void);
void SortHMDs(EGSCamera *camera, EGSListNode *anims, s16 sortBuffer);
void SortEMDs(EGSCamera *camera, EGSListNode *anims, s16 sortBuffer);
void SortGs(EGSCamera *camera, EGSListNode *anims, s32 sortBuffer);
s32 GetVideoMode(void);
void GsDrawOt(GsOT *ot);
void GetDispEnv(DISPENV *env);
void SetDispMask(s32 mask);
void SetDrawArea(DR_AREA *p, RECT *r);
void AddPrim(void *ot, void *p);
void GsSortBoxFill(GsBOXF *box, GsOT *ot, u16 pri);
u32 EGSDisplayFindAnimBoneVertexNearAndFacing(EGSAnim *anim, s32 bone, VECTOR *in, VECTOR *out);
u32 EGSDisplayFindHMDBoneNormalFacing(EGSHMDModel *hmd, s32 bone, VECTOR *in, EGSAnim *anim);
int EGSFrameCreateWithNode(EGSFrame **out, EGSFrame *parent);
s32 EGSFrameLinkParent(EGSFrame *frame, EGSFrame *parent);
void EGSFastInitFaceList(void);
void SetDrawMode(DR_MODE *p, s32 dfe, s32 dtd, u16 tpage, RECT *tw);
void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, u16 tpage);
void EGSMiscMemcpy(void *dst, void *src, s32 words);
void EGSDisplaySortFog(struct EGSFogInfo *info, u32 *ot);
void a_prim(u32 *ot, void *prim);
void EGSDisplayPointColor(EGSSectorModel *sector, EGSPointSource *acc);
int EGSFrameCreate(EGSFrame **out);
int EGSFrameGetPosition(EGSFrame *frame, EGSFrame *ref, VECTOR *out);
int EGSFrameSetPosition(EGSFrame *frame, EGSFrame *ref, VECTOR *pos);
void GsInitCoordinate2(GsCOORDINATE2 *super, GsCOORDINATE2 *base);
void EGSDisplayHAnimate(EGSAnim *anim, HAnimation *ha, s32 arg2);
HAnimation *FindFreeHAnimation(void);
s32 EGSDisplayHASetCurrentFrame(EGSAnim *anim, s32 id, s32 frame);
int GetTPage(int tp, int abr, int x, int y);
void EGSDisplayFlushCamera(EGSCamera *camera);
void EGSDisplayFadeOff(void);
void InitGabeDamage(void);
void InitDamagePolys(void);
int EGSMathFIXDiv(int a, int b);
u16 *EGSDisplayGetSectorLightArray(s32 info);

extern EGSFaceNode gFaceList[EGS_FACE_POOL_SIZE]; /* face cache */

/* .sdata (0x8010FDA0 gLRTick before it is unreferenced and stays in the splat blob) */
s32 gGameTick = 0;
u16 gCameraID = 0;
s16 gCurrentCamera = 0;
s32 gFogFlag = 0;
s32 gFogEnd = 0;
s32 gTerrainFog = 0x107FF;
s16 gDisplayBuffer = 0;
s16 gCurrentDrawBuffer = 1;
s16 gSortBuffer = 0;
EGSListNode *gFlashlightList = NULL;
void *gFlashlightFrame = NULL;
u8 gFlashlightHeadFlag = 1;
u8 gRearViewFlag = 0;
u8 gFogScrimFlag = 0;
s32 gFlashEffect = 0;
EGSListNode *gPointSourceList = NULL;
EGSListNode *gTextureAnimationList = NULL;
s32 gTRender = 0;
s16 gFrameRate = 3;
s32 dTicks = 0;
s32 emdFlag = 0;
void *gSectorsCollidedArray = NULL;
u16 gLoadC = 0;
u16 gLoadG = 0;
u16 gLoadP = 0;
s32 gPacketAreaFull = 0;
u8 *gPacketAreaEnd = NULL;
s32 gPacketAreaSize = 0;
s32 gPacketAreaSafeSize = 0;
s32 gPacketAreaMallocSize = 0;
void *gInitHeap = NULL;
s32 gColorCollisionFaces = 0;
s32 gCollideXZ = 0x130;
s32 gFineCollideXZ = 0xA5;
s32 gPointSourceCount = 0;
EGSPointSource *gCameraPointSource = &gPointSourceArray[1];
EGSListNode *gDisplayInterruptList = NULL;
EGSFaceNode *gFaceCache = NULL;
s32 gDamagePolyPtr = 0;
s16 gFadeRate = 0;
s16 gFadeRGB = 0;
void *gScrimModel = NULL;
void (*gFadeCallback)() = NULL;
static char mGPUErrorString[8] = "GPU ERR"; /* 8-byte error messages */
static DisplayInitFlags mDisplayInitFlags = { 1, 1 };
static s32 mResetGabeView = 1; /* reset the Gabe view */
static s32 mLastVSync = 0; /* last VSync count */
static char mPacketsFullString[8] = "PK FULL";
static char mFacesFullString[8] = "FC FULL";
static u8 *mSavedOutPacket = NULL; /* gOutPacket saved by EGSDisplayMovieMalloc */
static u8 *mSavedPacketAreaEnd = NULL; /* (&gOutPacket)[1] saved */
static s32 mSavedPacketAreaSize = 0; /* gPacketAreaSize saved */
static DamageInitFlags mDamageInitFlags = { 1, 1 }; /* deferred re-inits requested by EGSDisplayReinitCameras */
void *gOTStart = NULL;

/* .bss */
extern TILE mFadeTiles[2]; /* laid out by hand after EGSDisplayInit: as .lcomms */
extern DR_MODE mFadeModes[2]; /* aspsx 2.77 would 16-align the draw areas */
extern DR_AREA mOTDrawAreas[10]; /* per OT draw areas */

/* .data */
VECTOR gFoo = { 0, -0xFFF, 0, 0 };


#ifdef NON_MATCHING
/* Hand-written debug trap: `break 0`, then return to the caller with $ra replaced by gEmergencyRA
 * (the return goes through $at), so a caller that still holds its return address in $ra ends up
 * at gEmergencyRA instead. No C function can hand its caller a different $ra, so that part stays
 * asm; the original has no frame and touches only $at and $ra. */
void EGSEmergencyBreak(void) {
    s32 ra;

    __asm__ volatile("break 0" : : : "memory");
    ra = gEmergencyRA;
    __asm__ volatile(".set noreorder\n\t.set noat\n\tmove $1, $31\n\tmove $31, %0\n\tjr $1\n\tnop\n\t"
                     ".set at\n\t.set reorder"
                     :
                     : "r"(ra));
}
#else
/* hand-written: break 0, then returns through gEmergencyRA via $at */
INCLUDE_ASM("asm/main/nonmatchings/egsdisp", EGSEmergencyBreak);
#endif

s32 EGSDisplayInit(void) {
    s32 i;
    s32 off;

    EGSListInit();
    EGSHAnimationInit();
    GsSortClear(0, 0, 0, &gOtbl[gDisplayBuffer]);
    EGSDeviceRender();
    EGSDeviceRender();
    gCameraID = 0;
    for (off = 9 * sizeof(GsOT); off >= 0; off -= sizeof(GsOT)) {
        ((GsOT *)((u8 *)gOtbl + off))->length = 0;
    }
    for (i = 0; i < 2; i++) {
        gammaOT[i].length = 2;
        gammaOT[i].org = EGSMemMalloc(8);
        GsClearOt(0, 0, &gammaOT[i]);
    }
    gHMDVertTriplets = 0;
    return 0;
}

__asm__("\t.bss\nmFadeTiles:\t.space\t32\nmFadeModes:\t.space\t24\n"
        "mOTDrawAreas:\t.space\t120\n\t.text");

s32 EGSDisplayAddMovie(EGSCamera *camera) {
    if (camera->flags & 2) {
        return 0x1D;
    }
    camera->flags |= 2;
    return 0;
}

s32 EGSDisplayDeleteAllSprites(void) {
    return 0;
}

s32 EGSDisplayDeleteMovie(EGSCamera *camera) {
    camera->flags &= ~2;
    return 0;
}

s32 EGSDisplayAddGLine(EGSCamera *camera, EGSPrim *line) {
    line->data[1] = (u32)EGSListAdd(&camera->glines, line);
    return 0;
}

s32 EGSDisplayDeleteGLine(EGSCamera *camera, EGSPrim *line) {
    if (line != NULL) {
        if (line->data[1] == 0) {
            return 0;
        }
        EGSListRemove(&camera->glines, (EGSListNode *)line->data[1]);
        line->data[1] = 0;
    }
    return 0;
}

s32 EGSDisplayAddSprite(EGSCamera *camera, EGSSprite *sprite) {
    if (camera->id <= 0) {
        sprite->node = EGSListAdd(&camera->sprites, sprite);
    } else {
        sprite->node = NULL;
    }
    return 0;
}

s32 EGSDisplayDeleteSprite(EGSCamera *camera, EGSSprite *sprite) {
    if (sprite != NULL) {
        if (sprite->node == NULL) {
            return 0;
        }
        EGSListRemove(&camera->sprites, sprite->node);
        sprite->node = NULL;
    }
    return 0;
}

s32 EGSDisplayAddPoly(EGSCamera *camera, EGSPrim *poly) {
    if (camera->id <= 0) {
        poly->node = EGSListAdd(&camera->polys, poly);
    } else {
        poly->node = NULL;
    }
    return 0;
}

s32 EGSDisplayDeletePoly(EGSCamera *camera, EGSPrim *poly) {
    if (poly != NULL) {
        if (poly->node == NULL) {
            return 0;
        }
        EGSListRemove(&camera->polys, poly->node);
        poly->node = NULL;
    }
    return 0;
}

void EGSDisplayBuildPoly3F(EGSPrim *p, u32 color, u32 v0, u32 v1, u32 v2) {
    p->tag = 0x04000000;
    p->pri = 0;
    p->code = color | 0x20000000;
    p->data[0] = v0;
    p->data[1] = v1;
    p->data[2] = v2;
}

void EGSDisplayBuildPoly3FT(EGSPrim *p, u32 color, u32 v0, u32 uv0, u32 v1, u32 uv1, u32 v2, u32 uv2) {
    p->tag = 0x07000000;
    p->pri = 0;
    p->code = color | 0x24000000;
    p->data[0] = v0;
    p->data[1] = uv0;
    p->data[2] = v1;
    p->data[3] = uv1;
    p->data[4] = v2;
    p->data[5] = uv2;
}

void EGSDisplayBuildPoly3G(EGSPrim *p, u32 c0, u32 v0, u32 v1, u32 v2, u32 c1, u32 c2) {
    p->tag = 0x06000000;
    p->pri = 0;
    p->code = c0 | 0x30000000;
    p->data[0] = v0;
    p->data[2] = v1;
    p->data[4] = v2;
    p->data[1] = c1;
    p->data[3] = c2;
}

void EGSDisplayBuildPoly4F(EGSPrim *p, u32 color, u32 v0, u32 v1, u32 v2, u32 v3) {
    p->tag = 0x05000000;
    p->pri = 0;
    p->code = color | 0x28000000;
    p->data[0] = v0;
    p->data[1] = v1;
    p->data[4] = 4;
    p->data[2] = v2;
    p->data[3] = v3;
}

void EGSDisplayBuildPoly4FTrans(EGSPrim *p, u32 color, u32 v0, u32 v1, u32 v2, u32 v3, u32 abr) {
    p->tag = 0x05000000;
    p->pri = 0;
    p->code = color | 0x28000000;
    p->data[0] = v0;
    p->data[1] = v1;
    p->data[2] = v2;
    p->data[3] = v3;
    if (abr < 4) {
        p->data[4] = abr;
        ((u8 *)&p->code)[3] |= 2;
    } else {
        p->data[4] = 4;
    }
}

void EGSDisplayBuildPoly4FT(PrimFT4 *p, u32 xy0, u32 xy1, u32 xy2, u32 xy3, u32 color, EGSTexture *tex, s32 abr) {
    s32 mode;
    s32 shift;
    s32 tpage;
    s32 py;
    s32 w;
    s32 h;
    s32 uEnd;
    s32 vEnd;
    s32 u;
    s32 v;

    p->pri = 0;
    p->tag = 0x09000000;
    p->xy0 = xy0;
    p->xy1 = xy1;
    p->xy2 = xy2;
    p->code = color | 0x2C000000;
    p->xy3 = xy3;
    mode = tex->image.pmode & 3;
    shift = 0;
    if (mode == 0) {
        shift = 2;
    } else if (mode == 1) {
        shift = 1;
    }
    tpage = (u16)GetTPage(mode, abr, tex->image.px, tex->image.py);
    if (tpage < 16) {
        u = (tex->image.px - (tpage << 6)) << shift;
    } else {
        u = (tex->image.px - ((tpage - 16) << 6)) << shift;
    }
    py = tex->image.py;
    if (py < 0x100) {
        v = py;
    } else {
        v = py - 0x100;
    }
    w = (tex->image.pw << shift) - 1;
    h = tex->image.ph - 1;
    p->u0 = u;
    p->v0 = v;
    p->clut = (tex->image.cy << 6) | ((tex->image.cx >> 4) & 0x3F);
    p->v1 = v;
    p->tpage = tpage;
    p->u2 = u;
    uEnd = u + w;
    vEnd = v + h;
    p->u1 = uEnd;
    p->v2 = vEnd;
    p->u3 = uEnd;
    p->v3 = vEnd;
}

void EGSDisplayBuildPoly4G(EGSPrim *p, u32 c0, u32 v0, u32 v1, u32 v2, u32 v3, u32 c1, u32 c2, u32 c3) {
    p->tag = 0x08000000;
    p->pri = 0;
    p->code = c0 | 0x38000000;
    p->data[0] = v0;
    p->data[2] = v1;
    p->data[7] = 4;
    p->data[4] = v2;
    p->data[6] = v3;
    p->data[1] = c1;
    p->data[3] = c2;
    p->data[5] = c3;
}

void EGSDisplayBuildPoly4GTrans(EGSPrim *p, u32 c0, u32 v0, u32 v1, u32 v2, u32 v3, u32 c1, u32 c2, u32 c3, u32 abr) {
    p->tag = 0x08000000;
    p->pri = 0;
    p->code = c0 | 0x38000000;
    p->data[0] = v0;
    p->data[2] = v1;
    p->data[4] = v2;
    p->data[6] = v3;
    p->data[1] = c1;
    p->data[3] = c2;
    p->data[5] = c3;
    if (abr < 4) {
        p->data[7] = abr;
        ((u8 *)&p->code)[3] |= 2;
    } else {
        p->data[7] = 4;
    }
}

void EGSDisplayBuildPoly4GT(PrimGT4 *p, u32 xy0, u32 xy1, u32 xy2, u32 xy3, u32 c0, u32 c1, u32 c2, u32 c3, EGSTexture *tex, s32 abr) {
    s32 mode;
    s32 shift;
    s32 tpage;
    s32 py;
    s32 w;
    s32 h;
    s32 uEnd;
    s32 vEnd;
    s32 u;
    s32 v;

    p->xy1 = xy1;
    p->pri = 0;
    p->tag = 0x0C000000;
    p->xy0 = xy0;
    p->xy2 = xy2;
    p->code = c0 | 0x3C000000;
    p->c1 = c1;
    p->c2 = c2;
    p->c3 = c3;
    p->xy3 = xy3;
    mode = tex->image.pmode & 3;
    shift = 0;
    if (mode == 0) {
        shift = 2;
    } else if (mode == 1) {
        shift = 1;
    }
    tpage = (u16)GetTPage(mode, abr, tex->image.px, tex->image.py);
    if (tpage < 16) {
        u = (tex->image.px - (tpage << 6)) << shift;
    } else {
        u = (tex->image.px - ((tpage - 16) << 6)) << shift;
    }
    py = tex->image.py;
    if (py < 0x100) {
        v = py;
    } else {
        v = py - 0x100;
    }
    w = (tex->image.pw << shift) - 1;
    h = tex->image.ph - 1;
    p->u0 = u;
    p->v0 = v;
    p->clut = (tex->image.cy << 6) | ((tex->image.cx >> 4) & 0x3F);
    p->v1 = v;
    p->tpage = tpage;
    p->u2 = u;
    uEnd = u + w;
    vEnd = v + h;
    p->u1 = uEnd;
    p->v2 = vEnd;
    p->u3 = uEnd;
    p->v3 = vEnd;
}

void EGSDisplayBuildLineG(EGSPrim *p, u32 c0, u32 v0, u32 v1, u32 c1) {
    p->tag = 0x04000000;
    p->pri = 0;
    p->code = c0 | 0x50000000;
    p->data[0] = v0;
    p->data[2] = v1;
    p->data[1] = c1;
}

void EGSDisplayBuildLineF(EGSLineF *p, u32 color, u32 v0, u32 v1) {
    p->tag = 0x03000000;
    p->pri = 0;
    p->color = color | 0x40000000;
    p->xy0 = v0;
    p->xy1 = v1;
}

void EGSDisplayBuildTile1(EGSPrim *p, u32 color, u32 xy) {
    p->tag = 0x02000000;
    p->pri = 0;
    p->code = color | 0x68000000;
    p->data[0] = xy;
}

s32 EGSDisplayAddAnim(EGSCamera *camera, EGSAnim *anim) {
    if (camera->id != 0) {
        return 0;
    }
    if (anim == NULL) {
        return 1;
    }
    if (anim->node[0] != NULL) {
        return 0;
    }
    if ((anim->master->flags & (EGS_MASTER_HMD_NOSHADE | EGS_MASTER_HMD)) == EGS_MASTER_HMD) {
        anim->flags |= EGS_ANIM_UNPOSED;
    }
    anim->node[0] = EGSListAdd(&camera->anims, anim);
    return 0;
}

s32 EGSDisplayDeleteAnim(EGSCamera *camera, EGSAnim *anim) {
    s32 id = camera->id;
    HAnimation *ha;
    u32 flags;

    if (id != 0) {
        return 0;
    }
    if (anim == NULL) {
        return 1;
    }
    flags = anim->master->flags;
    if (anim->node[0] != NULL) {
        if (flags & 0x400000) {
            goto check;
            do {
                EGSDisplayHAStop(anim, ha->id);
            check:
                ha = EGSDisplayGetHA(anim, -1);
            } while (ha != NULL);
        }
        EGSListRemove(&camera->anims, anim->node[id]);
        anim->node[id] = NULL;
    }
    return 0;
}

s32 EGSDisplayClear(void) {
    RECT rect;
    u16 w;
    u16 h;

    EGSDeviceGraphicsGetResolution(&w, &h);
    rect.y = 0;
    rect.x = 0;
    rect.w = w;
    rect.h = h * 2;
    ClearImage(&rect, 0, 0, 0);
}

s32 EGSDisplayFlushClearRegions(void) {
    return 1;
}

s32 EGSDisplayClearRegion(void) {
    return 0;
}

void EGSDisplayRegisterSectorFaceCollisionArray(void *array) {
    gSectorsCollidedArray = array;
}

s32 EGSDisplayFindSectorWithLight(EGSAnim *anim, s32 light) {
    s32 info = anim->master->model.addr;
    u16 *lights;
    s32 i;

    if ((info >> 24) != -0x80) {
        return 0x19;
    }
    lights = EGSDisplayGetSectorLightArray(info);
    if (lights != NULL) {
        for (i = 0; i < 32; i += 2) {
            if ((lights[i] & 0x7FFF) == light) {
                return 0;
            }
            if ((s16)lights[i] == -1) {
                return 9;
            }
        }
    }
    return 9;
}

void EGSDisplayRunTextureAnimations(void) {
    EGSListNode *node;
    EGSTexAnim *ta;
    RECT rect;
    s16 *xy;

    for (node = gTextureAnimationList; node != NULL; node = node->next) {
        ta = node->data;
        rect.w = ta->w;
        rect.h = ta->h;
        if (ta->delay == 0 || dTicks < ta->lastTick + ta->delay) {
            return;
        }
        ta->lastTick = dTicks;
        xy = ta->frames[(s16)ta->frame++];
        rect.x = xy[0];
        rect.y = xy[1];
        MoveImage(&rect, ta->dest[0], ta->dest[1]);
        if ((s16)ta->frame == ta->numFrames) {
            ta->frame = 0;
        }
    }
}

/* libgpu P_TAG-style ordering-table tag: 24-bit next pointer + 8-bit word count */
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} OTTag;

/* addPrim: link prim in front of the OT entry. The volatile OT access keeps reorg from
 * putting the final store in the jr delay slot (resource_conflicts_p). */
void a_prim(u32 *ot, void *prim) {
    ((OTTag *)prim)->addr = ((volatile OTTag *)ot)->addr;
    ((volatile OTTag *)ot)->addr = (u32)prim;
}

/* mVideoBorderBox (the video-mode border box) */
const GsBOXF mVideoBorderBox = {0, -256, -240, 512, 3, 0, 0, 0};

s32 iEGSDisplaySort(EGSCamera *camera, u8 sortHMDs, s32 tick) {
    DR_TPAGE tpage;
    GsBOXF box;
    u8 *end;
    EGSListNode *sprites = camera->sprites;
    EGSListNode *polys = camera->polys;
    EGSListNode *glines = camera->glines;
    EGSListNode *anims;
    u8 skip = 0;
    u32 maxDepth = 1 << camera->otShift;
    u8 transp = camera->flags & 0x10;
    u8 *pkt;
    u8 *spkt;
    EGSSprite *sp;
    EGSPrim *prim;
    s32 len;
    s32 code;
    s32 words;
    s32 abr;

    gSubsectorsSorted = 0;
    gSubsectorPolysSorted = 0;
    gGameTick = tick;
    camera->polysSorted = 0;
    camera->unkA2 = 0;
    gPacketAreaEnd = (&gOutPacket)[gCurrentDrawBuffer] + gPacketAreaSize;
    end = gPacketAreaEnd;
    anims = camera->anims;
    if (camera->index == 0) {
        skip = gCameraArray[3].flags % 2; /* % keeps the u16 load (& 1 narrows it to lbu) */
    }
    for (; sprites != NULL && !skip; sprites = sprites->next) {
        spkt = GsOUT_PACKET_P;
        sp = sprites->data;
        if (end < spkt + 0x40) {
            gPacketAreaFull = 1;
            break;
        }
        if (sp->pri >= maxDepth) {
            sp->pri = maxDepth - 1;
        }
        if (sp->tpage < 0x20) {
            if (camera->index == 1) {
                GsSortFastSprite(sp, &gOtbl[gSortBuffer], sp->pri);
            } else {
                spkt[3] = 1;
                ((u32 *)spkt)[1] = 0xE1000200;
                a_prim((u32 *)gOtbl[gSortBuffer].org + sp->pri, spkt);
                GsOUT_PACKET_P = spkt + 8;
                GsSortSprite(sp, &gOtbl[gSortBuffer], sp->pri);
            }
        }
    }
    if (!(camera->flags & 2) && anims != NULL) {
        if (camera->index == 0) {
            InitPointSources(camera->refAnim);
        }
        if (sortHMDs) {
            SortHMDs(camera, anims, gSortBuffer);
        }
        if (camera->index == 0) {
            FinalizePointSources();
        }
        SortEMDs(camera, anims, gSortBuffer);
        SCRATCH_CALL3(SortGs, camera, anims, (u16)gSortBuffer);
    }
    camera->polysSorted += gSubsectorPolysSorted;
    for (; glines != NULL; glines = glines->next) {
        void *line = glines->data;

        if (end < GsOUT_PACKET_P + 0x20) {
            gPacketAreaFull = 1;
            break;
        }
        GsSortGLine(line, &gOtbl[gSortBuffer], 1);
    }
    pkt = GsOUT_PACKET_P;
    while (polys != NULL && !skip) {
        prim = polys->data;
        len = ((u8 *)&prim->tag)[3];
        words = len + 1;
        code = ((s8 *)&prim->code)[3] & 0xFD;
        if (end < pkt + 0x28) {
            gPacketAreaFull = 1;
            break;
        }
        if ((len == 2 && code != 0x68) || (len == 3 && code != 0x40) || (len == 6 && code != 0x30) ||
            (len == 4 && code != 0x20 && code != 0x50) || code == 0 || len <= 0 || (code & 0x80)) {
            *(Str8 *)gErrorString = *(Str8 *)mGPUErrorString;
            polys = polys->next;
            continue;
        }
        EGSMiscMemcpy(pkt, &prim->tag, words);
        if (transp && code == 0x3C) {
            ((u32 *)pkt)[1] &= 0xFF40FF00;
            ((u32 *)pkt)[4] &= 0xFF40FF00;
            ((u32 *)pkt)[7] &= 0xFF40FF00;
            ((u32 *)pkt)[10] &= 0xFF40FF00;
        }
        if (prim->pri >= maxDepth) {
            prim->pri = maxDepth - 1;
        }
        a_prim((u32 *)gOtbl[gSortBuffer].org + prim->pri, pkt);
        pkt += words * 4;
        if ((code == 0x28 && (abr = prim->data[4]) != 4) || (code == 0x38 && (abr = prim->data[7]) != 4)) {
            SetDrawTPage(&tpage, 0, 1, GetTPage(2, abr, 0, 0));
            EGSMiscMemcpy(pkt, &tpage, 2);
            a_prim(gOtbl[gSortBuffer].org, pkt);
            pkt += 0x20;
        }
        polys = polys->next;
    }
    GsOUT_PACKET_P = pkt;
    if (GetVideoMode() != 0) {
        box = mVideoBorderBox;
        GsSortBoxFill(&box, &gOtbl[gSortBuffer], 0);
    }
    return 0;
}

void EGSDisplayQueueInterrupt(void (*func)(), s32 delay, s32 arg) {
    EGSListNode *node = gDisplayInterruptList;
    DisplayInterrupt *irq;
    s32 i;
    s32 off;

    if (mDisplayInitFlags.clearIrqs) {
        for (off = (s32)(sizeof(gDisplayInterruptArray) - sizeof(DisplayInterrupt)); off >= 0; off -= sizeof(DisplayInterrupt)) {
            ((DisplayInterrupt *)((u8 *)gDisplayInterruptArray + off))->func = NULL;
        }
        mDisplayInitFlags.clearIrqs = 0;
    }
    for (; node != NULL; node = node->next) {
        irq = node->data;
        if (irq->func == func && irq->arg == arg) {
            if (delay == 0) {
                EGSListRemove(&gDisplayInterruptList, node);
                irq->func = NULL;
            } else {
                irq->delay = delay;
            }
            return;
        }
    }
    if (delay != 0) {
        for (i = 0; i < DISPLAY_IRQ_MAX; i++) {
            irq = &gDisplayInterruptArray[i];
            if (irq->func == NULL) {
                break;
            }
        }
        if (i >= DISPLAY_IRQ_MAX) {
            EGSDebugAssert(1, 0, mEGSDisplaySourceFile, 0x425);
        }
        irq->func = func;
        irq->delay = delay;
        irq->arg = arg;
        EGSListAdd(&gDisplayInterruptList, irq);
    }
}

void EGSDisplayCheckInterruptQueue(u8 vsync) {
    EGSListNode *node = gDisplayInterruptList;
    EGSListNode *next;
    DisplayInterrupt *irq;
    void (*func)();
    s32 delay;

    while (node != NULL) {
        irq = node->data;
        next = node->next;
        delay = 666;
        if (vsync || irq->arg == 0xE0C00000) {
            delay = --irq->delay;
        }
        if (delay == 0) {
            func = irq->func;
            irq->func = NULL;
            EGSListRemove(&gDisplayInterruptList, node);
            func(irq->arg);
        }
        node = next;
    }
}

void DCallback(void) {
    gpuTime = VSync(1);
    DrawSyncCallback(NULL);
}

void EGSDisplaySetupTransformLocalToScreen(EGSCamera *camera, MATRIX *m) {
    camera->coord.flg = 0;
    camera->coord.coord = camera->frame->matrix;
    GsSetProjection(camera->projection);
    GsSetView2(&camera->view);
    m->m[0][1] = -m->m[0][1];
    m->m[1][0] = -m->m[1][0];
    m->m[1][2] = -m->m[1][2];
    m->m[2][1] = -m->m[2][1];
    m->t[1] = -m->t[1];
    EGSDisplaySetupGTE(m);
    m->m[0][1] = -m->m[0][1];
    m->m[1][0] = -m->m[1][0];
    m->m[1][2] = -m->m[1][2];
    m->m[2][1] = -m->m[2][1];
    m->t[1] = -m->t[1];
}

void EGSDisplaySetupTransformWorldToScreen(EGSCamera *camera) {
    camera->coord.flg = 0;
    camera->coord.coord = camera->frame->matrix;
    GsSetProjection(camera->projection);
    GsSetView2(&camera->view);
    EGSDisplaySetupGTE(&gEGSIdentityMatrix);
}

void EGSDisplaySetupTransformFrameToScreen(EGSCamera *camera, MATRIX *src) {
    MATRIX m;

    m.m[0][0] = src->m[0][0];
    m.m[0][1] = -src->m[0][1];
    m.m[0][2] = src->m[0][2];
    m.m[1][0] = -src->m[1][0];
    m.m[1][1] = src->m[1][1];
    m.m[1][2] = -src->m[1][2];
    m.m[2][0] = src->m[2][0];
    m.m[2][1] = -src->m[2][1];
    m.m[2][2] = src->m[2][2];
    m.t[0] = src->t[0];
    m.t[1] = -src->t[1];
    m.t[2] = src->t[2];
    EGSDisplaySetupTransformLocalToScreen(camera, &m);
}

void EGSDisplaySortFade(GsOT *ot) {
    u32 *otp = ot->org;
    TILE *tile = &mFadeTiles[gDisplayBuffer];
    DR_MODE *mode = &mFadeModes[gDisplayBuffer];
    s32 ambient = *(u8 *)&gAmbientLight;
    void (*callback)();
    s32 i;
    s32 c;
    TILE *t;
    DR_MODE *m;

    if (mDisplayInitFlags.initFade) {
        mDisplayInitFlags.initFade = 0;
        gFadeRGB = ambient;
        for (i = 0; i < 2; i++) {
            m = &mFadeModes[i];
            t = &mFadeTiles[i];
            t->len = 3;
            t->code = 0x60;
            t->x0 = -0xD0;
            t->y0 = -0x88;
            t->w = 0x1A0;
            t->h = 0x110;
            t->code |= 2;
            SetDrawMode(m, 0, 1, GetTPage(1, 2, 0, 0), NULL);
        }
    }
    if (gFadeRate == 0) {
        c = ambient;
    } else {
        if ((gFadeRGB == 0xFF && gFadeRate > 0) || (gFadeRGB == ambient && gFadeRate < 0)) {
            if (gFadeCallback != NULL) {
                callback = gFadeCallback;
                gFadeCallback = NULL;
                callback();
            }
        } else {
            gFadeRGB += gFadeRate;
            if (gFadeRGB >= 0x100) {
                gFadeRGB = 0xFF;
            } else if (gFadeRGB < ambient) {
                gFadeRGB = ambient;
            }
        }
        c = gFadeRGB;
    }
    tile->r0 = c;
    tile->g0 = c;
    tile->b0 = c;
    *(u32 *)tile = (*(u32 *)tile & 0xFF000000) | (*otp & 0xFFFFFF);
    *otp = (*otp & 0xFF000000) | ((u32)tile & 0xFFFFFF);
    *(u32 *)mode = (*(u32 *)mode & 0xFF000000) | (*otp & 0xFFFFFF);
    *otp = (*otp & 0xFF000000) | ((u32)mode & 0xFFFFFF);
}

/* `gCameraArray->projection` (not `gCameraArray[0].projection`) keeps the projection load a plain
 * constant address, so cse has no sym+4 pseudo to derive &camera->view from; the position is then
 * re-read through gCameraArray[0] after GsSetView2. */
void EGSDisplaySortFogScrim(GsOT *ot) {
    MATRIX m;
    VECTOR pos;
    DR_TPAGE tpage;
    TILE tile;
    DR_MODE mode;
    u8 *pkt;
    EGSCamera *camera;

    m = gEGSIdentityMatrix;
    GsSetProjection(gCameraArray->projection);
    camera = gCameraArray;
    camera->coord.flg = 0;
    camera->coord.coord = camera->frame->matrix;
    GsSetView2(&camera->view);
    pos.vx = gCameraArray[0].frame->matrix.t[0];
    pos.vy = gCameraArray[0].frame->matrix.t[1];
    pos.vz = gCameraArray[0].frame->matrix.t[2];
    pos.vy = -pos.vy;
    m.t[0] = pos.vx;
    m.t[1] = pos.vy;
    m.t[2] = pos.vz;
    EGSDisplaySetupGTE(&m);
    EGSDisplaySortFog(gFogInfo, ot->org);
    pkt = GsOUT_PACKET_P;
    SetDrawTPage(&tpage, 0, 1, GetTPage(2, 1, 0, 0));
    EGSMiscMemcpy(pkt, &tpage, 2);
    a_prim(ot->org, pkt);
    pkt += 0x20;
    if (gFogInfo->abr != 4) {
        tile.len = 3;
        tile.code = 0x60;
        tile.x0 = -0xC0;
        tile.y0 = -0x78;
        tile.w = 0x180;
        tile.h = 0xF0;
        tile.code = 0x62;
        tile.r0 = gFogInfo->r;
        tile.g0 = gFogInfo->g;
        tile.b0 = gFogInfo->b;
        EGSMiscMemcpy(pkt, &tile, 4);
        a_prim(ot->org, pkt);
        pkt += 0x40;
        SetDrawMode(&mode, 0, 1, GetTPage(2, gFogInfo->abr, 0, 0), NULL);
        EGSMiscMemcpy(pkt, &mode, 3);
        a_prim(ot->org, pkt);
        pkt += 0x30;
    }
    GsOUT_PACKET_P = pkt;
}

INCLUDE_RODATA("asm/main/nonmatchings/egsdisp", mEGSDisplaySourceFile);

/* Keys: c0 is fd reused (stack 0x30); tags is gImageColors[i]; camera and image loops share `i`,
 * `j` is both the % 5 index and the level index; `e = gFLArray; n = gFLCount; e += n;` order. */
const VECTOR mDisplayUpVector = {0, 0x1000, 0, 0}; /* up vector */

s32 EGSDisplaySort(u8 run, s32 tick) {
    VECTOR dir;
    VECTOR up;
    VECTOR fd;
    MATRIX m;
    VECTOR c1;
    VECTOR c2;
    EGSAnim *ref = NULL;
    u8 movie;
    EGSListNode *node;
    EGSFlashlight *fl;
    FLEntry *e;
    EGSCamera *camera;
    GsOT *ot;
    EGSImage *img;
    s32 j;
    s32 p;
    u8 *mark;
    s32 angle;
    s32 depth;
    s32 left;
    s32 i;
    s32 load;
    u16 t;

    movie = *(u8 *)&gCameraArray[0].flags & 2;
    if (run) {
        ref = gCameraArray[0].refAnim;
    }
    gErrorString[0] = 0;
    gPacketAreaFull = 0;
    gRunFlag = run;
    lastCounterTickSort = lastCounterTick;
    if (ref != NULL) {
        up = mDisplayUpVector;
        dir.vx = ref->frame->matrix.m[0][2];
        dir.vy = ref->frame->matrix.m[1][2];
        dir.vz = ref->frame->matrix.m[2][2];
        dir.vy = 0;
        OuterProduct12(&dir, &up, &gPCGouraudLight);
        GsSetFlatLight(0, &gFoo);
        GsSetFlatLight(1, &gPCGouraudLight);
        GsSetFlatLight(2, &gFoo);
    }
    if (!movie) {
        EGSDisplayCheckInterruptQueue(run);
        movie = *(u8 *)&gCameraArray[0].flags & 2;
    }
    GsSetWorkBase((&gOutPacket)[gCurrentDrawBuffer]);
    if (!movie) {
        node = gFlashlightList;
        gFLCount = 0;
        for (; node != NULL; node = node->next) {
            s32 n;

            fl = node->data;
            fd.vx = fl->frame->matrix.m[0][2];
            fd.vy = fl->frame->matrix.m[1][2];
            fd.vz = fl->frame->matrix.m[2][2];
            fd.vy = -fd.vy;
            if (fl->headFlag & 1) {
                fd.vx = -fd.vx;
                fd.vy = -fd.vy;
                fd.vz = -fd.vz;
            }
            angle = ratan2(fd.vz, fd.vx);
            e = gFLArray;
            n = gFLCount;
            e += n;
            e->x = fl->frame->matrix.t[0];
            e->y = fl->frame->matrix.t[1];
            gFLCount = n + 1;
            e->z = fl->frame->matrix.t[2];
            e->y = -e->y;
            {
                /* ?: with different arm trees: expand_expr's `X ? A|B : A` singleton path would
                 * copy A first; here the else arm is cse'd to a copy of a (move v0,a0) */
                s32 a = angle & 0xFFFF;

                gFLArray[n].angle = (fl->color == 0xFF) ? a | 0x80000000 : angle & 0xFFFF;
            }
        }
        if (gTextureAnimationList != NULL && run) {
            EGSDisplayRunTextureAnimations();
        }
        if (mResetGabeView) {
            gGabeView.view = GsIDMATRIX2;
            mResetGabeView = 0;
            GsInitCoordinate2(NULL, &gGabeCoord);
            gGabeView.super = &gGabeCoord;
        }
    }
    for (i = 0; i < gCameraID; i++) {
        camera = &gCameraArray[i];
        if (i != 0) {
            camera->frame->matrix = gCameraArray[0].frame->matrix;
        }
        if (camera->id > 0) {
            camera->anims = gCameraArray[0].anims;
            camera->sprites = gCameraArray[0].sprites;
            camera->polys = gCameraArray[0].polys;
        }
        gSortBuffer = gCurrentDrawBuffer + camera->index * 2;
        if (gOtbl[gSortBuffer].length == 0) {
            continue;
        }
        gCurrentCamera = i;
        if (!movie && gFlashlightList != NULL) {
            for (node = gFlashlightList; node != NULL; node = node->next) {
                EGSFlashlight *fl = node->data;

                m = fl->frame->matrix;
                if (fl->headFlag & 1) {
                    fd.vx = m.m[0][0];
                    fd.vy = m.m[1][0];
                    fd.vz = m.m[2][0];
                    c1.vx = m.m[0][1];
                    c1.vy = m.m[1][1];
                    c1.vz = m.m[2][1];
                    c2.vx = m.m[0][2];
                    c2.vy = m.m[1][2];
                    c2.vz = m.m[2][2];
                    fd.vx = -fd.vx;
                    fd.vy = -fd.vy;
                    fd.vz = -fd.vz;
                    c2.vx = -c2.vx;
                    c2.vy = -c2.vy;
                    c2.vz = -c2.vz;
                    m.m[0][0] = fd.vx;
                    m.m[1][0] = fd.vy;
                    m.m[2][0] = fd.vz;
                    m.m[0][1] = c1.vx;
                    m.m[1][1] = c1.vy;
                    m.m[2][1] = c1.vz;
                    m.m[0][2] = c2.vx;
                    m.m[1][2] = c2.vy;
                    m.m[2][2] = c2.vz;
                }
                gGabeCoord.flg = 0;
                gGabeCoord.coord = m;
                GsSetView2(&gGabeView);
                fl->ws = GsWSMATRIX;
            }
        }
        if (!movie || (camera == &gCameraArray[1] && (gCameraArray[1].flags & 4))) {
            GsClearOt(0, 0, &gOtbl[gSortBuffer]);
            if (camera->id >= 0) {
                GsSetProjection(camera->projection);
                camera->coord.flg = 0;
                camera->coord.coord = camera->frame->matrix;
                GsSetView2(&camera->view);
                if (gFlashlightList != NULL || gFlashEffect > 0 || (camera->flags & 0x10)) {
                    gCameraWSMatrix = GsWSMATRIX;
                }
                gFogFlag = gTerrainFog;
                GsSetLightMode(1);
                GsSetFogParam(&gCameraArray[0].fogNear);
            }
            EGSDisplaySetGTEAmbient(camera->ambient[0] * 16, camera->ambient[1] * 16, camera->ambient[2] * 16);
            if (camera->flags & 1) {
                iEGSDisplaySort(camera, run, tick);
            }
        }
    }
    if ((u32)gGameTick < 60) {
        load = gMaxPackets;
        if (load >= 10000) {
            load = 9999;
        }
        gLoadP = load;
    } else {
        gLoadP = (GsOUT_PACKET_P - (&gOutPacket)[gCurrentDrawBuffer]) / 40;
    }
    if (!movie) {
        ot = &gammaOT[gCurrentDrawBuffer];
        left = (&gOutPacket)[gCurrentDrawBuffer] + gPacketAreaSize - GsOUT_PACKET_P;
        GsClearOt(0, 0, ot);
        if (left > 100) {
            EGSDisplaySortFade(ot);
        }
        if (gFogScrimFlag && gRunFlag && left > 5200) {
            EGSDisplaySortFogScrim(ot);
        }
    }
    t = gDisplayBuffer;
    gDisplayBuffer = gCurrentDrawBuffer;
    gCurrentDrawBuffer = t;
    if (!movie) {
        if (gOtbl[0].length != 0) {
            VSync(1);
            DrawSync(0);
            if (gCameraArray[0].flags & 0x10) {
                for (i = 1; i < 4; i++) {
                    j = (gImagePtr + i) % 5;
                    img = &gImages[j];
                    p = (s32)img->start;
                    if (img->levels && p != 0 && p != (s32)img->end) {
                        j = 0;
                        mark = img->marks[0];
                        depth = 20;
                        for (; p < (s32)img->end; p += 0x14) {
                            if (p == (s32)mark) {
                                depth = img->depths[j];
                                j++;
                                mark = img->marks[j];
                            }
                            if (depth - i <= 0) {
                                depth = i + 1;
                            }
                            ((u32 *)p)[1] = gImageColors[i];
                            AddPrim((u32 *)gOtbl[(s16)gDisplayBuffer].org + depth - i, (void *)p);
                        }
                    }
                }
            }
        }
    }
    if (movie) {
        gCameraArray[0].refAnim->faceList = NULL;
        DrawSync(0);
        VSync(0);
        EGSDeviceRender();
        return 1;
    }
    if (!gRunFlag) {
        VSync(2);
    } else {
        while (VSync(-1) < mLastVSync + (run ? gFrameRate : 2)) {
        }
    }
    mLastVSync = VSync(-1);
    EGSDeviceRender();
    DrawSyncCallback(DCallback);
    if (gPacketAreaFull) {
        *(Str8 *)gErrorString = *(Str8 *)mPacketsFullString;
    } else if (gFaceCache == NULL) {
        *(Str8 *)gErrorString = *(Str8 *)mFacesFullString;
    }
    dTicks++;
    return 0;
}

s32 EGSDisplayFlush(void) {
    ResetGraph(1);
    EGSDisplayClear();
    GsSwapDispBuff();
    ResetGraph(1);
    EGSDisplayClear();
    GsSwapDispBuff();
}

void EGSDisplayFadeFull(void) {
    gFadeRate = 1;
    gFadeRGB = 0xFF;
    EGSDisplayFlush();
}

void EGSDisplayFadeOff(void) {
    gFadeRate = 0;
    gFadeRGB = *(u8 *)&gAmbientLight;
}

s32 EGSDisplayFade(s32 dir, u32 speed, void (*done)()) {
    if (speed == 0 || speed >= 0xFF) {
        EGSDebugAssert(1, 0, mEGSDisplaySourceFile, 0x61D);
    }
    gFadeCallback = done;
    gFadeRate = dir * speed;
    return 1;
}

s32 EGSDisplayDraw(void) {
    u16 res[2];
    DISPENV env;
    RECT clear;
    GsBOXF box;
    GsOT *gamma = &gammaOT[gDisplayBuffer];
    u8 cleared;
    EGSCamera *camera;
    GsOT *ot;
    RECT *r;
    RECT *r2;
    DR_AREA *area;
    s32 ret;
    s32 i;
    s32 pri;
    s16 idx;
    u8 lace;

    ResetGraph(1);
    GsSwapDispBuff();
    EGSDeviceGraphicsGetResolution(&res[0], &res[1]);
    SetDispMask(1);
    if (gCameraArray[0].flags & 2) {
        ret = MoviePlayNextFrame();
        if (ret != 0) {
            return ret;
        }
        if (gCameraArray[1].flags & 4) {
            GsDrawOt(&gOtbl[(s16)(gDisplayBuffer + 2)]);
        }
    } else {
        cleared = 0;
        GetDispEnv(&env);
        lace = env.dispY;
        for (pri = 0; pri < 5; pri++) {
            for (i = 0; i < gCameraID; i++) {
                camera = &gCameraArray[i];
                idx = gDisplayBuffer + camera->index * 2;
                ot = &gOtbl[idx];
                if (ot->length == 0 || camera->priority != pri) {
                    continue;
                }
                r = camera->region;
                if (r->w == 0 || r->h == 0) {
                    continue;
                }
                if (lace == 0 && r->y < 0xF0) {
                    r->y += 0xF0;
                } else if (r->y >= 0xF0) {
                    ((RECT *)camera->region)->y -= 0xF0;
                }
                if (!(camera->flags & 1)) {
                    continue;
                }
                area = &mOTDrawAreas[idx];
                SetDrawArea(area, camera->region);
                AddPrim((u8 *)ot->org + ((4 << ot->length) - 4), area);
                if (!cleared) {
                    clear = *(RECT *)camera->region;
                    if (clear.h != 0xF0) {
                        clear.h = 0xF0;
                        clear.y = (clear.y >= 0xF0) ? 0xF0 : 0;
                    }
                    ClearImage(&clear, camera->bgColor[0], camera->bgColor[1], camera->bgColor[2]);
                    cleared = 1;
                } else if (camera->flags & 8) {
                    box.attribute = 0;
                    box.x = ((RECT *)camera->region)->x - POSITION.offx;
                    r2 = camera->region;
                    if (r2->y >= 0xF0) {
                        r2->y -= 0xF0;
                    }
                    box.y = ((RECT *)camera->region)->y - POSITION.offy;
                    box.w = ((RECT *)camera->region)->w;
                    box.h = ((RECT *)camera->region)->h;
                    box.r = camera->bgColor[0];
                    box.g = camera->bgColor[1];
                    box.b = camera->bgColor[2];
                    GsSortBoxFill(&box, ot, (1 << ot->length) - 2);
                }
                GsDrawOt(ot);
            }
        }
    }
    if (!(gCameraArray[0].flags & 2) && (gFadeRGB != 0 || gFogScrimFlag)) {
        GsDrawOt(gamma);
    }
    return 0;
}

s32 EGSCameraGetFrame(EGSFrame **out) {
    *out = gCameraArray[0].frame;
    return 0;
}

s32 EGSCameraSetProjection(u16 projection) {
    gCameraArray[0].projection = projection;
    return 0;
}

s32 EGSDisplayProjectionAngleToDistance(s32 angle, s32 *dist) {
    u16 w;
    u16 h;
    s32 tan;
    s32 err;

    if (angle >= 0x800) {
        return 1;
    }
    EGSDeviceGraphicsGetResolution(&w, &h);
    err = EGSMath_ValueTan(HALF(angle), &tan);
    if (err != 0) {
        return err;
    }
    *dist = EGSMathFIXDiv(HALF((s16)w), tan);
    return 0;
}

s32 EGSCameraSetProjectionAngle(EGSCamera *camera, s32 angle) {
    s32 dist;
    s32 err;

    err = EGSDisplayProjectionAngleToDistance(angle, &dist);
    if (err != 0) {
        return err;
    }
    camera->projection = dist;
    return 0;
}

s32 EGSCameraView(void) {
    return 0;
}

s32 EGSDisplayMovieMalloc(u8 *buf, s32 size) {
    u8 *start = (u8 *)((u32)(buf + size + 7) & ~7);
    u8 *end = D_80110234 + gPacketAreaSize;
    u32 newSize = (u32)(end - start - 8) >> 1;

    if (buf == NULL) {
        if (mSavedPacketAreaSize == 0) {
            return 0;
        }
        gPacketAreaSize = mSavedPacketAreaSize;
        mSavedPacketAreaSize = 0;
        gOutPacket = mSavedOutPacket;
        D_80110234 = mSavedPacketAreaEnd;
        return 1;
    }
    if ((u32)end < (u32)start) {
        return 0;
    }
    mSavedOutPacket = gOutPacket;
    gOutPacket = start;
    mSavedPacketAreaEnd = D_80110234;
    mSavedPacketAreaSize = gPacketAreaSize;
    gPacketAreaSize = newSize;
    D_80110234 = (u8 *)((u32)(start + newSize + 3) & ~3);
    return newSize;
}

s32 EGSDisplayCameraMalloc(EGSCamera *camera, s32 packets) {
    s32 first = camera->index * 2;
    s32 shift = camera->otShift;
    u32 size = 0;
    s32 i;

    if (gOtbl[first].length != 0) {
        return 0;
    }
    for (i = first; i < first + 2; i++) {
        size = 4 << shift;
        gOtbl[i].length = shift;
        gOtbl[i].org = EGSMemMalloc(size);
        GsClearOt(0, 0, &gOtbl[i]);
    }
    if (packets > 0) {
        s32 bytes = packets << 6;

        D_80110234 = _init_objend;
        gOutPacket = _init_objend + bytes;
        gPacketAreaSize = bytes;
        gPacketAreaSafeSize = bytes;
        gInitHeap = gOutPacket + bytes;
    }
    return size * 2;
}

s32 EGSDisplayMalloc(u32 size) {
    s32 i;
    u32 total;
    s32 half;
    s32 packets;

    gInitHeap = NULL;
    total = (gHMDVertTriplets + 4) * 0x24;
    gSortInfo = EGSMemMalloc(total);
    for (i = 0; i < gCameraID; i++) {
        total += EGSDisplayCameraMalloc(&gCameraArray[i], 0);
    }
    total += HMDInitOT();
    half = (s32)(size - total - 0x800) >> 1;
    packets = half / 40;
    gPacketAreaSafeSize = gPacketAreaSize = half & ~7;
    D_80110234 = EGSMemMalloc(half);
    gOutPacket = EGSMemMalloc(half);
    gMaxPackets = packets;
    return packets;
}

u32 *EGSDisplayPacketAreaMalloc(s32 size) {
    s32 half;
    s32 i;
    u8 *out;
    u32 *p;

    DrawSync(0);
    size = (size + 8) & ~7;
    half = size >> 1;
    if (gPacketAreaSize < half) {
        EGSDebugAssert(1, 0, mEGSDisplaySourceFile, 0x752);
    }
    if (gPacketAreaMallocSize != 0) {
        EGSDebugAssert(1, 0, mEGSDisplaySourceFile, 0x753);
    }
    gPacketAreaMallocSize = half;
    gPacketAreaSize -= half;
    gPacketAreaSafeSize -= half;
    out = gOutPacket + gPacketAreaSize;
    p = (u32 *)(out + gPacketAreaSize);
    D_80110234 = out;
    {
        u32 *q = p;

        for (i = 0; i < size >> 2; i++) {
            *q++ = 0;
        }
    }
    return p;
}

void EGSDisplayPacketAreaFree(void) {
    s32 size = gPacketAreaMallocSize;

    if (size != 0) {
        gPacketAreaMallocSize = 0;
        gPacketAreaSize += size;
        gPacketAreaSafeSize += size;
        D_80110234 = gOutPacket + gPacketAreaSize;
        DrawSync(0);
    }
}

#ifdef NON_MATCHING
/* 7 diff lines (r7K, was 8). The do {} while (0) (sched barrier) keeps sched1 from sinking the
 * birthing-boosted param copies down to the EGSFrameCreate call, so their live lengths grow and
 * pos/dist/region/priority/otShift get s2-s6 as in the original. r7K: `s32 id; u16 index = id;`
 * (a mode-changing copy survives cse; a same-mode u16/s16 copy is merged by cse2) plus an
 * s32-param inline doing the (s16) cast gives the original's plain move into s0. Left: the (s16)
 * extension lands in v1 (original a1, so v0/v1/a0 were all busy there at local-alloc; the la of
 * gCameraArray is pinned after the chain by the loop-note barrier) and parent's a0 copy is
 * scheduled later than in the original. r8Q: original sll v0/sra a1 means the sra dest was NOT tied to the
 * sll temp (local-alloc combine_regs refuses when the dest already has a qty or dies twice); reusing `id`/`err`
 * as the extension dest unties it (sll v0; sra v1) but costs 15-21 lines elsewhere. a1 also needs v1/a0 busy.
 * r9W: the a0/a1 param copies are a never-scheduled leading run in sched1 (sched.c skips reg-source SETs
 * up to the first note), so a0 can't stay live; moving gCameraID's increment after GetCam (v1 live) is 22.
 * r10AA: loading gCameraArray into a local before the index math (`EGSCamera *b = gCameraArray; b + (s16)i`)
 * keeps the base live across the chain (gets a0) and pushes the extension to v1 (10): a1 needs one more busy reg.
 * r14AI: prototypes match (EGSFrameCreate/Get/SetPosition, GsInitCoordinate2). `void *parentArg` + copy
 * to break the leading param-copy run is merged by cse (no change).
 * r15AO: la.sh: the sext dest is q2 (tied with the sll temp, life 24-34), overlapping only the chain
 * qty (v0); the gCameraID load (q0) dies at 22, so X gets v1. Base local + `gCameraID = id + 1` after
 * the index math: 20-26; `s16 i = index` / `id = (s16)index` / `err = (s16)index` dests: 15-21.
 * r16: 7 -> 2 diff lines. The sext lands in a1 (exact bytes) with an asm that does the pair itself and
 * clobbers v0/v1/a0 so local-alloc has only a1 left:
 *   { s32 x; __asm__("sll $2,%1,16\n\tsra %0,$2,16" : "=r"(x) : "r"(index) : "$2", "$3", "$4");
 *     camera = &gCameraArray[x]; }   (replaces GetCam(index); the a0 clobber is what frees a1: v1 only = 6)
 * Left: the a0 copy `addu s7,a0` + `sw s7` sit after the lbu s6 pair; the original puts them first (before
 * `sw s8; lw s8`). sched2 ready lists: the stack-arg loads are blocked 1 cycle after each store, so the
 * independent a0 copy (class 3, lowest LUID) fills the gap right after `sw s2`; in the original the loads
 * win there, i.e. insn 4 must not be ready (some successor still unscheduled). No effect: asm("" ::
 * "r"(parent)) (perturbs alloc: 15-26), $4 clobbers at every statement, asm `addu %0,$4,$0` as the parent
 * copy (moves it LATER), volatile/do-while barriers around id = gCameraID++ (13-18), parent pinned at $23. */
static inline EGSCamera *GetCam(s32 i) { return &gCameraArray[(s16)i]; }
s32 EGSCameraCreate(EGSFrame *parent, VECTOR *pos, u16 dist, void *region, u16 priority, u8 otShift, s32 unused, EGSCamera **out) {
    s32 id;
    u16 index;
    EGSCamera *camera;
    VECTOR p;
    s32 err;

    id = gCameraID++;
    index = id;
    do {} while (0);
    camera = GetCam(index);

    err = EGSFrameCreate(&camera->frame);
    if (err != 0) {
        return err;
    }
        camera->id = -1;
        camera->projection = dist;
        camera->priority = priority;
        camera->region = region;
        camera->index = index;
        camera->otShift = otShift;
        camera->flags = 0;
        camera->anims = NULL;
        camera->sprites = NULL;
        camera->glines = NULL;
        camera->polys = NULL;
        camera->refAnim = NULL;
        camera->bgColor[0] = camera->bgColor[1] = camera->bgColor[2] = 0;
        camera->fogOn = 0;
        camera->ambient[0] = 0x80;
        camera->ambient[1] = 0x80;
        camera->ambient[2] = 0x80;
        camera->view = GsIDMATRIX2;
        GsInitCoordinate2(NULL, &camera->coord);
        camera->viewCoord = &camera->coord;
        EGSFrameGetPosition(camera->frame, parent, &p);
        p.vx += pos->vx;
        p.vy += pos->vy;
        p.vz += pos->vz;
        EGSFrameSetPosition(camera->frame, parent, &p);
        *out = camera;
    return 0;
}
#else
INCLUDE_ASM("asm/main/nonmatchings/egsdisp", EGSCameraCreate);
#endif

s32 EGSDisplayTransformWorldPointToScreen(VECTOR *point, EGSCamera *camera, VECTOR *out) {
    MATRIX m;
    s32 v;
    s16 w;
    s16 h;

    EGSDeviceGraphicsGetResolution(&w, &h);
    (void)&v; /* the original keeps v in a stack slot */
    EGSFrameGetMatrix(camera->frame, NULL, &m);
    EGSGeometry_ReverseTransformPoint(point, &m, out);
    if (w == 0 || out->vz == 0) {
        return 7;
    }
    v = EGSMathFIXDiv(out->vx, out->vz);
    out->vx = EGSMathFIXMul(v, camera->projection);
    v = EGSMathFIXDiv(out->vy, out->vz);
    v = v * (h << 2) / (w * 3);
    out->vy = EGSMathFIXMul(v, camera->projection);
    return 1;
}

EGSCamera *EGSDisplayGetDefaultCamera(void) {
    return gCameraArray;
}

void EGSAnimSetReferenceAnim(void *anim) {
    gCameraArray[0].refAnim = anim;
}

void EGSDisplayRegisterScrimModel(void *model) {
    gScrimModel = model;
}

s32 EGSDisplayFogOn(EGSCamera *camera) {
    camera->fogOn = 1;
    return 0;
}

s32 EGSDisplaySetFogColor(EGSCamera *camera, u8 *rgb) {
    camera->fogColor[0] = camera->bgColor[0] = rgb[0];
    camera->fogColor[1] = camera->bgColor[1] = rgb[1];
    camera->fogColor[2] = camera->bgColor[2] = rgb[2];
    return 0;
}

void EGSDisplaySetTerrainFog(s16 start, s32 shift) {
    gTerrainFog = (shift << 16) + start;
}

s32 EGSDisplaySetFogDepth(EGSCamera *camera, s16 fogNear, s32 fogFar) {
    camera->fogNear = fogNear;
    camera->fogFar = fogFar;
    return 0;
}

s32 EGSDisplaySetAmbient(EGSCamera *camera, u8 r, u8 g, u8 b) {
    camera->ambient[0] = r;
    camera->ambient[1] = g;
    camera->ambient[2] = b;
    return 0;
}

void EGSHAnimationInit(void) {
    s32 off;

    for (off = (HANIM_MAX - 1) * sizeof(HAnimation); off >= 0; off -= sizeof(HAnimation)) {
        ((HAnimation *)((u8 *)gHAnimationArray + off))->node = NULL;
    }
}

HAnimation *FindFreeHAnimation(void) {
    s32 i;

    for (i = 0; i < HANIM_MAX; i++) {
        if (gHAnimationArray[i].node == NULL) {
            return &gHAnimationArray[i];
        }
    }
    return NULL;
}

void EGSDisplayHAStartUnique(EGSAnim *anim, s32 animId, u8 flags) {
    if (anim->haList != NULL) {
        EGSDisplayHAStop(anim, ((HAnimation *)anim->haList->data)->id);
    }
    EGSDisplayHAStart3(anim, animId, flags, 0, 30);
}

HAnimation *EGSDisplayGetHA(EGSAnim *anim, s32 id) {
    HAnimation *ha;
    EGSListNode *node;

    do {
        for (node = anim->haList; node != NULL; node = node->next) {
            ha = node->data;
            if (id < 0) {
                return ha;
            }
            if (ha->id == id) {
                return ha;
            }
        }
    } while (0);
    return NULL;
}

HAnimation *EGSDisplayGetHAWithType(EGSAnim *anim, s32 type) {
    EGSListNode *node;
    HAnimation *ha;

    do {
        for (node = anim->haList; node != NULL; node = node->next) {
            ha = node->data;
            if (type < 0) {
                return ha;
            }
            if (ha->type == type) {
                return ha;
            }
        }
    } while (0);
    return NULL;
}

s32 *EGSDisplayHAGetHipMotionArray(HAnimation *ha) {
    u8 *data = ha->data;
    s32 tag = ((s32 *)data)[-1];
    u8 *hip;

    if ((tag & 0xFFFF) != 0xEFEF) {
        return NULL;
    }
    hip = data - (((tag >> 8) & 0xFF00) + ((u32)tag >> 24));
    if (*hip != 0xEA) {
        return NULL;
    }
    return (s32 *)(hip + 4);
}

HAnimation *EGSDisplayHAStart3(EGSAnim *anim, s32 animId, s32 loop, s32 type, s32 speed) {
    EGSMasterAnim *model = anim->master;
    EGSListNode *node;
    EGSListNode *next;
    HAnimation *ha;
    HAnimation *cur;
    u8 *data;

    if (model->flags & EGS_MASTER_HMD_NOSHADE) {
        data = model->anims;
    } else {
        data = ((u8 **)model->anims)[animId];
    }
    node = anim->haList;
    if (data[0] == 0xEA) {
        data += data[1] + (data[2] << 8);
    }
    for (; node != NULL; node = next) {
        cur = node->data;
        next = node->next;
        if (cur->data == data) {
            return NULL;
        }
        if (cur->type == type || type == 0 || cur->type == 0) {
            EGSDisplayHAStop(anim, cur->id);
        }
    }
    ha = FindFreeHAnimation();
    if (ha == NULL) {
        EGSDebugAssert(1, 0, mEGSDisplaySourceFile, 0x887);
    }
    ha->node = (EGSListNode *)EGSListAdd((EGSListNode **)&anim->haList, ha);
    ha->flags.all = 0x40000000;
    if (loop) {
        ha->flags.all = 0x50000000;
    }
    ha->data = data;
    ha->cur = data;
    ha->frame = -1;
    ha->unk18 = -1;
    ha->id = animId;
    ha->speed = speed;
    ha->unk30 = 0;
    ha->callbackFlags = 0;
    ha->callback = NULL;
    ha->callbackArg = 0;
    ha->type = type;
    ha->loops = loop;
    EGSDisplayHASetCurrentFrame(anim, animId, 1);
    return ha;
}

void EGSDisplayHAStart2(void *hmd, s32 anim, s32 flags, s32 frame) {
    EGSDisplayHAStart3(hmd, anim, flags, frame, 30);
}

void EGSDisplayHAStart(void *hmd, s32 anim, s32 flags) {
    EGSDisplayHAStart3(hmd, anim, flags, 0, 30);
}

s32 EGSDisplayHAStop(EGSAnim *anim, s32 id) {
    HAnimation *ha = EGSDisplayGetHA(anim, id);

    if (ha == NULL) {
        return 0x2D;
    }
    if (ha->callbackFlags < 0 && ha->callback != NULL) {
        ha->callback(anim, 0x80000000, ha->callbackArg);
    }
    EGSListRemove((EGSListNode **)&anim->haList, ha->node);
    ha->id = -1;
    ha->node = NULL;
    ha->loops = -1;
    ha->flags.all &= 0xAFFFFFFF;
    return 0;
}

void EGSDisplayHMDCache(EGSAnim *anim, s32 add) {
    HMDCacheList *list = anim->master->model.hmd->cache;
    EGSAnim *obj = anim;
    HMDCacheEntry *e;
    s32 i;

    if (list == NULL) {
        EGSDebugAssert(1, 0, mEGSDisplaySourceFile, 0x8C4);
    }
    for (i = 0; i < list->count; i++) {
        e = &list->entries[i];
        if (add) {
            if (e->owner == NULL) {
                e->owner = anim;
                obj->data.frames = e->frames;
                obj->rot = e->rot;
                e->numDamage = 0;
                EGSFrameAddNode(e->frames[14], anim->frame); /* root bone of the 15-bone characters */
                return;
            }
        } else if (e->owner == anim) {
            e->owner = NULL;
            obj->data.frames = NULL;
            obj->rot = NULL;
            return;
        }
    }
    EGSDebugAssert(1, 0, mEGSDisplaySourceFile, 0x8DD);
}

void EGSDisplayRegisterHMD(EGSHMDModel *hmd) {
    s32 i;
    s32 verts = 0;
    s32 n = hmd->numBlocks;
    HMDBlock *blk = (HMDBlock *)(hmd->primOffset * 4 + (s32)hmd + 0x24);

    for (i = 0; i < n; i++) {
        verts += blk->numVerts;
        blk = (HMDBlock *)((u8 *)blk + blk->size);
    }
    if (gHMDVertTriplets < verts) {
        gHMDVertTriplets = verts;
    }
    if (hmd->numBlocks == 15) {
        s32 *coords = (s32 *)((u8 *)hmd + hmd->coordOffset);
        s32 *coords2;

        coords[0x1A4 / 4] = -0x33;
        coords[0x1B4 / 4] = -0xA;
        coords2 = (s32 *)((u8 *)hmd + hmd->coordOffset);
        coords2[0x1C4 / 4] = -0x14;
        coords2[0x1D4 / 4] = 0x14;
    }
}

void InitGabeDamage(void) {
    EGSAnim *ref;

    ((HMDCacheList *)&gGabeCache)->count = 1;
    ref = gCameraArray[0].refAnim;
    ((HMDCacheList *)&D_8011045C)->count = (s32)&gGabeCacheEntry; /* struct store: keeps sched order */
    gGabeCacheEntry.numDamage = 0;
    gGabeCacheEntry.frames = ref->data.frames;
    D_8011045C->owner = ref;
}

s32 EGSDisplayRegisterHMDDamage(EGSAnim *anim, s32 bone, VECTOR *in, VECTOR *out, u8 byVertex) {
    EGSHMDModel *hmd = anim->master->model.hmd;
    HMDCacheList *list = hmd->cache;
    HMDCacheEntry *e;
    MATRIX *m;
    u32 id;
    u32 found;
    s32 i;
    s32 j;
    s32 n;
    s32 k;

    if (mDamageInitFlags.initGabe) {
        InitGabeDamage();
        mDamageInitFlags.initGabe = 0;
    }
    if (anim == gCameraArray[0].refAnim) {
        list = (HMDCacheList *)&gGabeCache;
    }
    GsSetProjection(300);
    if (list == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; i++) {
        e = &list->entries[i];
        if (e->frames == anim->data.frames) {
            m = &e->frames[bone]->matrix;
            found = byVertex ? EGSDisplayFindAnimBoneVertexNearAndFacing(anim, bone, in, out)
                             : EGSDisplayFindHMDBoneNormalFacing(hmd, bone, in, anim);
            if (found == 0) {
                return 0;
            }
            id = found;
            j = 0;
            n = e->numDamage;
            if (!byVertex) {
                ApplyMatrixLV(m, in, out);
                out->vx += m->t[0];
                out->vy += m->t[1];
                out->vz += m->t[2];
                out->vy = -out->vy;
            }
            if (n == 10) {
                return 0;
            }
            for (; j < n; j++) {
                if (id == e->damage[j]) {
                    return 0;
                }
                if (id < e->damage[j]) {
                    break;
                }
            }
            for (k = n; j < k; k--) {
                e->damage[k] = e->damage[k - 1];
            }
            e->damage[j] = id;
            e->numDamage++;
            return 1;
        }
    }
    return 0;
}

s32 EGSFrameLinkParent(EGSFrame *frame, EGSFrame *parent) {
    frame->node->parent = parent;
    frame->node->next = parent->node->child;
    parent->node->child = frame;
    return 0;
}

/* model arrives as void * and is copied into the typed local: combine folds the a1 param copy
 * into that local's set, which ends sched1's untouchable run of leading hard-reg param copies
 * (sched.c schedule_block, b == 0), so the anims/copies copies get scheduled like the original. */
void EGSAnimHMDLink(EGSAnim *anim, void *model, void *anims, s32 copies) {
    EGSHMDModel *hmd = model;
    EGSFrame *root = anim->frame;
    MATRIX m;
    HMDCacheList *list;
    HMDCacheEntry *entries;
    HMDCacheEntry *e;
    EGSFrame **frames;
    HMDBlock *blk;
    EGSFrame *parent;
    s32 i;
    s32 j;

    anim->master->model.hmd = hmd;
    anim->master->flags |= EGS_MASTER_HMD;
    anim->data.frames = NULL;
    anim->rot = NULL;
    if (copies == 0 || hmd->cache == NULL) {
        list = EGSMemMalloc(8);
        entries = EGSMemMalloc(copies * sizeof(HMDCacheEntry));
        if (copies != 0) {
            list->count = copies;
            list->entries = entries;
            hmd->cache = list;
        }
        for (i = 0; copies != 0 ? i < copies : i <= 0; i++) {
            frames = EGSMemMalloc(hmd->numBlocks * 4);
            if (copies != 0) {
                e = &entries[i];
                e->owner = NULL;
                e->frames = frames;
                e->rot = EGSMemMalloc(hmd->numBlocks * 8);
            } else {
                anim->data.frames = frames;
                anim->rot = EGSMemMalloc(hmd->numBlocks * 8);
            }
            blk = (HMDBlock *)(hmd->primOffset * 4 + (s32)hmd + 0x24);
            for (j = 0; j < hmd->numBlocks; j++) {
                m.m[0][0] = blk->m[0];
                m.m[1][0] = blk->m[1];
                m.m[2][0] = blk->m[2];
                m.m[0][1] = blk->m[3];
                m.m[1][1] = blk->m[4];
                m.m[2][1] = blk->m[5];
                m.m[0][2] = blk->m[6];
                m.m[1][2] = blk->m[7];
                m.m[2][2] = blk->m[8];
                m.t[0] = blk->t[0];
                m.t[1] = blk->t[1];
                m.t[2] = blk->t[2];
                EGSFrameCreateWithNode(&frames[j], NULL);
                blk->frame = frames[j];
                EGSFrameSetMatrixParent(frames[j], &m);
                blk = (HMDBlock *)((s32)blk + blk->size);
            }
            blk = (HMDBlock *)(hmd->primOffset * 4 + (s32)hmd + 0x24);
            for (j = 0; j < hmd->numBlocks; j++) {
                if (blk->parent >= 0) {
                    parent = frames[blk->parent];
                } else {
                    parent = root;
                }
                EGSFrameLinkParent(frames[j], parent);
                blk = (HMDBlock *)((s32)blk + blk->size);
            }
        }
    } else {
        anim->data.frames = NULL;
        anim->rot = NULL;
    }
    anim->master->anims = anims;
    anim->haList = NULL;
}

void InitPointSources(void *anim) {
    EGSListNode *node = gPointSourceList;
    EGSPointSource *p;
    EGSPointSource *ps;
    s32 cnt;
    EGSFrame *frame;
    EGSAnimLight *light;
    s32 i;

    for (i = 0; i < gPointSourceCount; i++) {
        p = &gPointSourceArray[i];
        if (p->anim2 != NULL) {
            cnt = p->count;
            light = p->anim2->light;
            if (cnt != 0 && (i != 0 || gGabeInCamera)) {
                light->r = p->sum[0] / cnt * 8 + 500;
                light->g = p->sum[1] / cnt * 8 + 500;
                light->b = p->sum[2] / cnt * 8 + 500;
            }
        }
    }
    gPointSourceArray[0].anim = anim;
    gPointSourceCount = 2;
    gPointSourceArray[0].anim2 = anim;
    gPointSourceArray[1].anim = &gCameraAnim;
    gPointSourceArray[1].anim2 = NULL;
    gCameraAnim.owner = 0;
    gCameraAnim.frame = gCameraArray[0].frame;
    while (node != NULL && gPointSourceCount + 1 < 10) {
        ps = node->data;
        frame = ps->frame;
        if (frame == NULL) {
            EGSDebugAssert(1, 0, mEGSDisplaySourceFile, 0xA1B);
        }
        ps->pos[0] = frame->matrix.t[0];
        ps->pos[1] = frame->matrix.t[1];
        ps->pos[2] = frame->matrix.t[2];
        ps->anim = NULL;
        ps->anim2 = NULL;
        gPointSourceArray[gPointSourceCount++] = *ps;
        node = node->next;
    }
    gPointSourceHMD = gPointSourceCount;
}

/* volatile casts reproduce the frame reloads (real cause unknown); the per-branch
 * `ps->frame = f` (cross-jumped later) gives f the refs to outrank t in global-alloc */
void FinalizePointSources(void) {
    VECTOR v;
    EGSPointSource *ps;
    EGSAnim *a2;
    EGSAnim *a;
    EGSFrame *f;
    s32 *t;
    s32 i;

    for (i = 0; i < gPointSourceCount; i++) {
        ps = &gPointSourceArray[i];
        a2 = ps->anim2;
        a = ps->anim;
        if (i != 1 && a2 == NULL) {
            continue;
        }
        if (i == 1) {
            t = ((volatile EGSAnim *)a)->frame->matrix.t;
            ((volatile EGSAnim *)a)->faceList = NULL;
            f = ((volatile EGSAnim *)a)->frame;
            ps->frame = f;
        } else {
            t = ((volatile EGSAnim *)a2)->frame->matrix.t;
            f = ((volatile EGSAnim *)a2)->frame;
            ((volatile EGSAnim *)a2)->faceList = NULL;
            ps->frame = f;
        }
        ps->color = 0;
        ps->pos[0] = t[0];
        ps->pos[1] = t[1] + ((i != 0) ? 0x80 : 0x28);
        ps->pos[2] = t[2];
        ps->count = 0;
        ps->sum[2] = 0;
        ps->sum[1] = 0;
        ps->sum[0] = 0;
        if (i != 1) {
            ps->radius = gCollideXZ;
            if (i != 0) {
                ps->radius = gCollideXZ - 0x8C;
            }
        } else {
            ps->radius = gCollideXZ + 0x40;
        }
        if (a2 != NULL && (a2->flags2 & 0x10)) {
            ps->color = a2->master->box.max.pad;
            if (i != 0) {
                v.vx = a2->data.frames[0]->matrix.m[0][2];
                v.vy = a2->data.frames[0]->matrix.m[1][2];
                v.vz = a2->data.frames[0]->matrix.m[2][2];
                v.vy = -v.vy;
                ps->pos[0] -= v.vx >> 5;
                ps->pos[2] -= v.vz >> 5;
            }
        }
    }
    gPointSourceArray[gPointSourceCount].frame = NULL;
    EGSFastInitFaceList();
}

void EGSFaceListInit(EGSFaceNode *faces, s16 count) {
    s32 i;

    for (i = 0; i < count; i++) {
        if (i < count - 1) {
            faces[i].next = &faces[i + 1];
        } else {
            faces[i].next = NULL;
        }
    }
}

void *EGSFaceListHead(void **list) {
    while (*list != NULL) {
        list = *list;
    }
    return list;
}

void EGSFastInitFaceList(void) {
    gFaceCache = gFaceList;
    EGSFaceListInit(gFaceList, EGS_FACE_POOL_SIZE);
}

void EGSDisplayRegisterFaceCollisionAnim(void *anim) {
    gPointSourceCount = 1;
    gPointSourceArray[0].anim = anim;
    gPointSourceArray[0].anim2 = anim;
}

void EGSDisplaySetFlashlightFrame(void) {
}

void EGSDisplaySetFlashlightParameters(s16 intensity, s16 shift, s32 shift2) {
    s32 level = intensity;

    if (level > 0x80) {
        level = 0x80;
    }
    gFlashlightIntensity = level;
    gFlashlightShift = (shift2 << 16) + shift;
}

void EGSDisplaySetFlashTime(s32 effect) {
    gFlashEffect = effect;
    gFlashIntensity = 0x78;
}

void EGSDisplayFlashEffect(s32 effect, s32 intensity) {
    gFlashEffect = effect;
    gFlashIntensity = intensity;
}

void EGSDisplayRedFlashEffect(void) {
}

EGSTexAnim *EGSDisplayInitTextureAnimation(s16 *dest, s16 (*frames)[2], s32 numFrames, s32 delay, s32 frame) {
    EGSTexAnim *ta = EGSMemMalloc(sizeof(EGSTexAnim));

    ta->w = 0x10;
    ta->dest = dest;
    ta->frames = frames;
    ta->numFrames = numFrames;
    ta->h = 0x40;
    if (frame >= 0) {
        ta->frame = frame;
    } else {
        ta->frame = 0;
    }
    ta->delay = delay;
    ta->lastTick = 0;
    ta->node = EGSListAdd(&gTextureAnimationList, ta);
    return ta;
}

s32 EGSDisplayStartTextureAnimation(EGSTexAnim *ta) {
    if (ta != NULL) {
        ta->node = EGSListAdd(&gTextureAnimationList, ta);
        return 1;
    }
    return 0;
}

s32 EGSDisplayStopTextureAnimation(EGSTexAnim *ta) {
    if (ta == NULL) {
        return 0;
    }
    if (ta->node == NULL) {
        return 0;
    }
    EGSListRemove(&gTextureAnimationList, ta->node);
    return 1;
}

void EGSDisplayInitBillboardAnimation(EGSAnim *anim, s16 *src, s32 count) {
    BillboardAnim *ba = EGSMemMalloc(sizeof(BillboardAnim));
    s16 *frames = EGSMemMalloc(count * 4);
    s32 i;

    for (i = 0; i < count; i++) {
        s16 x = src[i * 2];
        s16 y = src[i * 2 + 1];
        frames[i * 2] = x - ((x >> 6) << 6);
        frames[i * 2 + 1] = y & 0xFF;
    }
    ba->frames = frames;
    ba->numFrames = count;
    ba->frame = rand() % count;
    ba->delay = rand() % 3 + 4;
    ba->lastTick = 0;
    anim->master->flags |= EGS_MASTER_BILLBOARD;
    anim->data.billboard = ba;
}

void EGSDisplayGetSectorRotBoxList(EGSAnim *anim, s32 *count, void **boxes) {
    EGSSectorModel *info = anim->master->model.sector;
    s32 *list = NULL;

    if (info != (EGSSectorModel *)-1) {
        list = info->rotBoxes;
    }
    if (list == NULL || anim->node[0] == NULL) {
        *count = 0;
        *boxes = NULL;
    } else {
        *count = *list;
        *boxes = list + 1;
    }
}

void *EGSDisplayGetMovieHeap(void) {
    return gTextureCache;
}

void EGSDisplayForceUpdate(EGSAnim *anim) {
    anim->flags |= EGS_ANIM_FORCE_UPDATE;
}

void EGSDisplayStopLevel(void) {
    s32 i;

    gFogScrimFlag = 0;
    gTextureAnimationList = NULL;
    gCameraArray[0].refAnim = NULL;
    gFlashlightList = NULL;
    gPointSourceList = NULL;
    gFlashEffect = 0;
    gCameraArray[0].flags &= ~1;
    for (i = 0; i < 3; i++) {
        EGSDisplayFlushCamera(&gCameraArray[i]);
    }
    EGSDisplayFadeOff();
}

void EGSDisplayReinitCameras(void) {
    s32 i;

    gCameraID = 0;
    gHMDVertTriplets = 0;
    gDisplayInterruptList = NULL;
    gTextureAnimationList = NULL;
    gFlashlightList = NULL;
    gFlashlightFrame = NULL;
    gFlashlightHeadFlag = 1;
    gFlashEffect = 0;
    gPointSourceList = NULL;
    gScrimModel = NULL;
    gRearViewFlag = 0;
    gFogScrimFlag = 0;
    for (i = (s32)(sizeof(gDisplayInterruptArray) - sizeof(DisplayInterrupt)); i >= 0; i -= sizeof(DisplayInterrupt)) {
        ((DisplayInterrupt *)((u8 *)gDisplayInterruptArray + i))->func = NULL;
    }
    gPointSourceCount = 0;
    masterAnimCount = -1;
    InitGabeDamage();
    InitImages();
    InitDamagePolys();
}

void EndFlash(EGSAnim *anim) {
    anim->light->dla = NULL;
    anim->flags2 &= ~EGS_ANIM2_GUN_FLASH;
}

void EGSAnimGunFlash(EGSAnim *anim, s32 time) {
    if (anim->light->dla == NULL) {
        anim->light->dla = gDLA_npc_gun_flash;
        anim->flags2 |= EGS_ANIM2_GUN_FLASH;
        EGSDisplayQueueInterrupt(EndFlash, time, (s32)anim);
        anim->master->box.max.pad = 0x304050;
    }
}

void EGSAnimGunFlash2(EGSAnim *anim, s32 time, u32 color) {
    EGSAnimGunFlash(anim, time);
    anim->master->box.max.pad = color & 0xFFFFFF;
}

EGSAnim *EGSDisplayGetPointSector(s32 *point) {
    EGSListNode *node;
    EGSAnim *anim;
    EGSMasterAnim *model;
    s32 id;

    for (node = gCameraArray[0].anims; node != NULL; node = node->next) {
        anim = node->data;
        model = anim->master;
        if (model->flags & EGS_MASTER_NO_BOX) {
            id = model->model.sector->id;
            if (id != -1 && id != 0xF0) {
                if (point[0] > model->box.min.vx && point[0] < model->box.max.vx && point[2] > model->box.min.vz &&
                    point[2] < model->box.max.vz) {
                    return anim;
                }
            }
        }
    }
    return NULL;
}

void InitDamagePolys(void) {
    s32 off;

    for (off = (DAMAGE_MAX - 1) * sizeof(EGSDamagePoly); off >= 0; off -= sizeof(EGSDamagePoly)) {
        ((EGSDamagePoly *)((u8 *)gDamagePolys + off))->active = 0;
    }
    gDamagePolyPtr = 0;
}

/* v = py & 0xFF is a single set (`v = py; v &= 0xFF` gets combined and leaves a USE at the block
 * label, so v dies twice and loses its local tie); the uv[0] high part goes in a single-death `t`
 * so the or/<< 16 chain ties into one reg, and uv[2]/uv[3] use their own `x`. */
void EGSDisplayRegisterDamage(VECTOR *pos, VECTOR *dir, VECTOR *normal, EGSTexture *tex, s32 owner) {
    VECTOR a;
    VECTOR b;
    EGSDamagePoly *d;
    s32 shift;
    s32 u;
    s32 w;
    u16 py;
    s16 h;
    s32 v;
    s32 t;
    s32 x;
    s32 s;

    d = &gDamagePolys[gDamagePolyPtr++];
    shift = 9;
    u = tex->image.px & 0x3F;
    w = tex->image.pw * 2 - 1;
    py = tex->image.py;
    h = tex->image.ph - 1;
    if (owner == 666) {
        shift = 8;
    }
    if (mDamageInitFlags.initDamage) {
        InitDamagePolys();
        mDamageInitFlags.initDamage = 0;
    }
    if (gDamagePolyPtr == DAMAGE_MAX) {
        gDamagePolyPtr = 0;
    }
    d->active = 1;
    d->owner = (void *)owner;
    t = ((tex->image.cy << 6) | ((tex->image.cx >> 4) & 0x3F)) << 16;
    v = py & 0xFF;
    d->uv[0] = t + (v << 8) + u * 2;
    x = ((v + h) << 8) + u * 2;
    s = ((((py >> 4) & 0x10) | (((tex->image.px & 0x3FF) >> 6) | 0x80) | ((py & 0x200) * 4)) << 16) + (v << 8) + u * 2 +
               (s16)w;
    d->uv[2] = x;
    d->uv[3] = x + (s16)w;
    d->uv[1] = s;
    OuterProduct12(dir, normal, &a);
    if (a.vx == 0 && a.vy == 0 && a.vz == 0) {
        OuterProduct12(dir, pos, &a);
    }
    GTEMath_VectorNormal(&a, &a);
    OuterProduct12(&a, dir, &b);
    GTEMath_VectorNormal(&b, &b);
    a.vx >>= shift;
    a.vy >>= shift;
    a.vz >>= shift;
    b.vx >>= shift;
    b.vy >>= shift;
    b.vz >>= shift;
    d->v[0].vx = pos->vx - a.vx + b.vx;
    d->v[0].vy = -(pos->vy - a.vy + b.vy);
    d->v[0].vz = pos->vz - a.vz + b.vz;
    d->v[1].vx = pos->vx + a.vx + b.vx;
    d->v[1].vy = -(pos->vy + a.vy + b.vy);
    d->v[1].vz = pos->vz + a.vz + b.vz;
    d->v[2].vx = pos->vx + a.vx - b.vx;
    d->v[2].vy = -(pos->vy + a.vy - b.vy);
    d->v[2].vz = pos->vz + a.vz - b.vz;
    d->v[3].vx = pos->vx - a.vx - b.vx;
    d->v[3].vy = -(pos->vy - a.vy - b.vy);
    d->v[3].vz = pos->vz - a.vz - b.vz;
}

void EGSDisplayRegisterFootprint(EGSFrame *frame, s32 kind, void *owner) {
    VECTOR dir;
    VECTOR pos;

    pos.vx = frame->matrix.t[0];
    pos.vy = frame->matrix.t[1];
    pos.vz = frame->matrix.t[2];
    pos.vy = -pos.vy;
    dir.vx = frame->matrix.m[0][2];
    dir.vy = frame->matrix.m[1][2];
    dir.vz = frame->matrix.m[2][2];
    dir.vy = -dir.vy;
    dir.vx = -dir.vx;
    dir.vy = -dir.vy;
    dir.vz = -dir.vz;
    EGSDisplayRegisterDamage(&pos, owner, &dir, kind, 666);
}

void EGSDisplayRemoveDamage(void *owner) {
    s32 i;

    for (i = 0; i < DAMAGE_MAX; i++) {
        if (gDamagePolys[i].owner == owner) {
            gDamagePolys[i].active = 0;
        }
    }
}

s32 EGSDisplayHASetCurrentFrame(EGSAnim *anim, s32 id, s32 frame) {
    HAnimation *ha = EGSDisplayGetHA(anim, id);
    EGSHMDModel *hmd = anim->master->model.hmd;
    u8 *p;
    u8 b;
    u32 mask;
    s32 i;
    s32 f;

    if (ha == NULL) {
        return 0x2D;
    }
    p = ha->data;
    for (;;) {
        if ((*p >> 4) != 0xF) {
            return 0;
        }
        f = p[1];
        if (f == frame) {
            ha->cur = p;
            ha->frame = f;
            return 0;
        }
        if (f == 0xFC) {
            return 0x2E;
        }
        p += 2;
        {
            u32 hi = p[0];
            mask = p[1] | (hi << 8);
        }
        p += 2;
        for (i = 0; i < hmd->numBlocks; i++, mask >>= 1) {
            b = *p;
            if (mask & 1) {
                if (!(b & 0x80)) {
                    p += 2;
                } else if (b & 0x40) {
                    p += 4;
                } else if (!(b & 0x20)) {
                    p += 3;
                } else {
                    p += 6;
                }
                if (f == 1 || i == 0) {
                    p += 3;
                }
            }
        }
    }
}

void EGSDisplaySetAlternateViewpoint(MATRIX *m) {
    gGabeCoord.flg = 0;
    m->m[0][2] = -m->m[0][2];
    m->m[1][2] = -m->m[1][2];
    m->m[2][2] = -m->m[2][2];
    m->m[0][0] = -m->m[0][0];
    m->m[1][0] = -m->m[1][0];
    m->m[2][0] = -m->m[2][0];
    gGabeCoord.coord = *m;
    GsSetView2(&gGabeView);
    EGSDisplaySetupGTE(&gEGSIdentityMatrix);
    gInvWSMatrix = GsWSMATRIX;
    m->m[0][2] = -m->m[0][2];
    m->m[1][2] = -m->m[1][2];
    m->m[2][2] = -m->m[2][2];
    m->m[0][0] = -m->m[0][0];
    m->m[1][0] = -m->m[1][0];
    m->m[2][0] = -m->m[2][0];
    gGabeCoord.coord = *m;
    GsSetView2(&gGabeView);
    gGabeWSMatrix = GsWSMATRIX;
    EGSDisplaySetupGTE(&gEGSIdentityMatrix);
}

void EGSAnimOnScreen(EGSAnim *anim) {
    GsSetProjection(gCameraArray[0].projection);
    EGSDisplaySetupGTE(anim->frame);
    EGSDisplayOnScreen(0x2000, 0xF0);
}

void EGSDisplayGetLoad(u16 *c, u16 *g, u16 *p, char **err) {
    *c = gLoadC;
    *g = gLoadG;
    *p = gLoadP;
    *err = gErrorString;
}

void EGSDisplayPointSourceInit(EGSPointSource *ps) {
    ps->node = NULL;
    ps->anim = NULL;
    ps->color = 0;
    ps->radius = 0;
}

void EGSDisplayPointSourceFrame(EGSPointSource *ps, void *frame) {
    ps->frame = frame;
}

void EGSDisplayPointSourceParams(EGSPointSource *ps, s16 radius, s32 color) {
    ps->radius = radius;
    ps->color = color;
}

s32 EGSDisplayPointSourceOn(EGSPointSource *ps) {
    if (ps->node != NULL) {
        return 0;
    }
    if (ps->frame != NULL) {
        ps->node = EGSListAdd(&gPointSourceList, ps);
        return 1;
    }
    return 0;
}

s32 EGSDisplayPointSourceOff(EGSPointSource *ps) {
    if (ps->node == NULL) {
        return 0;
    }
    EGSListRemove(&gPointSourceList, ps->node);
    ps->node = NULL;
    return 1;
}

void EGSDisplayFlashlightInit(EGSFlashlight *fl) {
    fl->range = 0x50;
    fl->width = 0xE;
    fl->node = NULL;
    fl->frame = NULL;
    fl->headFlag = 0;
    fl->shift = 6;
    fl->unk18 = 0;
    fl->color = 0xFFFFFF;
}

void EGSDisplayFlashlightFrame(EGSFlashlight *fl, void *frame, u8 headFlag) {
    fl->headFlag = headFlag != 0;
    fl->frame = frame;
}

void EGSDisplayFlashlightParams(EGSFlashlight *fl, s32 range, s32 width, s32 shift) {
    fl->range = range;
    fl->width = width;
    fl->shift = shift;
}

s32 EGSDisplayFlashlightOn(EGSFlashlight *fl) {
    if (fl->node != NULL) {
        return 0;
    }
    if (fl->frame != NULL) {
        fl->node = EGSListAdd(&gFlashlightList, fl);
        return 1;
    }
    return 0;
}

s32 EGSDisplayFlashlightOff(EGSFlashlight *fl) {
    if (fl->node == NULL) {
        return 0;
    }
    EGSListRemove(&gFlashlightList, fl->node);
    fl->node = NULL;
    return 1;
}

s32 EGSDisplayIsFlashlightOn(EGSFlashlight *fl) {
    return fl->node != NULL;
}

void EGSDisplaySetAmbientLight(s32 r, s32 g, s32 b) {
    gAmbientLight = (b << 16) + (g << 8) + r;
}

void EGSDisplaySetCollideXZ(s32 xz, s32 fineXZ) {
    gCollideXZ = xz;
    gFineCollideXZ = fineXZ;
}

void iEGSDisplayFromLetterbox(void (*done)()) {
    s32 i;
    u8 busy = 0;
    RECT *r;

    for (i = 0; i < 3; i++) {
        r = gCameraArray[i].region;
        if (done == NULL) {
            while (r->h < 0xF0) {
                r->h += 4;
                r->y -= 2;
            }
        } else if (r->h < 0xF0) {
            busy = 1;
            r->h += 4;
            r->y -= 2;
        }
    }
    if (done != NULL) {
        if (busy) {
            EGSDisplayQueueInterrupt(iEGSDisplayFromLetterbox, 2, (s32)done);
        } else {
            done();
        }
    }
}

void iEGSDisplayToLetterbox(void (*done)()) {
    s32 i;
    u8 busy = 0;
    RECT *r;

    for (i = 0; i < 3; i++) {
        r = gCameraArray[i].region;
        if (done == NULL) {
            while (r->h > 0xA0) {
                r->h -= 4;
                r->y += 2;
            }
        } else if (r->h > 0xA0) {
            busy = 1;
            r->h -= 4;
            r->y += 2;
        }
    }
    if (done != NULL) {
        if (busy) {
            EGSDisplayQueueInterrupt(iEGSDisplayToLetterbox, 2, (s32)done);
        } else {
            done();
        }
    }
}

void EGSDisplayFromLetterbox(void (*done)()) {
    EGSDisplayQueueInterrupt(iEGSDisplayToLetterbox, 0, (s32)done);
    iEGSDisplayFromLetterbox(done);
}

void EGSDisplayToLetterbox(void (*done)()) {
    EGSDisplayQueueInterrupt(iEGSDisplayFromLetterbox, 0, (s32)done);
    iEGSDisplayToLetterbox(done);
}

void EGSDisplayTextOverMovies(u8 on) {
    if (on) {
        gCameraArray[1].flags |= 4;
    } else {
        gCameraArray[1].flags &= ~4;
    }
}

u32 EGSDisplayGetFuzzyFoggedOutDistance(void) {
    u32 start = gTerrainFog & 0xFFFF;
    u32 shift = ((u32)gTerrainFog >> 16) - 1;
    u32 dist = start + ((0x1000 - start) >> shift);

    if (start >= 0x1000) {
        return 15000;
    }
    return dist + (dist >> 3);
}

void EGSDisplayFlushCamera(EGSCamera *camera) {
    EGSListFlush(&camera->anims);
    EGSListFlush(&camera->sprites);
    EGSListFlush(&camera->glines);
    EGSListFlush(&camera->polys);
}

void EGSDisplayRegisterFogScrim(void *info) {
    gFogInfo = info;
    gFogScrimFlag = 1;
}

void EGSDisplaySetFrameRate(s16 rate) {
    gFrameRate = rate;
}

void EGSDisplayNoSort(void) {
    DrawSync(0);
}

void EGSDisplayResetOTs(void) {
    s32 i;

    for (i = 0; i < gCameraID * 2; i++) {
        gOtbl[i].length = 0;
    }
}

/*
 * TODO: the original reads dTicks (0x8010FDE0) with lui/lw, not $gp, as SortGs does for this
 * TU's other small data: BillboardAnimate..SortGs were probably built where those symbols were
 * extern (another TU, or before their definitions). aspsx $gp-converts any operand naming a
 * symbol defined earlier in this TU, so the load is an inline asm lui/lw for now.
 */
static inline s32 DTicksLuiLw(void) {
    s32 v;
    __asm__("lui %0, 0x8011\n\tlw %0, -0x220(%0)" : "=r"(v));
    return v;
}
#define DT DTicksLuiLw()
#define POLY_SH(p, o) (*(s16 *)((p) + (o)))
void BillboardAnimate(EGSAnim *anim) {
    BillboardAnim *ba = anim->data.billboard;
    u8 *poly;
    s16 *xy;
    s32 u;
    s32 vb;
    s32 vt;

    if (ba->delay != 0 && DT >= ba->lastTick + ba->delay) {
        ba->lastTick = DT;
        poly = anim->master->model.any;
        xy = &ba->frames[(s16)ba->frame++ * 2];
        u = xy[0] * 2;
        vb = (xy[1] + 0x1F) << 8;
        vt = xy[1] << 8;
        POLY_W(poly, 0x28) = vb + u + 0x1F;
        POLY_W(poly, 0x44) = vt + u;
        POLY_W(poly, 0x20) = (POLY_SH(poly, 0x22) << 16) + vb + u;
        POLY_W(poly, 0x24) = (POLY_SH(poly, 0x26) << 16) + vt + u;
        POLY_W(poly, 0x3C) = (POLY_SH(poly, 0x3E) << 16) + vt + u + 0x1F;
        POLY_W(poly, 0x40) = (POLY_SH(poly, 0x42) << 16) + vb + u + 0x1F;
        if ((s16)ba->frame == ba->numFrames) {
            ba->frame = 0;
        }
    }
}

s32 FuzzyXZDistancePoint2Point(VECTOR *a, VECTOR *b) {
    s32 dx;
    s32 dz;
    s32 sum;
    s32 diff;
    s32 half;
    s32 quarter;

    dx = a->vx - b->vx;
    if (dx < 0) {
        dx = b->vx - a->vx;
    }
    dz = a->vz - b->vz;
    sum = dx + dz;
    if (dz < 0) {
        dz = b->vz - a->vz;
        sum = dx + dz;
    }
    diff = dx - dz;
    half = sum >> 1;
    quarter = sum >> 2;
    if (diff < 0) {
        diff = dz - dx;
    }
    if (diff < half) {
        sum -= quarter;
    } else if (half + quarter >= diff) {
        sum -= sum >> 3;
    }
    return sum;
}

#ifdef NON_MATCHING
/* r7K first C draft, 228/863 masked diff lines (control flow follows the original). The original
 * reaches gTerrainFog/gFogFlag/gRunFlag/gFLCount/gGameTick/dTicks/gInfraredColor* with lui/lw
 * (only gOTStart through $gp), like BillboardAnimate: it was built where those were not small
 * data of the TU. Most call-crossing values live in stack slots reloaded through t1-t3 (slot order
 * 0x90.. = declaration order below). Left: anim gets s2 (orig s1, shared with sortBuffer), the
 * sortBuffer*0x14 / camera spill schedule at entry, and reload-register (t1-t3) choices that stop
 * jump2 cross-jumping the bias stores (-72/-10). A while loop whose run test does its own
 * advance (as the original layout suggests) scores worse (274).
 * r14AI (228 -> 178): anim now gets s1 (the bias magnitude uses `v`, not `d`, so d's priority drops below
 * anim's); angle is s32 (lh into fp, no sll/sra); the wide range test is an if/else into a block-local
 * `in` (bnez; slti 0x501 in the slot; slti 0x821; beqz); 600 - a is computed before the sh clamp.
 * Left: angle (fp in orig) still outranks sumG/sumB (s6/s7), frame is 8 bytes smaller (one spill slot
 * fewer: offset spill at 0x138, orig 0x140), entry schedule of the camera spill / sortBuffer*5.
 * r15 (178 -> 108): empty asm uses of sumG/sumB lift them above angle so angle gets fp; the camera
 * view copy uses its own pointer cf (f's long live range had taken t0); `ot` loaded first; b twice-set
 * keeps the (s16)b sign-extend; cap folded into a ternary. Left: orig has one more (unreferenced)
 * stack-slot pseudo before the sortBuffer*20 spill (0x138 hole), loop-head load order of e->angle
 * (orig lw wide first), the bias/far/range/att init store order, r/g/b temp copies in the 0x40 branch. */
extern s32 gInfraredColorNoGp[] __asm__("gInfraredColor+0+0");
extern s32 gInfraredColorSnifferNoGp[] __asm__("gInfraredColorSniffer+0+0");
extern s32 gTerrainFogNoGp[] __asm__("gTerrainFog+0+0");
extern s32 gFogFlagNoGp[] __asm__("gFogFlag+0+0");
extern u8 gRunFlagNoGp[] __asm__("gRunFlag+0+0");
extern s32 gFLCountNoGp[] __asm__("gFLCount+0+0");
extern s32 gGameTickNoGp[] __asm__("gGameTick+0+0");
extern s32 dTicksNoGp2[] __asm__("dTicks+0+0");
void EGSDisplayTMDSetupGTE(EGSFrame *frame);
s32 EGSDisplayTMDOnScreen(s32 dist, s32 size);
void EGSDisplaySortGMD(void *tmd, u8 flags, u32 *ot, s8 attr);
s32 DoSortHMD(EGSHMDModel *hmd, s32 flags, u32 *ot, EGSAnim *anim);
void EGSDisplayAnimateHMD(EGSAnim *anim);
void EGSFrameUpdateHierarchy(EGSFrame *frame);
void EGSFrameSetRotationMatrix(EGSFrame *frame, EGSFrame *parent, MATRIX *m);
s32 EGSDisplayCalculateHMDTerrainLighting(EGSListNode *node, EGSAnim *anim, SVECTOR *out);
void BillboardAnimate(EGSAnim *anim);

/* GTE far (back) colour: RBK, GBK, BBK */
#define gte_SetBackColor(r, g, b) \
    __asm__ volatile("ctc2 %0, $13\n\tctc2 %1, $14\n\tctc2 %2, $15" : : "r"(r), "r"(g), "r"(b))

void SortGs(EGSCamera *camera, EGSListNode *anims, s32 sortBuffer) {
    VECTOR pos;
    MATRIX rot;
    MATRIX view;
    VECTOR dir;
    VECTOR side;
    VECTOR n;
    EGSMasterAnim *model;
    u32 mflags;
    u32 *ot;
    s32 index;
    s32 fogNear;
    s32 fogFar;
    s32 fogRange;
    s32 fogOn;
    EGSAnim *gabe;
    u8 run;
    s32 flags;
    u8 sniffer;
    u8 boost;
    s16 bias;
    s32 far;
    s32 range;
    u8 attr;
    s32 dist;
    EGSAnim *att;
    EGSAnim *anim;
    EGSFrame *f;
    EGSFrame *cf;
    FLEntry *e;
    EGSAnimLight *light;
    void *tmd;
    s32 z;
    s32 d;
    s32 a;
    s32 sh;
    s32 v;
    s32 i;
    u8 wide;
    s32 angle;
    s32 sum;
    s32 sumG;
    s32 sumB;
    s32 lev;
    s32 r;
    s16 g;
    s16 b;
    s32 c;
    s32 t;
    u8 fb;

    sniffer = 0;
    ot = gOtbl[sortBuffer].org;
    fogNear = gTerrainFogNoGp[0] & 0xFFFF;
    fogFar = fogNear + ((0x1000 - fogNear) >> (gTerrainFogNoGp[0] >> 16));
    fogRange = fogFar - fogNear;
    flags = camera->flags;
    index = camera->index;
    fogOn = gFogFlagNoGp[0];
    gabe = gPointSourceArray[0].anim;
    run = gRunFlagNoGp[0];
    if (flags & 0x10) {
        sniffer = gInfraredColorNoGp[0] == gInfraredColorSnifferNoGp[0];
    }
    boost = 0;
    if (index == 0 && !(flags & 0x10)) {
        boost = gCameraArray[3].flags & 1;
    }
    if ((u32)gGameTickNoGp[0] < 9) {
        return;
    }
    gOTStart = ot;
    if (camera->anims != NULL) {
        cf = gCameraArray[0].frame;
        view.m[0][0] = cf->matrix.m[0][0];
        view.m[0][1] = -cf->matrix.m[0][1];
        view.m[0][2] = cf->matrix.m[0][2];
        view.m[1][0] = -cf->matrix.m[1][0];
        view.m[1][1] = cf->matrix.m[1][1];
        view.m[1][2] = -cf->matrix.m[1][2];
        view.m[2][0] = cf->matrix.m[2][0];
        view.m[2][1] = -cf->matrix.m[2][1];
        view.m[2][2] = cf->matrix.m[2][2];
        view.t[0] = cf->matrix.t[0];
        view.t[1] = -cf->matrix.t[1];
        view.t[2] = cf->matrix.t[2];
        dir.vx = view.m[0][0];
        dir.vy = view.m[1][0];
        dir.vz = view.m[2][0];
        dir.vx = -dir.vx;
        dir.vy = -dir.vy;
        dir.vz = -dir.vz;
        dir.vy = 0;
        GTEMath_VectorNormal(&dir, &dir);
        side.vy = 0x1000;
        side.vx = -dir.vz;
        side.vz = dir.vx;
        GTEMath_VectorNormal(&side, &n);
        EGSGeometry_UnitVectorToRotationMatrix(&n, 0, &rot);
    }
    while (anims != NULL) {
        anim = anims->data;
        model = anim->master;
        mflags = model->flags;
        if (!(mflags & (EGS_MASTER_HMD_NOSHADE | EGS_MASTER_MODEL_BOX)) || (anim->flags & EGS_ANIM_HIDDEN)) {
            goto next;
        }
        sum = 0;
        sumG = 0;
        sumB = 0;
        bias = 0;
        far = fogFar;
        range = fogRange;
        att = NULL;
        attr = anim->lightAttr;
        if ((mflags & EGS_MASTER_HMD) && (anim->flags2 & EGS_ANIM2_NO_CULL)) {
            dist = 20000;
        } else if (mflags & EGS_MASTER_ATTACHED) {
            dist = 2000;
            att = anim->data.holder;
            if (att != NULL) {
                dist = 4500;
            } else if (model->detail.any != NULL) {
                f = anim->frame;
                if (f->node == NULL) {
                    f->matrix.m[0][0] = rot.m[0][0];
                    anim->frame->matrix.m[0][1] = -rot.m[0][1];
                    anim->frame->matrix.m[0][2] = rot.m[0][2];
                    anim->frame->matrix.m[1][0] = -rot.m[1][0];
                    anim->frame->matrix.m[1][1] = rot.m[1][1];
                    anim->frame->matrix.m[1][2] = -rot.m[1][2];
                    anim->frame->matrix.m[2][0] = rot.m[2][0];
                    anim->frame->matrix.m[2][1] = -rot.m[2][1];
                    anim->frame->matrix.m[2][2] = rot.m[2][2];
                } else {
                    EGSFrameSetRotationMatrix(f, NULL, &rot);
                }
            }
        } else {
            dist = 4500;
        }
        for (i = 0; i < gFLCountNoGp[0]; i++) {
            s32 in;

            e = &gFLArray[i];
            angle = *(s16 *)&e->angle;
            pos.vx = anim->frame->matrix.t[0];
            pos.vy = anim->frame->matrix.t[1];
            wide = e->angle >> 31;
            pos.vy = -pos.vy;
            pos.vz = anim->frame->matrix.t[2];
            d = FuzzyXZDistancePoint2Point(&pos, (VECTOR *)e);
            if (wide) {
                in = d < 0x501;
            } else {
                in = d < 0x821;
            }
            if (in) {
                pos.vx -= e->x;
                pos.vy -= e->y;
                pos.vz -= e->z;
                a = ratan2(pos.vz, pos.vx) - angle;
                if (a < 0) {
                    a += 0x1000;
                }
                if (a > 0x800) {
                    a = 0x1000 - a;
                }
                if (a < 600) {
                    sh = d >> 9;
                    v = 600 - a;
                    if (sh < 2) {
                        sh = 2;
                    }
                    v >>= sh;
                    if (!wide) {
                        sum += v;
                        sumG += v;
                        sumB += v;
                    } else {
                        sum = v >> 2;
                        sumG += v >> 4;
                        sumB += v >> 4;
                    }
                }
            }
        }
        __asm__("" : : "r"(sumG), "r"(sumB)); /* raise sumG/sumB alloc priority above angle (fp) */
        if (anim->lightAttr & EGS_ANIM_LIGHT_FAR_FOG) {
            far += far >> 1;
            range = far - fogNear;
        }
        EGSDisplayTMDSetupGTE(anim->frame);
        if (anim->flags2 & EGS_ANIM2_FAR_VISIBLE) {
            z = EGSDisplayTMDOnScreen(dist, 0x400);
        } else {
            z = EGSDisplayTMDOnScreen(dist, index ? 0x8C : 0x190);
        }
        if (!(anim->flags2 & EGS_ANIM2_NO_CULL)) {
            if (z == 0 || (fogOn && far < z)) {
                goto next;
            }
        }
        if (anim->lightAttr & EGS_ANIM_LIGHT_FIXED) {
            lev = (anim->lightAttr & EGS_ANIM_LIGHT_LEVEL) << 8;
        } else {
            lev = 0xC00;
        }
        lev += sum * 16;
        r = 0xFFF;
        if (lev < 0x1000) {
            r = lev;
        }
        if (flags & 0x10) {
            b = 0;
            r = 0;
            g = 0x3FF;
        } else if (anim->lightAttr & EGS_ANIM_LIGHT_TERRAIN) {
            c = anim->data.color;
            r = c >> 16;
            if (c == 0) {
                EGSDisplayCalculateHMDTerrainLighting(gCameraArray[0].anims, anim, (SVECTOR *)&n);
                c = ((((SVECTOR *)&n)->vx >> 4) << 16) + ((((SVECTOR *)&n)->vy >> 4) << 8) +
                    (((SVECTOR *)&n)->vz >> 4);
                anim->data.color = c;
                if (c == 0) {
                    anim->data.color = 1;
                }
                r = c >> 16;
            }
            g = (c >> 8) & 0xFF;
            b = c & 0xFF;
            __asm__("" : "=r"(b) : "0"(b)); /* b twice-set: keeps the (s16)b sign extension */
            if (sum != 0) {
                r = r + sum < 0x100 ? r + sum : 0xFF;
                g = g + sumG < 0x100 ? g + sumG : 0xFF;
                b = b + sumB < 0x100 ? b + sumB : 0xFF;
            }
            r <<= 4;
            g <<= 4;
            b <<= 4;
        } else {
            b = r;
            if (sum >= 31 && sumB < sum) {
                t = r >> 6;
                r = (t < (sum < 0x100 ? sum : 0xFF) ? (sum < 0x100 ? sum : 0xFF) : t) << 4;
                b = 0;
                g = 0;
            } else {
                g = b;
            }
        }
        if (fogOn && fogNear < z) {
            t = far - z;
            r = (s16)r * t / range;
            g = g * t / range;
            gte_SetBackColor(r, g, b * t / range);
        } else {
            gte_SetBackColor(r, g, b);
        }
        anim->flags2 &= 0x7F;
        if (att != NULL) {
            light = att->light;
            if (!run || att->node[0] == NULL) {
                goto next;
            }
            if (((flags & 0x10) || (gCameraArray[3].flags & 1)) && att == gabe) {
                goto next;
            }
            anim->flags2 = (anim->flags2 & 0xF) | (att->flags2 & 0xF0) | 0x80;
            if (att->lightAttr & EGS_ANIM_LIGHT_TRANSLUCENT) {
                attr |= 0x20;
            }
            if (!(flags & 0x10)) {
                gte_SetBackColor(light->r, light->g, light->b);
            }
            fb = att->flags3;
            if (fb & 0x10) {
                bias = -72;
            } else if (fb & 0x20) {
                bias = -24;
            } else {
                v = 24;
                if (att == gabe) {
                    v = 12;
                }
                if (att->side == 1) {
                    bias = v;
                } else if (att->side == -1) {
                    bias = -v;
                }
                if (z < 60 && bias < 0) {
                    bias = 0;
                }
            }
        } else if (anim->side == 1) {
            bias = gabe->side * 12;
        } else {
            bias = -10;
        }
        gOtbl[sortBuffer].org = ot + bias;
        if (mflags & EGS_MASTER_BILLBOARD) {
            BillboardAnimate(anim);
        } else if (!(mflags & EGS_MASTER_ATTACHED)) {
            anim->side = 0;
        } else if (anim->flags & EGS_ANIM_UPDATE_FRAMES) {
            EGSFrameUpdateHierarchy(anim->frame);
        }
        if (mflags & EGS_MASTER_HMD) {
            EGSDisplayAnimateHMD(anim);
            DoSortHMD(model->model.hmd, camera->flags << 16, gOtbl[sortBuffer].org, anim);
        } else {
            if (anim->flags2 & 4) {
                tmd = model->detail.any;
            } else {
                tmd = model->model.any;
            }
            if ((mflags & EGS_MASTER_ATTACHED) && att == NULL && model->detail.any != NULL) {
                t = dTicksNoGp2[0] & 0xF;
                if (t >= 8) {
                    c = 0xFFF - (15 - t) * 250;
                } else {
                    c = 0xFFF - t * 250;
                }
                if (!(flags & 0x10)) {
                    gte_SetBackColor(c, c, c);
                }
                tmd = model->detail.any;
            }
            if (boost) {
                gte_SetBackColor(300, 300, 300);
            }
            if (sniffer) {
                attr |= 0x20;
            }
            EGSDisplaySortGMD(tmd, anim->flags2, gOtbl[sortBuffer].org, attr);
        }
        if (bias != 0) {
            gOtbl[sortBuffer].org = ot;
        }
    next:
        anims = anims->next;
    }
}
#else
INCLUDE_ASM("asm/main/nonmatchings/egsdisp", SortGs);
#endif

/*
 * EGSDisplayTMDSetupGTE / TMDOnScreen / SortGMD are hand-written GTE asm, so no C compiles to them;
 * the C below (NON_MATCHING) says what they do and the INCLUDE_ASM stays the real source.
 * Their asm is unlike cc1 output: trapping add/sub/addi, $t8/$t9 as plain temps, SetupGTE saves
 * s0-s7/fp at 0($sp) (no outgoing arg area) and, being a leaf, no $ra; OnScreen uses no stack;
 * SortGMD saves $ra although it calls nothing, keeps `ot` at 0x60($sp), returns 0 in $v0
 * (declared void here) and fetches the next primitive's vertices while rtpt runs.
 * Arguments come in $a0-$a3 as usual.
 */
#ifdef NON_MATCHING
/* GTE register access in the style of libgte's inline_c.h (cop2 commands as .word, two nops first) */
#define GTE_MTC2(reg, v) __asm__ volatile("mtc2 %0, $" #reg : : "r"(v))
#define GTE_MFC2(reg) ({ s32 _v; __asm__ volatile("mfc2 %0, $" #reg "\n\tnop" : "=r"(_v)); _v; })
#define GTE_CFC2(reg) ({ s32 _v; __asm__ volatile("cfc2 %0, $" #reg "\n\tnop" : "=r"(_v)); _v; })
#define GTE_LWC2(reg, p) __asm__ volatile("lwc2 $" #reg ", 0(%0)" : : "r"(p))
#define GTE_SWC2(reg, p) __asm__ volatile("swc2 $" #reg ", 0(%0)" : : "r"(p) : "memory")
#define GTE_CMD(op) __asm__ volatile("nop\n\tnop\n\t.word " #op)
#define gte_rtps() GTE_CMD(0x4A180001)  /* perspective transform of V0 */
#define gte_rtpt() GTE_CMD(0x4A280030)  /* perspective transform of V0-V2 */
#define gte_nclip() GTE_CMD(0x4B400006) /* MAC0 = winding of SXY0-2 (>= 0: front facing) */
#define gte_ncdt() GTE_CMD(0x4AF80416)  /* light normals V0-V2 with RGBC (depth cue by IR0) */

extern MATRIX GsLIGHTWSMATRIX;
void SetRotMatrix(MATRIX *m);
void SetLightMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);

/* Loads the GTE for drawing a model placed by `frame`: light matrix GsLIGHTWSMATRIX * frame,
 * rotation GsWSMATRIX * frame, translation GsWSMATRIX * frame.t + GsWSMATRIX.t. */
void EGSDisplayTMDSetupGTE(EGSFrame *frame) {
    MATRIX m;
    SVECTOR pos;

    MulMatrix0(&GsLIGHTWSMATRIX, &frame->matrix, &m);
    SetLightMatrix(&m);
    MulMatrix0(&GsWSMATRIX, &frame->matrix, &m);
    /* frame.t goes through the GTE IR registers (lwc2), which keep only its low 16 bits */
    pos.vx = frame->matrix.t[0];
    pos.vy = frame->matrix.t[1];
    pos.vz = frame->matrix.t[2];
    m.t[0] = GsWSMATRIX.t[0] +
             ((GsWSMATRIX.m[0][0] * pos.vx + GsWSMATRIX.m[0][1] * pos.vy + GsWSMATRIX.m[0][2] * pos.vz) >> 12);
    m.t[1] = GsWSMATRIX.t[1] +
             ((GsWSMATRIX.m[1][0] * pos.vx + GsWSMATRIX.m[1][1] * pos.vy + GsWSMATRIX.m[1][2] * pos.vz) >> 12);
    m.t[2] = GsWSMATRIX.t[2] +
             ((GsWSMATRIX.m[2][0] * pos.vx + GsWSMATRIX.m[2][1] * pos.vy + GsWSMATRIX.m[2][2] * pos.vz) >> 12);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* Visibility test of the model origin with the matrices EGSDisplayTMDSetupGTE loaded: 0 if it is
 * behind the camera, deeper than maxDepth or at least halfWidth off the screen centre in x;
 * otherwise its depth * 3 / 4 (> 0). */
s32 EGSDisplayTMDOnScreen(s32 maxDepth, s32 halfWidth) {
    s32 z;
    s32 sx;

    GTE_MTC2(0, 0); /* V0 = (0, 0, 0) */
    GTE_MTC2(1, 0);
    gte_rtps();
    z = GTE_MFC2(19); /* SZ3 */
    if (z <= 0 || z - maxDepth > 0) {
        return 0;
    }
    sx = (s16)GTE_MFC2(14); /* SXY2 */
    if (sx < 0) {
        sx = -sx;
    }
    if (sx - halfWidth >= 0) {
        return 0;
    }
    return (u32)(z + z + z) >> 2;
}
#else
INCLUDE_ASM("asm/main/nonmatchings/egsdisp", EGSDisplayTMDSetupGTE);

INCLUDE_ASM("asm/main/nonmatchings/egsdisp", EGSDisplayTMDOnScreen);
#endif

#ifdef NON_MATCHING
/* One triangle of a GMD model (see EGSDisplaySortGMD). */
typedef struct GMDPrim {
    /* 0x00 */ u32 tex0; /* uv0 (bits 0-15), tpage (16-23), CLUT row - 480 (24-30), 31: semi-transparent */
    /* 0x04 */ u32 tex1; /* uv1 (0-15), uv2 (16-31) */
    /* 0x08 */ u32 verts; /* vertex indices (0-7, 8-15, 16-23), lighting type (24-30); bit 31 of
                           * the first primitive: the model has packed vertices */
    /* 0x0C */ u32 normals; /* normal indices (0-7, 8-15, 16-23) */
} GMDPrim;

/* GMD model header, the fields EGSDisplaySortGMD reads. */
typedef struct GMDHeader {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ u16 nPrims;
    /* 0x06 */ u16 vertOffset; /* vertex table, from the header */
    /* 0x08 */ u16 normalOffset; /* normal table, from the header */
    /* 0x0A */ u8 unk0A[0xE];
    /* 0x18 */ GMDPrim prims[1];
} GMDHeader;

/* The packet it builds: a libgpu POLY_GT3. */
typedef struct GMDPoly {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 rgb0; /* code 0x34 (0x36 semi-transparent) in the top byte */
    /* 0x08 */ u32 xy0;
    /* 0x0C */ u32 uv0Clut;
    /* 0x10 */ u32 rgb1;
    /* 0x14 */ u32 xy1;
    /* 0x18 */ u32 uv1Tpage;
    /* 0x1C */ u32 rgb2;
    /* 0x20 */ u32 xy2;
    /* 0x24 */ u32 uv2;
} GMDPoly; /* size 0x28 */

/* Scratchpad words the original keeps its loop limits in. */
#define GMD_PACKET_LIMIT (*(u8 **)0x1F800010)
#define GMD_OT_START (*(u32 **)0x1F800014)

#define GMD_INDEX(w, n) (((w) >> ((n) * 8)) & 0xFF)

/* Packed vertex word: x bits 0-9, y 10-19, z 20-31 (all signed) -> GTE VXY / VZ registers rxy, rz. */
#define GMD_LOAD_PACKED_VERTEX(rxy, rz, w)                                                           \
    do {                                                                                         \
        GTE_MTC2(rxy, (((s32)((w) << 22) >> 22) & 0xFFFF) | (((s32)((w) << 12) >> 22) << 16)); \
        GTE_MTC2(rz, (s32)(w) >> 20);                                                     \
    } while (0)

/* Normal word: x = (s8)bits 0-7 << 6, y = (s8)bits 8-15 << 6, z = bits 10-23 as a signed value
 * (so its low six bits are y's top six, as the original decodes it) -> GTE VXY / VZ registers rxy, rz. */
#define GMD_LOAD_NORMAL(rxy, rz, w)                                                    \
    do {                                                                           \
        GTE_MTC2(rxy, ((((s8)(w)) << 6) & 0xFFFF) | (((s8)((w) >> 8)) << 22));   \
        GTE_MTC2(rz, (s32)((w) << 8) >> 18);                                \
    } while (0)

/*
 * Sorts a GMD model (a compact TMD-like list of textured triangles) into `ot` as gouraud textured
 * POLY_GT3s, with the GTE matrices of EGSDisplayTMDSetupGTE. The lighting type of a triangle
 * (verts bits 24-30) decides: 0 = unlit (dropped unless flags & 0x10), 1 = lit but dropped when
 * flags & 0x80, others lit. attr < 0 draws every triangle unlit, attr & 0x20 makes them all
 * semi-transparent. Lit triangles go through ncdt from their vertex normals, the GTE back colour
 * (set by the caller with gte_SetBackColor) acting as ambient; the base colour is white, or green
 * when the back colour's red is 0. Unlit triangles get the base colour itself. The CLUT is at
 * (768, 480 + row); texture pages left of x page 6 are moved 6 pages right. Back faces are culled;
 * the OT entry is the average depth / 4, clamped to gOTStart. Stops with gPacketAreaFull = 1 when
 * the packet area runs out.
 */
void EGSDisplaySortGMD(void *tmd, u8 flags, u32 *ot, s8 attr) {
    GMDHeader *gmd = tmd;
    GMDPrim *prim = gmd->prims;
    u8 *verts = (u8 *)gmd + gmd->vertOffset;
    u8 *normals = (u8 *)gmd + gmd->normalOffset;
    GMDPoly *pkt = (GMDPoly *)GsOUT_PACKET_P;
    s32 count = gmd->nPrims;
    s32 shift; /* log2 of the vertex/normal stride: 3 = SVECTOR, 2 = packed word */
    s32 type;
    s32 unlit;
    u32 color;
    u32 z;
    u32 w;
    u32 tpage;
    u32 *slot;

    GMD_PACKET_LIMIT = gPacketAreaEnd - 0x1E;
    GMD_OT_START = gOTStart;
    shift = ((s32)prim->verts < 0) ? 2 : 3;
    do {
        if (shift == 3) {
            GTE_LWC2(0, verts + (GMD_INDEX(prim->verts, 0) << 3));
            GTE_LWC2(1, verts + (GMD_INDEX(prim->verts, 0) << 3) + 4);
            GTE_LWC2(2, verts + (GMD_INDEX(prim->verts, 1) << 3));
            GTE_LWC2(3, verts + (GMD_INDEX(prim->verts, 1) << 3) + 4);
            GTE_LWC2(4, verts + (GMD_INDEX(prim->verts, 2) << 3));
            GTE_LWC2(5, verts + (GMD_INDEX(prim->verts, 2) << 3) + 4);
        } else {
            w = *(u32 *)(verts + (GMD_INDEX(prim->verts, 0) << 2));
            GMD_LOAD_PACKED_VERTEX(0, 1, w);
            w = *(u32 *)(verts + (GMD_INDEX(prim->verts, 1) << 2));
            GMD_LOAD_PACKED_VERTEX(2, 3, w);
            w = *(u32 *)(verts + (GMD_INDEX(prim->verts, 2) << 2));
            GMD_LOAD_PACKED_VERTEX(4, 5, w);
        }
        gte_rtpt();
        unlit = attr < 0;
        color = (GTE_CFC2(13) != 0) ? 0x34FFFFFF : 0x3400FF00; /* RBK */
        z = (GTE_MFC2(16) + GTE_MFC2(17) + GTE_MFC2(18)) >> 2; /* SZ1 + SZ2 + SZ3 */
        gte_nclip();
        type = (prim->verts >> 24) & 0x7F;
        if (type == 1 && (flags & 0x80)) {
            goto next;
        }
        if (type == 0) {
            if (!(flags & 0x10)) {
                goto next;
            }
            unlit = 1;
        }
        if (GTE_MFC2(24) < 0) { /* MAC0: back facing */
            goto next;
        }
        GTE_SWC2(13, &pkt->xy1);
        GTE_SWC2(14, &pkt->xy2);
        GTE_SWC2(12, &pkt->xy0);
        if ((attr & 0x20) || (s32)prim->tex0 < 0) {
            color |= 0x02000000;
        }
        if (unlit) {
            GTE_MTC2(20, color); /* RGB0-2 */
            GTE_MTC2(21, color);
            GTE_MTC2(22, color);
        } else {
            w = *(u32 *)(normals + (GMD_INDEX(prim->normals, 0) << shift));
            GMD_LOAD_NORMAL(0, 1, w);
            w = *(u32 *)(normals + (GMD_INDEX(prim->normals, 1) << shift));
            GMD_LOAD_NORMAL(2, 3, w);
            w = *(u32 *)(normals + (GMD_INDEX(prim->normals, 2) << shift));
            GMD_LOAD_NORMAL(4, 5, w);
            GTE_MTC2(6, color); /* RGBC */
            GTE_MTC2(8, 0);     /* IR0: no depth cueing */
            gte_ncdt();
        }
        pkt->uv0Clut = (prim->tex0 & 0xFFFF) | ((((prim->tex0 >> 24) & 0x7F) + 480) << 22) | (0x30 << 16);
        tpage = (prim->tex1 & 0xFFFF) | (prim->tex0 & 0xFF0000);
        if ((s32)((tpage >> 16) & 0xF) - 6 < 0) {
            tpage += 6 << 16;
        }
        pkt->uv1Tpage = tpage;
        pkt->uv2 = prim->tex1 >> 16;
        slot = (u32 *)((u8 *)ot + (z & 0xFFFC));
        if (slot < GMD_OT_START) {
            slot = GMD_OT_START;
        }
        pkt->tag = *slot;
        ((u8 *)&pkt->tag)[3] = 9; /* length in words */
        *slot = (u32)pkt;
        ((u8 *)slot)[3] = 0;
        GTE_SWC2(20, &pkt->rgb0);
        GTE_SWC2(21, &pkt->rgb1);
        GTE_SWC2(22, &pkt->rgb2);
        pkt++;
        if (GMD_PACKET_LIMIT < (u8 *)pkt) {
            gPacketAreaFull = 1;
            break;
        }
    next:
        prim++;
    } while (--count > 0);
    GsOUT_PACKET_P = (u8 *)pkt;
}
#else
INCLUDE_ASM("asm/main/nonmatchings/egsdisp", EGSDisplaySortGMD);
#endif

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
