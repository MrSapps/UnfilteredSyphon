#ifndef EGSDISP_H
#define EGSDISP_H

#include "common.h"
#include "egsmath.h"
#include "egsmisc.h"

/* Display camera (gCameraArray, 0xF4 bytes). */
typedef struct EGSCamera {
    /* 0x00 */ struct EGSFrame *frame;
    /* 0x04 */ u16 projection;
    /* 0x06 */ u16 flags; /* EGS_CAMERA_* */
    /* 0x08 */ u8 priority;
    /* 0x09 */ u8 index;
    /* 0x0A */ u8 otShift;
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ void *region;
    /* 0x10 */ u8 bgColor[3];
    /* 0x13 */ u8 unk13;
    /* 0x14 */ s32 id;
    /* 0x18 */ GsCOORDINATE2 coord;
    /* 0x68 */ MATRIX view;
    /* 0x88 */ GsCOORDINATE2 *viewCoord;
    /* 0x8C */ EGSListNode *anims;
    /* 0x90 */ EGSListNode *sprites;
    /* 0x94 */ EGSListNode *glines;
    /* 0x98 */ EGSListNode *polys;
    /* 0x9C */ void *refAnim;
    /* 0xA0 */ u16 polysSorted;
    /* 0xA2 */ u16 unkA2;
    /* 0xA4 */ u8 unkA4[0x3C];
    /* 0xE0 */ u8 ambient[3];
    /* 0xE3 */ u8 unkE3;
    /* 0xE4 */ s16 fogNear;
    /* 0xE6 */ u8 unkE6[2];
    /* 0xE8 */ s32 fogFar;
    /* 0xEC */ u8 fogColor[3];
    /* 0xEF */ u8 unkEF;
    /* 0xF0 */ u8 fogOn;
    /* 0xF1 */ u8 unkF1[3];
} EGSCamera; /* size 0xF4 */

/* EGSCamera.flags */
#define EGS_CAMERA_DISPLAYED 1
#define EGS_CAMERA_MOVIE 2
#define EGS_CAMERA_TEXT_OVER_MOVIE 4
#define EGS_CAMERA_GAME 8

/* Defined in egsdisp.c */
extern EGSCamera gCameraArray[]; /* by EGSCamera.id */
extern s32 gColorCollisionFaces;
extern s16 gCurrentDrawBuffer;
extern char gErrorString[];
extern s32 gFogFlag;
extern s32 gPacketAreaMallocSize;
extern s32 gPointSourceCount;
extern s32 gTerrainFog;
s32 EGSDisplayCameraMalloc(EGSCamera *camera, s32 packets);
void EGSDisplayNoSort(void);
void EGSDisplayRegisterFogScrim(void *info);
void EGSDisplaySetAlternateViewpoint(MATRIX *m);
void EGSDisplaySetCollideXZ(s32 xz, s32 fineXZ);
void EGSDisplaySetFlashTime(s32 effect);

#endif /* EGSDISP_H */
