#ifndef COBJ_H
#define COBJ_H

#include "common.h"
#include "egsmath.h"
#include "egsframe.h"
#include "collision.h"
#include "egsanim.h"

struct GameObjectRuntime;

/* A collision object (0x14 bytes): entry of a TerrSector box list (game objects, windows,
 * rotated boxes), and what a line of sight / collision query hit (sectorInfo for the
 * terrain, dummyCobjInfo for windows). */
typedef struct CobjInfo {
    /* 0x00 */ struct GameObjectRuntime *gobj; /* COBJ_TYPE_ROTBOX: the CobjRotBox */
    /* 0x04 */ u8 type;   /* COBJ_TYPE_* */
    /* 0x05 */ u8 unk05;  /* 1 from all callers */
    /* 0x06 */ u8 flags;  /* COBJ_FLAG_* */
    /* 0x07 */ u8 pooled; /* 1: allocated from the free list */
    /* 0x08 */ u8 inside; /* hot boxes: the player is inside (callback on each change) */
    /* 0x09 */ u8 pad09[3];
    /* 0x0C */ s32 callback; /* CobjInfoCallback */
    /* 0x10 */ struct CobjInfo *next;
} CobjInfo; /* size 0x14 */

typedef void (*CobjInfoCallback)(CobjInfo *node, s32 kind, struct GameObjectRuntime *arg);

/* CobjInfo.type */
#define COBJ_TYPE_ROTBOX 1 /* a terrain sector's rotated box (also the terrain itself) */
#define COBJ_TYPE_GOBJ 2   /* a game object's collision box, or a window */
#define COBJ_TYPE_MODEL 3  /* an animated model's bounds */

/* CobjInfo.flags */
#define COBJ_FLAG_TOUCH 0x2 /* MSG_TOUCH to the object when the player is inside its box */

/* Axis-aligned bounds (models: GameObjectModel + 0). */
typedef struct CobjBounds {
    /* 0x00 */ VECTOR min;
    /* 0x10 */ VECTOR max;
} CobjBounds;

/* Rotated box built by InitBxv2 from model bounds (0x48 bytes, GameObjectModel + 0x30). */
typedef struct CobjBxv {
    /* 0x00 */ s32 mode;      /* InitBxv2: 0x80; GobjLOSLoop: 0 for doors and the like, -1 otherwise */
    /* 0x04 */ SVECTOR verts[8]; /* verts[0].pad: radius of the collision test range */
    /* 0x44 */ s32 state;     /* -1 until InitBxv ran */
} CobjBxv; /* size 0x48 */

/* A ray: origin and full length direction. */
typedef struct LOSRay {
    /* 0x00 */ VECTOR origin;
    /* 0x10 */ VECTOR dir;
} LOSRay;

/* What a filter is handed for: the sector (&TerrSector.collisionModel) or the node. */
typedef void (*CobjFilterFunc)(void *subject, void *filter, u8 *ok);

/* A CobjLoop filter (0x8C bytes): the function is called with the filter itself, whose
 * data depends on the function. */
typedef struct CobjFilter {
    /* 0x00 */ CobjFilterFunc func;
    /* 0x04 */ struct GameObjectRuntime *arg; /* handed to the nodes' callbacks; set by the filter */
    /* 0x08 */ union {
        /* CobjHandleHotBox(XZ): is point within radius of the box? */
        struct {
            /* 0x08 */ VECTOR point;
            /* 0x18 */ struct GameObjectRuntime *self; /* never hits its own box */
            /* 0x1C */ s32 radius;
        } box;
        /* CobjHandleHotBoxLosXZ / the line of sight walk (GTELOSLoop) */
        struct {
            /* 0x08 */ struct GameObjectRuntime *ignore; /* the shooter: never hit */
            /* 0x0C */ struct GameObjectRuntime *target; /* the line ends at it */
            /* 0x10 */ u8 unk10; /* 1 */
            /* 0x14 */ LOSRay ray;
            /* 0x34 */ VECTOR mid;  /* middle of the ray */
            /* 0x44 */ s32 radius;  /* half its length + 0xF00 */
            /* 0x48 */ s32 length;
            /* 0x4C */ s32 halfLength; /* CobjHandleHotBoxLosXZ: box margin */
            /* 0x50 */ s32 nearestZ;
            /* 0x54 */ u8 hit;
            /* 0x58 */ VECTOR hitPos;
            /* 0x68 */ VECTOR hitNormal;
            /* 0x78 */ CobjInfo hitInfo;
        } los;
    } u;
} CobjFilter; /* size 0x8C */

/* A collision query (0x124 bytes), run by CobjLoop over the dummy sectors, the query's sector
 * and its neighbours: the sectors go through sectorFilter, the nodes of each sector's lists[kind]
 * through nodeFilter. Line of sight queries (los.c) use nodeFilter's u.los. */
typedef struct CobjQuery {
    /* 0x00 */ s16 sector;
    /* 0x04 */ s32 kind; /* TerrSector.lists index */
    /* 0x08 */ u8 stopOnHit;
    /* 0x0C */ CobjFilter sectorFilter;
    /* 0x98 */ CobjFilter nodeFilter;
} CobjQuery; /* size 0x124 */

/* GameObjectModel as the collision code sees it (fields gameobj.h does not name yet). */
typedef struct LOSModel {
    /* 0x00 */ CobjBounds bounds;
    /* 0x20 */ u8 unk20[8];
    /* 0x28 */ u32 flags; /* GameObjectModel.flags */
    /* 0x2C */ u8 unk2C[4];
    /* 0x30 */ CobjBxv box; /* built by InitBxv */
} LOSModel;

/* GameObjectAnim as the collision code sees it (fields gameobj.h does not name yet). */
typedef struct LOSAnim {
    /* 0x00 */ u8 unk00[0xB];
    /* 0x0B */ u8 collideFlags; /* LOS_ANIM_* */
    /* 0x0C */ struct EGSFrame *frame;
    /* 0x10 */ LOSModel *model;
    /* 0x14 */ u16 id; /* gameObjectsInfo index in the low 10 bits */
    /* 0x16 */ s16 collided;
    /* 0x18 */ struct EGSFrame **frames;
} LOSAnim;

/* LOSAnim.collideFlags */
#define LOS_ANIM_SOLID 0x2   /* CobjAddCollisionBoxGobj solid: registered as a collision box */
#define LOS_ANIM_BULLETS 0x4 /* CobjAddCollisionBoxGobj bullets: blocks and pushes */
#define LOS_ANIM_ON_TRIANGLE 0x80 /* friendly.c: the ground face is a triangle */

/* Terrain face as the line of sight tests it */
typedef struct LOSTerrFace {
    /* 0x00 */ union {
        s32 flags; /* negative: a quad */
        struct {
            s16 unk00;
            s16 material; /* low 6 bits: surface damage fx */
        } half;
    } hdr;
    /* 0x04 */ u8 unk04[3];
    /* 0x07 */ u8 v0;
    /* 0x08 */ u8 v3;
    /* 0x09 */ u8 unk09;
    /* 0x0A */ u8 v1;
    /* 0x0B */ u8 v2;
} LOSTerrFace;

/* Line of sight hit (0x50 bytes, losHitArray). */
typedef struct LOSHit {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u32 z; /* screen depth from the ray origin */
    /* 0x08 */ s32 type; /* LOS_HIT_* */
    /* 0x0C */ CobjBxv *box;
    /* 0x10 */ VECTOR normal;
    /* 0x20 */ VECTOR point;
    /* 0x30 */ u8 unk30[0x18];
    /* 0x48 */ LOSAnim *owner;
    /* 0x4C */ union {
        CobjInfo *node;    /* the list entry hit (LOS_HIT_GOBJ, LOS_HIT_WINDOW) */
        LOSTerrFace *face; /* LOS_HIT_TERRAIN */
    } u;
} LOSHit; /* size 0x50 */

/* LOSHit.type: the TerrSector list the hit came from */
#define LOS_HIT_TERRAIN 0
#define LOS_HIT_GOBJ 1
#define LOS_HIT_WINDOW 2

#define LOS_HIT_MAX 26

/* Terrain sector (gTerrSector[], 0x3C bytes) with its collision state. */
typedef struct TerrSector {
    /* 0x00 */ struct EGSAnim *anim; /* the sector's display anim (SetupTerrain) */
    /* 0x04 */ void *parts[4]; /* the streamed 64K segments of the sector's EMD (terrain.c) */
    /* 0x14 */ void *collisionModel;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 unk19;
    /* 0x1A */ u8 unk1A;
    /* 0x1B */ u8 unk1B;
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 pad1D[3];
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ CobjInfo *lists[5]; /* per query kind; gCobjDummySector_Gobj: COBJ_LIST_* */
} TerrSector; /* size 0x3C */

/* TerrSector.lists / CobjQuery.kind. gCobjDummySector_Gobj's lists match LOS_HIT_*; for a terrain
 * sector kinds 0 and 4 walk its rotated boxes instead (those flagged 1 / 0x10). */
#define COBJ_LIST_SOLID 0
#define COBJ_LIST_BULLET_BOXES 1
#define COBJ_LIST_WINDOWS 2
#define COBJ_LIST_HOT_BOXES 4 /* the player's trigger boxes (HotboxCallback) */

extern TerrSector gCobjDummySector_RotBox; /* rotated boxes */
extern TerrSector gCobjDummySector_Gobj;   /* game object boxes and windows */

/* Defined in cobj.c */
extern CobjInfo *sectorCobj;
extern s16 losEndPointZ;
extern u16 losGCount;
extern u32 losHitCount;
extern MATRIX *losInvMatrix;
extern LOSHit losHitArray[LOS_HIT_MAX];
extern LOSRay losRay;
extern CobjInfo sectorInfo;
extern CobjInfo dummyCobjInfo;
extern s32 losWindowCount;
s32 CobjLoop(CobjQuery *q);
void InitBxv2(CobjBxv *bxv, CobjBounds *bounds, s32 pad);
s32 CobjAddBulletCollisionBoxGobj(Gobj *gobj, u8 arg1, s32 arg2, u8 arg3);
s32 CobjAddCollisionBoxGobj(Gobj *gobj, s32 arg1, s32 arg2, u8 solid, u8 bullets);
s32 CobjAddWindowGobj(Gobj *gobj, u8 arg1, s32 arg2, u8 arg3);
s32 CobjHandleHotBox(CobjInfo *node, CobjFilter *q, u8 *hit);
s32 CobjInit(s32 unused);
s32 CobjRemoveBulletCollisionBoxGobj(Gobj *gobj);
s32 CobjRemoveCollisionBoxGobj(Gobj *gobj);
s32 CobjRemoveWindowGobj(Gobj *gobj);
s32 CollisionPhysicsGobj_DetectorMotion(Gobj *obj, Gobj *other, CollisionDetector *det, CollisionContact **hits, s32 count, u8 *sliding);
void GTELOSLoop(CobjQuery *query, u8 windows, u8 arg2);
void InitBxv(u8 *model);
s32 LOSGetSortOrder(void);
void PreSortHits(CobjQuery *query);
extern u32 losSortedCount;
extern LOSHit *losHitsSorted[LOS_HIT_MAX]; /* losHitArray entries, nearest first */
extern Gobj *losWindowArray[];             /* the windows the last line of sight went through */

#endif /* COBJ_H */
