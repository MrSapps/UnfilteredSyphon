#include "common.h"
#include "system.h"
#include "gameobj.h"
#include "gobj.h"
#include "scratch.h"
#include "joystick.h"
#include "collision.h"
#include "movement.h"
#include "friendly.h"

/* friendly.c's data is defined in C (docs/data_migration.md) */

/* Bit-string access that tolerates an unaligned base. */
#define BITS_WORD(arr, n, w, b)           \
    {                                     \
        u32 _m;                           \
        w = (u32 *)(arr);                 \
        b = (n);                          \
        _m = (u32)w & 3;                  \
        if (_m) {                         \
            b = (n) + _m * 8;             \
            w = (u32 *)((u32)w & ~3);     \
        }                                 \
    }

/* SPAD_LEAVE followed by a use of $sp: the assembler put a load-delay nop there. */
#define SPAD_LEAVE_NOP() __asm__ volatile("lui $29, 0x1F80\n\tlw $29, 0($29)\n\tnop")

/* A collision polygon handed to the friendly-collision code: up to 4 vertices + normal. */
typedef struct FriendlyPoly {
    /* 0x00 */ s32 count;
    /* 0x04 */ VECTOR v[4];
    /* 0x44 */ s32 nx, ny, nz;
    /* 0x50 */ s32 unk50;
} FriendlyPoly;

/* Temporary faces (CollisionGobjAddFakeFace), cleared after every collision update. */
typedef struct FakeFacePool {
    /* 0x000 */ s32 count;
    /* 0x004 */ CollisionFaceNode faces[30];
    /* 0x52C */ SVECTOR verts[30][4];
    /* 0x8EC */ u8 edgeFlags[30];
} FakeFacePool;

extern FakeFacePool mCollisionFakeFacePool;
static s32 mNegatedVertexCount = 0;      /* .sdata: number of vertices in mNegatedVertices */
static SVECTOR *mNegatedVertices[400]; /* .bss: vertices whose y is currently negated */

void CollisionInitFakeFaces(void);
void CollisionClearFakeFaces(void);

/* The camera's anim block, wrapped in a temporary gobj to reuse the face-list code. */
extern GameObjectAnim gCameraAnim;

/* A face found under/around an object (fields seen so far). */
typedef struct FoundFace {
    /* 0x00 */ VECTOR p0;
    /* 0x10 */ VECTOR p1;
    /* 0x20 */ VECTOR dir; /* p1 - p0 */
    /* 0x30 */ VECTOR normal;
    /* 0x40 */ s32 midY;
    /* 0x44 */ s32 facing; /* normal . collector direction */
    /* 0x48 */ u8 left;      /* probe point inside the face's left edge */
    /* 0x49 */ u8 right;
    /* 0x4A */ u8 unk4A[2];
    /* 0x4C */ u32 kind;
} FoundFace;

/* One class of collected faces (floor/wall/...). */
typedef struct FaceGroup {
    /* 0x00 */ s32 flagBit; /* bit of move->edgeFlags set while best != NULL */
    /* 0x04 */ s32 leftBit;
    /* 0x08 */ s32 rightBit;
    /* 0x0C */ s32 facingMin;
    /* 0x10 */ s32 facingMax;
    /* 0x14 */ s32 distMin;
    /* 0x18 */ s32 distMax;
    /* 0x1C */ s32 count;
    /* 0x20 */ FoundFace *faces[16];
    /* 0x60 */ FoundFace *best;
} FaceGroup; /* size 0x64 */

/* Faces collected around an object (one global instance, mFaceCollect). */
typedef struct FaceCollect {
    /* 0x000 */ FaceGroup groups[5];
    /* 0x1F4 */ VECTOR pos;
    /* 0x204 */ s32 dir[3];
    /* 0x210 */ u8 unk210[4];
    /* 0x214 */ s32 vel[3]; /* in whole units (>> 12) */
    /* 0x220 */ u8 unk220[4];
    /* 0x224 */ VECTOR ref; /* pos with vy = reference y */
    /* 0x234 */ VECTOR probeLeft;
    /* 0x244 */ VECTOR probeRight;
    /* 0x254 */ FoundFace found[32];
    /* 0xC54 */ s32 foundCount;
} FaceCollect;

static void iFriendlyFaceGroupFindBest(Gobj *gobj, struct FaceCollect *c, struct FaceGroup *g);
s32 EGSMathFIXMul(s32 a, s32 b);
void CollisionGobjAddFakeFace(Gobj *gobj, FriendlyPoly *poly, u8 flags);

/* .data: the face groups' parameters are initialised, the rest is zero */
static FaceCollect mFaceCollect = {
    {
        { FRIENDLY_EDGE_LEDGE, 0, 0, 0x800, 0x7FFFFFFF, -0x30, 0x10 },
        { FRIENDLY_EDGE_LOW, 0, 0, (s32)0x80000001, -0x800, -0x10, 0x30 },
        { FRIENDLY_EDGE_MID, 12, 13, (s32)0x80000001, -0x800, -0x10, 0x50 },
        { FRIENDLY_EDGE_JUMP, 14, 15, (s32)0x80000001, -0x800, -0x33, 0x60 },
        { FRIENDLY_EDGE_HIGH, 16, 17, (s32)0x80000001, -0x800, -0x1B, 0x50 },
    },
};
static void iFriendlyFaceGroupFindBestSided(Gobj *gobj, FaceCollect *c, FaceGroup *g);
s32 FriendlyGobjGetReferenceY(Gobj *gobj, u8 useMove);
s32 GobjCollideLoop(Gobj *gobj);
static void iFriendlyGobjNegateFaceListYs(Gobj *gobj, u8 unnegate);
static s32 iFriendlyGobjCollideHotBoxes(Gobj *gobj);
static s32 iFriendlyGobjFindGroundFace(Gobj *gobj, u8 *found, struct CollisionFace **face, s32 *floorY, s32 *dist);
s32 EGSGeometryINT_PointProjectOnFacePlaneAlongY(VECTOR *p, FriendlyPoly *face, u8 *ok, s32 *y);
u8 ShadowCalculateProjectionMatrix(VECTOR *normal, void *out);
static void iFriendlyGobjUpdateGround(Gobj *gobj);
static void iFriendlyGobjCollectEdges(Gobj *gobj);
static void iFriendlyGobjSortFoundFaces(Gobj *gobj);
void FriendlyGobjNegateFaceListYs(Gobj *gobj);
void FriendlyGobjUnNegateFaceListYs(Gobj *gobj);
void FriendlyGobjCollectGameObjectBoxFaces(Gobj *gobj);

/* One collision test handed to CobjLoop (0x8C bytes). */
typedef struct CobjTest {
    /* 0x00 */ void (*handler)();
    /* 0x04 */ u8 unk04[4];
    /* 0x08 */ VECTOR pos;
    /* 0x18 */ Gobj *gobj;
    /* 0x1C */ s32 radius;
    /* 0x20 */ u8 unk20[0x6C];
} CobjTest;

typedef struct CobjRequest {
    /* 0x00 */ s16 sector;
    /* 0x04 */ s32 flags;
    /* 0x08 */ u8 unk08;
    /* 0x0C */ CobjTest tests[2];
} CobjRequest;

extern u16 gGabeSector;
void CobjLoop(CobjRequest *req);
void CobjHandleHotBoxXZ();
void CobjHandleHotBox();

/* Build the six faces (two per axis) of every collision box. */
/* The vertex/face/flag tables are [box][x][y][z] / [box][axis][side] (as in gtegeo.c); flat
 * [box][axis * 2 + side] indexing defeats the strength reduction of the face offsets. */
void FriendlyInit(void) {
    SVECTOR *quad[4];
    s32 box;
    s32 axis;
    s32 side;

    for (box = 0; box < COLL_BOX_MAX; box++) {
        for (axis = 0; axis < 3; axis++) {
            for (side = 0; side < 2; side++) {
                switch (axis) {
                    case 0:
                        quad[0] = &mCollisionBoxVertices[box][side][0][0];
                        quad[1] = &mCollisionBoxVertices[box][side][0][1];
                        quad[2] = &mCollisionBoxVertices[box][side][1][1];
                        quad[3] = &mCollisionBoxVertices[box][side][1][0];
                        break;
                    case 1:
                        quad[0] = &mCollisionBoxVertices[box][0][side][0];
                        quad[1] = &mCollisionBoxVertices[box][1][side][0];
                        quad[2] = &mCollisionBoxVertices[box][1][side][1];
                        quad[3] = &mCollisionBoxVertices[box][0][side][1];
                        break;
                    case 2:
                        quad[0] = &mCollisionBoxVertices[box][0][0][side];
                        quad[1] = &mCollisionBoxVertices[box][0][1][side];
                        quad[2] = &mCollisionBoxVertices[box][1][1][side];
                        quad[3] = &mCollisionBoxVertices[box][1][0][side];
                        break;
                }
                mCollisionBoxFaces[box][axis][side].face.count = 4;
                switch (side) {
                    case 0:
                        mCollisionBoxFaces[box][axis][side].face.verts[0] = quad[0];
                        mCollisionBoxFaces[box][axis][side].face.verts[1] = quad[1];
                        mCollisionBoxFaces[box][axis][side].face.verts[2] = quad[2];
                        mCollisionBoxFaces[box][axis][side].face.verts[3] = quad[3];
                        break;
                    case 1:
                        mCollisionBoxFaces[box][axis][side].face.verts[0] = quad[0];
                        mCollisionBoxFaces[box][axis][side].face.verts[1] = quad[3];
                        mCollisionBoxFaces[box][axis][side].face.verts[2] = quad[2];
                        mCollisionBoxFaces[box][axis][side].face.verts[3] = quad[1];
                        break;
                }
                mCollisionBoxFaces[box][axis][side].face.edgeFlags = &mCollisionBoxFaceFlags[box][axis][side];
                mCollisionBoxFaces[box][axis][side].face.normal = (SVECTOR *)mCollisionBoxFaces[box][axis][side].face.normalBuf;
            }
        }
    }
    CollisionInitFakeFaces();
}

void CollisionInitFakeFaces(void) {
    s32 i, j;
    CollisionFaceNode *f;

    for (i = 0; i < 30; i++) {
        f = &mCollisionFakeFacePool.faces[i];
        f->face.count = 0;
        for (j = 0; j < 4; j++) {
            /* two address forms: 2D index for the pointer, byte offset i*32 + j*8 for the clears */
            f->face.verts[j] = &mCollisionFakeFacePool.verts[i][j];
            (*(SVECTOR *)((u8 *)mCollisionFakeFacePool.verts + (i * 32 + j * 8))).vx = 0;
            (*(SVECTOR *)((u8 *)mCollisionFakeFacePool.verts + (i * 32 + j * 8))).vy = 0;
            (*(SVECTOR *)((u8 *)mCollisionFakeFacePool.verts + (i * 32 + j * 8))).vz = 0;
        }
        f->face.normal = (SVECTOR *)f->face.normalBuf;
        f->face.normalBuf[0] = 0;
        f->face.normalBuf[1] = 0;
        f->face.normalBuf[2] = 0;
        f->face.edgeFlags = &mCollisionFakeFacePool.edgeFlags[i];
        mCollisionFakeFacePool.edgeFlags[i] = 0;
        f->prev = NULL;
        f->next = NULL;
    }
    CollisionClearFakeFaces();
}

void CollisionClearFakeFaces(void) {
    mCollisionFakeFacePool.count = 0;
}

void CollisionGobjAddFakeFace(Gobj *gobj, FriendlyPoly *poly, u8 flags) {
    CollisionFaceNode *f;
    CollisionFace *face;
    int i;

    if (mCollisionFakeFacePool.count < 30) {
        f = &mCollisionFakeFacePool.faces[mCollisionFakeFacePool.count];
        face = &f->face;
        face->count = poly->count;
        for (i = 0; i < poly->count; i++) {
            face->verts[i]->vx = poly->v[i].vx;
            face->verts[i]->vy = poly->v[i].vy;
            face->verts[i]->vz = poly->v[i].vz;
        }
        face->normalBuf[0] = poly->nx;
        face->normalBuf[1] = poly->ny;
        face->normalBuf[2] = poly->nz;
        face->normal = (SVECTOR *)face->normalBuf;
        *face->edgeFlags = flags;
        f->prev = NULL;
        f->next = gobj->anim->faceList;
        gobj->anim->faceList = f;
        if (f->next != NULL) {
            f->next->prev = f;
        }
        mCollisionFakeFacePool.count++;
    }
}

/* Negate (or restore) the y of every vertex and normal in gobj's face list. */
static void iFriendlyGobjNegateFaceListYs(Gobj *gobj, u8 unnegate) {
    CollisionFaceNode *f;
    SVECTOR *v;
    int i;
    int j;
    int n;

    f = gobj->anim->faceList;
    if (unnegate == 1) {
        for (i = 0; i < mNegatedVertexCount; i++) {
            mNegatedVertices[i]->vy = -mNegatedVertices[i]->vy;
        }
        mNegatedVertexCount = 0;
        while (f != NULL) {
            f->face.normal->vy = -f->face.normal->vy;
            f = f->next;
        }
    } else {
        while (f != NULL) {
            n = f->face.count;
            for (i = 0; i < n; i++) {
                v = f->face.verts[i];
                for (j = 0; j < mNegatedVertexCount; j++) {
                    if (mNegatedVertices[j] == v) {
                        break;
                    }
                }
                if (j >= mNegatedVertexCount) {
                    if (mNegatedVertexCount >= 400) {
                        return;
                    }
                    v->vy = -v->vy;
                    mNegatedVertices[mNegatedVertexCount++] = v;
                }
            }
            f->face.normal->vy = -f->face.normal->vy;
            f = f->next;
        }
    }
}

static s32 iFriendlyGobjCollideHotBoxes(Gobj *gobj) {
    VECTOR pos;
    CobjRequest req;

    pos = gobj->move->translation.cur.pos;
    req.sector = gGabeSector;
    req.flags = 4;
    req.unk08 = 0;
    req.tests[0].handler = CobjHandleHotBoxXZ;
    req.tests[0].pos = pos;
    req.tests[0].radius = 0x2580;
    req.tests[0].gobj = gobj;
    req.tests[1].handler = CobjHandleHotBox;
    req.tests[1].pos = pos;
    req.tests[1].gobj = gobj;
    req.tests[1].radius = 0xA00;
    CobjLoop(&req);
    return 0;
}

static s32 iFriendlyGobjCollectGameObjectBoxFaces(Gobj *gobj) {
    SCRATCH_CALL1(GobjCollideLoop, gobj);
    return 0;
}

/* Is pt inside the (convex, XZ) polygon? */
static s32 iFriendlyPointInPolyXZ(VECTOR *pt, FriendlyPoly *poly, u8 *inside) {
    VECTOR edge;
    VECTOR rel;
    struct {
        s32 vx, vy;
    } dot;
    int i;
    int next;

    *inside = 1;
    for (i = 0; i < poly->count; i++) {
        if (i + 1 == poly->count) {
            next = 0;
        } else {
            next = i + 1;
        }
        edge.vx = poly->v[i].vz - poly->v[next].vz;
        edge.vz = poly->v[next].vx - poly->v[i].vx;
        rel.vx = pt->vx - poly->v[i].vx;
        rel.vz = pt->vz - poly->v[i].vz;
        dot.vx = rel.vx * edge.vx + rel.vz * edge.vz;
        if (dot.vx > 0) {
            *inside = 0;
            break;
        }
    }
    return 1;
}

/*
 * `pp = &poly` (a user variable set inside the loop, so loop.c leaves it there) keeps
 * &poly in s0 for the two calls; `(&poly.v[i])->vx` makes the copy loop's giv base
 * &poly.v (hoisted and spilled), not &poly + 4.
 *
 * Find the highest face of gobj's face list under its feet (within 0x40 above
 * them); *face, *floorY and *dist (feet - floor) describe it.
 */
static s32 iFriendlyGobjFindGroundFace(Gobj *gobj, u8 *found, CollisionFace **face, s32 *floorY, s32 *dist) {
    VECTOR pos;
    FriendlyPoly poly;
    u8 near;
    u8 hit;
    s32 y;
    CollisionFaceNode *f;
    CollisionFace *cf;
    u32 *words;
    s32 bit;
    s32 top;
    s32 d;
    s32 i;
    FriendlyPoly *pp;

    f = gobj->anim->faceList;
    pos = gobj->move->lowest;
    pos.vy -= 9;
    pos = gobj->move->translation.cur.pos;
    pos.vx += gobj->move->coll->hold->translation.cur.pos.vx;
    pos.vy += gobj->move->coll->hold->translation.cur.pos.vy;
    pos.vz += gobj->move->coll->hold->translation.cur.pos.vz;
    pos.vy -= gobj->move->coll->hold->radius;
    gobj->move->height = MOVE_NO_GROUND;
    top = pos.vy + 0x40;
    *found = 0;
    *face = NULL;
    *dist = 0x7FFFFFFF;
    for (; f != NULL; f = f->next) {
        cf = &f->face;
        BITS_WORD(&f->face.info, 0, words, bit);
        if ((*words & (1 << bit)) || cf->normal->vy <= 0x800) {
            continue;
        }
        switch (cf->count) {
            case 3:
                near = 0;
                if (!(top < cf->verts[0]->vy && top < cf->verts[1]->vy && top < cf->verts[2]->vy)) {
                    near = 1;
                }
                break;
            case 4:
                near = 0;
                if (!(top < cf->verts[0]->vy && top < cf->verts[1]->vy && top < cf->verts[2]->vy &&
                      top < cf->verts[3]->vy)) {
                    near = 1;
                }
                break;
            default:
                near = 0;
                for (i = 0; i < cf->count; i++) {
                    if (top >= cf->verts[i]->vy) {
                        near = 1;
                        break;
                    }
                }
                break;
        }
        if (near) {
            poly.count = cf->count;
            for (i = 0; i < poly.count; i++) {
                (&poly.v[i])->vx = cf->verts[i]->vx;
                (&poly.v[i])->vy = cf->verts[i]->vy;
                (&poly.v[i])->vz = cf->verts[i]->vz;
            }
            pp = &poly;
            iFriendlyPointInPolyXZ(&pos, pp, &near);
            if (near) {
                EGSGeometryINT_PointProjectOnFacePlaneAlongY(&pos, pp, &hit, &y);
                d = pos.vy - y;
                if (hit && d >= -0x3F && d < *dist) {
                    gobj->move->height = y;
                    *found = 1;
                    *face = (CollisionFace *)cf;
                    *floorY = y;
                    *dist = d;
                }
            }
        }
    }
    return 1;
}

static void iFriendlyGobjUpdateGround(Gobj *gobj) {
    u8 found;
    CollisionFace *face;
    s32 unk20;
    s32 dist;

    if (gobj == NULL || gobj->move == NULL || gobj->move->coll == NULL) {
        return;
    }
    if (gobj->move->coll->mode == COLL_MODE_GRAB) {
        gobj->move->edgeFlags &= ~MOVE_EDGE_AIRBORNE;
        gobj->move->edgeFlags &= ~MOVE_EDGE_NEAR_GROUND;
    } else {
        if (gobj->move->edgeFlags & MOVE_EDGE_GROUND) {
            gobj->move->edgeFlags &= ~MOVE_EDGE_AIRBORNE;
        }
        if (gobj->move->edgeFlags & MOVE_EDGE_FLOOR) {
            gobj->move->edgeFlags &= ~MOVE_EDGE_NEAR_GROUND;
        }
    }
    iFriendlyGobjFindGroundFace(gobj, &found, &face, &unk20, &dist);
    gobj->move->coll->ground = face;
    if (face != NULL && face->count == 3) { /* standing on a triangle */
        gobj->anim->unk00[0xB] |= 0x80;
    } else {
        gobj->anim->unk00[0xB] &= 0x7F;
    }
    if (face != NULL) {
        VECTOR point;
        VECTOR normal;
        MoveInfo *move;

        point.vx = face->verts[0]->vx;
        point.vy = face->verts[0]->vy;
        point.vz = face->verts[0]->vz;
        normal.vx = face->normal->vx;
        normal.vy = face->normal->vy;
        normal.vz = face->normal->vz;
        move = gobj->move;
        move->edgeBase = point;
        move->edgeNormal = normal;
        gobj->move->charMove->drawShadow = ShadowCalculateProjectionMatrix(
            &normal, &gobj->move->charMove->shadowMatrix);
    } else {
        gobj->move->charMove->drawShadow = 0;
    }
    if (found && dist <= 0x40 && gobj->move->coll->mode != COLL_MODE_GRAB &&
        !(gobj->move->edgeFlags & MOVE_EDGE_FLOOR) && face->normalBuf[1] < 0xB50) {
        gobj->move->edgeFlags &= ~MOVE_EDGE_AIRBORNE;
        gobj->move->edgeFlags |= MOVE_EDGE_NEAR_GROUND;
    } else if (!found || dist > 0x40) {
        if (gobj->move->coll->mode != COLL_MODE_GRAB &&
            !(gobj->move->edgeFlags & MOVE_EDGE_GROUND)) {
            gobj->move->edgeFlags |= MOVE_EDGE_AIRBORNE;
            gobj->move->edgeFlags &= ~MOVE_EDGE_NEAR_GROUND;
        }
    }
}

s32 FriendlyGobjGetReferenceY(Gobj *gobj, u8 useMove) {
    VECTOR a;
    VECTOR b;
    VECTOR c;
    CollisionInfo *ride;
    GameObjectAnim *anim;
    s32 floorY;

    ride = NULL;
    if (gobj != NULL && gobj->move != NULL) {
        if (gobj->move->coll != NULL) {
            ride = gobj->move->coll;
        }
    }
    if (gobj->cas->active == 8) {
        if ((u8)(gobj->kind - 1) < 2 &&
            ((anim = (GameObjectAnim *)gobj->anim)->model->flags & GOBJ_MODEL_FLAG_400000) &&
            !(anim->unk00[8] & 0x10) && gobj->move != NULL && ride != NULL && ride->mode == COLL_MODE_GRAB &&
            ride->grab != NULL && (ride->grab->bone == 8 || ride->grab->bone == 2)) {
            a.vx = anim->frames[ride->grab->bone]->matrix.t[0];
            a.vy = gobj->anim->frames[ride->grab->bone]->matrix.t[1];
            a.vz = gobj->anim->frames[ride->grab->bone]->matrix.t[2];
            a.vy = -a.vy;
            return a.vy - 0xD0;
        }
        b.vx = gobj->anim->frames[8]->matrix.t[0];
        b.vy = gobj->anim->frames[8]->matrix.t[1];
        b.vz = gobj->anim->frames[8]->matrix.t[2];
        b.vy = -b.vy;
        c.vx = gobj->anim->frames[8]->matrix.t[0];
        c.vy = gobj->anim->frames[8]->matrix.t[1];
        c.vz = gobj->anim->frames[8]->matrix.t[2];
        c.vy = -c.vy;
        if (b.vy < c.vy) {
            return c.vy - 0xD0;
        }
        return b.vy - 0xD0;
    }
    floorY = gobj->move->height;
    a = gobj->move->lowest;
    a.vy -= 9;
    if ((gobj->cas->flags & 0x9000) || gobj->cas->active == 4 || gobj->cas->active == 10 ||
        (gobj->cas->flags & 0x800000) || (gobj->move->edgeFlags & MOVE_EDGE_AIRBORNE) ||
        floorY == MOVE_NO_GROUND || a.vy - floorY > 0x40 || (ride != NULL && ride->mode == COLL_MODE_GRAB)) {
        if (useMove) {
            return a.vy;
        }
        b = gobj->move->translation.cur.pos;
        return b.vy - 0x69;
    }
    return floorY;
}

static void iFriendlyFaceSortEdge(void *arg0, FaceCollect *c, FoundFace *face) {
    s32 ref;
    s32 mid;
    s32 sum;
    s32 lo;
    s32 hi;

    ref = c->ref.vy;
    sum = face->p0.vy + face->p1.vy;
    if (sum >= 0) {
        mid = (sum >> 1) - ref;
    } else {
        mid = -(-sum >> 1) - ref;
    }
    if (face->p0.vy < face->p1.vy) {
        lo = face->p0.vy - ref;
        hi = face->p1.vy - ref;
    } else {
        lo = face->p1.vy - ref;
        hi = face->p0.vy - ref;
    }
    if (lo <= 0x20 && hi >= -0x80 && c->groups[0].count < 16) {
        c->groups[0].faces[c->groups[0].count++] = face;
        face->midY = mid;
    }
}

/* Shares its prologue with iFriendlyFaceSortEdge. */
#define FACE_LIST_ADD(list)                     \
    if ((list).count >= 16) {                   \
        return;                                 \
    }                                           \
    (list).faces[(list).count++] = face;        \
    face->midY = mid;

static void iFriendlyFaceSort(void *arg0, FaceCollect *c, FoundFace *face) {
    s32 ref;
    s32 mid;
    s32 sum;
    s32 lo;
    s32 hi;

    ref = c->ref.vy;
    sum = face->p0.vy + face->p1.vy;
    if (sum >= 0) {
        mid = (sum >> 1) - ref;
    } else {
        mid = -(-sum >> 1) - ref;
    }
    if (face->p0.vy < face->p1.vy) {
        lo = face->p0.vy - ref;
        hi = face->p1.vy - ref;
    } else {
        lo = face->p1.vy - ref;
        hi = face->p0.vy - ref;
    }
    if (face->kind >= 3 && ((c->vel[1] >= 0 && hi >= 200 && lo <= c->vel[1] + 0xD8) ||
                            (hi >= c->vel[1] + 200 && lo <= 0xD8))) {
        FACE_LIST_ADD(c->groups[3]);
    } else if (face->kind >= 2 && lo < 0x50) {
        if (lo <= 0x20 && hi >= -0x80) {
            FACE_LIST_ADD(c->groups[0]);
        }
        FACE_LIST_ADD(c->groups[1]);
    } else if (face->kind >= 2 && hi >= 0x50 && lo <= 0xC8) {
        FACE_LIST_ADD(c->groups[2]);
    } else if (face->kind >= 3 && hi >= 0xD8 && lo <= 0x1A0) {
        FACE_LIST_ADD(c->groups[4]);
    }
}

/* FriendlyDot for the facing test. */
static inline void FriendlyFacing(s32 *a, s32 *b, s32 *out) {
    VECTOR unused; /* never used, but gives the inline a 16-byte frame: that is what puts dist after it on the stack */
    *out = EGSMathFIXMul(a[0], b[0]) + EGSMathFIXMul(a[1], b[1]) + EGSMathFIXMul(a[2], b[2]);
}

/* *out = a . b (4.12 fixed point). */
static inline void FriendlyDot(s32 *a, s32 *b, s32 *out) {
    *out = EGSMathFIXMul(a[0], b[0]) + EGSMathFIXMul(a[1], b[1]) + EGSMathFIXMul(a[2], b[2]);
}

/* *out = signed distance of pos from the plane through p with normal n. */
static inline void FriendlyPlaneDist(VECTOR *pos, VECTOR *p, VECTOR *n, s32 *out) {
    VECTOR rel;

    rel.vx = pos->vx - p->vx;
    rel.vy = pos->vy - p->vy;
    rel.vz = pos->vz - p->vz;
    FriendlyDot(&rel.vx, &n->vx, out);
}

/* Is pos (XZ) on the inner side of the edge a-b of a face with normal n? */
static inline void FriendlyInsideEdge(VECTOR *a, VECTOR *b, VECTOR *pos, VECTOR *n, u8 *out) {
    struct {
        s32 edge, rel;
    } cross;

    cross.edge = -n->vx * b->vz - -n->vz * b->vx;
    cross.rel = (pos->vz - a->vz) * -n->vx - (pos->vx - a->vx) * -n->vz;
    if (cross.edge > 0) {
        *out = cross.rel >= 0 && !(cross.edge < cross.rel);
    } else if (cross.edge < 0) {
        *out = cross.rel <= 0 && !(cross.rel < cross.edge);
    } else {
        *out = 0;
    }
}

#define FACE_LIST_DROP(g, i)                              \
    {                                                     \
        FoundFace *_t = (g)->faces[i];                    \
        (g)->faces[i] = (g)->faces[(g)->count - 1];       \
        (g)->faces[(g)->count - 1] = _t;                  \
        (g)->count--;                                     \
    }

/*
 * Keep the faces of g that face c's direction and lie within g's distance
 * range of c->pos; g->best becomes the most facing one.
 */
static void iFriendlyFaceGroupFindBest(Gobj *gobj, FaceCollect *c, FaceGroup *g) {
    VECTOR p;
    VECTOR n;
    VECTOR a;
    VECTOR b;
    VECTOR pos;
    VECTOR n2;
    s32 facing;
    s32 dist;
    u8 inside;
    FoundFace *face;
    FoundFace *best;
    s32 bestFacing;
    s32 i;

    bestFacing = 0x7FFFFFFF;
    best = NULL;
    inside = 0;
    for (i = 0; i < g->count;) {
        face = g->faces[i];
        FriendlyFacing(c->dir, &face->normal.vx, &facing);
        if (facing < g->facingMin || facing > g->facingMax) {
            FACE_LIST_DROP(g, i);
            continue;
        }
        face->facing = facing;
        p = face->p0;
        n = face->normal;
        FriendlyPlaneDist(&c->pos, &p, &n, &dist);
        if (dist < g->distMin || dist > g->distMax) {
            FACE_LIST_DROP(g, i);
            continue;
        }
        i++;
    }
    for (i = 0; i < g->count;) {
        face = g->faces[i];
        a = face->p0;
        b = face->dir;
        pos = c->pos;
        n2 = face->normal;
        FriendlyInsideEdge(&a, &b, &pos, &n2, &inside);
        if (!inside) {
            FACE_LIST_DROP(g, i);
            continue;
        }
        i++;
    }
    for (i = 0; i < g->count; i++) {
        face = g->faces[i];
        if (best == NULL || face->facing < bestFacing) {
            best = face;
            bestFacing = face->facing;
        }
    }
    if (best != NULL) {
        gobj->move->edgeFlags |= 1 << g->flagBit;
        g->best = best;
    } else {
        gobj->move->edgeFlags &= ~(1 << g->flagBit);
    }
}

/*
 * Like iFriendlyFaceGroupFindBest, but also work out whether c's position is inside each
 * face's left/right edge (from the two probe points when Gabe is climbing,
 * else from points one unit along the face); faces inside neither are dropped.
 * The best face's left/right flags (or those of faces nearly parallel to it)
 * set g's leftBit/rightBit in move->edgeFlags.
 */
static void iFriendlyFaceGroupFindBestSided(Gobj *gobj, FaceCollect *c, FaceGroup *g) {
    VECTOR p;
    VECTOR n;
    VECTOR a;
    VECTOR b;
    VECTOR pos;
    VECTOR n2;
    VECTOR dir;
    s32 facing;
    s32 dist;
    s32 len;
    s32 dot;
    FoundFace *face;
    FoundFace *best;
    s32 bestFacing;
    u8 left;
    u8 right;
    s32 i;

    bestFacing = 0x7FFFFFFF;
    left = 0;
    i = 0;
    right = 0;
    best = NULL;
    while (i < g->count) {
        face = g->faces[i];
        FriendlyFacing(c->dir, &face->normal.vx, &facing);
        if (facing < g->facingMin || facing > g->facingMax) {
            FACE_LIST_DROP(g, i);
            continue;
        }
        face->facing = facing;
        p = face->p0;
        n = face->normal;
        FriendlyPlaneDist(&c->pos, &p, &n, &dist);
        if (dist < g->distMin || dist > g->distMax) {
            FACE_LIST_DROP(g, i);
            continue;
        }
        i++;
    }
    for (i = 0; i < g->count;) {
        face = g->faces[i];
        a = face->p0;
        b = face->dir;
        if (gobj->cas->active == 8 && g == &c->groups[3]) {
            pos = c->probeLeft;
            n2 = face->normal;
            FriendlyInsideEdge(&a, &b, &pos, &n2, &face->left);
            pos = c->probeRight;
            n2 = face->normal;
            FriendlyInsideEdge(&a, &b, &pos, &n2, &face->right);
        } else {
            dir.vx = b.vx;
            dir.vy = 0;
            dir.vz = b.vz;
            EGSMath_VectorModulus(&dir, &len);
            len = 0x10000 / len;
            dir.vx = EGSMathFIXMul(dir.vx, len);
            dir.vy = EGSMathFIXMul(dir.vy, len);
            dir.vz = EGSMathFIXMul(dir.vz, len);
            pos.vx = c->pos.vx - dir.vx;
            pos.vy = c->pos.vy - dir.vy;
            pos.vz = c->pos.vz - dir.vz;
            n2 = face->normal;
            FriendlyInsideEdge(&a, &b, &pos, &n2, &face->left);
            pos.vx = c->pos.vx + dir.vx;
            pos.vy = c->pos.vy + dir.vy;
            pos.vz = c->pos.vz + dir.vz;
            n2 = face->normal;
            FriendlyInsideEdge(&a, &b, &pos, &n2, &face->right);
        }
        if (*(u16 *)&face->left == 0) { /* neither left nor right */
            FACE_LIST_DROP(g, i);
            continue;
        }
        i++;
    }
    for (i = 0; i < g->count; i++) {
        face = g->faces[i];
        if (best == NULL || face->facing < bestFacing) {
            best = face;
            bestFacing = face->facing;
        }
    }
    if (best != NULL) {
        left = best->left;
        right = best->right;
        for (i = 0; i < g->count && (!left || !right); i++) {
            face = g->faces[i];
            if (face != best) {
                FriendlyDot(&face->normal.vx, &best->normal.vx, &dot);
                if (dot >= 0xB50) {
                    if (!left) {
                        left = face->left;
                    }
                    if (!right) {
                        right = face->right;
                    }
                }
            }
        }
    }
    gobj->move->edgeFlags &= ~(1 << g->leftBit);
    gobj->move->edgeFlags &= ~(1 << g->rightBit);
    if (best != NULL) {
        gobj->move->edgeFlags |= 1 << g->flagBit;
        if (left) {
            gobj->move->edgeFlags |= 1 << g->leftBit;
        }
        if (right) {
            gobj->move->edgeFlags |= 1 << g->rightBit;
        }
        g->best = best;
    } else {
        gobj->move->edgeFlags &= ~(1 << g->flagBit);
    }
}

/* Turn each found edge into a 0x40-high fake wall face pushed 8 units out along its normal. */
static void iFriendlyGobjAddEdgeWalls(Gobj *gobj, FaceCollect *c) {
    FriendlyPoly poly;
    VECTOR a;
    VECTOR b;
    VECTOR n;
    VECTOR off;
    FoundFace **edges;
    int i;
    int count;

    if (JoystickGobjShouldCollideWithEdges(gobj)) {
        count = c->groups[0].count;
        poly.count = 4;
        edges = c->groups[0].faces;
        for (i = 0; i < count; i++) {
            a = edges[i]->p0;
            b = edges[i]->p1;
            n = edges[i]->normal;
            off.vx = EGSMathFIXMul(n.vx, 8);
            off.vy = EGSMathFIXMul(n.vy, 8);
            off.vz = EGSMathFIXMul(n.vz, 8);
            a.vx += off.vx;
            a.vy += off.vy;
            a.vz += off.vz;
            b.vx += off.vx;
            b.vy += off.vy;
            b.vz += off.vz;
            poly.v[0] = b;
            poly.v[1] = a;
            poly.v[2] = a;
            poly.v[3] = b;
            poly.v[2].vy += 0x40;
            poly.v[3].vy += 0x40;
            poly.nx = -n.vx;
            poly.ny = -n.vy;
            poly.nz = -n.vz;
            CollisionGobjAddFakeFace(gobj, &poly, 0);
        }
    }
}

static void iFriendlyFindBestEdge(Gobj *gobj, FaceCollect *c) {
    int i;
    FoundFace *face;

    for (i = 0; i < c->groups[0].count; i++) {
        face = c->groups[0].faces[i];
        if (face->kind < 2) {
            c->groups[0].faces[i] = c->groups[0].faces[c->groups[0].count - 1];
            c->groups[0].faces[c->groups[0].count - 1] = face;
            c->groups[0].count--;
        }
    }
    iFriendlyFaceGroupFindBest(gobj, c, &c->groups[0]);
}

static void iFriendlyFindBestLowFace(Gobj *gobj, FaceCollect *c) {
}

static void iFriendlyFindBestMidFace(Gobj *gobj, FaceCollect *c) {
    iFriendlyFaceGroupFindBestSided(gobj, c, &c->groups[2]);
}

static void iFriendlyFindBestJumpFace(Gobj *gobj, FaceCollect *c) {
    iFriendlyFaceGroupFindBestSided(gobj, c, &c->groups[3]);
}

static void iFriendlyFindBestHighFace(Gobj *gobj, FaceCollect *c) {
    iFriendlyFaceGroupFindBestSided(gobj, c, &c->groups[4]);
}

#define FIX_TO_INT(x) ((x) >= 0 ? (x) >> 12 : -(-(x) >> 12))
void GTEMath_VectorNormal(VECTOR *in, VECTOR *out);

/* As iFriendlyGobjSortFoundFaces, everything goes through c = &mFaceCollect.  The edgeFlags choice is a real
 * if/else: its join label ends cse's path, so cf (&f->face) is opaque afterwards (count,
 * normal and verts are read through cf, and flags is re-masked).  k (the second vertex)
 * is its own variable, not the dedupe loop's j. */
/*
 * Fill mFaceCollect for gobj: position, probes, direction and velocity, then
 * collect the flagged edges of its face list as found faces (deduplicated)
 * and sort them into the first group.
 */
static void iFriendlyGobjCollectEdges(Gobj *gobj) {
    FaceCollect *c;
    CollisionFace *cf;
    CollisionFaceNode *f;
    FoundFace *found;
    SVECTOR **verts;
    VECTOR normal;
    VECTOR v;
    u8 *edgeFlags;
    u8 flags;
    s32 n;
    s32 i;
    s32 j;
    s32 k;

    c = &mFaceCollect;
    c->foundCount = 0;
    c->pos = gobj->move->translation.cur.pos;
    c->probeLeft.vx = gobj->anim->frames[8]->matrix.t[0];
    c->probeLeft.vy = gobj->anim->frames[8]->matrix.t[1];
    c->probeLeft.vz = gobj->anim->frames[8]->matrix.t[2];
    c->probeLeft.vy = -c->probeLeft.vy;
    c->probeRight.vx = gobj->anim->frames[2]->matrix.t[0];
    c->probeRight.vy = gobj->anim->frames[2]->matrix.t[1];
    c->probeRight.vz = gobj->anim->frames[2]->matrix.t[2];
    c->probeRight.vy = -c->probeRight.vy;
    c->ref = c->pos;
    c->ref.vy = FriendlyGobjGetReferenceY(gobj, 0);
    c->dir[0] = gobj->anim->frame->matrix.m[0][2];
    c->dir[1] = gobj->anim->frame->matrix.m[1][2];
    c->dir[2] = gobj->anim->frame->matrix.m[2][2];
    c->dir[1] = -c->dir[1];
    c->vel[0] = gobj->move->translation.next.vel.vx + gobj->move->translation.next.accel.vx;
    c->vel[1] = gobj->move->translation.next.vel.vy + gobj->move->translation.next.accel.vy;
    c->vel[2] = gobj->move->translation.next.vel.vz + gobj->move->translation.next.accel.vz;
    c->vel[0] = FIX_TO_INT(c->vel[0]);
    c->vel[1] = FIX_TO_INT(c->vel[1]);
    c->vel[2] = FIX_TO_INT(c->vel[2]);
    for (f = gobj->anim->faceList; f != NULL; f = f->next) {
        flags = *f->face.edgeFlags;
        cf = &f->face;
        if (flags == 0) {
            continue;
        }
        if (f->face.count == 4) {
            edgeFlags = f->face.edgeFlags - 1;
        } else {
            edgeFlags = f->face.edgeFlags - 12;
        }
        if (*edgeFlags & MOVE_EDGE_LEDGE) {
            continue;
        }
        n = cf->count;
        normal.vx = cf->normal->vx;
        normal.vy = cf->normal->vy;
        normal.vz = cf->normal->vz;
        verts = cf->verts;
        for (i = 0; i < n; i++) {
            if (!((flags >> (i * 2)) & 3)) {
                continue;
            }
            if (c->foundCount >= 32) {
                return;
            }
            found = &c->found[c->foundCount];
            k = i + 1;
            if (k == n) {
                k = 0;
            }
            if (normal.vy > 0x800) {
                found->p0.vx = verts[i]->vx;
                found->p0.vy = verts[i]->vy;
                found->p0.vz = verts[i]->vz;
                found->p1.vx = verts[k]->vx;
                found->p1.vy = verts[k]->vy;
                found->p1.vz = verts[k]->vz;
            } else {
                found->p0.vx = verts[k]->vx;
                found->p0.vy = verts[k]->vy;
                found->p0.vz = verts[k]->vz;
                found->p1.vx = verts[i]->vx;
                found->p1.vy = verts[i]->vy;
                found->p1.vz = verts[i]->vz;
            }
            found->dir.vx = found->p1.vx - found->p0.vx;
            found->dir.vy = found->p1.vy - found->p0.vy;
            found->dir.vz = found->p1.vz - found->p0.vz;
            for (j = 0; j < c->foundCount; j++) {
                if (c->found[j].p0.vx == found->p0.vx && c->found[j].p0.vy == found->p0.vy &&
                    c->found[j].p0.vz == found->p0.vz && c->found[j].p1.vx == found->p1.vx &&
                    c->found[j].p1.vy == found->p1.vy && c->found[j].p1.vz == found->p1.vz) {
                    break;
                }
            }
            if (j < c->foundCount) {
                continue;
            }
            v.vx = -found->dir.vz;
            v.vy = 0;
            v.vz = found->dir.vx;
            GTEMath_VectorNormal(&v, &found->normal);
            found->kind = (flags >> (i * 2)) & 3;
            c->foundCount++;
        }
    }
    c->groups[0].count = 0;
    for (i = 0; i < c->foundCount; i++) {
        iFriendlyFaceSortEdge(gobj, c, &c->found[i]);
    }
    iFriendlyGobjAddEdgeWalls(gobj, c);
}

/* All accesses go through c, set at the top: cse folds (plus c k) to constant addresses at
 * use time, so expand never forces a D+k address into a pseudo and use_related_value has no
 * D+0x1F4 register to tie the later addresses to. */
static void iFriendlyGobjSortFoundFaces(Gobj *gobj) {
    FaceCollect *c;
    int i;

    c = &mFaceCollect;
    c->pos = gobj->move->translation.cur.pos;
    c->probeLeft.vx = gobj->anim->frames[8]->matrix.t[0];
    c->probeLeft.vy = gobj->anim->frames[8]->matrix.t[1];
    c->probeLeft.vz = gobj->anim->frames[8]->matrix.t[2];
    c->probeLeft.vy = -c->probeLeft.vy;
    c->probeRight.vx = gobj->anim->frames[2]->matrix.t[0];
    c->probeRight.vy = gobj->anim->frames[2]->matrix.t[1];
    c->probeRight.vz = gobj->anim->frames[2]->matrix.t[2];
    c->probeRight.vy = -c->probeRight.vy;
    c->ref = c->pos;
    c->ref.vy = FriendlyGobjGetReferenceY(gobj, 0);
    c->dir[0] = gobj->anim->frame->matrix.m[0][2];
    c->dir[1] = gobj->anim->frame->matrix.m[1][2];
    c->dir[2] = gobj->anim->frame->matrix.m[2][2];
    c->dir[1] = -c->dir[1];
    c->vel[0] = gobj->move->translation.next.vel.vx + gobj->move->translation.next.accel.vx;
    c->vel[1] = gobj->move->translation.next.vel.vy + gobj->move->translation.next.accel.vy;
    c->vel[2] = gobj->move->translation.next.vel.vz + gobj->move->translation.next.accel.vz;
    c->vel[0] = FIX_TO_INT(c->vel[0]);
    c->vel[1] = FIX_TO_INT(c->vel[1]);
    c->vel[2] = FIX_TO_INT(c->vel[2]);
    c->groups[0].count = 0;
    c->groups[1].count = 0;
    c->groups[2].count = 0;
    c->groups[3].count = 0;
    c->groups[4].count = 0;
    for (i = 0; i < c->foundCount; i++) {
        iFriendlyFaceSort(gobj, c, &c->found[i]);
    }
    iFriendlyFindBestEdge(gobj, c);
    iFriendlyFindBestLowFace(gobj, c);
    iFriendlyFindBestMidFace(gobj, c);
    iFriendlyFindBestJumpFace(gobj, c);
    iFriendlyFindBestHighFace(gobj, c);
}

u8 FriendlyGobjGetFoundEdge(Gobj *gobj, s32 kind) {
    FaceGroup *slots;
    FoundFace *edge;
    CharacterMovement *info;

    slots = mFaceCollect.groups;
    edge = NULL;
    if (gobj == NULL) {
        goto fail;
    }
    if (gobj->move == NULL) {
        return 0;
    }
    if (gobj->move->charMove == NULL) {
        return 0;
    }
    info = gobj->move->charMove;
    switch (kind) {
        case FRIENDLY_EDGE_LEDGE:
            edge = slots[0].best;
            break;
        case FRIENDLY_EDGE_LOW:
            edge = slots[1].best;
            break;
        case FRIENDLY_EDGE_MID:
            edge = slots[2].best;
            break;
        case FRIENDLY_EDGE_JUMP:
            edge = slots[3].best;
            break;
        case FRIENDLY_EDGE_HIGH:
            edge = slots[4].best;
            break;
    }
    if (edge == NULL) {
    fail:
        return 0;
    }
    info->foundEdge.pt = edge->p0;
    info->foundEdge.dir = edge->dir;
    info->foundEdge.normal = edge->normal;
    return 1;
}

void FriendlyGobjNegateFaceListYs(Gobj *gobj) {
    SPAD_ENTER();
    iFriendlyGobjNegateFaceListYs(gobj, 0);
    SPAD_LEAVE_NOP();
}

void FriendlyGobjUnNegateFaceListYs(Gobj *gobj) {
    SPAD_ENTER();
    iFriendlyGobjNegateFaceListYs(gobj, 1);
    SPAD_LEAVE_NOP();
}

void FriendlyGobjCollectGameObjectBoxFaces(Gobj *gobj) {
    iFriendlyGobjCollectGameObjectBoxFaces(gobj);
}

void FriendlyGobjUpdateBeforeCollision(Gobj *gobj) {
    MoveInfo *move;
    VECTOR v;

    SPAD_ENTER();
    iFriendlyGobjCollectEdges(gobj);
    SPAD_LEAVE();
    move = gobj->move;
    if ((move->edgeFlags & MOVE_EDGE_AIRBORNE) || (gobj->cas->flags & 0x1000)) {
        v = move->lowest;
        gobj->move->highest = v;
    }
}

void FriendlyGobjUpdateAfterCollision(Gobj *gobj) {
    iFriendlyGobjCollideHotBoxes(gobj);
    SPAD_ENTER();
    iFriendlyGobjUpdateGround(gobj);
    SPAD_LEAVE();
    SPAD_ENTER();
    iFriendlyGobjSortFoundFaces(gobj);
    SPAD_LEAVE();
    SPAD_ENTER();
    CollisionClearFakeFaces();
    SPAD_LEAVE_NOP();
}

void FriendlyPreparePlayerAndCameraFaceListsBeforeUse(u8 collect) {
    Gobj camera;
    GameObjectAnim *anim;

    if (gObjPlayer != NULL) {
        FriendlyGobjNegateFaceListYs(gObjPlayer);
        if (collect) {
            FriendlyGobjCollectGameObjectBoxFaces(gObjPlayer);
        }
    }
    anim = &gCameraAnim;
    if ((u32)anim->faceList > 0x80000000) {
        camera.anim = anim;
        FriendlyGobjNegateFaceListYs(&camera);
    }
}

void FriendlyRevertPlayerAndCameraFaceListsAfterUse(void) {
    Gobj camera;
    GameObjectAnim *anim;

    if (gObjPlayer != NULL) {
        FriendlyGobjUnNegateFaceListYs(gObjPlayer);
    }
    anim = &gCameraAnim;
    if ((u32)anim->faceList > 0x80000000) {
        camera.anim = anim;
        FriendlyGobjUnNegateFaceListYs(&camera);
    }
}
