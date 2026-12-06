#ifndef TERRAIN_H
#define TERRAIN_H

#include "common.h"
#include "egsanim.h"
#include "stream.h"
#include "cobj.h"
#include "egsdisp.h"

#define EMD_OFFSET_COUNT 33

/* Sector/object model data as loaded (EMD). Offsets are segment:offset until fixed up. */
typedef struct EMDHeader {
    /* 0x00 */ u8 unk00[2];
    /* 0x02 */ s16 fixed; /* -1 once the offsets are pointers */
    /* 0x04 */ s32 offsets[EMD_OFFSET_COUNT]; /* segment in bits 14+, offset in the low 14 */
    /* 0x88 */ u8 unk88[4];
    /* 0x8C */ u8 *segments[4]; /* 64K each */
    /* 0x9C */ s32 unk9C;        /* segment:offset like offsets[] */
} EMDHeader;

/* Defined in terrain.c */
extern s32 gTerrSectorCount;
extern void *gTextureCache;
/* (terrain.c's commons, declared here in its definition order: the first declaration of each
 * sets their order) */
extern s32 gNumTerrainDataBlocks;
extern struct TerrainCacheEntry *gTerrainCache;
extern s32 gTerrainCacheFreeBlocks;
extern s32 gTerrainCacheInactiveBlocks;
extern TerrSector *gTerrSector;
void FixupTerrain(void);
void GSAddAnim(void *anim);
void GSDeleteAnim(void *anim);
void InitStreaming(void);
void TerrainReplaceSector(s32 sector, s32 with);
void AckVram(void);
void FixupEMDGameObject(EMDHeader *emd, EGSAnim *anim);
void FlushedStreamCallback(s32 *req);
void GSActivateGameObject(Gobj *gobj, EGSCamera *display, EGSCamera *sniperDisplay);
void GSDeactivateGameObject(Gobj *gobj, EGSCamera *display, EGSCamera *sniperDisplay);
void SetupTerrain(s32 sectorsPerBlock, u8 preload);
void StreamVramPage(s32 page, s32 bank);
void TerrainUpdateActivation();
void TerrainZoom(VECTOR *pos, s32 sector);
void TerrainZoomAndOrient(VECTOR *pos, VECTOR *dir, s32 sector);
void VramSwap(StreamReq *req);

#endif /* TERRAIN_H */
