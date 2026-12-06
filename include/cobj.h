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
    /* 0x05 */ u8 unused05; /* set to 1 by every caller, never read */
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
            /* 0x10 */ u8 unused10; /* set to 1 by los.c, never read */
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

/* Terrain face as the line of sight tests it */
typedef struct LOSTerrFace {
    /* 0x00 */ union {
        s32 flags; /* negative: a quad */
        struct {
            u16 uv0;      /* u, v of the first vertex */
            s16 material; /* low 6 bits: surface damage fx; bits 6-10: CLUT row (EGSDisplaySortSector) */
        } half;
    } hdr;
    /* 0x04 */ u8 uv1[2]; /* triangles: u, v of v1 (quads derive theirs from uv0) */
    /* 0x06 */ u8 tpage;  /* texture page bits of the GPU packet */
    /* 0x07 */ u8 v0;
    /* 0x08 */ u8 v3;      /* triangles: u of v2 */
    /* 0x09 */ u8 uvFlags; /* triangles: v of v2; quads: UV size (bit 3) and flip bits (0, 1) */
    /* 0x0A */ u8 v1;
    /* 0x0B */ u8 v2;
} LOSTerrFace;

/* Line of sight hit (0x50 bytes, losHitArray). */
typedef struct LOSHit {
    /* 0x00 */ s32 unused00; /* LOSRotBoxV: 1 when 3+ box corners are nearer than the ray end; never read */
    /* 0x04 */ u32 z; /* screen depth from the ray origin */
    /* 0x08 */ s32 type; /* LOS_HIT_* */
    /* 0x0C */ CobjBxv *box;
    /* 0x10 */ VECTOR normal;
    /* 0x20 */ VECTOR point;
    /* 0x30 */ SVECTOR faceVerts[3]; /* LOSTestAnimFaceTriangle: the hit triangle (losAnimFace.verts) */
    /* 0x48 */ struct EGSAnim *owner;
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
    /* 0x18 */ u8 unused18; /* 0x18-0x27: set by CobjInit (3, 1, 0, 0, 0, 0, 0), never read */
    /* 0x19 */ u8 unused19;
    /* 0x1A */ u8 unused1A;
    /* 0x1B */ u8 unused1B;
    /* 0x1C */ u8 unused1C;
    /* 0x1D */ u8 pad1D[3];
    /* 0x20 */ s32 unused20;
    /* 0x24 */ s32 unused24;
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
void InitBxv2(CobjBxv *bxv, EGSBox *bounds, s32 pad);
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
void InitBxv(EGSMasterAnim *master);
s32 LOSGetSortOrder(void);
void PreSortHits(CobjQuery *query);
extern LOSHit *losBlocker; /* what stopped the last line of sight, NULL: nothing */
extern u32 losSortedCount;
extern LOSHit *losHitsSorted[LOS_HIT_MAX]; /* losHitArray entries, nearest first */
extern Gobj *losWindowArray[];             /* the windows the last line of sight went through */

s32 CobjListAdd(CobjInfo *node, CobjInfo **list);
s32 CobjListAddCopy(CobjInfo *src, CobjInfo **list);
s32 CobjListRemoveGobj(Gobj *gobj, CobjInfo **list);
s32 iCollisionPhysicsGetKineticFrictionForce(VECTOR *v, s32 force, VECTOR *out);
s32 HMDLOSLoop(EGSAnim *anim);
s32 CobjHandleHotBoxXZ(EGSAnim **box, s32 arg1, u8 *out);

#endif /* COBJ_H */
