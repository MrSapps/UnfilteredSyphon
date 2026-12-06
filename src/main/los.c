#include "common.h"
#include "scratch.h"
#include "gameobj.h"
#include "gobj.h"
#include "cobj.h"
#include "los.h"
#include "egsdisp.h"
#include "camera.h"
#include "gamecam.h"

s32 EGSMathFIXMul(s32 a, s32 b);
void EGSGeometry_VectorRotateYXZ(VECTOR *in, VECTOR *angles, VECTOR *out);

/* Straight ahead, rotated by the request's angles */
static const VECTOR sLOSForward = { 0, 0, 0x1000, 0 };

void LOSGetGobjLOSTestPoint(Gobj *gobj, VECTOR *out) {
    if ((gobj->kind == GOBJ_KIND_PLAYER || gobj->kind == GOBJ_KIND_NPC) &&
        (gobj->anim->master->flags & EGS_MASTER_HMD) && !(gobj->anim->flags & EGS_ANIM_UNPOSED) && gobj->move != NULL) {
        out->vx = gobj->anim->data.frames[0]->matrix.t[0]; /* the head */
        out->vy = gobj->anim->data.frames[0]->matrix.t[1];
        out->vz = gobj->anim->data.frames[0]->matrix.t[2];
        out->vy = -out->vy - 8;
    } else {
        out->vx = gobj->anim->frame->matrix.t[0];
        out->vy = gobj->anim->frame->matrix.t[1];
        out->vz = gobj->anim->frame->matrix.t[2];
        out->vy = -out->vy;
    }
}

extern u16 gGabeSector;
extern Gobj *losWindowArray[]; /* the windows the last line of sight went through */

s32 EGSMath_VectorModulus(VECTOR *v, s32 *out);
void GTELOSLoop(CobjQuery *query, u8 windows, u8 forcedOnly);
void WindowLOSLoop(CobjQuery *query);

#define HALF(x) ((x) >= 0 ? (x) >> 1 : -(-(x) >> 1))

/* FAKE bits: `fp` is the original's dead `addiu s0,sp,0x10` in the HALF(length) bltz slot: one pseudo set
 * twice (&from, later &ctx for SCRATCH_CALL1) whose first range's uses were folded away. The empty asm
 * uses raise its refs so global-alloc ranks it above req (s0 vs s1); setting it before the `from` movstr
 * keeps cse from turning it into a copy of the movstr address pseudo (combine can't merge across the call).
 * cam.vx in a1 is pinned with a register local. */
u8 _LOSPoint2Point(LOSRequest *req) {
    VECTOR from;
    VECTOR delta;
    VECTOR half;
    VECTOR mid;
    VECTOR cam;
    CobjQuery ctx;
    s32 length;
    s32 halfLength;
    VECTOR *fp;

    fp = &from;
    from = *req->from;
    delta.vx = req->to->vx - req->from->vx;
    delta.vy = req->to->vy - req->from->vy;
    delta.vz = req->to->vz - req->from->vz;
    EGSMath_VectorModulus(&delta, &length);
    halfLength = HALF(length);
    __asm__("" : : "r"(fp));
    __asm__("" : : "r"(fp));
    __asm__("" : : "r"(fp));
    half.vx = HALF(delta.vx);
    half.vy = HALF(delta.vy);
    half.vz = HALF(delta.vz);
    mid.vx = from.vx + half.vx;
    mid.vy = from.vy + half.vy;
    mid.vz = from.vz + half.vz;
    { register s32 cx __asm__("$5"); cx = gCamera->display->frame->matrix.t[0]; cam.vx = cx; }
    cam.vy = gCamera->display->frame->matrix.t[1];
    cam.vz = gCamera->display->frame->matrix.t[2];
    cam.vy = -cam.vy;
    do {} while (0);

    {
        u16 s = gGabeSector;
        ctx.kind = 0;
        ctx.sector = s;
    }
    ctx.stopOnHit = req->hitPos == NULL;
    ctx.nodeFilter.u.los.ray.origin = from;
    ctx.nodeFilter.u.los.ray.dir = delta;
    ctx.nodeFilter.u.los.mid = mid;
    ctx.nodeFilter.u.los.ignore = req->fromObj;
    ctx.nodeFilter.u.los.target = req->toObj;
    ctx.nodeFilter.u.los.radius = halfLength + 0xF00;
    ctx.nodeFilter.u.los.length = length;
    ctx.nodeFilter.u.los.halfLength = halfLength;
    ctx.nodeFilter.u.los.unk10 = 1;
    ctx.nodeFilter.u.los.nearestZ = 0x7FFFFFFF;
    ctx.nodeFilter.u.los.hit = 0;
    ctx.nodeFilter.u.los.hitPos = *req->to;
    if (req->toObj != NULL) {
        ctx.nodeFilter.u.los.hitInfo.gobj = req->toObj;
        ctx.nodeFilter.u.los.hitInfo.type = COBJ_TYPE_GOBJ;
        ctx.nodeFilter.u.los.hitInfo.unk05 = 0;
        ctx.nodeFilter.u.los.hitInfo.flags = 0;
        ctx.nodeFilter.u.los.hitInfo.pooled = 0;
        ctx.nodeFilter.u.los.hitInfo.callback = 0;
        ctx.nodeFilter.u.los.hitInfo.inside = 0;
        ctx.nodeFilter.u.los.hitInfo.next = NULL;
    } else {
        ctx.nodeFilter.u.los.hitInfo.gobj = NULL;
        ctx.nodeFilter.u.los.hitInfo.type = 0;
        ctx.nodeFilter.u.los.hitInfo.unk05 = 0;
        ctx.nodeFilter.u.los.hitInfo.flags = 0;
        ctx.nodeFilter.u.los.hitInfo.pooled = 0;
        ctx.nodeFilter.u.los.hitInfo.callback = 0;
        ctx.nodeFilter.u.los.hitInfo.inside = 0;
        ctx.nodeFilter.u.los.hitInfo.next = NULL;
    }
    GTELOSLoop(&ctx, 0, 0);
    if (req->noHit != NULL) {
        *req->noHit = ctx.nodeFilter.u.los.hit != 1;
    }
    if (req->hitPos != NULL) {
        *req->hitPos = ctx.nodeFilter.u.los.hitPos;
        if (req->hitNormal != NULL && ctx.nodeFilter.u.los.hit == 1) {
            *req->hitNormal = ctx.nodeFilter.u.los.hitNormal;
        }
        if (req->hitInfo != NULL) {
            *req->hitInfo = ctx.nodeFilter.u.los.hitInfo;
        }
    }
    if (req->windowHit != NULL && req->windowInfo != NULL) {
        ctx.nodeFilter.u.los.hit = 0;
        ctx.nodeFilter.u.los.hitInfo.gobj = NULL;
        ctx.nodeFilter.u.los.hitInfo.type = 0;
        ctx.nodeFilter.u.los.hitInfo.unk05 = 0;
        ctx.nodeFilter.u.los.hitInfo.flags = 0;
        ctx.nodeFilter.u.los.hitInfo.pooled = 0;
        ctx.nodeFilter.u.los.hitInfo.callback = 0;
        ctx.nodeFilter.u.los.hitInfo.inside = 0;
        ctx.nodeFilter.u.los.hitInfo.next = NULL;
        fp = (VECTOR *)&ctx;
        SCRATCH_CALL1(WindowLOSLoop, fp);
        *req->windowHit = losWindowCount != 0;
        dummyCobjInfo.gobj = losWindowArray[0];
        dummyCobjInfo.type = COBJ_TYPE_GOBJ;
        *req->windowInfo = dummyCobjInfo;
    }
    return 0;
}

/* The first product is held in a temp until the next call's arguments are loaded. */
u8 _LOSPointAlongDirection(LOSRequest *req) {
    VECTOR to;
    VECTOR step;
    s32 x;
    s32 y;
    s32 dist;

    x = EGSMathFIXMul(req->dir->vx, req->distance);
    y = req->dir->vy;
    dist = req->distance;
    step.vx = x;
    step.vy = EGSMathFIXMul(y, dist);
    step.vz = EGSMathFIXMul(req->dir->vz, req->distance);
    to.vx = req->from->vx + step.vx;
    to.vy = req->from->vy + step.vy;
    to.vz = req->from->vz + step.vz;
    req->to = &to;
    return _LOSPoint2Point(req);
}

/* The first product is held in a temp until the next call's arguments are loaded. */
u8 _LOSPointAlongAngleDirectionYXZ(LOSRequest *req) {
    VECTOR to;
    VECTOR dir = sLOSForward;
    s32 x;
    s32 dist;

    EGSGeometry_VectorRotateYXZ(&dir, req->angles, &dir);
    x = EGSMathFIXMul(dir.vx, req->distance);
    dist = req->distance;
    dir.vx = x;
    dir.vy = EGSMathFIXMul(dir.vy, dist);
    dir.vz = EGSMathFIXMul(dir.vz, req->distance);
    to.vx = req->from->vx + dir.vx;
    to.vy = req->from->vy + dir.vy;
    to.vz = req->from->vz + dir.vz;
    req->to = &to;
    req->toObj = (Gobj *)-1;
    return _LOSPoint2Point(req);
}

u8 _LOSGobj2Gobj(LOSRequest *req) {
    VECTOR from;
    VECTOR to;

    if (req->fromObj == NULL || req->toObj == NULL || req->fromObj->anim == NULL || req->toObj->anim == NULL) {
        return 0;
    }
    LOSGetGobjLOSTestPoint(req->fromObj, &from);
    LOSGetGobjLOSTestPoint(req->toObj, &to);
    req->from = &from;
    req->to = &to;
    return _LOSPoint2Point(req);
}

u8 _LOSGobj2Point(LOSRequest *req) {
    VECTOR from;

    if (req->fromObj == NULL || req->fromObj->anim == NULL) {
        return 0;
    }
    LOSGetGobjLOSTestPoint(req->fromObj, &from);
    req->from = &from;
    return _LOSPoint2Point(req);
}

/* The first product is held in a temp until the next call's arguments are loaded. */
u8 _LOSGobjAlongDirection(LOSRequest *req) {
    VECTOR from;
    VECTOR to;
    VECTOR step;
    s32 x;
    s32 y;
    s32 dist;

    if (req->fromObj == NULL || req->fromObj->anim == NULL) {
        return 0;
    }
    LOSGetGobjLOSTestPoint(req->fromObj, &from);
    x = EGSMathFIXMul(req->dir->vx, req->distance);
    y = req->dir->vy;
    dist = req->distance;
    step.vx = x;
    step.vy = EGSMathFIXMul(y, dist);
    step.vz = EGSMathFIXMul(req->dir->vz, req->distance);
    to.vx = from.vx + step.vx;
    to.vy = from.vy + step.vy;
    to.vz = from.vz + step.vz;
    req->from = &from;
    req->to = &to;
    return _LOSPoint2Point(req);
}

/* The first product is held in a temp until the next call's arguments are loaded. */
u8 _LOSGobjAlongAngleDirectionYXZ(LOSRequest *req) {
    VECTOR from;
    VECTOR to;
    VECTOR dir = sLOSForward;
    s32 x;
    s32 dist;

    if (req->fromObj == NULL || req->fromObj->anim == NULL) {
        return 0;
    }
    LOSGetGobjLOSTestPoint(req->fromObj, &from);
    EGSGeometry_VectorRotateYXZ(&dir, req->angles, &dir);
    x = EGSMathFIXMul(dir.vx, req->distance);
    dist = req->distance;
    dir.vx = x;
    dir.vy = EGSMathFIXMul(dir.vy, dist);
    dir.vz = EGSMathFIXMul(dir.vz, req->distance);
    to.vx = from.vx + dir.vx;
    to.vy = from.vy + dir.vy;
    to.vz = from.vz + dir.vz;
    req->from = &from;
    req->to = &to;
    return _LOSPoint2Point(req);
}

/* The hitInfo tail stores are written in both arms: cross-jumping merges them after sched1,
 * so sched1 sees the GTELOSLoop arg sets alone in the join block and keeps them by the call. */
u8 _LOSPoint2PointCollide(LOSRequest *req) {
    VECTOR from;
    VECTOR delta;
    VECTOR half;
    VECTOR mid;
    CobjQuery ctx;
    s32 length;
    s32 halfLength;

    from = *req->from;
    delta.vx = req->to->vx - req->from->vx;
    delta.vy = req->to->vy - req->from->vy;
    delta.vz = req->to->vz - req->from->vz;
    EGSMath_VectorModulus(&delta, &length);
    halfLength = HALF(length);
    half.vx = HALF(delta.vx);
    half.vy = HALF(delta.vy);
    half.vz = HALF(delta.vz);
    mid.vx = from.vx + half.vx;
    mid.vy = from.vy + half.vy;
    mid.vz = from.vz + half.vz;

    ctx.kind = 0;
    ctx.sector = gGabeSector;
    ctx.stopOnHit = req->hitPos == NULL && req->hitNormal == NULL && req->hitInfo == NULL;
    ctx.nodeFilter.u.los.ray.origin = from;
    ctx.nodeFilter.u.los.ray.dir = delta;
    ctx.nodeFilter.u.los.mid = mid;
    ctx.nodeFilter.u.los.ignore = req->fromObj;
    ctx.nodeFilter.u.los.target = req->toObj;
    ctx.nodeFilter.u.los.radius = halfLength + 0xF00;
    ctx.nodeFilter.u.los.length = length;
    ctx.nodeFilter.u.los.halfLength = halfLength;
    ctx.nodeFilter.u.los.unk10 = 1;
    ctx.nodeFilter.u.los.nearestZ = 0x7FFFFFFF;
    ctx.nodeFilter.u.los.hit = 0;
    ctx.nodeFilter.u.los.hitPos = *req->to;
    if (req->toObj != NULL) {
        ctx.nodeFilter.u.los.hitInfo.gobj = req->toObj;
        ctx.nodeFilter.u.los.hitInfo.type = COBJ_TYPE_GOBJ;
        ctx.nodeFilter.u.los.hitInfo.unk05 = 0;
        ctx.nodeFilter.u.los.hitInfo.flags = 0;
        ctx.nodeFilter.u.los.hitInfo.pooled = 0;
        ctx.nodeFilter.u.los.hitInfo.callback = 0;
        ctx.nodeFilter.u.los.hitInfo.inside = 0;
        ctx.nodeFilter.u.los.hitInfo.next = NULL;
    } else {
        ctx.nodeFilter.u.los.hitInfo.gobj = NULL;
        ctx.nodeFilter.u.los.hitInfo.type = 0;
        ctx.nodeFilter.u.los.hitInfo.unk05 = 0;
        ctx.nodeFilter.u.los.hitInfo.flags = 0;
        ctx.nodeFilter.u.los.hitInfo.pooled = 0;
        ctx.nodeFilter.u.los.hitInfo.callback = 0;
        ctx.nodeFilter.u.los.hitInfo.inside = 0;
        ctx.nodeFilter.u.los.hitInfo.next = NULL;
    }
    GTELOSLoop(&ctx, 1, 0);
    if (req->noHit != NULL) {
        *req->noHit = ctx.nodeFilter.u.los.hit != 1;
    }
    if (req->hitPos != NULL) {
        *req->hitPos = ctx.nodeFilter.u.los.hitPos;
    }
    if (req->hitNormal != NULL && ctx.nodeFilter.u.los.hit == 1) {
        *req->hitNormal = ctx.nodeFilter.u.los.hitNormal;
    }
    if (req->hitInfo != NULL) {
        *req->hitInfo = ctx.nodeFilter.u.los.hitInfo;
    }
    return 0;
}
