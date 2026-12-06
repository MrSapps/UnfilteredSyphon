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

/* Terrain sector (gTerrSector[], 0x3C bytes) with its collision state */
typedef struct CobjTerrSector {
    /* 0x00 */ void *model;
    /* 0x04 */ u8 unk04[0x10];
    /* 0x14 */ void *collisionModel;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 unk19;
    /* 0x1A */ u8 unk1A;
    /* 0x1B */ u8 unk1B;
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 pad1D[3];
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ struct CobjNode *lists[5]; /* per query kind; gCobjDummySector_Gobj: COBJ_LIST_* */
} CobjTerrSector; /* size 0x3C */

/* gCobjDummySector_Gobj's node lists */
#define COBJ_LIST_BULLET_BOXES 1
#define COBJ_LIST_WINDOWS 2

extern CobjTerrSector gCobjDummySector_RotBox; /* rotated boxes */
extern CobjTerrSector gCobjDummySector_Gobj;   /* game object boxes and windows */

/* Defined in cobj.c */
extern CobjInfo *sectorCobj;
extern s16 losEndPointZ;
extern u16 losGCount;
extern u32 losHitCount;
extern MATRIX *losInvMatrix;

#endif /* COBJ_H */
