#ifndef TERRAIN_H
#define TERRAIN_H

#include "common.h"

/* Defined in terrain.c */
extern s32 gTerrSectorCount;
extern void *gTextureCache;
void FixupTerrain(void);
void GSAddAnim(void *anim);
void GSDeleteAnim(void *anim);
void InitStreaming(void);
void TerrainReplaceSector(s32 sector, s32 with);

#endif /* TERRAIN_H */
