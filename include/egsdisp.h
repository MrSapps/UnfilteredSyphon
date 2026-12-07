#ifndef EGSDISP_H
#define EGSDISP_H

#include "common.h"
#include "egsmath.h"
#include "egsmisc.h"
#include "egsframe.h"
#include "egsanim.h"

struct EGSHMDModel;
struct EGSSprite;
struct EGSTexture;

/* Display camera (gCameraArray, 0xF4 bytes). */
typedef struct EGSCamera {
    /* 0x00 */ struct EGSFrame *frame;
    /* 0x04 */ u16 projection;
    /* 0x06 */ u16 flags; /* EGS_CAMERA_* */
    /* 0x08 */ u8 priority;
    /* 0x09 */ u8 index;
    /* 0x0A */ u8 otShift;
    /* 0x0B */ u8 pad0B;
    /* 0x0C */ void *region;
    /* 0x10 */ u8 bgColor[3];
    /* 0x13 */ u8 pad13;
    /* 0x14 */ s32 id;
    /* 0x18 */ GsCOORDINATE2 coord;
    /* 0x68 */ MATRIX view;
    /* 0x88 */ GsCOORDINATE2 *viewCoord;
    /* 0x8C */ EGSListNode *anims;
    /* 0x90 */ EGSListNode *sprites;
    /* 0x94 */ EGSListNode *glines;
    /* 0x98 */ EGSListNode *polys;
    /* 0x9C */ EGSAnim *refAnim; /* the player: lights and sorts are relative to it */
    /* 0xA0 */ u16 polysSorted;
    /* 0xA2 */ u16 sectorsSorted; /* terrain sector models sorted this frame (SortEMDs) */
    /* 0xA4 */ u8 unusedA4[0x3C]; /* never accessed by the C or the asm */
    /* 0xE0 */ u8 ambient[3];
    /* 0xE3 */ u8 padE3;
    /* 0xE4 */ s16 fogNear;
    /* 0xE6 */ u8 padE6[2];
    /* 0xE8 */ s32 fogFar;
    /* 0xEC */ u8 fogColor[3];
    /* 0xEF */ u8 padEF;
    /* 0xF0 */ u8 fogOn;
    /* 0xF1 */ u8 padF1[3];
} EGSCamera; /* size 0xF4 */

/* EGSCamera.flags */
#define EGS_CAMERA_DISPLAYED 1
#define EGS_CAMERA_MOVIE 2
#define EGS_CAMERA_TEXT_OVER_MOVIE 4
#define EGS_CAMERA_GAME 8
#define EGS_CAMERA_INFRARED 0x10 /* infrared/sniffer goggles view */

/* Point light source (0x2C bytes; gPointSourceArray holds per-frame copies). */
typedef struct EGSPointSource {
    /* 0x00 */ EGSListNode *node;
    /* 0x04 */ EGSFrame *frame;
    /* 0x08 */ EGSAnim *anim; /* lit anim (per-frame copies) */
    /* 0x0C */ s32 color;
    /* 0x10 */ s16 pos[3];
    /* 0x16 */ s16 radius;
    /* 0x18 */ s32 count; /* terrain light accumulated at pos: samples */
    /* 0x1C */ s32 sum[3]; /* and their r, g, b sums */
    /* 0x28 */ EGSAnim *anim2; /* anim whose light colour is set from the sums */
} EGSPointSource; /* size 0x2C */

/* Flashlight (cone light, 0x40 bytes, EGSDisplayRegisterFlashlight). */
typedef struct EGSFlashlight {
    /* 0x00 */ EGSListNode *node;
    /* 0x04 */ s32 headFlag; /* bit 0: mounted on the head (follows gFlashlightFrame) */
    /* 0x08 */ EGSFrame *frame;
    /* 0x0C */ s32 range;
    /* 0x10 */ s32 width;
    /* 0x14 */ s32 shift;
    /* 0x18 */ s32 unused18; /* zeroed on create (0x28 for the chopper/subway searchlights), never read */
    /* 0x1C */ s32 color; /* 0x00BBGGRR, 0xFF: wide beam */
    /* 0x20 */ MATRIX ws; /* world-screen matrix seen from the light */
} EGSFlashlight; /* size 0x40 */

/* Display primitive (EGSDisplayBuildPoly*, EGSDisplayAddPoly): list node and OT depth, then
 * the GPU packet that is copied to the packet area. */
typedef struct EGSPrim {
    /* 0x00 */ EGSListNode *node; /* in EGSCamera.polys, NULL while not displayed */
    /* 0x04 */ u32 pri;  /* OT depth */
    /* 0x08 */ u32 tag;  /* GPU packet: length in words << 24 */
    /* 0x0C */ u32 code; /* code << 24 | bgr */
    /* 0x10 */ u32 data[1];
} EGSPrim;

/* A screen vertex in a GPU packet: written as one word (y << 16 | x) or as its s16 halves */
typedef union EGSPrimXY {
    u32 packed; /* y << 16 | x */
    DVECTOR pt;
} EGSPrimXY;

/* Flat line primitive (EGSDisplayBuildLineF) */
typedef struct EGSLineF {
    /* 0x00 */ EGSListNode *node; /* in EGSCamera.polys, NULL while not displayed */
    /* 0x04 */ u32 pri;   /* OT depth */
    /* 0x08 */ u32 tag;   /* 3 << 24 */
    /* 0x0C */ u32 color; /* 0x40 << 24 | bgr */
    /* 0x10 */ EGSPrimXY xy0;
    /* 0x14 */ EGSPrimXY xy1;
} EGSLineF;

/* Gouraud line (particle shots, built in Particle.prim) */
typedef struct EGSLineG2 {
    /* 0x00 */ EGSListNode *node;
    /* 0x04 */ u32 pri; /* OT depth */
    /* 0x08 */ u32 tag; /* 4 << 24 */
    /* 0x0C */ u32 c0;  /* 0x50 << 24 | bgr */
    /* 0x10 */ u32 xy0; /* y << 16 | x */
    /* 0x14 */ u32 c1;
    /* 0x18 */ u32 xy1;
} EGSLineG2;

/* A vertex's texture coordinates in a textured GPU packet: u, v and the clut (vertex 0),
 * the tpage (vertex 1) or padding */
typedef struct EGSTexCoord {
    /* 0x00 */ u8 u, v;
    /* 0x02 */ u16 attr;
} EGSTexCoord;

/* Textured triangle (EGSDisplayBuildPoly3FT): POLY_FT3 behind the prim header */
typedef struct EGSPolyFT3 {
    /* 0x00 */ EGSListNode *node; /* in EGSCamera.polys, NULL while not displayed */
    /* 0x04 */ u32 pri;  /* OT depth */
    /* 0x08 */ u32 tag;  /* 7 << 24 */
    /* 0x0C */ u32 code; /* 0x24 << 24 | bgr */
    /* 0x10 */ u32 xy0;  /* y << 16 | x */
    /* 0x14 */ EGSTexCoord uv0; /* attr: clut */
    /* 0x18 */ u32 xy1;
    /* 0x1C */ EGSTexCoord uv1; /* attr: tpage */
    /* 0x20 */ u32 xy2;
    /* 0x24 */ EGSTexCoord uv2;
} EGSPolyFT3; /* size 0x28 */

/* Flat triangle (EGSDisplayBuildPoly3F) */
typedef struct EGSPolyF3 {
    /* 0x00 */ EGSListNode *node; /* in EGSCamera.polys, NULL while not displayed */
    /* 0x04 */ u32 pri;   /* OT depth */
    /* 0x08 */ u32 tag;   /* 4 << 24 */
    /* 0x0C */ u32 color; /* 0x20 << 24 | bgr */
    /* 0x10 */ u32 xy0;   /* y << 16 | x */
    /* 0x14 */ u32 xy1;
    /* 0x18 */ u32 xy2;
} EGSPolyF3;

/* Gouraud triangle (EGSDisplayBuildPoly3G) */
typedef struct EGSPolyG3 {
    /* 0x00 */ EGSListNode *node; /* in EGSCamera.polys, NULL while not displayed */
    /* 0x04 */ u32 pri; /* OT depth */
    /* 0x08 */ u32 tag; /* 6 << 24 */
    /* 0x0C */ u32 c0;  /* 0x30 << 24 | bgr */
    /* 0x10 */ u32 xy0; /* y << 16 | x */
    /* 0x14 */ u32 c1;
    /* 0x18 */ u32 xy1;
    /* 0x1C */ u32 c2;
    /* 0x20 */ u32 xy2;
} EGSPolyG3;

/* Flat quad (EGSDisplayBuildPoly4F) */
typedef struct EGSPolyF4 {
    /* 0x00 */ EGSListNode *node; /* in EGSCamera.polys, NULL while not displayed */
    /* 0x04 */ u32 pri;   /* OT depth */
    /* 0x08 */ u32 tag;   /* 5 << 24 */
    /* 0x0C */ u32 color; /* 0x28 << 24 | bgr */
    /* 0x10 */ EGSPrimXY xy[4];
    /* 0x20 */ u32 abr;   /* semi-transparency rate, 4: opaque */
} EGSPolyF4;

/* Gouraud quad (EGSDisplayBuildPoly4G) */
typedef struct EGSPolyG4 {
    /* 0x00 */ EGSListNode *node; /* in EGSCamera.polys, NULL while not displayed */
    /* 0x04 */ u32 pri; /* OT depth */
    /* 0x08 */ u32 tag; /* 8 << 24 */
    /* 0x0C */ u32 c0;  /* 0x38 << 24 | bgr */
    /* 0x10 */ u32 xy0; /* y << 16 | x */
    /* 0x14 */ u32 c1;
    /* 0x18 */ u32 xy1;
    /* 0x1C */ u32 c2;
    /* 0x20 */ u32 xy2;
    /* 0x24 */ u32 c3;
    /* 0x28 */ u32 xy3;
    /* 0x2C */ u32 abr; /* semi-transparency rate, 4: opaque */
} EGSPolyG4;

/* Textured quad (EGSDisplayBuildPoly4FT): POLY_FT4 behind the prim header */
typedef struct EGSPolyFT4 {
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
} EGSPolyFT4;

/* Gouraud textured quad (EGSDisplayBuildPoly4GT): POLY_GT4 behind the prim header */
typedef struct EGSPolyGT4 {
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
} EGSPolyGT4;

/* Texture animation: copies frames of a strip to a VRAM rectangle (0x18 bytes). */
typedef struct EGSTexAnim {
    /* 0x00 */ EGSListNode *node; /* in gTextureAnimationList */
    /* 0x04 */ u8 numFrames;
    /* 0x05 */ u8 delay; /* in dTicks, 0: stopped */
    /* 0x06 */ u16 frame;
    /* 0x08 */ u8 w; /* VRAM rectangle size */
    /* 0x09 */ u8 h;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ s32 lastTick;
    /* 0x10 */ DVECTOR *dest; /* VRAM x, y the frames are copied to */
    /* 0x14 */ DVECTOR *frames; /* VRAM x, y of each frame */
} EGSTexAnim; /* size 0x18 */

/* Billboard texture animation (EGSAnim.data.billboard, 0xC bytes). */
typedef struct BillboardAnim {
    /* 0x00 */ u8 numFrames;
    /* 0x01 */ u8 delay;
    /* 0x02 */ u16 frame;
    /* 0x04 */ s32 lastTick;
    /* 0x08 */ s16 *frames; /* u, v pairs */
} BillboardAnim;

/* Fog scrim mesh (gFogInfo, EGSDisplayRegisterFogScrim): drawn by EGSDisplaySortFog as
 * Gouraud quads. */
typedef struct EGSFogInfo {
    /* 0x00 */ SVECTOR *verts;
    /* 0x04 */ CVECTOR *colors; /* per vertex; cd is the GPU code 0x3A (POLY_G4) */
    /* 0x08 */ u8 (*quads)[4];  /* 4 vertex indices per quad */
    /* 0x0C */ s16 quadCount;
    /* 0x0E */ s16 vertCount;
    /* 0x10 */ s32 abr; /* semi-transparency mode of the scrim tile, 4: no scrim tile */
    /* 0x14 */ u8 r, g, b; /* scrim tile colour */
} EGSFogInfo;

/* Terrain sector model data (EGSMasterAnim.model.sector): header of its first streamed part. */
typedef struct EGSSectorModel {
    /* 0x00 */ u8 bank; /* VRAM bank in the high nibble */
    /* 0x01 */ u8 unused01;
    /* 0x02 */ s16 id; /* sector, -1/0xF0: none */
    /* 0x04 */ void *subsectors[32]; /* -1 terminated (EGSDisplaySortSector,
                                     EGSDisplayGetSectorBox, EGSDisplayLOSSectorPolys) */
    /* 0x84 */ s32 *rotBoxes; /* count, then the rotated collision boxes */
    /* 0x88 */ u32 pages; /* texture pages used, bit per page of the bank */
} EGSSectorModel;

/* Hierarchical (HMD bone) animation (gHAnimationArray, 0xAC bytes). The keyframe stream
 * at cur starts with an 0xFn marker byte and a frame code (0xFC = end, 1 = translation
 * included), then a big-endian 16-bit bone mask, then per masked bone a delta-packed
 * rotation. */
typedef struct HAnimation {
    /* 0x00 */ EGSListNode *node; /* in EGSAnim.haList, NULL when free */
    /* 0x04 */ s16 id; /* animation index, -1 when free */
    /* 0x06 */ s16 speed;
    /* 0x08 */ union {
        u32 all; /* HA_* */
        u8 steps; /* blend steps left */
    } flags;
    /* 0x0C */ u8 *data; /* keyframe stream */
    /* 0x10 */ u8 *cur;
    /* 0x14 */ s32 frame; /* frame code at cur */
    /* 0x18 */ s32 unused18; /* -1 on start, never read */
    /* 0x1C */ void (*callback)(EGSAnim *anim, s32 event, s32 arg);
    /* 0x20 */ s32 callbackFlags; /* HA_CB_FRAME | frame code, HA_CB_LOOP, < 0: on stop */
    /* 0x24 */ s32 callbackArg;
    /* 0x28 */ s32 type; /* starting one stops the running ones of the same type (0: all) */
    /* 0x2C */ s32 loops;
    /* 0x30 */ s32 unused30; /* 0 on start, never read */
    /* 0x34 */ SVECTOR saved[15]; /* blend target rotation per bone */
} HAnimation; /* size 0xAC */

#define HANIM_MAX 14

/* HAnimation.flags */
#define HA_LOOP 0x10000000
#define HA_BLEND 0x20000000
#define HA_ACTIVE 0x40000000

/* HAnimation.callbackFlags */
#define HA_CB_FRAME 0x04000000 /* call on the frame in the low byte */
#define HA_CB_LOOP 0x10000000  /* call on each loop */
#define HA_CB_STOP 0x80000000  /* call on stop (also the event passed) */

#define EGS_FACE_POOL_SIZE 150

/* Damage decal (gDamagePolys, 0x38 bytes). */
typedef struct EGSDamagePoly {
    /* 0x00 */ SVECTOR v[4];
    /* 0x20 */ s32 active;
    /* 0x24 */ void *owner;
    /* 0x28 */ u32 uv[4]; /* uv0+clut, uv1+tpage, uv2, uv3 */
} EGSDamagePoly; /* size 0x38 */

#define DAMAGE_MAX 60

/* Interrupt-queue entry (gDisplayInterruptArray). */
typedef struct DisplayInterrupt {
    /* 0x00 */ void (*func)();
    /* 0x04 */ s32 delay; /* in vsyncs */
    /* 0x08 */ s32 arg;
} DisplayInterrupt;

#define DISPLAY_IRQ_MAX 12

/* Defined in egsdisp.c */
extern EGSCamera gCameraArray[]; /* by EGSCamera.id */
extern EGSPointSource gPointSourceArray[]; /* this frame's point sources: 0 the player, 1 the camera */
extern s32 gColorCollisionFaces;
extern s16 gCurrentDrawBuffer;
extern char gErrorString[];
extern s32 gFogFlag;
extern u16 gCurrentCamera; /* index into gCameraArray */
extern s32 gFogEnd;
extern s32 gFlashEffect;
extern EGSListNode *gFlashlightList;
extern s32 gPacketAreaMallocSize;
extern s32 gPointSourceCount;
extern s32 gTerrainFog;
extern s32 gGameTick;
extern s32 dTicks;
/* flashlight beams collected for this frame's sort */
typedef struct FLEntry {
    /* 0x00 */ s32 x, y, z;
    /* 0x0C */ u32 angle; /* bit 31: wide beam */
} FLEntry;
extern FLEntry gFLArray[];
extern s32 gFLCount;
extern u8 gRunFlag;
extern GsOT gOtbl[]; /* two OTs (draw buffers) per camera */
extern u8 *gPacketAreaEnd;
extern s32 gPacketAreaFull;
extern u8 *GsOUT_PACKET_P; /* libgs: next free packet */

/* Defined in egssortgs.c */
extern void *gOTStart;
void BillboardAnimate(EGSAnim *anim);
s32 FuzzyXZDistancePoint2Point(VECTOR *a, VECTOR *b);
void SortGs(EGSCamera *camera, EGSListNode *anims, s32 sortBuffer);

/* Defined in egstmdgte.s */
void EGSDisplayTMDSetupGTE(EGSFrame *frame);
s32 EGSDisplayTMDOnScreen(s32 maxDepth, s32 halfWidth);
void EGSDisplaySortGMD(void *tmd, u8 flags, u32 *ot, s8 attr);
s32 EGSDisplayCameraMalloc(EGSCamera *camera, s32 packets);
void EGSDisplayNoSort(void);
void EGSDisplayRegisterFogScrim(EGSFogInfo *info);
void EGSDisplaySetAlternateViewpoint(MATRIX *m);
void EGSDisplaySetCollideXZ(s32 xz, s32 fineXZ);
void EGSDisplaySetFlashTime(s32 effect);
void EGSAnimGunFlash(EGSAnim *anim, s32 time);
void EGSAnimGunFlash2(EGSAnim *anim, s32 time, u32 color);
void EGSAnimHMDLink(EGSAnim *anim, void *model, void *anims, s32 copies);
void EGSAnimSetReferenceAnim(void *anim);
s32 EGSCameraSetProjectionAngle(EGSCamera *camera, s32 angle);
s32 EGSDisplayAddAnim(EGSCamera *camera, EGSAnim *anim);
s32 EGSDisplayAddMovie(EGSCamera *camera, s32 mode); /* mode unused (SysPlayMovieCB passes 1) */
s32 EGSDisplayAddPoly(EGSCamera *camera, EGSPrim *poly);
s32 EGSDisplayAddSprite(EGSCamera *camera, struct EGSSprite *sprite);
void EGSDisplayBuildLineF(EGSLineF *p, u32 color, u32 v0, u32 v1);
void EGSDisplayBuildLineG(EGSPrim *p, u32 c0, u32 v0, u32 v1, u32 c1);
void EGSDisplayBuildPoly3F(EGSPrim *p, u32 color, u32 v0, u32 v1, u32 v2);
void EGSDisplayBuildPoly3FT(EGSPrim *p, u32 color, u32 v0, u32 uv0, u32 v1, u32 uv1, u32 v2, u32 uv2);
void EGSDisplayBuildPoly3G(EGSPrim *p, u32 c0, u32 v0, u32 v1, u32 v2, u32 c1, u32 c2);
void EGSDisplayBuildPoly4F(EGSPrim *p, u32 color, u32 v0, u32 v1, u32 v2, u32 v3);
void EGSDisplayBuildPoly4FT(EGSPolyFT4 *p, u32 xy0, u32 xy1, u32 xy2, u32 xy3, u32 color, struct EGSTexture *tex, s32 abr);
void EGSDisplayTransformWorldToScreen(VECTOR *world, VECTOR *screen); /* egsgte.s: screen x, y and z of a world point */
void EGSDisplayBuildPoly4G(EGSPrim *p, u32 c0, u32 v0, u32 v1, u32 v2, u32 v3, u32 c1, u32 c2, u32 c3);
s32 EGSDisplayDeleteAnim(EGSCamera *camera, EGSAnim *anim);
s32 EGSDisplayDeleteMovie(EGSCamera *camera);
s32 EGSDisplayDeletePoly(EGSCamera *camera, EGSPrim *poly);
s32 EGSDisplayDeleteSprite(EGSCamera *camera, struct EGSSprite *sprite);
s32 EGSDisplayDraw(void);
s32 EGSDisplayFade(s32 dir, u32 speed, void (*done)());
void EGSDisplayFadeFull(void);
void EGSDisplayFadeOff(void);
s32 EGSDisplayFindSectorWithLight(EGSAnim *anim, s32 light);
void EGSDisplayFlashlightFrame(EGSFlashlight *fl, void *frame, u8 headFlag);
void EGSDisplayFlashlightInit(EGSFlashlight *fl);
s32 EGSDisplayFlashlightOff(EGSFlashlight *fl);
s32 EGSDisplayFlashlightOn(EGSFlashlight *fl);
void EGSDisplayFlashlightParams(EGSFlashlight *fl, s32 range, s32 width, s32 shift);
s32 EGSDisplayFlush(void);
s32 EGSDisplayFogOn(EGSCamera *camera);
void EGSDisplayFromLetterbox(void (*done)());
u32 EGSDisplayGetFuzzyFoggedOutDistance(void);
HAnimation *EGSDisplayGetHA(EGSAnim *anim, s32 id);
HAnimation *EGSDisplayGetHAWithType(EGSAnim *anim, s32 type);
void EGSDisplayGetLoad(u16 *c, u16 *g, u16 *p, char **err);
EGSAnim *EGSDisplayGetPointSector(s32 *point);
void EGSDisplayGetSectorRotBoxList(EGSAnim *anim, s32 *count, void **boxes);
s32 *EGSDisplayHAGetHipMotionArray(HAnimation *ha);
s32 EGSDisplayHASetCurrentFrame(EGSAnim *anim, s32 id, s32 frame);
HAnimation *EGSDisplayHAStart3(EGSAnim *anim, s32 animId, s32 loop, s32 type, s32 speed);
void EGSDisplayHAStartUnique(EGSAnim *anim, s32 animId, u8 flags);
s32 EGSDisplayHAStop(EGSAnim *anim, s32 id);
void EGSDisplayHMDCache(EGSAnim *anim, s32 add);
s32 EGSDisplayInit(void);
EGSTexAnim *EGSDisplayInitTextureAnimation(DVECTOR *dest, DVECTOR *frames, s32 numFrames, s32 delay, s32 frame);
s32 EGSDisplayMalloc(u32 size);
s32 EGSDisplayMovieMalloc(u8 *buf, s32 size);
void EGSDisplayPacketAreaFree(void);
u32 *EGSDisplayPacketAreaMalloc(s32 size);
void EGSDisplayPointSourceFrame(EGSPointSource *ps, void *frame);
void EGSDisplayPointSourceInit(EGSPointSource *ps);
s32 EGSDisplayPointSourceOff(EGSPointSource *ps);
void EGSDisplayPointSourceParams(EGSPointSource *ps, s32 radius, s32 color);
s32 EGSDisplayPointSourceOn(EGSPointSource *ps);
s32 EGSDisplayProjectionAngleToDistance(s32 angle, s32 *dist);
void EGSDisplayQueueInterrupt(void (*func)(), s32 delay, s32 arg);
void EGSDisplayRegisterDamage(VECTOR *pos, VECTOR *dir, VECTOR *normal, struct EGSTexture *tex, s32 owner);
void EGSDisplayRegisterFootprint(EGSFrame *frame, s32 kind, void *owner);
void EGSDisplayRegisterHMD(struct EGSHMDModel *hmd);
s32 EGSDisplayRegisterHMDDamage(EGSAnim *anim, s32 bone, VECTOR *in, VECTOR *out, u8 byVertex);
void EGSDisplayRegisterSectorFaceCollisionArray(void *array);
void EGSDisplayReinitCameras(void);
void EGSDisplayRemoveDamage(void *owner);
void EGSDisplayResetOTs(void);
s32 EGSDisplaySetFogColor(EGSCamera *camera, u8 *rgb);
void EGSDisplaySetTerrainFog(s16 start, s32 shift);
void EGSDisplaySetupTransformLocalToScreen(EGSCamera *camera, MATRIX *m);
void EGSDisplaySetupTransformWorldToScreen(EGSCamera *camera);
s32 EGSDisplaySort(u8 run, s32 tick);
s32 EGSDisplayStartTextureAnimation(EGSTexAnim *ta);
void EGSDisplayStopLevel(void);
s32 EGSDisplayStopTextureAnimation(EGSTexAnim *ta);
void EGSDisplayTextOverMovies(u8 on);
void EGSDisplayToLetterbox(void (*done)());
s32 EGSDisplayTransformWorldPointToScreen(VECTOR *point, EGSCamera *camera, VECTOR *out);
extern void *gInitHeap;

/* Psy-Q libgs/libgte/libgpu calls of the display code (not in psyq.h) */
extern MATRIX GsWSMATRIX;      /* world to screen */
extern MATRIX GsLIGHTWSMATRIX; /* flat light directions, world space */
void SetRotMatrix(MATRIX *m);
void SetLightMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
void GsSetFlatLight(s32 id, VECTOR *light);
void GsSetWorkBase(void *base);
void GsSetLightMode(s32 mode);
void GsSetFogParam(void *fog);
void GsClearOt(u16 offset, u16 point, GsOT *ot);
void GsSortOt(GsOT *src, GsOT *dst);
void GsDrawOt(GsOT *ot);
void GsSwapDispBuff(void);
void GsSortClear(u8 r, u8 g, u8 b, GsOT *ot);
s32 GetVideoMode(void);
void SetDispMask(s32 mask);

/* Defined in egshmdgte.s */
u32 EGSDisplayFindAnimBoneVertexNearAndFacing(EGSAnim *anim, s32 bone, VECTOR *in, VECTOR *out);
u32 EGSDisplayFindHMDBoneNormalFacing(struct EGSHMDModel *hmd, s32 bone, VECTOR *in, EGSAnim *anim);

/* Defined in egssort.c */
extern u8 gGabeInCamera;
void SortDamage(s32 sortBuffer);
void EGSDisplaySubdividePolys(s32 sortBuffer);
void SortEMDs(EGSCamera *camera, EGSListNode *anims, s32 sortBuffer);

/* Defined in egsemda.s */
void EGSDisplayLOSSectorPolys(s32 sector, u8 steep, u8 arg2);
void EGSDisplaySortFog(struct EGSFogInfo *info, u32 *ot);

/* Defined in egsgte.s */
void EGSDisplaySetupGTE(MATRIX *m); /* rotation/translation registers from m (an EGSFrame's matrix) */
s32 EGSFastCalculateZ(s32 x, s32 y, s32 z); /* view depth of a point */
u16 *EGSDisplayGetSectorLightArray(s32 sector); /* NULL if the sector has no lights */
void EGSDisplayKillAnimatedLight(s32 sector, s32 id);
void EGSDisplaySectorLight(s32 sector, s32 id, u8 on);

s32 EGSDisplayClear();
void iEGSDisplayFromLetterbox(void (*done)());
void iEGSDisplayToLetterbox(void (*done)());
void EGSFaceListInit(CollisionFaceNode *faces, s16 count);
void EGSHAnimationInit(void);
void EndFlash(EGSAnim *anim);
void EGSDisplayCheckInterruptQueue(u8 vsync);
void EGSDisplayRunTextureAnimations(void);
void DCallback(void);
void EGSDisplaySortFade(GsOT *ot);
void EGSDisplaySortFogScrim(GsOT *ot);
s32 iEGSDisplaySort(EGSCamera *camera, u8 sortHMDs, s32 tick);
void InitPointSources(void *anim);
void FinalizePointSources(void);
s32 EGSFrameLinkParent(EGSFrame *frame, EGSFrame *parent);
void EGSFastInitFaceList(void);
void a_prim(u32 *ot, void *prim);
HAnimation *FindFreeHAnimation(void);
void EGSDisplayFlushCamera(EGSCamera *camera);
void InitGabeDamage(void);
void InitDamagePolys(void);
s32 EGSCameraCreate(EGSFrame *parent, VECTOR *pos, u16 dist, void *region, u16 priority, u8 otShift, s32 unused, EGSCamera **out);

#endif /* EGSDISP_H */
