#ifndef COBJ_H
#define COBJ_H

#include "common.h"
#include "egsmath.h"

/* What a line of sight / collision query hit (0x14 bytes): sectorInfo for the terrain,
 * dummyCobjInfo for windows. */
typedef struct CobjInfo {
    /* 0x00 */ void *obj;
    /* 0x04 */ u8 kind; /* 1: terrain sector, 2: game object or window */
    /* 0x05 */ u8 unk05;
    /* 0x06 */ u8 unk06;
    /* 0x07 */ u8 unk07;
    /* 0x08 */ u8 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
} CobjInfo; /* size 0x14 */

/* Defined in cobj.c */
extern CobjInfo *sectorCobj;
extern s16 losEndPointZ;
extern u16 losGCount;
extern u32 losHitCount;
extern MATRIX *losInvMatrix;

#endif /* COBJ_H */
