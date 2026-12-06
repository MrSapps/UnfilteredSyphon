#include "common.h"
#include "gobj.h"
#include "system.h"
#include "physics.h"

/* .data (docs/data_migration.md) */
VECTOR gPhysicsGravityAcceleration = { 0, -10518, 0, 0 }; /* added to accel each tick */

s32 EGSMathFIXMul(s32 a, s32 b);
s32 EGSMathFIXDiv(s32 a, s32 b);
void EGSMath_VectorModulus(VECTOR *v, s32 *out);
void EGSMath_VectorNegate(VECTOR *v, VECTOR *out);
void EGSGeometry_VectorProjectOnPlane(VECTOR *v, VECTOR *normal, VECTOR *out);

#define VECTOR_IS_ZERO(v) ((v)->vx == 0 && (v)->vy == 0 && (v)->vz == 0)

s32 PhysicsGobjBasicInit(Gobj *gobj, s32 mass, u8 gravity) {
    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    gobj->move->mass = mass;
    gobj->move->gravity = gravity;
    return 1;
}

s32 PhysicsGobjInit(Gobj *gobj, s32 mass, u8 gravity) {
    MoveInfo *move;

    if (gobj == NULL) {
        return 0;
    }
    move = gobj->move;
    if (move == NULL) {
        return 0;
    }
    if (move->physics == NULL) {
        if ((move->physics = EGSMemMalloc(8)) == NULL) {
            return 0;
        }
    }
    PhysicsGobjBasicInit(gobj, mass, gravity);
    return 1;
}

s32 PhysicsGobjUpdate(Gobj *gobj) {
    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    if (gobj->move->physics == NULL) {
        return 0;
    }
    if (gobj->move->gravity == 1) {
        gobj->move->translation.next.accel.vx += gPhysicsGravityAcceleration.vx;
        gobj->move->translation.next.accel.vy += gPhysicsGravityAcceleration.vy;
        gobj->move->translation.next.accel.vz += gPhysicsGravityAcceleration.vz;
    }
    return 1;
}

s32 PhysicsGobjRegisterForce(Gobj *gobj, VECTOR *force) {
    VECTOR accel;
    s32 *v; /* accel as an array: v[0] is a plain scalar store */
    s32 mass;

    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    mass = gobj->move->mass;
    if (mass > 0 && mass != 0x1000) {
        v = &accel.vx;
        v[0] = EGSMathFIXDiv(force->vx, mass);
        v[1] = EGSMathFIXDiv(force->vy, mass);
        v[2] = EGSMathFIXDiv(force->vz, mass);
        gobj->move->translation.next.accel.vx += accel.vx;
        gobj->move->translation.next.accel.vy += accel.vy;
        gobj->move->translation.next.accel.vz += accel.vz;
    } else {
        gobj->move->translation.next.accel.vx += force->vx;
        gobj->move->translation.next.accel.vy += force->vy;
        gobj->move->translation.next.accel.vz += force->vz;
    }
    return 1;
}

/* Case 2's deceleration lives in memory (reloaded and negated before each call): it is passed
 * by address to the scaling helper. */
static inline void iFrictionScale(VECTOR *vel, s32 *decel, VECTOR *out) {
    out->vx = EGSMathFIXMul(vel->vx, -*decel);
    out->vy = EGSMathFIXMul(vel->vy, -*decel);
    out->vz = EGSMathFIXMul(vel->vz, -*decel);
}

s32 PhysicsApplyFrictionToVelocity(s32 friction, VECTOR *vel, s32 mode, VECTOR *normal, VECTOR *out) {
    s32 speed;
    s32 decel;
    s32 *o;

    if (friction <= 0 || (normal != NULL && VECTOR_IS_ZERO(normal) == 1) ||
        (vel != NULL && VECTOR_IS_ZERO(vel) == 1)) {
        out->vx = 0;
        out->vy = 0;
        out->vz = 0;
    } else {
        switch (mode) {
            case 0:
                EGSMath_VectorModulus(vel, &speed);
                if (friction < speed) {
                    friction = -friction;
                    out->vx = EGSMathFIXMul(vel->vx, friction);
                    out->vy = EGSMathFIXMul(vel->vy, friction);
                    out->vz = EGSMathFIXMul(vel->vz, friction);
                    /* through a plain s32 pointer: the stores may alias speed, so each
                     * out->v? store stays ahead of the next speed reload */
                    o = &out->vx;
                    o[0] = EGSMathFIXDiv(o[0], speed);
                    o[1] = EGSMathFIXDiv(o[1], speed);
                    o[2] = EGSMathFIXDiv(o[2], speed);
                } else {
                    EGSMath_VectorNegate(vel, out);
                }
                break;
            case 1:
                if (friction < 0x1000) {
                    friction = -friction;
                    out->vx = EGSMathFIXMul(vel->vx, friction);
                    out->vy = EGSMathFIXMul(vel->vy, friction);
                    out->vz = EGSMathFIXMul(vel->vz, friction);
                } else {
                    EGSMath_VectorNegate(vel, out);
                }
                break;
            case 2:
                EGSMath_VectorModulus(vel, &speed);
                decel = EGSMathFIXMul(friction, speed);
                if (decel < 0x1000) {
                    iFrictionScale(vel, &decel, out);
                } else {
                    EGSMath_VectorNegate(vel, out);
                }
                break;
    }
    /* never leave a component exactly zero */
    if (out->vx == 0) {
        out->vx = vel->vx > 0 ? -1 : vel->vx < 0;
    }
    if (out->vy == 0) {
        out->vy = vel->vy > 0 ? -1 : vel->vy < 0;
    }
    if (out->vz == 0) {
        out->vz = vel->vz > 0 ? -1 : vel->vz < 0;
    }
    if (normal != NULL) {
        EGSGeometry_VectorProjectOnPlane(out, normal, out);
    }
    }
    return 1;
}
