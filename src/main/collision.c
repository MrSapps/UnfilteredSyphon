#include "common.h"
#include "system.h"
#include "level.h"
#include "gameobj.h"
#include "gobj.h"
#include "egsmath.h"
#include "collision.h"
#include "friendly.h"
#include "joystick.h"
#include "movement.h"
#include "egsdisp.h"
#include "camera.h"
#include "gamecam.h"

/* A polygon flattened onto its dominant plane (x/z hold the two kept axes). */
typedef struct CollPoly2D {
    /* 0x00 */ s32 count;
    /* 0x04 */ VECTOR v[5];
} CollPoly2D;

/* A moving sphere tested against one face. */
typedef struct CollisionProbe {
    /* 0x00 */ VECTOR pos;
    /* 0x10 */ s32 radius;
    /* 0x14 */ VECTOR move;
    /* 0x24 */ CollisionFace *poly;
    /* 0x28 */ s32 frontTolerance; /* hits faces up to this far (<< 12) beyond the sphere... */
    /* 0x2C */ s32 backTolerance;  /* ...and with the center this far behind them */
    /* 0x30 */ s32 edgeTolerance;  /* contact may be this far outside the face's edges (<< 12) */
    /* 0x34 */ s32 slideLimit;     /* approach speed up to which the sphere is pushed out and slides */
    /* 0x38 */ u8 hit;
    /* 0x3C */ s32 dist;      /* signed distance of pos from the plane, << 12 */
    /* 0x40 */ s32 planeDist; /* -(move . normal) */
    /* 0x44 */ VECTOR contact;
    /* 0x54 */ VECTOR response;       /* correction of the move: moveCorrection + depenetration */
    /* 0x64 */ VECTOR moveCorrection; /* cancels the move into the face */
    /* 0x74 */ VECTOR depenetration;  /* pushes the sphere out of the face */
} CollisionProbe;

s32 EGSFrameSetPosition(EGSFrame *frame, EGSFrame *ref, VECTOR *pos);
s32 EGSFrameSetOrientation(EGSFrame *frame, s32 arg1, VECTOR *dir, s32 roll);
s32 EGSMathINT_SolveLinear2VectorEquationForParameters(VECTOR *v, s32 *out);

/* The camera frame. */
#define CAM_FRAME gCamera->display->frame
/* 12.12 fixed point dot product. */
#define DOT_FIX(a, b) (EGSMathFIXMul((a).vx, (b).vx) + EGSMathFIXMul((a).vy, (b).vy) + EGSMathFIXMul((a).vz, (b).vz))

s32 EGSMathFIX_VectorClipToLength(VECTOR *v, s32 length, VECTOR *out);
#define HALVE(x) ((x) >= 0 ? (x) >> 1 : -(-(x) >> 1))
/* libgte.h */
#define copyVector(v0, v1) (v0)->vx = (v1)->vx, (v0)->vy = (v1)->vy, (v0)->vz = (v1)->vz

/* MIN(m, 0) - r, written so that it does not fold to a MIN_EXPR */
#define EXTEND_DOWN(m, r) ((m) <= 0 ? (m) - (r) : -(r))
#define MAX(a, b) ((a) < (b) ? (b) : (a))
/* same, but folds to a MAX_EXPR before any surrounding arithmetic is distributed into it */
#define MAXF(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* Axis-aligned box swept by a probe. */
typedef struct CollBox {
    VECTOR min;
    VECTOR max;
} CollBox;

/* Scratch for the 2/3-plane solve in CollisionSolveContactPlanes (bss). */
static VECTOR mSolvePlanes[4];
static s32 mSolveParams[6];
s32 EGSMathINT_SolveLinear3VectorEquationForParameters(VECTOR *v, s32 *out);
s32 EGSMath_VectorModulus(VECTOR *v, s32 *out);

#define GOBJ_GRABBING(obj) \
    ((obj) != NULL && (obj)->move != NULL && (obj)->move->coll != NULL && (obj)->move->coll->mode == COLL_MODE_GRAB)

#define FIX_TO_INT(x) ((x) >= 0 ? (x) >> 12 : -(-(x) >> 12))
#define IABS(x) ((x) >= 0 ? (x) : -(x)) /* folds to an abs insn */

/* Octagonal approximation of the length of (x, z). */
#define APPROX_LEN(vx, vz) ({                   \
    s32 x_ = IABS(vx);                           \
    s32 z_ = IABS(vz);                           \
    s32 sum_ = x_ + z_;                         \
    s32 diff_ = x_ - z_;                        \
    s32 half_ = sum_ >> 1;                      \
    s32 quarter_ = sum_ >> 2;                   \
    if (diff_ < 0) {                            \
        diff_ = z_ - x_;                        \
    }                                           \
    if (diff_ < half_) {                        \
        sum_ -= quarter_;                       \
    } else if (diff_ <= half_ + quarter_) {     \
        sum_ -= sum_ >> 3;                      \
    }                                           \
    sum_;                                       \
})

static const VECTOR sCollisionZeroVector = { 0, 0, 0, 0 }; /* this TU's whole .rdata */

void EGSFrameTransformPoint(VECTOR *in, EGSFrame *frame, EGSFrame *ref, VECTOR *out);
s32 MovementBasicInfoReset(MovementBasicInfo *info, VECTOR *pos);
void CollisionProbeTestPlane(CollisionProbe *p);
static u8 CollPolyContainsPoint(VECTOR *pt, CollisionFace *poly, s32 tol);
void CollisionProbeGetResponse(CollisionProbe *p);
s8 *CASGetHipMotion(s16 id);
u8 JoystickGobjIsInFullRetreat(Gobj *gobj);
s32 EGSFrameTransformVector(VECTOR *in, EGSFrame *frame, EGSFrame *ref, VECTOR *out);
s32 MovementBasicInfoUpdate(MovementBasicInfo *info, VECTOR *pos);
s32 MovementBasicInfoUpdateCurrent(MovementBasicInfo *info);
s32 EGSMath_VectorModulus(VECTOR *v, s32 *out);
s32 EGSMathINT_VectorScaleToLength(VECTOR *v, s32 length, VECTOR *out);
s32 CollisionGobjUpdateDetectorPositions(Gobj *obj);
s32 CollisionGobjUpdateHoldDetector(Gobj *obj, u8 attach);
void CollisionDetectorCollideFaces(Gobj *obj, CollisionDetector *det, s32 slideLimit, CollisionContact **contacts, s32 *count);
static s32 CollisionGobjUpdateModeGrab(Gobj *obj);
static s32 CollisionGobjUpdateModePhysics(Gobj *obj);
s32 CollisionGobjUpdateFallFlags(Gobj *obj);
void CollisionGobjApplyAngularFriction(Gobj *obj);
s32 MovementGobjUpdatePosition(Gobj *obj, s32 a, s32 b);
s32 CollisionDetectorInitParams(CollisionDetector *det, CollisionDetectorParams *params, Gobj *ref);
s32 CollisionDetectorAddToList(CollisionDetector *det, s32 pos, CollisionDetector **list);
s32 CollisionDetectorRemoveFromList(CollisionDetector *det, CollisionDetector **list);
s32 CollisionGobjSetModeGrab(Gobj *obj, CollisionGrab *grab);
s32 CollisionGobjSetMode(Gobj *obj, s32 *mode);
u8 CollisionGobjGetInfo(Gobj *obj, CollisionInfo **out);
void OuterProduct0(VECTOR *a, VECTOR *b, VECTOR *out);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR *a, VECTOR *b, s32 *dist);
u8 ShadowCalculateProjectionMatrix(VECTOR *normal, void *out);

/* Tests mask in the aligned word holding the (possibly unaligned) halfword at p. */
static inline s32 FlagWordTest(void *p, u32 mask) {
    u32 a = (u32)p;
    s32 sh = 0;

    if (a & 3) {
        sh = (a & 3) * 8;
        a &= ~3;
    }
    return *(u32 *)a & (mask << sh);
}

/* The detector the object is carried by: the held one, else the one it rests on. */
static inline CollisionDetector *CollisionInfoActiveDetector(CollisionInfo *info) {
    CollisionDetector *d = info->hold;
    if (d == NULL) {
        d = info->support;
    }
    return d;
}

void CollisionProbeTestPlane(CollisionProbe *p) {
    VECTOR n;
    VECTOR m;
    VECTOR rel;
    VECTOR a;
    VECTOR b;
    s32 planeDist;
    s32 dist;
    s32 ratio;
    s32 r;

    /* memory-resident scalars: the original took their addresses somewhere */
    (void)&planeDist;
    (void)&dist;
    (void)&ratio;
    p->hit = 0;
    n.vx = p->poly->normal->vx;
    n.vy = p->poly->normal->vy;
    n.vz = p->poly->normal->vz;
    m.vx = FIX_TO_INT(p->move.vx);
    m.vy = FIX_TO_INT(p->move.vy);
    m.vz = FIX_TO_INT(p->move.vz);
    planeDist = -(m.vx * n.vx + m.vy * n.vy + m.vz * n.vz);
    if (planeDist >= -0x54C0) {
        rel.vx = p->pos.vx - p->poly->verts[0]->vx;
        rel.vy = p->pos.vy - p->poly->verts[0]->vy;
        rel.vz = p->pos.vz - p->poly->verts[0]->vz;
        dist = rel.vx * n.vx + rel.vy * n.vy + rel.vz * n.vz;
        rel.vx <<= 12;
        rel.vy <<= 12;
        rel.vz <<= 12;
        r = p->radius << 12;
        if (dist - planeDist - r <= p->frontTolerance && dist >= -p->backTolerance) {
            p->hit = 1;
            p->dist = dist;
            p->planeDist = planeDist;
            if (p->slideLimit >= planeDist) {
                a.vx = EGSMathFIXMul(n.vx, planeDist - dist);
                a.vy = EGSMathFIXMul(n.vy, planeDist - dist);
                a.vz = EGSMathFIXMul(n.vz, planeDist - dist);
                b.vx = p->move.vx + a.vx;
                b.vy = p->move.vy + a.vy;
                b.vz = p->move.vz + a.vz;
            } else {
                ratio = EGSMathFIXDiv(dist, planeDist);
                b.vx = EGSMathFIXMul(p->move.vx, ratio);
                /* the const read lets the b.vx store sink past this load, as in the original */
                b.vy = EGSMathFIXMul(((const VECTOR *)&p->move)->vy, ratio);
                b.vz = EGSMathFIXMul(p->move.vz, ratio);
            }
            p->contact.vx = rel.vx + b.vx;
            p->contact.vy = rel.vy + b.vy;
            p->contact.vz = rel.vz + b.vz;
        }
    }
}

static s32 CollPoly2DContainsPoint(VECTOR *pt, CollPoly2D *poly, s32 tol) {
    VECTOR edge;
    VECTOR rel;
    s32 dot;
    s32 len;
    s32 i;
    s32 j;

    (void)&dot;
    tol = FIX_TO_INT(tol);
    for (i = 0; i < poly->count; i++) {
        j = i + 1;
        if (j == poly->count) {
            j = 0;
        }
        edge.vx = poly->v[i].vz - poly->v[j].vz;
        edge.vz = poly->v[j].vx - poly->v[i].vx;
        len = APPROX_LEN(edge.vx, edge.vz) > 1 ? APPROX_LEN(edge.vx, edge.vz) : 1;
        rel.vx = pt->vx - poly->v[i].vx;
        rel.vz = pt->vz - poly->v[i].vz;
        dot = rel.vx * edge.vx + rel.vz * edge.vz;
        if (tol * len < dot) {
            return 0;
        }
    }
    return 1;
}

/* Flattens poly onto its dominant axis plane and tests pt against it. */
static u8 CollPolyContainsPoint(VECTOR *pt, CollisionFace *poly, s32 tol) {
    VECTOR p;
    CollPoly2D flat;
    s32 ax;
    s32 ay;
    s32 az;
    s32 max;
    s32 i;

    ax = IABS(poly->normal->vx);
    ay = IABS(poly->normal->vy);
    az = IABS(poly->normal->vz);
    max = MAX(ax, MAX(ay, az));
    flat.count = poly->count;
    if (max == ax) {
        if (poly->normal->vx < 0) {
            p.vx = FIX_TO_INT(pt->vy);
            p.vz = FIX_TO_INT(pt->vz);
            flat.v[0].vx = 0;
            flat.v[0].vz = 0;
            for (i = 1; i < poly->count; i++) {
                flat.v[i].vx = poly->verts[i]->vy - poly->verts[0]->vy;
                flat.v[i].vz = poly->verts[i]->vz - poly->verts[0]->vz;
            }
        } else {
            p.vx = -FIX_TO_INT(pt->vy);
            p.vz = FIX_TO_INT(pt->vz);
            flat.v[0].vx = 0;
            flat.v[0].vz = 0;
            for (i = 1; i < poly->count; i++) {
                flat.v[i].vx = poly->verts[0]->vy - poly->verts[i]->vy;
                flat.v[i].vz = poly->verts[i]->vz - poly->verts[0]->vz;
            }
        }
    } else if (max == ay) {
        if (poly->normal->vy >= 0) {
            p.vx = FIX_TO_INT(pt->vx);
            p.vz = FIX_TO_INT(pt->vz);
            flat.v[0].vx = 0;
            flat.v[0].vz = 0;
            for (i = 1; i < poly->count; i++) {
                flat.v[i].vx = poly->verts[i]->vx - poly->verts[0]->vx;
                flat.v[i].vz = poly->verts[i]->vz - poly->verts[0]->vz;
            }
        } else {
            p.vx = -FIX_TO_INT(pt->vx);
            p.vz = FIX_TO_INT(pt->vz);
            flat.v[0].vx = 0;
            flat.v[0].vz = 0;
            for (i = 1; i < poly->count; i++) {
                flat.v[i].vx = poly->verts[0]->vx - poly->verts[i]->vx;
                flat.v[i].vz = poly->verts[i]->vz - poly->verts[0]->vz;
            }
        }
    } else {
        if (poly->normal->vz < 0) {
            p.vx = FIX_TO_INT(pt->vx);
            p.vz = FIX_TO_INT(pt->vy);
            flat.v[0].vx = 0;
            flat.v[0].vz = 0;
            for (i = 1; i < poly->count; i++) {
                flat.v[i].vx = poly->verts[i]->vx - poly->verts[0]->vx;
                flat.v[i].vz = poly->verts[i]->vy - poly->verts[0]->vy;
            }
        } else {
            p.vx = -FIX_TO_INT(pt->vx);
            p.vz = FIX_TO_INT(pt->vy);
            flat.v[0].vx = 0;
            flat.v[0].vz = 0;
            for (i = 1; i < poly->count; i++) {
                flat.v[i].vx = poly->verts[0]->vx - poly->verts[i]->vx;
                flat.v[i].vz = poly->verts[i]->vy - poly->verts[0]->vy;
            }
        }
    }
    return CollPoly2DContainsPoint(&p, &flat, tol);
}

void CollisionProbeGetResponse(CollisionProbe *p) {
    s32 r = p->radius * 4096;
    s32 plane = p->planeDist;
    SVECTOR *nrm = p->poly->normal;
    s32 dist = p->dist;

    if (p->slideLimit >= plane) {
        VECTOR n;

        n.vx = nrm->vx;
        n.vy = nrm->vy;
        n.vz = nrm->vz;
        p->response.vx = EGSMathFIXMul(n.vx, plane - dist + r);
        p->response.vy = EGSMathFIXMul(n.vy, plane - dist + r);
        p->response.vz = EGSMathFIXMul(n.vz, plane - dist + r);
        p->moveCorrection.vx = EGSMathFIXMul(n.vx, plane);
        p->moveCorrection.vy = EGSMathFIXMul(n.vy, plane);
        p->moveCorrection.vz = EGSMathFIXMul(n.vz, plane);
        p->depenetration.vx = p->response.vx - p->moveCorrection.vx;
        p->depenetration.vy = p->response.vy - p->moveCorrection.vy;
        p->depenetration.vz = p->response.vz - p->moveCorrection.vz;
    } else {
        VECTOR t;
        VECTOR d;

        d.vx = EGSMathFIXDiv(p->move.vx, plane);
        /* the const read lets the previous store sink past this load, as in the original */
        d.vy = EGSMathFIXDiv(((const VECTOR *)&p->move)->vy, plane);
        d.vz = EGSMathFIXDiv(p->move.vz, plane);
        t.vx = EGSMathFIXMul(d.vx, dist - r);
        t.vy = EGSMathFIXMul(d.vy, dist - r);
        t.vz = EGSMathFIXMul(d.vz, dist - r);
        p->response.vx = t.vx - p->move.vx;
        p->response.vy = t.vy - p->move.vy;
        p->response.vz = t.vz - p->move.vz;
        p->moveCorrection = p->response;
        p->depenetration.vx = 0;
        p->depenetration.vy = 0;
        p->depenetration.vz = 0;
    }
}

void CollisionProbeTestPoly(CollisionProbe *p) {
    CollisionProbeTestPlane(p);
    if (p->hit) {
        p->hit = CollPolyContainsPoint(&p->contact, p->poly, p->edgeTolerance);
        if (p->hit) {
            CollisionProbeGetResponse(p);
        }
    }
}

/* Box covering a sphere of radius rad/radY moving by move (<< 12), grown by r. */
void CollisionGetSweptBox(VECTOR *pos, s32 r, s32 bottom, s32 top, VECTOR *move, s32 rad, s32 radY, CollBox *box) {
    box->min.vx = pos->vx + FIX_TO_INT(EXTEND_DOWN(move->vx, rad)) - r;
    box->min.vy = bottom + FIX_TO_INT(EXTEND_DOWN(move->vy, radY));
    box->min.vz = pos->vz + FIX_TO_INT(EXTEND_DOWN(move->vz, rad)) - r;
    box->max.vx = pos->vx + FIX_TO_INT(MAX(move->vx, 0) + rad) + r;
    box->max.vy = top + FIX_TO_INT(MAX(move->vy, 0) + radY);
    box->max.vz = pos->vz + FIX_TO_INT(MAX(move->vz, 0) + rad) + r;
}

u8 CollBoxOverlapsPoly(CollBox *box, CollisionFace *poly) {
    SVECTOR *a = poly->verts[0];
    SVECTOR *b = poly->verts[1];
    SVECTOR *c = poly->verts[2];
    SVECTOR *d;

    if (poly->count == 3) {
        if (a->vy < box->min.vy && b->vy < box->min.vy && c->vy < box->min.vy) {
            return 0;
        }
        if (a->vy > box->max.vy && b->vy > box->max.vy && c->vy > box->max.vy) {
            return 0;
        }
        if (a->vx < box->min.vx && b->vx < box->min.vx && c->vx < box->min.vx) {
            return 0;
        }
        if (a->vx > box->max.vx && b->vx > box->max.vx && c->vx > box->max.vx) {
            return 0;
        }
        if (a->vz < box->min.vz && b->vz < box->min.vz && c->vz < box->min.vz) {
            return 0;
        }
        if (a->vz > box->max.vz && b->vz > box->max.vz && c->vz > box->max.vz) {
            return 0;
        }
    } else if (poly->count == 4) {
        d = poly->verts[3];
        if (a->vy < box->min.vy && b->vy < box->min.vy && c->vy < box->min.vy && d->vy < box->min.vy) {
            return 0;
        }
        if (a->vy > box->max.vy && b->vy > box->max.vy && c->vy > box->max.vy && d->vy > box->max.vy) {
            return 0;
        }
        if (a->vx < box->min.vx && b->vx < box->min.vx && c->vx < box->min.vx && d->vx < box->min.vx) {
            return 0;
        }
        if (a->vx > box->max.vx && b->vx > box->max.vx && c->vx > box->max.vx && d->vx > box->max.vx) {
            return 0;
        }
        if (a->vz < box->min.vz && b->vz < box->min.vz && c->vz < box->min.vz && d->vz < box->min.vz) {
            return 0;
        }
        if (a->vz > box->max.vz && b->vz > box->max.vz && c->vz > box->max.vz && d->vz > box->max.vz) {
            return 0;
        }
    } else {
        return 0;
    }
    return 1;
}

void CollisionDetectorCollideFaces(Gobj *obj, CollisionDetector *det, s32 slideLimit, CollisionContact **contacts, s32 *count) {
    VECTOR lo;
    VECTOR hi;
    VECTOR mv;
    VECTOR lowPos;
    VECTOR highPos;
    CollBox box;
    CollisionProbe probe;
    VECTOR sum;
    VECTOR d;
    VECTOR a;
    u8 collect;
    u8 onGround;
    u8 onSteep;
    u8 onWall;
    s32 k;
    s32 rad;
    s32 av;
    s32 r;
    s32 top;
    s32 bottom;
    s32 pass;
    s32 n;
    s32 i;
    s32 j;
    s32 slope;
    s32 vcount;
    SVECTOR **v;
    CollisionFaceNode *face;
    s16 *info;
    CollisionFace *poly;

    onGround = 0;
    onSteep = 0;
    onWall = 0;
    sum = sCollisionZeroVector;
    n = 0;
    collect = 0;
    if (count != NULL) {
        collect = contacts != NULL;
    }
    if (collect) {
        *count = 0;
    }
    k = det->radius * 0x4CC;
    av = IABS(k);
    r = MAXF(MAX(av, 0x6660), 0x4CC0);
    hi = det->worldPos;
    lo = hi;
    lo.vy -= det->radius;
    hi.vy += det->radius + det->height;
    {
        /* the radius argument is loaded before the move copy */
        s32 t = det->radius;
        mv = det->move;
        CollisionGetSweptBox(&det->worldPos, t, lo.vy, hi.vy, &mv, r, r, &box);
    }
    rad = det->radius;
    lowPos = lo;
    lowPos.vy += rad;
    highPos = hi;
    highPos.vy -= rad;
    top = lowPos.vy + FIX_TO_INT(MAX(mv.vy, 0) + r);
    bottom = highPos.vy + FIX_TO_INT(EXTEND_DOWN(mv.vy, r));
    probe.frontTolerance = 0x4CC0;
    probe.backTolerance = k;
    probe.edgeTolerance = 0x6660;
    probe.slideLimit = slideLimit;
    probe.radius = rad;
    for (face = obj->anim->faceList; face != NULL; face = face->next) {
        poly = &face->face;
        info = &face->face.normalBuf.pad;
        if (!FlagWordTest(info, COLL_FACE_IGNORE) && CollBoxOverlapsPoly(&box, poly) == 1) {
            face->face.normalBuf.pad |= COLL_FACE_NEAR;
            vcount = face->face.count;
            v = face->face.verts;
            if (v[0]->vy <= top || v[1]->vy <= top || v[2]->vy <= top || (vcount == 4 && v[3]->vy <= top)) {
                *info |= COLL_FACE_LOW;
            }
            if (v[0]->vy >= bottom || v[1]->vy >= bottom || v[2]->vy >= bottom ||
                (vcount == 4 && v[3]->vy >= bottom)) {
                *info |= COLL_FACE_HIGH;
            }
        }
    }
    for (pass = 0; pass < 2U; pass++) {
        for (face = obj->anim->faceList; face != NULL; face = face->next) {
            poly = &face->face;
            if (face->face.normalBuf.pad & COLL_FACE_NEAR) {
                vcount = face->face.count;
                slope = face->face.normalBuf.vy;
                v = face->face.verts;
                probe.hit = 0;
                if (pass == 1) {
                    if ((face->face.normalBuf.pad & COLL_FACE_LOW) && slope >= -0x7FF &&
                        (slope >= 0xB50 || v[0]->vy >= top - 12 || v[1]->vy >= top - 12 || v[2]->vy >= top - 12 ||
                         (vcount == 4 && v[3]->vy >= top - 12))) {
                        probe.poly = poly;
                        probe.pos = lowPos;
                        probe.move = det->move;
                        probe.edgeTolerance = 0x6660;
                        CollisionProbeTestPoly(&probe);
                    }
                } else if ((face->face.normalBuf.pad & COLL_FACE_HIGH) && slope < 0x800) {
                    probe.poly = poly;
                    probe.pos = highPos;
                    probe.move = det->move;
                    probe.edgeTolerance = FIX_TO_INT((MAXF(0x1000 - IABS(slope), 0) * 2 + 0x1000) * 0x6660);
                    CollisionProbeTestPoly(&probe);
                }
                if (probe.hit == 1) {
                    if (slope > 0xB50) {
                        for (i = 0; i < vcount; i++) {
                            j = (i != vcount - 1) ? i + 1 : 0;
                            d.vx = v[j]->vx - v[i]->vx;
                            d.vy = v[j]->vy - v[i]->vy;
                            a.vx = IABS(d.vx);
                            d.vz = v[j]->vz - v[i]->vz;
                            a.vy = IABS(d.vy);
                            a.vz = IABS(d.vz);
                            if (a.vx < a.vy) {
                                s32 t = a.vx;
                                a.vx = a.vy;
                                a.vy = t;
                            }
                            if (a.vx < a.vz) {
                                s32 t = a.vx;
                                a.vx = a.vz;
                                a.vz = t;
                            }
                            if (a.vx + ((a.vy + a.vz) >> 2) - 1 < 10U) {
                                probe.hit = 0;
                                break;
                            }
                        }
                    }
                    if (probe.hit == 1) {
                        det->response.vx += probe.response.vx;
                        det->response.vy += probe.response.vy;
                        det->response.vz += probe.response.vz;
                        d.vx = HALVE(probe.depenetration.vx);
                        d.vy = HALVE(probe.depenetration.vy);
                        d.vz = HALVE(probe.depenetration.vz);
                        det->response.vx -= d.vx;
                        det->response.vy -= d.vy;
                        det->response.vz -= d.vz;
                        det->move.vx += probe.moveCorrection.vx;
                        det->move.vy += probe.moveCorrection.vy;
                        det->move.vz += probe.moveCorrection.vz;
                        d.vx = FIX_TO_INT(probe.depenetration.vx);
                        d.vy = FIX_TO_INT(probe.depenetration.vy);
                        d.vz = FIX_TO_INT(probe.depenetration.vz);
                        lowPos.vx += d.vx;
                        lowPos.vy += d.vy;
                        lowPos.vz += d.vz;
                        highPos.vx += d.vx;
                        highPos.vy += d.vy;
                        highPos.vz += d.vz;
                        if (slope >= 0x800) {
                            if (pass == 1) {
                                onGround = 1;
                                if (slope >= 0xB50) {
                                    onSteep = 1;
                                }
                            }
                        } else if (slope >= -0x800) {
                            onWall = 1;
                        }
                        if (collect == 1 && *count < 15) {
                            contacts[*count]->count = poly->count;
                            for (j = 0; j < poly->count; j++) {
                                copyVector(&contacts[*count]->verts[j], poly->verts[j]);
                            }
                            copyVector(&contacts[*count]->normal, poly->normal);
                            contacts[*count]->kind = 1;
                            (*count)++;
                        }
                    }
                }
            }
        }
    }
    if (n != 0) {
        sum.vx /= n;
        sum.vy /= n;
        sum.vz /= n;
        sum.vx = HALVE(sum.vx);
        sum.vy = HALVE(sum.vy);
        sum.vz = HALVE(sum.vz);
        det->response.vx += sum.vx;
        det->response.vy += sum.vy;
        det->response.vz += sum.vz;
    }
    for (face = obj->anim->faceList; face != NULL; face = face->next) {
        face->face.normalBuf.pad &= ~(COLL_FACE_NEAR | COLL_FACE_HIGH | COLL_FACE_LOW);
    }
    if (onSteep) {
        (obj)->move->edgeFlags |= MOVE_EDGE_FLOOR;
    }
    if (onGround) {
        (obj)->move->edgeFlags |= MOVE_EDGE_GROUND;
    }
    if (onWall) {
        (obj)->move->edgeFlags |= MOVE_EDGE_WALL;
    }
}

s32 CollisionGobjPhysicsStep(Gobj *obj) {
    VECTOR pos;
    VECTOR delta;
    CollisionInfo *info;
    CollisionDetector *det;
    CollisionDetector *cur;
    u8 blocked = 0; /* never set: the delta is always applied */

    info = (obj)->move->coll;
    CollisionGobjUpdateDetectorPositions(obj);
    CollisionGobjUpdateHoldDetector(obj, 1);
    det = info->support;
    if (det != NULL && (obj)->move->coll->mode == COLL_MODE_PHYSICS) {
        CollisionPhysicsGobj_DetectorMotion(obj, 0, det, det->contacts, det->contactCount, &info->sliding);
    }
    det = info->modelDet;
    if (det != NULL) {
        CollisionPhysicsGobj_DetectorMotion(obj, 0, det, det->contacts, det->contactCount, &info->sliding);
    }
    MovementGobjUpdateVelocity(obj, 1, 0);
    MovementGobjUpdateMovement(obj, 1, 0);
    if ((obj)->move->coll->mode == COLL_MODE_PHYSICS) {
        if (info->push == NULL) {
            CollisionGobjSetPushDetector(obj, -1);
        }
        info->support = info->push;
        CollisionGobjSetPushDetector(obj, 0);
    }
    CollisionGobjUpdateHoldDetector(obj, 0);
    pos = (obj)->move->translation.cur.pos;
    delta = (obj)->move->translation.next.delta;
    det = CollisionInfoActiveDetector(info);
    cur = info->support;
    if (det != NULL) {
        det->worldPos.vx = pos.vx + det->translation.cur.pos.vx;
        det->worldPos.vy = pos.vy + det->translation.cur.pos.vy;
        det->worldPos.vz = pos.vz + det->translation.cur.pos.vz;
        det->move.vx = delta.vx + det->translation.next.delta.vx;
        det->move.vy = delta.vy + det->translation.next.delta.vy;
        det->move.vz = delta.vz + det->translation.next.delta.vz;
        det->response.vx = 0;
        det->response.vy = 0;
        det->response.vz = 0;
        if (det != info->hold) {
            det->contactCount = 0;
            cur->contactCount = 0;
        } else {
            CollisionDetectorCollideFaces(obj, det, 0x7FFFFFFF, cur->contacts, &cur->contactCount);
        }
        if (cur->contactCount != 0 && !blocked) {
            delta.vx += det->response.vx;
            delta.vy += det->response.vy;
            delta.vz += det->response.vz;
            (obj)->move->translation.next.delta = delta;
        }
    }
    return 1;
}

void CollisionGobjSetPushDetector(Gobj *obj, s32 which) {
    CollisionInfo *info;
    CollisionDetector *det;
    s32 best;
    s32 i;

    if (obj != NULL && obj->move != NULL && (info = obj->move->coll) != NULL) {
        if (which < 0) {
            best = 0x7FFFFFFF;
            for (det = info->pushList; det != NULL; det = det->next) {
                if (det->translation.cur.pos.vy - det->radius < best) {
                    best = det->translation.cur.pos.vy - det->radius;
                    info->push = det;
                }
            }
        } else if (which == 0) {
            info->push = NULL;
        } else {
            det = info->pushList;
            i = 1;
            while (i != which && det != NULL) {
                i++;
                det = det->next;
            }
            info->push = det;
        }
    }
}

s32 CollisionGobjUpdateDetectorPositions(Gobj *obj) {
    VECTOR pos;
    VECTOR off;
    VECTOR world;
    VECTOR rel;
    VECTOR d;
    s32 len;
    CollisionInfo *info;
    CollisionDetector *det;

    info = (obj)->move->coll;
    pos = (obj)->move->translation.cur.pos;
    off = (obj)->move->detectorOffset;
    det = info->support;
    if (det != NULL) {
        EGSFrameTransformPoint(&det->offset, det->frame, NULL, &world);
        rel.vx = world.vx - pos.vx;
        rel.vy = world.vy - pos.vy;
        rel.vz = world.vz - pos.vz;
        rel.vx += off.vx;
        rel.vy += off.vy;
        rel.vz += off.vz;
        MovementBasicInfoUpdateCurrent(&det->translation);
        MovementBasicInfoUpdate(&det->translation, &rel);
        if ((obj)->move->coll->mode == COLL_MODE_PHYSICS) {
            d.vx = det->translation.next.pos.vx - det->translation.cur.pos.vx;
            d.vy = det->translation.next.pos.vy - det->translation.cur.pos.vy;
            d.vz = det->translation.next.pos.vz - det->translation.cur.pos.vz;
            EGSMath_VectorModulus(&d, &len);
            if (len > 0x10) {
                EGSMathINT_VectorScaleToLength(&det->translation.next.delta, 0x10, &d);
            }
            rel.vx = det->translation.cur.pos.vx + d.vx;
            rel.vy = det->translation.cur.pos.vy + d.vy;
            rel.vz = det->translation.cur.pos.vz + d.vz;
            MovementBasicInfoUpdate(&det->translation, &rel);
        }
    }
    det = info->modelDet;
    if (det != NULL) {
        EGSFrameTransformPoint(&det->offset, obj->anim->frame, NULL, &world);
        rel.vx = world.vx - pos.vx;
        rel.vy = world.vy - pos.vy;
        rel.vz = world.vz - pos.vz;
        MovementBasicInfoUpdateCurrent(&det->translation);
        MovementBasicInfoUpdate(&det->translation, &rel);
    }
    for (det = info->pushList; det != NULL; det = det->next) {
        if (det != info->support) {
            EGSFrameTransformPoint(&det->offset, det->frame, NULL, &world);
            rel.vx = world.vx - pos.vx;
            rel.vy = world.vy - pos.vy;
            rel.vz = world.vz - pos.vz;
            rel.vx += off.vx;
            rel.vy += off.vy;
            rel.vz += off.vz;
            MovementBasicInfoUpdateCurrent(&det->translation);
            MovementBasicInfoUpdate(&det->translation, &rel);
        }
    }
    return 1;
}

s32 CollisionGobjUpdateHoldDetector(Gobj *obj, u8 attach) {
    VECTOR v;
    VECTOR unused1; /* unused locals, they only size the frame */
    SVECTOR unused2;
    CollisionInfo *info;
    CollisionDetector *det;
    s8 *hip;
    s32 i;

    info = (obj)->move->coll;
    hip = CASGetHipMotion(obj->id);
    if (hip != NULL) {
        if (attach == 1) {
            if (info->hold == NULL) {
                info->hold = info->holdSaved;
                info->holdSaved = NULL;
            }
            det = info->hold;
            if (det != NULL) {
                v.vx = 0;
                v.vy = det->radius - hip[1];
                v.vz = 0;
                EGSFrameTransformVector(&v, obj->anim->frame, NULL, &v);
                MovementBasicInfoUpdateCurrent(&det->translation);
                MovementBasicInfoUpdate(&det->translation, &v);
                info->drive.vx = -(hip[0] << 12);
                info->drive.vy = 0;
                info->drive.vz = -(hip[2] << 12);
                if (JoystickGobjIsInFullRetreat(obj)) {
                    if ((obj->cas->flags & 0x100000) ||
                        ((obj->cas->flags & 4) && JoystickGobjIsWalkKeyPressed(obj))) {
                        info->drive.vz = -info->drive.vz;
                    } else if (obj->cas->flags & 4) {
                        info->drive.vz = -(info->drive.vz * 2);
                    }
                }
                if (info->support != NULL) {
                    det->contactCount = info->support->contactCount;
                    for (i = 0; i < det->contactCount; i++) {
                        det->contacts[i] = info->support->contacts[i];
                    }
                } else {
                    det->contactCount = 0;
                }
                info->support = det;
                info->noCarry[0] = 0;
                info->noCarry[1] = 0;
                info->noCarry[2] = 0;
                det->height = (obj)->move->highest.vy - (obj)->move->lowest.vy;
            }
        }
    } else if (attach == 0) {
        if (info->holdSaved == NULL) {
            info->holdSaved = info->hold;
            info->hold = NULL;
        }
        det = info->hold;
        if (det != NULL && info->support != NULL) {
            v.vx = 0;
            v.vy = 0;
            v.vz = 0;
            v.vy = info->support->translation.next.pos.vy - info->support->radius + det->radius;
            MovementBasicInfoUpdateCurrent(&det->translation);
            MovementBasicInfoUpdate(&det->translation, &v);
            det->height = (obj)->move->highest.vy - (obj)->move->lowest.vy;
        }
    }
    return 1;
}

s32 CollisionInit(void) {
    FriendlyInit();
    return 1;
}

u8 CollisionGobjGetInfo(Gobj *obj, CollisionInfo **out) {
    if (obj == NULL) {
        return 0;
    }
    if (obj->move != NULL) {
        *out = obj->move->coll;
        return 1;
    }
    return 0;
}

s32 CollisionGobjGetGrabInfo(Gobj *obj, CollisionGrab **out) {
    if (obj == NULL || obj->move == NULL) {
        return 0;
    }
    if (obj->move->coll != NULL) {
        *out = obj->move->coll->grab;
        return 1;
    }
    return 0;
}

s32 CollisionGobjSetGrabInfo(Gobj *obj, CollisionGrab *grab) {
    s16 ok = 0;

    if (obj != NULL && obj->move != NULL) {
        if (obj->move->coll == NULL) {
            return 0;
        }
        obj->move->coll->grab = grab;
        ok = 1;
    }
    return ok;
}

s32 CollisionGobjSetMode(Gobj *obj, s32 *mode) {
    obj->move->coll->mode = *mode;
    return 1;
}

s32 CollisionGobjBasicInit(Gobj *obj, s32 height, s32 restitution, s32 friction, s32 angularRestitution,
                           s32 angularFriction) {
    s16 ok = 0;
    MoveInfo *move;

    if (obj != NULL) {
        move = obj->move;
        if (move == NULL) {
            return 0;
        }
        move->collides = 2;
        move->height = height;
        if (restitution < 0) {
            restitution = 0;
        }
        if (friction < 0) {
            friction = 0x1000;
        }
        if (angularRestitution < 0) {
            angularRestitution = 0;
        }
        if (angularFriction < 0) {
            angularFriction = 0x1000;
        }
        move->restitution = restitution;
        move->friction = friction;
        move->angularRestitution = angularRestitution;
        move->unk13C = angularFriction;
        move->edgeFlags = 0;
        ok = 1;
    }
    return ok;
}

s32 CollisionGobjInit(Gobj *obj, s32 *mode) {
    MoveInfo *move;

    if (obj == NULL || obj->move == NULL) {
        return 0;
    }
    CollisionGobjBasicInit(obj, MOVE_NO_GROUND, -1, -1, -1, -1);
    move = obj->move;
    move->coll = EGSMemMalloc(sizeof(CollisionInfo));
    if (move->coll == NULL) {
        return 0;
    }
    move->coll->grab = NULL;
    move->coll->drive.vx = 0;
    move->coll->drive.vy = 0;
    move->coll->drive.vz = 0;
    move->coll->support = NULL;
    move->coll->push = NULL;
    move->coll->hold = NULL;
    move->coll->modelDet = NULL;
    move->coll->pushList = NULL;
    move->coll->ground = 0;
    move->coll->sliding = 0;
    CollisionGobjSetMode(obj, mode);
    return 1;
}

s32 CollisionDetectorInitParams(CollisionDetector *det, CollisionDetectorParams *params, Gobj *ref) {
    VECTOR pos;
    VECTOR refPos;
    VECTOR zero = sCollisionZeroVector;

    if (det == NULL) {
        return 0;
    }
    det->frame = params->frame;
    det->offset = params->offset;
    det->radius = params->radius;
    det->minY = params->minY;
    det->maxY = params->maxY;
    det->floorMinNormalY = params->floorMinNormalY;
    det->floorMaxNormalY = params->floorMaxNormalY;
    det->wallStatic = params->wallStatic;
    det->wallKinetic = params->wallKinetic;
    det->floorStatic = params->floorStatic;
    det->floorKinetic = params->floorKinetic;
    EGSFrameTransformPoint(&det->offset, det->frame, NULL, &pos);
    if (ref != NULL) {
        MovementGobjGetPosition(ref, &refPos);
        pos.vx -= refPos.vx;
        pos.vy -= refPos.vy;
        pos.vz -= refPos.vz;
    }
    MovementBasicInfoReset(&det->translation, &pos);
    MovementBasicInfoReset(&det->rotation, &zero);
    det->worldPos.vx = 0;
    det->worldPos.vy = 0;
    det->worldPos.vz = 0;
    det->move.vx = 0;
    det->move.vy = 0;
    det->move.vz = 0;
    det->response.vx = 0;
    det->response.vy = 0;
    det->response.vz = 0;
    det->contactCount = 0;
    det->contacts = params->contacts;
    det->next = NULL;
    return 1;
}

s32 CollisionDetectorCreate(CollisionDetector **out, CollisionDetectorParams *params, Gobj *ref) {
    if (out != NULL) {
        *out = EGSMemMalloc(sizeof(CollisionDetector));
        if (*out != NULL) {
            CollisionDetectorInitParams(*out, params, ref);
            return 1;
        }
    }
    return 0;
}

s32 CollisionGobjGetPushDetectorList(Gobj *obj, CollisionDetector **out) {
    CollisionInfo *info;
    u8 ok = CollisionGobjGetInfo(obj, &info);

    if (info == NULL || !ok) {
        return 0;
    }
    *out = info->pushList;
    return 1;
}

s32 CollisionGobjSetPushDetectorList(Gobj *obj, CollisionDetector *list) {
    CollisionInfo *info;
    u8 ok = CollisionGobjGetInfo(obj, &info);

    if (info == NULL || !ok) {
        return 0;
    }
    info->pushList = list;
    return 1;
}

s32 CollisionDetectorAddToList(CollisionDetector *det, s32 pos, CollisionDetector **list) {
    CollisionDetector *prev = NULL;
    CollisionDetector *cur = *list;
    s32 i = 0;

    while (cur != NULL && (i < pos || pos < 0)) {
        prev = cur;
        cur = cur->next;
        i++;
    }
    if (prev != NULL) {
        prev->next = det;
    } else {
        *list = det;
    }
    det->next = cur;
    return 1;
}

s32 CollisionDetectorRemoveFromList(CollisionDetector *det, CollisionDetector **list) {
    CollisionDetector *cur;

    if (*list == det) {
        *list = det->next;
    } else {
        cur = *list;
        while (cur != NULL && cur->next != det) {
            cur = cur->next;
        }
        if (cur == NULL) {
            return 0;
        }
        cur->next = det->next;
    }
    det->next = NULL;
    return 1;
}

s32 CollisionDetectorReorderInList(CollisionDetector *det, s32 pos, CollisionDetector **list) {
    CollisionDetectorRemoveFromList(det, list);
    CollisionDetectorAddToList(det, pos, list);
    return 1;
}

s32 CollisionGobjGetMode(Gobj *obj, s32 *out) {
    if (obj == NULL || obj->move == NULL) {
        return 0;
    }
    if (obj->move->coll != NULL) {
        *out = obj->move->coll->mode;
        return 1;
    }
    return 0;
}

s32 CollisionGobjSetModeGrab(Gobj *obj, CollisionGrab *grab) {
    s32 ok = 0;
    CollisionInfo *info;

    if (obj != NULL) {
        if (obj->move == NULL || obj->move->coll == NULL) {
            return 0;
        }
        obj->move->coll->grab = grab;
        if (grab == NULL) {
            info = obj->move->coll;
            if (info->mode == COLL_MODE_GRAB) {
                info->mode = info->prevMode;
            }
        } else {
            grab->ticks = 0;
            if (obj->move->coll->mode != COLL_MODE_GRAB) {
                obj->move->coll->prevMode = obj->move->coll->mode;
            }
            obj->move->coll->mode = COLL_MODE_GRAB;
        }
        ok = 1;
    }
    return ok;
}

static s32 CollisionGobjUpdateModeGrab(Gobj *obj) {
    VECTOR pos;
    VECTOR d;
    VECTOR fpos;
    VECTOR off;
    s32 len;
    EGSFrame *frame;
    CollisionGrab *grab;

    if (obj == NULL || (obj)->move == NULL) {
        return 0;
    }
    if ((obj)->move->coll == NULL) {
        return 0;
    }
    CollisionGobjUpdateDetectorPositions(obj);
    CollisionGobjUpdateHoldDetector(obj, 1);
    CollisionGobjUpdateHoldDetector(obj, 0);
    (obj)->move->coll->hold->worldPos.vx = (obj)->move->translation.cur.pos.vx + (obj)->move->coll->hold->translation.cur.pos.vx;
    (obj)->move->coll->hold->worldPos.vy = (obj)->move->translation.cur.pos.vy + (obj)->move->coll->hold->translation.cur.pos.vy;
    (obj)->move->coll->hold->worldPos.vz = (obj)->move->translation.cur.pos.vz + (obj)->move->coll->hold->translation.cur.pos.vz;
    grab = (obj)->move->coll->grab;
    if (grab == NULL) {
        return 0;
    }
    {
        if (grab->duration >= 0 && grab->ticks >= grab->duration) {
            CollisionGobjSetModeGrab(obj, NULL);
            return 1;
        }
        MovementBasicInfoReset(&(obj)->move->translation, NULL);
        MovementBasicInfoReset(&(obj)->move->rotation, NULL);
        pos = (obj)->move->translation.cur.pos;
        if (grab->bone == -1) {
            frame = obj->anim->frame;
        } else {
            frame = obj->anim->frames[grab->bone];
        }
        fpos.vx = frame->matrix.t[0];
        fpos.vy = frame->matrix.t[1];
        fpos.vz = frame->matrix.t[2];
        fpos.vy = -fpos.vy;
        if (grab->ticks == 0) {
            if (!grab->keepTarget) {
                grab->target = fpos;
            } else {
                grab->keepTarget = 0;
            }
        }
        if (grab->offset.vx != 0 || grab->offset.vy != 0 || grab->offset.vz != 0) {
            EGSFrameTransformVector(&grab->offset, frame, NULL, &off);
            grab->target.vx += off.vx;
            grab->target.vy += off.vy;
            grab->target.vz += off.vz;
        }
        d.vx = grab->target.vx - fpos.vx;
        d.vy = grab->target.vy - fpos.vy;
        d.vz = grab->target.vz - fpos.vz;
        d.vx <<= 12;
        d.vy <<= 12;
        d.vz <<= 12;
        if (obj->cas->active == 8) {
            EGSMath_VectorModulus(&d, &len);
            if (len > 0xB320) {
                d.vx = HALVE(d.vx);
                d.vy = HALVE(d.vy);
                d.vz = HALVE(d.vz);
            }
        } else {
            EGSMathFIX_VectorClipToLength(&d, 0xB320, &d);
        }
        (obj)->move->translation.next.delta.vx += d.vx;
        (obj)->move->translation.next.delta.vy += d.vy;
        (obj)->move->translation.next.delta.vz += d.vz;
        grab->ticks++;
        return 1;
    }
}

s32 CollisionGobjSetModeEdgeGrab(Gobj *obj, CollisionEdgeGrab *eg) {
    VECTOR n;
    VECTOR p;
    VECTOR fp;
    EGSFrame local;
    VECTOR d;
    VECTOR eq[3];
    s32 res[4];
    VECTOR along;
    VECTOR target;
    CharacterEdge *edge;
    EGSFrame *frame;
    s32 zero;

    if (eg == NULL || obj == NULL || (obj)->move == NULL) {
        return 0;
    }
    edge = &(obj)->move->charMove->foundEdge;
    if (eg->face != COLL_EDGE_FACE_KEEP) {
        if (eg->face == COLL_EDGE_FACE_EDGE) {
            n.vx = -edge->normal.vx;
            n.vy = -edge->normal.vy;
            n.vz = -edge->normal.vz;
        } else {
            n = edge->normal;
        }
    }
    if (eg->isEdge == 1) {
        frame = obj->anim->frames[eg->grab.bone];
        zero = eg->grab.offset.vx == 0 && eg->grab.offset.vy == 0 && eg->grab.offset.vz == 0;
        if (zero == 1) {
            p.vx = frame->matrix.t[0];
            p.vy = frame->matrix.t[1];
            p.vz = frame->matrix.t[2];
            p.vy = -p.vy;
        } else {
            EGSFrameTransformPoint(&eg->grab.offset, frame, NULL, &p);
        }
        if (eg->face != COLL_EDGE_FACE_KEEP) {
            local.node = NULL;
            fp.vx = obj->anim->frame->matrix.t[0];
            fp.vy = obj->anim->frame->matrix.t[1];
            fp.vz = obj->anim->frame->matrix.t[2];
            fp.vy = -fp.vy;
            EGSFrameSetPosition(&local, NULL, &fp);
            EGSFrameSetOrientation(&local, 0, &n, 0);
            EGSFrameTransformPoint(&p, NULL, obj->anim->frame, &p);
            EGSFrameTransformPoint(&p, &local, NULL, &p);
        }
        d.vx = edge->pt.vx - p.vx;
        d.vy = edge->pt.vy - p.vy;
        d.vz = edge->pt.vz - p.vz;
        eq[0] = edge->normal;
        eq[1] = edge->dir;
        eq[2] = d;
        eq[0].vx = -eq[0].vx;
        eq[0].vy = -eq[0].vy;
        eq[0].vz = -eq[0].vz;
        eq[1].vx = -eq[1].vx;
        eq[1].vy = -eq[1].vy;
        eq[1].vz = -eq[1].vz;
        eq[0].vy = 0;
        eq[1].vy = 0;
        eq[2].vy = 0;
        if (EGSMathINT_SolveLinear2VectorEquationForParameters(eq, res) != 0) {
            return 0;
        }
        {
            s32 t;

            (void)&t;
            t = EGSMathFIXDiv(res[3], res[2]);
            along.vx = EGSMathFIXMul(edge->dir.vx, t);
            /* the const read lets the previous store sink past this load, as in the original */
            along.vy = EGSMathFIXMul(((const VECTOR *)&edge->dir)->vy, t);
            along.vz = EGSMathFIXMul(edge->dir.vz, t);
            target.vx = edge->pt.vx + along.vx;
            target.vy = edge->pt.vy + along.vy;
            target.vz = edge->pt.vz + along.vz;
            target.vy += eg->up;
            if (eg->side != 0 || eg->out != 0) {
                VECTOR dirn;
                VECTOR tmp;

                dirn = edge->dir;
                dirn.vy = 0;
                GTEMath_VectorNormal((VECTOR *)&dirn, (VECTOR *)&dirn);
                tmp.vx = EGSMathFIXMul(dirn.vx, eg->side);
                /* the const read lets the previous store sink past this load, as in the original */
                tmp.vy = EGSMathFIXMul(dirn.vy, ((const CollisionEdgeGrab *)eg)->side);
                tmp.vz = EGSMathFIXMul(dirn.vz, eg->side);
                target.vx += tmp.vx;
                target.vy += tmp.vy;
                target.vz += tmp.vz;
                if (eg->out != 0) {
                    VECTOR perp;
                    VECTOR tmp2;

                    perp.vx = -dirn.vz;
                    perp.vy = 0;
                    perp.vz = dirn.vx;
                    tmp2.vx = EGSMathFIXMul(perp.vx, eg->out);
                    /* the const read lets the previous store sink past this load, as in the original */
                    tmp2.vy = EGSMathFIXMul(perp.vy, ((const CollisionEdgeGrab *)eg)->out);
                    tmp2.vz = EGSMathFIXMul(perp.vz, eg->out);
                    target.vx += tmp2.vx;
                    target.vy += tmp2.vy;
                    target.vz += tmp2.vz;
                }
            }
        }
        eg->grab.target = target;
        eg->grab.keepTarget = 1;
    }
    if (eg->face != COLL_EDGE_FACE_KEEP && obj != NULL && (obj)->move != NULL && (obj)->move->charMove != NULL) {
        (obj)->move->charMove->faceDir = n;
    }
    CollisionGobjSetModeGrab(obj, &eg->grab);
    return 1;
}

void CollisionGobjReleaseModeGrabCAS(s16 id) {
    CollisionGobjSetModeGrab(gameObjectsInfo[id].runtime, NULL);
}

static s32 CollisionGobjUpdateModePhysics(Gobj *obj) {
    CollisionGobjPhysicsStep(obj);
    return 1;
}

s32 CollisionGobjUpdateFallFlags(Gobj *obj) {
    VECTOR vel;
    VECTOR low;
    u32 flags;
    u8 wasFallHard;
    u8 wasNearGround;
    u8 wasFalling;
    s32 groundY;
    s32 drop;

    flags = (obj)->move->edgeFlags;
    (obj)->move->edgeFlags &= ~MOVE_EDGE_FALL_HARD;
    (obj)->move->edgeFlags &= ~MOVE_EDGE_LAND_HARD;
    (obj)->move->edgeFlags &= ~MOVE_EDGE_LAND;
    (obj)->move->edgeFlags &= ~MOVE_EDGE_FALLING;
    wasFallHard = (flags >> 9) & 1;      /* MOVE_EDGE_FALL_HARD */
    wasNearGround = (flags >> 19) & 1;   /* MOVE_EDGE_NEAR_GROUND */
    vel = (obj)->move->translation.cur.vel;
    wasFalling = (flags >> 21) & 1;      /* MOVE_EDGE_FALLING */
    groundY = (obj)->move->charMove->groundY;
    low = (obj)->move->lowest;
    if (GOBJ_GRABBING(obj) || groundY == MOVE_NO_GROUND) {
        drop = 0;
    } else {
        drop = groundY - low.vy;
    }
    if (wasFallHard || (drop > 0x288 && wasFalling && !wasNearGround)) {
        if ((obj)->move->edgeFlags & MOVE_EDGE_FLOOR) {
            (obj)->move->edgeFlags |= MOVE_EDGE_LAND_HARD;
        } else {
            (obj)->move->edgeFlags |= MOVE_EDGE_FALLING;
            if (drop > 0x510) {
                (obj)->move->edgeFlags |= MOVE_EDGE_FALL_HARD;
            }
        }
    } else if (wasFalling || vel.vy < -0x1D709) {
        if (((obj)->move->edgeFlags & MOVE_EDGE_FLOOR) && drop > 0x120) {
            (obj)->move->edgeFlags |= MOVE_EDGE_LAND;
        } else {
            (obj)->move->edgeFlags |= MOVE_EDGE_FALLING;
        }
    }
    if (((obj)->move->edgeFlags & MOVE_EDGE_FLOOR) || GOBJ_GRABBING(obj) || groundY == MOVE_NO_GROUND) {
        (obj)->move->charMove->groundY = low.vy;
    }
    return 1;
}

void CollisionGobjUpdateSpeedFlags(Gobj *obj, s32 speed) {
    if (obj->move->edgeFlags & MOVE_EDGE_GROUND) {
        obj->move->edgeFlags &= ~MOVE_EDGE_AIRBORNE;
    }
    if (obj->move->edgeFlags & MOVE_EDGE_FLOOR) {
        obj->move->edgeFlags &= ~MOVE_EDGE_NEAR_GROUND;
    }
    if (speed <= 0x40000 || (obj->move->edgeFlags & MOVE_EDGE_GROUND)) {
        if (!(obj->move->edgeFlags & MOVE_EDGE_FLOOR)) {
            obj->move->edgeFlags |= MOVE_EDGE_NEAR_GROUND;
        }
    }
    if (speed > 0x40000) {
        if (!(obj->move->edgeFlags & MOVE_EDGE_GROUND)) {
            obj->move->edgeFlags |= MOVE_EDGE_AIRBORNE;
        }
    }
}

void CollisionGobjApplyAngularFriction(Gobj *obj) {
    VECTOR v;
    VECTOR w;
    s32 f;

    if (obj->kind == GOBJ_KIND_PLAYER || obj->kind == GOBJ_KIND_NPC) {
        v = (obj)->move->rotation.cur.vel;
        v.vx = 0;
        v.vz = 0;
        v.vy = -v.vy;
        (obj)->move->rotation.next.accel.vx += v.vx;
        (obj)->move->rotation.next.accel.vy += v.vy;
        (obj)->move->rotation.next.accel.vz += v.vz;
    } else if ((obj)->move->edgeFlags & MOVE_EDGE_GROUND) {
        v.vx = (obj)->move->rotation.next.vel.vx + (obj)->move->rotation.next.accel.vx;
        v.vy = (obj)->move->rotation.next.vel.vy + (obj)->move->rotation.next.accel.vy;
        v.vz = (obj)->move->rotation.next.vel.vz + (obj)->move->rotation.next.accel.vz;
        w = v;
        f = (obj)->move->unk13C;
        if (f != 0x1000) {
            if (f != 0) {
                w.vx = EGSMathFIXMul(w.vx, f);
                w.vy = EGSMathFIXMul(w.vy, f);
                w.vz = EGSMathFIXMul(w.vz, f);
            } else {
                w.vx = 0;
                w.vy = 0;
                w.vz = 0;
            }
        }
        f = (obj)->move->angularRestitution;
        if (f != 0) {
            if (f != 0x1000) {
                f += 0x1000;
                w.vx = EGSMathFIXMul(w.vx, f);
                w.vy = EGSMathFIXMul(w.vy, f);
                w.vz = EGSMathFIXMul(w.vz, f);
            } else {
                w.vx *= 2;
                w.vy *= 2;
                w.vz *= 2;
            }
        }
        w.vx = -w.vx;
        w.vy = -w.vy;
        w.vz = -w.vz;
        (obj)->move->rotation.next.accel.vx += w.vx;
        (obj)->move->rotation.next.accel.vy += w.vy;
        (obj)->move->rotation.next.accel.vz += w.vz;
    }
}

void CollisionGobjBasicUpdate_Human(Gobj *obj) {
    VECTOR pos;
    VECTOR push;
    VECTOR e0;
    VECTOR e1;
    VECTOR base;
    VECTOR nrm;
    VECTOR dir;
    VECTOR tmp;
    VECTOR d;
    VECTOR q;
    s32 dist0;
    s32 dist1;
    s32 len;
    MoveInfo *move;
    CharacterMovement *cm;
    s8 *hip;
    s32 k;
    s32 y;

    push = sCollisionZeroVector;
    if (obj != NULL && (obj)->move != NULL && (obj)->move->charMove != NULL) {
        move = (obj)->move;
        cm = move->charMove;
        pos = move->translation.cur.pos;
        hip = CASGetHipMotion(obj->id);
        if (hip != NULL) {
            push.vz -= hip[2] << 12;
            push.vx -= hip[0] << 12;
            pos.vy -= hip[1];
        } else {
            d = move->detectorOffset;
            q = move->lowest;
            q.vy -= 9;
            pos.vy = q.vy + d.vy;
        }
        e0 = move->charMove->edge0;
        e1 = move->charMove->edge1;
        if (cm->edgeDirty) {
            d.vx = e1.vx - e0.vx;
            d.vy = e1.vy - e0.vy;
            d.vz = e1.vz - e0.vz;
            if (d.vx == 0 && d.vz == 0) {
                nrm.vy = 0x1000;
                nrm.vx = 0;
                nrm.vz = 0;
                base.vx = e0.vx;
                base.vy = MIN(e0.vy, e1.vy);
                base.vz = e0.vz;
            } else {
                q.vy = 0;
                q.vx = d.vz;
                q.vz = -d.vx;
                OuterProduct0(&d, &q, &nrm);
                GTEMath_VectorNormal((VECTOR *)&nrm, (VECTOR *)&nrm);
                EGSGeometry_GetFuzzyDistancePoint2Point(&e0, &pos, &dist0);
                EGSGeometry_GetFuzzyDistancePoint2Point(&e1, &pos, &dist1);
                if (dist0 <= dist1) {
                    base = e0;
                } else {
                    base = e1;
                }
            }
            dir.vy = 0;
            dir.vx = d.vx;
            dir.vz = d.vz;
            EGSMath_VectorModulus(&dir, &len);
            if (len != 0) {
                dir.vx = EGSMathFIXDiv(dir.vx, len);
                dir.vy = dir.vy;
                dir.vz = EGSMathFIXDiv(dir.vz, len);
            } else {
                dir.vx = 0;
                dir.vy = 0;
                dir.vz = 0;
            }
            len <<= 12;
            move->edgeBase = base;
            move->edgeNormal = nrm;
            cm->edgeLen = len;
            cm->edgeDir = dir;
            cm->edgeDirty = 0;
            cm->drawShadow = ShadowCalculateProjectionMatrix(&nrm, &cm->shadowMatrix);
        } else {
            base = move->edgeBase;
            nrm = move->edgeNormal;
            len = cm->edgeLen;
            dir = cm->edgeDir;
        }
        {
        VECTOR acc;
        VECTOR fwd;
        VECTOR right;
        VECTOR tmp2;
        s32 dot;
        s32 dot2;
        s32 h;
        s32 h2;

        if ((obj)->move->edgeFlags & MOVE_EDGE_GROUND) {
            acc = sCollisionZeroVector;
            if ((obj)->move->edgeFlags & MOVE_EDGE_FLOOR) {
                push.vz -= cm->pushZ;
                push.vy -= cm->pushY;
                fwd.vx = obj->anim->frame->matrix.m[0][2];
                fwd.vy = obj->anim->frame->matrix.m[1][2];
                fwd.vz = obj->anim->frame->matrix.m[2][2];
                fwd.vy = -fwd.vy;
                right.vx = fwd.vz;
                right.vy = 0;
                right.vz = -fwd.vx;
                if (push.vx != 0) {
                    tmp.vx = EGSMathFIXMul(right.vx, push.vx);
                    tmp.vy = EGSMathFIXMul(right.vy, push.vx);
                    tmp.vz = EGSMathFIXMul(right.vz, push.vx);
                    acc.vx += tmp.vx;
                    acc.vy += tmp.vy;
                    acc.vz += tmp.vz;
                }
                if (push.vz != 0) {
                    tmp.vx = EGSMathFIXMul(fwd.vx, push.vz);
                    tmp.vy = EGSMathFIXMul(fwd.vy, push.vz);
                    tmp.vz = EGSMathFIXMul(fwd.vz, push.vz);
                    acc.vx += tmp.vx;
                    acc.vy += tmp.vy;
                    acc.vz += tmp.vz;
                }
                (void)&dot;
                dot = DOT_FIX(acc, nrm);
                tmp2.vx = EGSMathFIXMul(nrm.vx, dot);
                tmp2.vy = EGSMathFIXMul(nrm.vy, dot);
                tmp2.vz = EGSMathFIXMul(nrm.vz, dot);
                acc.vx -= tmp2.vx;
                acc.vy -= tmp2.vy;
                acc.vz -= tmp2.vz;
                acc.vy += push.vy;
            }
            fwd = move->translation.next.vel;
            acc.vx += fwd.vx;
            acc.vy += fwd.vy;
            acc.vz += fwd.vz;
            right = move->translation.next.accel;
            acc.vx += right.vx;
            acc.vy += right.vy;
            acc.vz += right.vz;
            (void)&dot2;
            dot2 = DOT_FIX(acc, nrm);
            if (dot2 < 0) {
                if (cm->pushY == 0) {
                    k = 0xCCCC;
                    if ((obj)->move->edgeFlags & MOVE_EDGE_FLOOR) {
                        fwd.vx = EGSMathFIXMul(nrm.vx, 0xCCCC);
                        fwd.vy = EGSMathFIXMul(nrm.vy, 0xCCCC);
                        fwd.vz = EGSMathFIXMul(nrm.vz, 0xCCCC);
                        acc.vx += fwd.vx;
                        acc.vy += fwd.vy;
                        acc.vz += fwd.vz;
                    } else {
                        acc.vx = EGSMathFIXMul(nrm.vx, dot2 + k);
                        acc.vy = EGSMathFIXMul(nrm.vy, dot2 + k);
                        acc.vz = EGSMathFIXMul(nrm.vz, dot2 + k);
                    }
                }
                acc.vx = -acc.vx;
                acc.vy = -acc.vy;
                acc.vz = -acc.vz;
                (obj)->move->translation.next.accel.vx += acc.vx;
                (obj)->move->translation.next.accel.vy += acc.vy;
                (obj)->move->translation.next.accel.vz += acc.vz;
            }
        }
        MovementGobjUpdateVelocity(obj, 1, 0);
        MovementGobjUpdateMovement(obj, 1, 0);
        (obj)->move->edgeFlags &= ~MOVE_EDGE_AIRBORNE;
        (obj)->move->edgeFlags &= ~MOVE_EDGE_GROUND;
        (obj)->move->edgeFlags &= ~MOVE_EDGE_FLOOR;
        right = sCollisionZeroVector;
        fwd = (obj)->move->translation.next.delta;
        tmp.vx = pos.vx - base.vx;
        tmp.vy = pos.vy - base.vy;
        tmp.vz = pos.vz - base.vz;
        tmp.vx <<= 12;
        tmp.vy <<= 12;
        tmp.vz <<= 12;
        tmp.vx += fwd.vx;
        tmp.vy += fwd.vy;
        tmp.vz += fwd.vz;
        (void)&h;
        h = DOT_FIX(tmp, nrm);
        if (h <= 0x4CC0) {
            (void)&h2;
            h2 = -DOT_FIX(fwd, nrm);
            (obj)->move->edgeFlags |= MOVE_EDGE_GROUND;
            if (nrm.vy >= 0xB50) {
                (obj)->move->edgeFlags |= MOVE_EDGE_FLOOR;
            }
            right.vx = EGSMathFIXMul(nrm.vx, -h);
            right.vy = EGSMathFIXMul(nrm.vy, -h);
            right.vz = EGSMathFIXMul(nrm.vz, -h);
        }
        (obj)->move->translation.next.delta.vx += right.vx;
        (obj)->move->translation.next.delta.vy += right.vy;
        (obj)->move->translation.next.delta.vz += right.vz;
        cm->pushZ = 0;
        cm->pushY = 0;
        {
        VECTOR dl;
        VECTOR p;
        VECTOR r;
        VECTOR perp;
        s32 cross;
        s32 side;

        if (len != 0 || e0.vy == e1.vy) {
            tmp2 = sCollisionZeroVector;
            dl = (obj)->move->translation.next.delta;
            dl.vx = FIX_TO_INT(dl.vx);
            dl.vy = FIX_TO_INT(dl.vy);
            dl.vz = FIX_TO_INT(dl.vz);
            p.vx = pos.vx + dl.vx;
            p.vy = pos.vy + dl.vy;
            p.vz = pos.vz + dl.vz;
            r.vx = p.vx - e0.vx;
            r.vy = p.vy - e0.vy;
            r.vz = p.vz - e0.vz;
            if (e0.vx != e1.vx || e0.vy != e1.vy || e0.vz != e1.vz) {
                (void)&cross;
                cross = r.vx * dir.vx + r.vz * dir.vz;
                if (cross < -6) {
                    tmp2.vx = -(r.vx << 12);
                    tmp2.vy = r.vy > 0 ? 0 : -(r.vy << 12);
                    tmp2.vz = -(r.vz << 12);
                    if (nrm.vy < 0xB50 && e0.vy <= e1.vy) {
                        (obj)->move->charMove->edgeDirty = 1;
                        (obj)->move->charMove->edge0 = e0;
                        (obj)->move->charMove->edge1 = e0;
                    }
                } else if (cross > len + 6) {
                    tmp2.vx = (e1.vx - p.vx) << 12;
                    tmp2.vy = MAXF(e1.vy - p.vy, 0) << 12;
                    tmp2.vz = (e1.vz - p.vz) << 12;
                    if (nrm.vy < 0xB50 && e0.vy >= e1.vy) {
                        (obj)->move->charMove->edgeDirty = 1;
                        (obj)->move->charMove->edge0 = e1;
                        (obj)->move->charMove->edge1 = e1;
                    }
                } else {
                    perp.vx = dir.vz;
                    perp.vy = 0;
                    perp.vz = -dir.vx;
                    (void)&side;
                    side = r.vx * perp.vx + r.vz * perp.vz;
                    if (IABS(side) > 0x6660) {
                        tmp2.vx = EGSMathFIXMul(perp.vx, -side);
                        tmp2.vy = EGSMathFIXMul(perp.vy, -side);
                        tmp2.vz = EGSMathFIXMul(perp.vz, -side);
                    }
                }
            } else {
                tmp2.vx = -(r.vx << 12);
                tmp2.vy = 0;
                tmp2.vz = -(r.vz << 12);
            }
            (obj)->move->translation.next.delta.vx += tmp2.vx;
            (obj)->move->translation.next.delta.vy += tmp2.vy;
            (obj)->move->translation.next.delta.vz += tmp2.vz;
        }
        MovementGobjUpdatePosition(obj, 1, 0);
        dl = (obj)->move->translation.cur.pos;
        p.vx = e1.vx - e0.vx;
        p.vy = e1.vy - e0.vy;
        p.vz = e1.vz - e0.vz;
        if (p.vx == 0 && p.vz == 0) {
            y = MIN(e0.vy, e1.vy);
        } else {
            if (IABS(p.vx) > IABS(p.vz)) {
                y = e0.vy + p.vy * (dl.vx - e0.vx) / p.vx;
            } else {
                y = e0.vy + p.vy * (dl.vz - e0.vz) / p.vz;
            }
        }
        (obj)->move->height = y;
        CollisionGobjUpdateFallFlags(obj);
        CollisionGobjUpdateSpeedFlags(obj, h);
        CollisionGobjApplyAngularFriction(obj);
        }
        }
    }
}

void CollisionGobjBasicUpdate_NonHuman(Gobj *obj) {
    VECTOR push;
    VECTOR base;
    VECTOR v;
    VECTOR vel;
    VECTOR acc;
    s32 t;
    s32 k;
    MoveInfo *move;

    (void)&t;
    move = (obj)->move;
    push = sCollisionZeroVector;
    (obj)->move->edgeFlags &= ~MOVE_EDGE_GROUND;
    (obj)->move->edgeFlags &= ~MOVE_EDGE_FLOOR;
    if (move->collides == 3) {
        base = move->lowest;
    } else {
        base = move->translation.cur.pos;
    }
    push.vy = move->height - base.vy - FIX_TO_INT(move->translation.next.delta.vy);
    if (IABS(push.vy) <= 0x7FFFE) {
        push.vy <<= 12;
        if (push.vy >= -0x4CC0 && move->translation.next.delta.vy <= 0x54C0) {
            v.vx = (obj)->move->translation.next.vel.vx + (obj)->move->translation.next.accel.vx;
            v.vy = (obj)->move->translation.next.vel.vy + (obj)->move->translation.next.accel.vy;
            v.vz = (obj)->move->translation.next.vel.vz + (obj)->move->translation.next.accel.vz;
            if (v.vy <= 0x54C0) {
                (obj)->move->edgeFlags |= MOVE_EDGE_GROUND;
                (obj)->move->edgeFlags |= MOVE_EDGE_FLOOR;
            }
            move->translation.next.delta.vx += push.vx;
            move->translation.next.delta.vy += push.vy;
            move->translation.next.delta.vz += push.vz;
            if ((obj)->move->edgeFlags & MOVE_EDGE_GROUND) {
                v = sCollisionZeroVector;
                vel = move->translation.next.vel;
                acc = move->translation.next.accel;
                vel.vx += acc.vx;
                vel.vy += acc.vy;
                vel.vz += acc.vz;
                t = move->restitution;
                k = move->friction;
                v.vy = 0;
                if (vel.vy < 0) {
                    v.vy = -vel.vy;
                }
                if (t != 0 && vel.vy < 0) {
                    t = EGSMathFIXMul(vel.vy, -t);
                    v.vy += t;
                }
                if (k != 0 && vel.vy < 0) {
                    vel.vy = 0;
                    acc.vx = EGSMathFIXMul(vel.vx, -k);
                    acc.vy = EGSMathFIXMul(vel.vy, -k);
                    acc.vz = EGSMathFIXMul(vel.vz, -k);
                    v.vx += acc.vx;
                    v.vy += acc.vy;
                    v.vz += acc.vz;
                }
                move->translation.next.accel.vx += v.vx;
                move->translation.next.accel.vy += v.vy;
                move->translation.next.accel.vz += v.vz;
            }
        }
    }
    MovementGobjUpdatePosition(obj, 1, 0);
    MovementGobjUpdateVelocity(obj, 1, 0);
    MovementGobjUpdateMovement(obj, 1, 0);
    CollisionGobjApplyAngularFriction(obj);
}

s32 CollisionGobjUpdate(Gobj *obj) {
    CollisionInfo *info;
    VECTOR *pm;

    if (obj == NULL || (obj)->move == NULL || (obj)->move->coll == NULL) {
        return 0;
    }
    (obj)->move->edgeFlags &= ~MOVE_EDGE_FLOOR;
    (obj)->move->edgeFlags &= ~MOVE_EDGE_GROUND;
    (obj)->move->edgeFlags &= ~MOVE_EDGE_WALL;
    switch ((obj)->move->coll->mode) {
        case COLL_MODE_GRAB:
            CollisionGobjUpdateModeGrab(obj);
            break;
        case COLL_MODE_PHYSICS:
            CollisionGobjUpdateModePhysics(obj);
            break;
        default:
            return 0;
    }
    CollisionGobjUpdateFallFlags(obj);
    info = (obj)->move->coll;
    info->drive.vx = 0;
    info->drive.vy = 0;
    info->drive.vz = 0;
    info->noCarry[0] = 1;
    info->noCarry[1] = 1;
    info->noCarry[2] = 1;
    pm = &(obj)->move->pendingMove;
    if (pm->vx != 0 || pm->vy != 0 || pm->vz != 0) {
        pm->vx <<= 12;
        pm->vy <<= 12;
        pm->vz <<= 12;
        (obj)->move->translation.next.delta.vx += pm->vx;
        (obj)->move->translation.next.delta.vy += pm->vy;
        (obj)->move->translation.next.delta.vz += pm->vz;
        pm->vx = 0;
        pm->vy = 0;
        pm->vz = 0;
    }
    MovementGobjUpdatePosition(obj, 1, 0);
    CollisionGobjApplyAngularFriction(obj);
    return 1;
}

/* Also called from cobj.c (CollisionPhysicsGobj_DetectorMotion). The first (.vx) stores of b and of
 * each push go through `*(s32 *)&` (non-struct MEMs, so sched orders them like the original). */
s32 CollisionSolveContactPlanes(VECTOR *v, VECTOR *rest, VECTOR *axis, s32 *lenOut, CollisionContact **hits, s32 *count) {
    VECTOR a;
    VECTOR b;
    VECTOR cur;
    VECTOR n;
    VECTOR planes[3];
    s32 dot;
    s32 dot2;
    s32 len;
    s32 ratio;
    s32 pass;
    s32 best;
    s32 min;
    s32 i;
    CollisionContact **next;
    CollisionContact *tmp;

    (void)&dot;
    (void)&dot2;
    (void)&len;
    (void)&ratio;
    pass = 0;
    next = hits;
    do {
        switch (pass) {
            case 0:
                cur = *v;
                break;
            case 1:
                cur = b;
                break;
            case 2:
                cur = b;
                break;
        }
        best = -1;
        min = 0x7FFFFFFF;
        for (i = pass; i < *count; i++) {
            n = hits[i]->normal;
            dot = DOT_FIX(cur, n);
            if (((pass == 0 && dot < 0) || dot < -0x3320) && dot < min) {
                switch (pass) {
                    case 0:
                        best = i;
                        min = dot;
                        break;
                    case 1:
                        dot2 = DOT_FIX(planes[0], n);
                        if (IABS(dot2) < 0xF0B) {
                            best = i;
                            min = dot;
                        }
                        break;
                    case 2:
                        dot2 = DOT_FIX(planes[0], n);
                        if (IABS(dot2) < 0xF0B) {
                            dot2 = DOT_FIX(planes[1], n);
                            if (IABS(dot2) < 0xF0B) {
                                best = i;
                                min = dot;
                            }
                        }
                        break;
                }
            }
        }
        if (best >= 0) {
            planes[pass] = hits[best]->normal;
            switch (pass) {
                case 0:
                    a.vx = EGSMathFIXMul(planes[0].vx, min);
                    a.vy = EGSMathFIXMul(planes[0].vy, min);
                    a.vz = EGSMathFIXMul(planes[0].vz, min);
                    b.vx = v->vx - a.vx;
                    b.vy = v->vy - a.vy;
                    b.vz = v->vz - a.vz;
                    break;
                case 1:
                    OuterProduct12((VECTOR *)&planes[1], (VECTOR *)&planes[0], (VECTOR *)axis);
                    GTEMath_VectorNormal((VECTOR *)axis, (VECTOR *)axis);
                    *lenOut = DOT_FIX(*v, *axis);
                    *(s32 *)&b = EGSMathFIXMul(axis->vx, *lenOut);
                    b.vy = EGSMathFIXMul(axis->vy, *lenOut);
                    b.vz = EGSMathFIXMul(axis->vz, *lenOut);
                    a.vx = v->vx - b.vx;
                    a.vy = v->vy - b.vy;
                    a.vz = v->vz - b.vz;
                    break;
                case 2:
                    a = *v;
                    b.vx = 0;
                    b.vy = 0;
                    b.vz = 0;
                    break;
            }
            tmp = hits[best];
            hits[best] = *next;
            *next = tmp;
            next++;
            pass++;
        }
    } while (pass < 3 && best >= 0);
    switch (pass) {
        case 1:
            EGSMath_VectorModulus(&b, lenOut);
            if (*lenOut != 0) {
                axis->vx = EGSMathFIXDiv(b.vx, *lenOut);
                axis->vy = EGSMathFIXDiv(b.vy, *lenOut);
                axis->vz = EGSMathFIXDiv(b.vz, *lenOut);
                break;
            }
            axis->vx = 0;
            axis->vy = 0;
            axis->vz = 0;
            break;
        case 2:
            break;
        case 3:
            *lenOut = 0;
            axis->vx = 0;
            axis->vy = 0;
            axis->vz = 0;
            break;
    }
    *count = pass;
    *rest = b;
    switch (*count) {
        case 1:
            hits[0]->push = a;
            hits[0]->weight = 0x1000;
            break;
        case 2:
            mSolvePlanes[0] = hits[0]->normal;
            mSolvePlanes[1] = hits[1]->normal;
            EGSMath_VectorModulus(&a, &len);
            mSolvePlanes[2].vx = EGSMathFIXDiv(a.vx, len);
            mSolvePlanes[2].vy = EGSMathFIXDiv(a.vy, len);
            mSolvePlanes[2].vz = EGSMathFIXDiv(a.vz, len);
            EGSMathINT_SolveLinear2VectorEquationForParameters(mSolvePlanes, mSolveParams);
            ratio = EGSMathFIXDiv(mSolveParams[1], mSolveParams[0]);
            hits[0]->weight = ratio;
            mSolvePlanes[0].vx = EGSMathFIXMul(mSolvePlanes[0].vx, len);
            mSolvePlanes[0].vy = EGSMathFIXMul(mSolvePlanes[0].vy, len);
            mSolvePlanes[0].vz = EGSMathFIXMul(mSolvePlanes[0].vz, len);
            *(s32 *)&hits[0]->push = EGSMathFIXMul(mSolvePlanes[0].vx, ratio);
            hits[0]->push.vy = EGSMathFIXMul(mSolvePlanes[0].vy, ratio);
            hits[0]->push.vz = EGSMathFIXMul(mSolvePlanes[0].vz, ratio);
            ratio = EGSMathFIXDiv(mSolveParams[3], mSolveParams[2]);
            hits[1]->weight = ratio;
            mSolvePlanes[1].vx = EGSMathFIXMul(mSolvePlanes[1].vx, len);
            mSolvePlanes[1].vy = EGSMathFIXMul(mSolvePlanes[1].vy, len);
            mSolvePlanes[1].vz = EGSMathFIXMul(mSolvePlanes[1].vz, len);
            *(s32 *)&hits[1]->push = EGSMathFIXMul(mSolvePlanes[1].vx, ratio);
            hits[1]->push.vy = EGSMathFIXMul(mSolvePlanes[1].vy, ratio);
            hits[1]->push.vz = EGSMathFIXMul(mSolvePlanes[1].vz, ratio);
            break;
        case 3:
            mSolvePlanes[0] = hits[0]->normal;
            mSolvePlanes[1] = hits[1]->normal;
            mSolvePlanes[2] = hits[2]->normal;
            EGSMath_VectorModulus(&a, &len);
            mSolvePlanes[3].vx = EGSMathFIXDiv(a.vx, len);
            mSolvePlanes[3].vy = EGSMathFIXDiv(a.vy, len);
            mSolvePlanes[3].vz = EGSMathFIXDiv(a.vz, len);
            EGSMathINT_SolveLinear3VectorEquationForParameters(mSolvePlanes, mSolveParams);
            ratio = EGSMathFIXDiv(mSolveParams[1], mSolveParams[0]);
            hits[0]->weight = ratio;
            mSolvePlanes[0].vx = EGSMathFIXMul(mSolvePlanes[0].vx, len);
            mSolvePlanes[0].vy = EGSMathFIXMul(mSolvePlanes[0].vy, len);
            mSolvePlanes[0].vz = EGSMathFIXMul(mSolvePlanes[0].vz, len);
            *(s32 *)&hits[0]->push = EGSMathFIXMul(mSolvePlanes[0].vx, ratio);
            hits[0]->push.vy = EGSMathFIXMul(mSolvePlanes[0].vy, ratio);
            hits[0]->push.vz = EGSMathFIXMul(mSolvePlanes[0].vz, ratio);
            ratio = EGSMathFIXDiv(mSolveParams[3], mSolveParams[2]);
            hits[1]->weight = ratio;
            mSolvePlanes[1].vx = EGSMathFIXMul(mSolvePlanes[1].vx, len);
            mSolvePlanes[1].vy = EGSMathFIXMul(mSolvePlanes[1].vy, len);
            mSolvePlanes[1].vz = EGSMathFIXMul(mSolvePlanes[1].vz, len);
            *(s32 *)&hits[1]->push = EGSMathFIXMul(mSolvePlanes[1].vx, ratio);
            hits[1]->push.vy = EGSMathFIXMul(mSolvePlanes[1].vy, ratio);
            hits[1]->push.vz = EGSMathFIXMul(mSolvePlanes[1].vz, ratio);
            ratio = EGSMathFIXDiv(mSolveParams[5], mSolveParams[4]);
            hits[2]->weight = ratio;
            mSolvePlanes[2].vx = EGSMathFIXMul(mSolvePlanes[2].vx, len);
            mSolvePlanes[2].vy = EGSMathFIXMul(mSolvePlanes[2].vy, len);
            mSolvePlanes[2].vz = EGSMathFIXMul(mSolvePlanes[2].vz, len);
            *(s32 *)&hits[2]->push = EGSMathFIXMul(mSolvePlanes[2].vx, ratio);
            hits[2]->push.vy = EGSMathFIXMul(mSolvePlanes[2].vy, ratio);
            hits[2]->push.vz = EGSMathFIXMul(mSolvePlanes[2].vz, ratio);
            break;
    }
    return 1;
}

/* Also called from cobj.c (CollisionPhysicsGobj_DetectorMotion). */
s32 CollisionGetRelativeMotion(Gobj *a, Gobj *b, VECTOR *rel, VECTOR *out) {
    VECTOR va;
    VECTOR vb;
    VECTOR aa;
    VECTOR ab;
    VECTOR pa;
    VECTOR pb;
    VECTOR sum;
    VECTOR vc;
    VECTOR dv;
    s32 ratio;
    s32 ma;
    s32 mb;

    (void)&ratio;
    va = (a)->move->translation.next.vel;
    aa = (a)->move->translation.next.accel;
    ma = (a)->move->mass;
    if (ma == 0x1000) {
        pa = va;
    } else {
        pa.vx = EGSMathFIXMul(va.vx, ma);
        pa.vy = EGSMathFIXMul(va.vy, ma);
        pa.vz = EGSMathFIXMul(va.vz, ma);
    }
    if (b != NULL && (b)->move != NULL) {
        vb = (b)->move->translation.next.vel;
        ab = (b)->move->translation.next.accel;
        rel->vx = va.vx - vb.vx;
        rel->vy = va.vy - vb.vy;
        rel->vz = va.vz - vb.vz;
        mb = (b)->move->mass;
        if (mb > 0) {
            if (mb == 0x1000) {
                pb = vb;
            } else {
                pb.vx = EGSMathFIXMul(vb.vx, mb);
                pb.vy = EGSMathFIXMul(vb.vy, mb);
                pb.vz = EGSMathFIXMul(vb.vz, mb);
            }
            sum.vx = pa.vx + pb.vx;
            sum.vy = pa.vy + pb.vy;
            sum.vz = pa.vz + pb.vz;
            ratio = EGSMathFIXDiv(ma, ma + mb);
            vc.vx = EGSMathFIXMul(sum.vx, ratio);
            vc.vy = EGSMathFIXMul(sum.vy, ratio);
            vc.vz = EGSMathFIXMul(sum.vz, ratio);
        } else if (ma == 0x1000) {
            vc = vb;
        } else {
            vc.vx = EGSMathFIXMul(vb.vx, ma);
            vc.vy = EGSMathFIXMul(vb.vy, ma);
            vc.vz = EGSMathFIXMul(vb.vz, ma);
        }
    } else {
        ab.vx = 0;
        ab.vy = 0;
        ab.vz = 0;
        *rel = va;
        vc.vx = 0;
        vc.vy = 0;
        vc.vz = 0;
    }
    dv.vx = vc.vx - pa.vx;
    dv.vy = vc.vy - pa.vy;
    dv.vz = vc.vz - pa.vz;
    if (ma == 0x1000) {
        *out = aa;
    } else {
        out->vx = EGSMathFIXMul(aa.vx, ma);
        out->vy = EGSMathFIXMul(aa.vy, ma);
        out->vz = EGSMathFIXMul(aa.vz, ma);
    }
    out->vx -= dv.vx;
    out->vy -= dv.vy;
    out->vz -= dv.vz;
    return 1;
}

s32 CollisionGobjGetDriveMotion(Gobj *obj, CollisionDetector *det, VECTOR *vel, VECTOR *out) {
    VECTOR fwd;
    VECTOR right;
    VECTOR t;
    VECTOR g;
    s8 carry[3];
    s32 mass;
    CollisionInfo *info;

    mass = (obj)->move->mass;
    info = (obj)->move->coll;
    vel->vx = 0;
    vel->vy = 0;
    vel->vz = 0;
    out->vx = 0;
    out->vy = 0;
    out->vz = 0;
    if (det == info->support) {
        fwd.vx = obj->anim->frame->matrix.m[0][2];
        fwd.vy = obj->anim->frame->matrix.m[1][2];
        fwd.vz = obj->anim->frame->matrix.m[2][2];
        fwd.vy = -fwd.vy;
        right.vx = fwd.vz;
        right.vy = 0;
        right.vz = -fwd.vx;
        if (info->drive.vx != 0) {
            t.vx = EGSMathFIXMul(right.vx, info->drive.vx);
            /* the const read lets the previous store sink past this load, as in the original */
            t.vy = EGSMathFIXMul(right.vy, ((const CollisionInfo *)info)->drive.vx);
            t.vz = EGSMathFIXMul(right.vz, info->drive.vx);
            out->vx += t.vx;
            out->vy += t.vy;
            out->vz += t.vz;
        }
        if (info->drive.vz != 0) {
            t.vx = EGSMathFIXMul(fwd.vx, info->drive.vz);
            /* the const read lets the previous store sink past this load, as in the original */
            t.vy = EGSMathFIXMul(fwd.vy, ((const CollisionInfo *)info)->drive.vz);
            t.vz = EGSMathFIXMul(fwd.vz, info->drive.vz);
            out->vx += t.vx;
            out->vy += t.vy;
            out->vz += t.vz;
        }
        out->vy += info->drive.vy;
        *vel = *out;
        if (mass != 0x1000 && mass != 0) {
            vel->vx = EGSMathFIXDiv(vel->vx, mass);
            vel->vy = EGSMathFIXDiv(vel->vy, mass);
            vel->vz = EGSMathFIXDiv(vel->vz, mass);
        }
        carry[0] = info->noCarry[0] == 0;
        carry[1] = info->noCarry[1] == 0;
        carry[2] = info->noCarry[2] == 0;
        if (carry[0] || carry[1] || carry[2]) {
            g = info->support->translation.next.vel;
            if (carry[0]) {
                if (carry[2]) {
                    out->vx += g.vx;
                    out->vz += g.vz;
                } else {
                    s32 d1;

                    (void)&d1;
                    d1 = DOT_FIX(g, right);
                    t.vx = EGSMathFIXMul(right.vx, d1);
                    t.vy = EGSMathFIXMul(right.vy, d1);
                    t.vz = EGSMathFIXMul(right.vz, d1);
                    out->vx += t.vx;
                    out->vy += t.vy;
                    out->vz += t.vz;
                }
            } else {
                s32 d2;

                (void)&d2;
                d2 = DOT_FIX(g, fwd);
                t.vx = EGSMathFIXMul(fwd.vx, d2);
                t.vy = EGSMathFIXMul(fwd.vy, d2);
                t.vz = EGSMathFIXMul(fwd.vz, d2);
                out->vx += t.vx;
                out->vy += t.vy;
                out->vz += t.vz;
            }
            if (carry[1]) {
                out->vy += g.vy;
            }
            if (mass != 0x1000 && mass != 0) {
                out->vx = EGSMathFIXMul(out->vx, mass);
                out->vy = EGSMathFIXMul(out->vy, mass);
                out->vz = EGSMathFIXMul(out->vz, mass);
            }
            if (out->vy <= 0) {
                out->vy = 0;
            }
            g = info->support->translation.cur.vel;
            if (carry[0]) {
                if (carry[2]) {
                    vel->vx += g.vx;
                    vel->vz += g.vz;
                } else {
                    s32 d3;

                    (void)&d3;
                    d3 = DOT_FIX(g, right);
                    t.vx = EGSMathFIXMul(right.vx, d3);
                    t.vy = EGSMathFIXMul(right.vy, d3);
                    t.vz = EGSMathFIXMul(right.vz, d3);
                    vel->vx += t.vx;
                    vel->vy += t.vy;
                    vel->vz += t.vz;
                }
            } else {
                s32 d4;

                (void)&d4;
                d4 = DOT_FIX(g, fwd);
                t.vx = EGSMathFIXMul(fwd.vx, d4);
                t.vy = EGSMathFIXMul(fwd.vy, d4);
                t.vz = EGSMathFIXMul(fwd.vz, d4);
                vel->vx += t.vx;
                vel->vy += t.vy;
                vel->vz += t.vz;
            }
            if (carry[1]) {
                vel->vy += g.vy;
            }
            if (vel->vy <= 0) {
                vel->vy = 0;
            }
        }
    }
    if (JoystickGobjIsInPureStrafe(obj)) {
        VECTOR axis;
        VECTOR proj;
        MATRIX cam;
        s32 d5;
        s32 d6;

        (void)&d5;
        (void)&d6;
        cam.m[0][0] = CAM_FRAME->matrix.m[0][0];
        cam.m[0][1] = -CAM_FRAME->matrix.m[0][1];
        cam.m[0][2] = CAM_FRAME->matrix.m[0][2];
        cam.m[1][0] = -CAM_FRAME->matrix.m[1][0];
        cam.m[1][1] = CAM_FRAME->matrix.m[1][1];
        cam.m[1][2] = -CAM_FRAME->matrix.m[1][2];
        cam.m[2][0] = CAM_FRAME->matrix.m[2][0];
        cam.m[2][1] = -CAM_FRAME->matrix.m[2][1];
        cam.m[2][2] = CAM_FRAME->matrix.m[2][2];
        proj.vx = cam.m[0][0];
        proj.vy = cam.m[1][0];
        proj.vz = cam.m[2][0];
        axis.vx = -proj.vz;
        axis.vy = 0;
        axis.vz = proj.vx;
        d5 = DOT_FIX(*out, axis);
        proj.vx = EGSMathFIXMul(axis.vx, d5);
        proj.vy = EGSMathFIXMul(axis.vy, d5);
        proj.vz = EGSMathFIXMul(axis.vz, d5);
        out->vx -= proj.vx;
        out->vy -= proj.vy;
        out->vz -= proj.vz;
        d6 = DOT_FIX(*vel, axis);
        proj.vx = EGSMathFIXMul(axis.vx, d6);
        proj.vy = EGSMathFIXMul(axis.vy, d6);
        proj.vz = EGSMathFIXMul(axis.vz, d6);
        vel->vx -= proj.vx;
        vel->vy -= proj.vy;
        vel->vz -= proj.vz;
    }
    return 1;
}

/* Also called from cobj.c (CollisionPhysicsGobj_DetectorMotion). */
void CollisionProjectOnContacts(VECTOR *v, CollisionContact **hit, s32 planes, VECTOR *axis, VECTOR *out, s32 *len) {
    VECTOR n;
    s32 dot;
    s32 dot2;

    (void)&dot;
    (void)&dot2;
    if (planes == 1) {
        dot = EGSMathFIXMul(v->vx, (*hit)->normal.vx) + EGSMathFIXMul(v->vy, (*hit)->normal.vy) +
              EGSMathFIXMul(v->vz, (*hit)->normal.vz);
        n.vx = EGSMathFIXMul((*hit)->normal.vx, dot);
        n.vy = EGSMathFIXMul((*hit)->normal.vy, dot);
        n.vz = EGSMathFIXMul((*hit)->normal.vz, dot);
        out->vx = v->vx - n.vx;
        out->vy = v->vy - n.vy;
        out->vz = v->vz - n.vz;
        if (len != NULL) {
            EGSMath_VectorModulus(out, len);
        }
    } else if (planes == 2) {
        dot2 = EGSMathFIXMul(v->vx, axis->vx) + EGSMathFIXMul(v->vy, axis->vy) + EGSMathFIXMul(v->vz, axis->vz);
        out->vx = EGSMathFIXMul(axis->vx, dot2);
        out->vy = EGSMathFIXMul(axis->vy, dot2);
        out->vz = EGSMathFIXMul(axis->vz, dot2);
        if (len != NULL) {
            *len = IABS(dot2);
        }
    } else if (planes == 3) {
        out->vx = 0;
        out->vy = 0;
        out->vz = 0;
        if (len != NULL) {
            *len = 0;
        }
    }
}

