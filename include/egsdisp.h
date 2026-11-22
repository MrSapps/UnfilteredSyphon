#ifndef EGSDISP_H
#define EGSDISP_H

#include "common.h"
#include "egsmath.h"

/* Defined in egsdisp.c */
extern s32 gColorCollisionFaces;
extern s16 gCurrentDrawBuffer;
extern char gErrorString[];
extern s32 gFogFlag;
extern s32 gPacketAreaMallocSize;
extern s32 gPointSourceCount;
extern s32 gTerrainFog;
void EGSDisplayNoSort(void);
void EGSDisplayRegisterFogScrim(void *info);
void EGSDisplaySetAlternateViewpoint(MATRIX *m);
void EGSDisplaySetCollideXZ(s32 xz, s32 fineXZ);
void EGSDisplaySetFlashTime(s32 effect);

#endif /* EGSDISP_H */
