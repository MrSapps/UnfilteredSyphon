#include "common.h"
#include "game.h"
#include "gobj.h"
#include "scratch.h"
#include "camera.h"

/*
 * camera.c's data in original order (docs/data_migration.md). The main camera
 * (0x80112DE4) and gCamera are gamecam.c's.
 */

/* .data */
VECTOR32 gDefaultPosition = { 0, 0, 0, 0 };
VECTOR32 gDefaultAngle = { 0, 0, 0, 0 };
CameraModeParams gDefaultInitParams = { -1 };

/* .sdata */
Camera *gCameraList[CAMERA_COUNT] = { NULL, NULL };
u8 gDefaultDisplayPriority = 2;
static u16 mCameraNextId = 0;
static s32 mCameraUnused = 0; /* unreferenced */

/* One component of a move's current value, sprung towards its goal (CameraMoveStep). */
typedef struct CameraSpring {
    /* 0x00 */ s32 value;
    /* 0x04 */ s32 vel;
    /* 0x08 */ s32 accel;
    /* 0x0C */ s32 target;
    /* 0x10 */ s32 targetVel;
    /* 0x14 */ s32 targetAccel;
    /* 0x18 */ s32 maxVel;
    /* 0x1C */ s32 maxAccel;
    /* 0x20 */ s32 gain;
} CameraSpring; /* size 0x24 */

/* A whole vector sprung towards its goal (CameraSpringStepXZ works in the XZ plane). */
typedef struct CameraSpringVec {
    /* 0x00 */ VECTOR32 value;
    /* 0x10 */ VECTOR32 vel;
    /* 0x20 */ VECTOR32 accel;
    /* 0x30 */ VECTOR32 target;
    /* 0x40 */ VECTOR32 targetVel;
    /* 0x50 */ VECTOR32 targetAccel;
    /* 0x60 */ s32 maxVel;
    /* 0x64 */ s32 maxAccel;
    /* 0x68 */ s32 gain;
} CameraSpringVec;

/* .bss: CameraMoveStep's spring work areas */
static CameraSpring mCameraSpring;
static CameraSpringVec mCameraSpringVec;

/* .rdata */
static const s32 mCameraOnes[4] = { 1, 1, 1, 0 }; /* starts every game TU's .rdata */

u8 CameraMoveSetGoalScalar(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveSetGoalVector(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveSetGoalAngle(CameraMoveInfo *move, CameraAccess *access);
u8 CameraAccessGetVector(VECTOR32 *src, VECTOR32 *unused, u32 type, CameraAccess *access);
u8 CameraMoveSetGoalAngleFromDirection(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveHoldGoal(CameraMoveInfo *move, s32 *mask);
void CameraWrapAngle(s32 angle, s32 *out);
void CameraUnwrapAngleNear(s32 angle, s32 ref, s32 *out);
u8 CameraMoveInfoAccess(s32 op, CameraMoveInfo *move, u32 field, CameraAccess *access);
u8 CameraAccessVector(s32 op, VECTOR32 *p, VECTOR32 *next, u32 type, CameraAccess *access);
u8 CameraMoveAccessGoal(s32 op, CameraMoveInfo *move, CameraAccess *access);
u8 CameraAccessReadOnlyVector(s32 op, s32 *src, VECTOR32 *next, u32 type, CameraAccess *access);
u8 CameraFrameInfoAccess(s32 op, CameraFrameInfo *info, u32 field, CameraAccess *access);
u8 CameraAccessFramePointer(s32 op, EGSFrame **p, u8 writable, CameraAccess *access);
u8 CameraAccessFrameVector(s32 op, VECTOR32 *p, u8 writable, CameraAccess *access);
u8 CameraAccessSetVector(VECTOR32 *dst, VECTOR32 *next, u32 type, CameraAccess *access);
u8 CameraMoveSetGoal(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveSetGoalDirection(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveAddGoal(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveAddGoalScalar(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveAddGoalVector(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveAddGoalAngle(CameraMoveInfo *move, CameraAccess *access);
void CameraUpdateLeadFrame(Camera *cam);
void CameraUpdateWatchFrame(Camera *cam);
void CameraMotionUpdate(CameraMotion *m, VECTOR32 *value, u8 full);

void EGSMath_ValueModulus(s32 value, s32 mod, s32 *out);
void EGSFrameTransformPoint(VECTOR32 *point, EGSFrame *frame, s32 arg2, VECTOR32 *out);
void EGSFrameGetOrientation(EGSFrame *frame, s32 arg1, VECTOR32 *out);
void *memset(void *dst, s32 c, u32 n);
void EGSDisplayProjectionAngleToDistance(s32 angle, u16 *dist);
void EGSCameraCreate(EGSFrame *parent, VECTOR32 *pos, u16 dist, void *region, u8 priority, s32 otShift, s32 unused, EGSCamera **out);
void EGSFrameSetRotationYXZ(EGSFrame *frame, s32 arg1, VECTOR32 *angle);
extern GOBJ_MATRIX gCameraOriginalMatrices[CAMERA_COUNT];
extern s32 gCameraOriginalProjections[CAMERA_COUNT];

void EGSFrameGetMatrix(EGSFrame *frame, s32 arg1, GOBJ_MATRIX *m);
void EGSFrameSetMatrix(EGSFrame *frame, s32 arg1, GOBJ_MATRIX *m);
void EGSFrameGetLocalAxes(EGSFrame *frame, s32 arg1, VECTOR32 *x, VECTOR32 *y, VECTOR32 *z);
void EGSFrameSetLocalAxes(EGSFrame *frame, s32 arg1, VECTOR32 *x, VECTOR32 *y, VECTOR32 *z);
void EGSFrameGetLocalY(EGSFrame *frame, s32 arg1, VECTOR32 *out);
void EGSFrameGetLocalZ(EGSFrame *frame, s32 arg1, VECTOR32 *out);
void EGSGeometryFIX_VectorGetAngleFromXZPlane(VECTOR32 *v, s32 *out);
void EGSGeometry_VectorGetXZAngleFromZAxis(VECTOR32 *v, s32 *out);
void EGSMath_VectorINTtoFIX(VECTOR32 *in, VECTOR32 *out);
s32 EGSMathFIXMul(s32 a, s32 b);
u8 CameraScaleForDisplay(Camera *cam);
void CameraUpdate(Camera *cam);
u8 CameraMoveStep(CameraMoveInfo *move);
void EGSMiscMemcpy(void *dst, void *src, s32 size);
void EGSGeometry_ReverseTransformVector(VECTOR32 *in, GOBJ_MATRIX *m, VECTOR32 *out);

void SYSCameraInit(void) {
    mCameraNextId = 0;
}

u8 CameraInit(Camera *cam, EGSCamera *display, VECTOR32 *pos, VECTOR32 *angle, s32 fov, void *region,
              u8 priority, s32 unused, CameraModeFuncs *funcs, CameraModeParams *params, u8 activate, u8 show) {
    u8 ret = 1;
    u16 dist;
    s32 id;
    s32 next;

    if (cam == NULL || region == NULL) {
        ret = 0;
    } else {
        memset(cam, 0, sizeof(Camera));
        if (pos == NULL) {
            pos = &gDefaultPosition;
        }
        if (fov < 0) {
            fov = 0x2AA;
        }
        if (priority >= 5) {
            priority = gDefaultDisplayPriority;
        }
        if (angle == NULL) {
            angle = &gDefaultAngle;
        }
        if (params == NULL) {
            params = &gDefaultInitParams;
        }
        EGSDisplayProjectionAngleToDistance(fov, &dist);
        if (display == NULL) {
            EGSCameraCreate(NULL, pos, dist, region, priority, 11, unused, &cam->display);
            id = mCameraNextId;
            next = id + 1;
            cam->display->id = (s16)id;
            cam->display->flags |= EGS_CAMERA_GAME;
            mCameraNextId = next;
            EGSFrameSetRotationYXZ(cam->display->frame, 0, angle);
        } else {
            cam->display = display;
        }
        cam->self.frame = cam->display->frame;
        cam->self.pos.value = *pos;
        cam->self.pos.vel.vx = 0;
        cam->self.pos.vel.vy = 0;
        cam->self.pos.vel.vz = 0;
        cam->self.pos.accel.vx = 0;
        cam->self.pos.accel.vy = 0;
        cam->self.pos.accel.vz = 0;
        cam->self.angle.value = *angle;
        cam->self.angle.vel.vx = 0;
        cam->self.angle.vel.vy = 0;
        cam->self.angle.vel.vz = 0;
        cam->self.angle.accel.vx = 0;
        cam->self.angle.accel.vy = 0;
        cam->self.angle.accel.vz = 0;
        CameraSetLeadFrame(cam, NULL, NULL);
        CameraSetWatchFrame(cam, NULL, NULL);
        CameraSetMode(cam, funcs, params);
        cam->access.vec.vx = fov;
        CameraAccessMoveInfo(cam, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_CURRENT);
        cam->access.vec.vx = fov;
        cam->access.apply = 1;
        CameraAccessMoveInfo(cam, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_GOAL);
        if (activate == 1) {
            CameraActivate(cam, 1);
        }
        CameraDisplay(cam, show);
    }
    return ret;
}

u8 CameraActivate(Camera *cam, u8 on) {
    u8 ret = 1;
    s32 i;

    if (on == 1) {
        CameraActivate(cam, 0);
    }
    i = 0;
    if (cam == NULL) {
        ret = 0;
    } else {
        for (; i < CAMERA_COUNT; i++) {
            if (on == 1) {
                if (gCameraList[i] == NULL) {
                    gCameraList[i] = cam;
                    break;
                }
            } else if (gCameraList[i] == cam) {
                gCameraList[i] = NULL;
                break;
            }
        }
        if (i >= CAMERA_COUNT) {
            ret = 0;
        }
    }
    return ret;
}

u8 CameraDisplay(Camera *cam, u8 on) {
    s32 ret = 1;
    EGSCamera *display;

    if (cam == NULL || (display = cam->display) == NULL) {
        ret = 0;
    } else if (on == 1) {
        display->flags |= EGS_CAMERA_DISPLAYED;
    } else {
        display->flags &= ~EGS_CAMERA_DISPLAYED;
    }
    return ret;
}

u8 CameraActivateAndDisplay(Camera *cam, u8 on) {
    s32 ret = CameraActivate(cam, on);

    if (ret == 1) {
        ret = CameraDisplay(cam, on);
    }
    return ret;
}

u8 CameraGetDisplay(Camera *cam, EGSCamera **out) {
    if (cam == NULL) {
        return 0;
    }
    if (out != NULL) {
        *out = cam->display;
        return 1;
    }
    return 0;
}

u8 CameraSetDisplayRegion(Camera *cam, void *region) {
    u8 ret = 0;
    EGSCamera *display;

    if (cam != NULL && region != NULL) {
        display = cam->display;
        ret = 1;
        if (display == NULL) {
            ret = 0;
        } else {
            display->region = region;
        }
    }
    return ret;
}

u8 CameraSetDisplayPriority(Camera *cam, u8 priority) {
    u8 ret = 0;
    EGSCamera *display;

    if (cam != NULL) {
        display = cam->display;
        ret = 1;
        if (display == NULL) {
            ret = 0;
        } else {
            display->priority = priority;
        }
    }
    return ret;
}

u8 CameraSetMode(Camera *cam, CameraModeFuncs *funcs, CameraModeParams *params) {
    CameraModeFuncs *old;
    u8 ret = 1;
    s32 i;
    CameraMoveInfo *move;
    CameraModeMove *mm;
    CameraSpringParams *limit;
    u8 ok1;
    u8 ok2;
    VECTOR32 *src;
    VECTOR32 *frameSrc;
    EGSFrame **framePtr;

    if (params == NULL) {
        ret = cam->access.params != NULL;
    } else {
        cam->access.params = params;
    }
    if (ret == 1) {
        old = cam->funcs;
        cam->funcs = funcs;
        for (i = 0; i < CAMERA_MOVE_MAX; i++) {
            move = &cam->move[i];
            limit = &cam->access.params->spring[i];
            mm = &cam->funcs->moves[i];
            if (move != NULL && limit != NULL && mm != NULL) {
                move->active = mm->active;
                move->type = mm->type;
                move->springMode = mm->springMode;
                if (move->type == CAMERA_VALUE_SCALAR) {
                    move->min.vx = move->nextMin.vx = 0x80000001;
                    move->max.vx = move->nextMax.vx = 0x7FFFFFFF;
                } else {
                    move->min.vx = move->nextMin.vx = 0x80000001;
                    move->min.vy = move->nextMin.vy = 0x80000001;
                    move->min.vz = move->nextMin.vz = 0x80000001;
                    move->max.vx = move->nextMax.vx = 0x7FFFFFFF;
                    move->max.vy = move->nextMax.vy = 0x7FFFFFFF;
                    move->max.vz = move->nextMax.vz = 0x7FFFFFFF;
                }
                EGSMiscMemcpy(&move->spring, limit, sizeof(CameraSpringParams) / sizeof(s32));
                EGSMiscMemcpy(&move->nextSpring, limit, sizeof(CameraSpringParams) / sizeof(s32));
                if (move->type == CAMERA_VALUE_SCALAR) {
                    move->goalSet[0] = 0;
                } else {
                    move->goalSet[0] = 0;
                    move->goalSet[1] = 0;
                    move->goalSet[2] = 0;
                }
            } else {
                ret = 0;
            }
        }
        if (ret == 1) {
            if (cam->move[CAMERA_MOVE_DISTANCE].active == ret) {
                cam->access.vec.vx = cam->access.params->distance;
                cam->access.apply = 1;
                CameraAccessMoveInfo(cam, CAMERA_ACCESS_SET, CAMERA_MOVE_DISTANCE, CAMERA_MOVE_FIELD_GOAL);
            }
            for (i = 0; i < CAMERA_MOVE_MAX; i++) {
                move = &cam->move[i];
                mm = &cam->funcs->moves[i];
                if (mm->moveField <= CAMERA_MOVE_FIELD_GOAL) {
                    ok1 = CameraAccessMoveInfo(cam, CAMERA_ACCESS_GET, mm->moveIndex, mm->moveField);
                } else {
                    ok1 = 0;
                }
                src = cam->access.src;
                ok2 = 0;
                if (mm->frameIndex != -1 && mm->frameField != -1) {
                    ok2 = CameraAccessFrameInfo(cam, CAMERA_ACCESS_GET, mm->frameIndex, mm->frameField);
                }
                frameSrc = cam->access.src;
                framePtr = cam->access.framePtr;
                if (ok1 == 1) {
                    move->origin = src;
                } else if (ok2 == 1 && mm->frameField != CAMERA_FRAME_FIELD_FRAME) {
                    move->origin = frameSrc;
                } else {
                    move->origin = NULL;
                }
                if (ok2 == 1 && mm->frameField == CAMERA_FRAME_FIELD_FRAME) {
                    move->frameRef = framePtr;
                } else {
                    move->frameRef = NULL;
                }
            }
            if (ret == 1 && cam->funcs != old) {
                ret = cam->funcs->init(cam);
            }
        }
    }
    return ret;
}

void CameraSetLeadFrame(Camera *cam, EGSFrame *frame, VECTOR32 *offset) {
    if (cam != NULL) {
        cam->lead.frame = frame;
        if (offset != NULL) {
            cam->lead.offset = *offset;
        }
        CameraUpdateLeadFrame(cam);
        cam->lead.pos.vel.vx = 0;
        cam->lead.pos.vel.vy = 0;
        cam->lead.pos.vel.vz = 0;
        cam->lead.pos.accel.vx = 0;
        cam->lead.pos.accel.vy = 0;
        cam->lead.pos.accel.vz = 0;
        cam->lead.angle.vel.vx = 0;
        cam->lead.angle.vel.vy = 0;
        cam->lead.angle.vel.vz = 0;
        cam->lead.angle.accel.vx = 0;
        cam->lead.angle.accel.vy = 0;
        cam->lead.angle.accel.vz = 0;
    }
}

void CameraSetWatchFrame(Camera *cam, EGSFrame *frame, VECTOR32 *offset) {
    if (cam != NULL) {
        cam->watch.frame = frame;
        if (offset != NULL) {
            cam->watch.offset = *offset;
        }
        CameraUpdateWatchFrame(cam);
        cam->watch.pos.vel.vx = 0;
        cam->watch.pos.vel.vy = 0;
        cam->watch.pos.vel.vz = 0;
        cam->watch.pos.accel.vx = 0;
        cam->watch.pos.accel.vy = 0;
        cam->watch.pos.accel.vz = 0;
        cam->watch.angle.vel.vx = 0;
        cam->watch.angle.vel.vy = 0;
        cam->watch.angle.vel.vz = 0;
        cam->watch.angle.accel.vx = 0;
        cam->watch.angle.accel.vy = 0;
        cam->watch.angle.accel.vz = 0;
    }
}

void CameraSetLeadFrameOffset(Camera *cam, VECTOR32 *offset) {
    cam->lead.offset = *offset;
}

void CameraSetWatchFrameOffset(Camera *cam, VECTOR32 *offset) {
    cam->watch.offset = *offset;
}

u8 CameraSetParent(Camera *cam, Camera *parent) {
    u8 ret = 0;

    if (cam != NULL) {
        if (parent == NULL) {
            cam->self.parent = NULL;
        } else {
            cam->self.parent = parent->self.frame;
        }
        ret = 1;
    }
    return ret;
}

u8 CameraAccessMoveInfo(Camera *cam, s32 op, s32 index, s32 field) {
    CameraMoveInfo *move = &cam->move[index];
    u8 ret;

    if (move != NULL && move->active == 1) {
        ret = CameraMoveInfoAccess(op, move, field, &cam->access);
    } else {
        ret = 0;
    }
    return ret;
}

u8 CameraAccessFrameInfo(Camera *cam, s32 op, s32 which, s32 field) {
    u8 ret;

    cam->access.frame = cam->self.frame;
    switch (which) {
    case CAMERA_FRAME_SELF:
        ret = CameraFrameInfoAccess(op, &cam->self, field, &cam->access);
        break;
    case CAMERA_FRAME_LEAD:
        ret = CameraFrameInfoAccess(op, &cam->lead, field, &cam->access);
        break;
    case CAMERA_FRAME_WATCH:
        ret = CameraFrameInfoAccess(op, &cam->watch, field, &cam->access);
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

u8 CameraMoveInfoAccess(s32 op, CameraMoveInfo *move, u32 field, CameraAccess *access) {
    u8 ret;

    switch (field) {
    case CAMERA_MOVE_FIELD_CURRENT:
        ret = CameraAccessVector(op, &move->current.value, NULL, move->type, access);
        if (op == CAMERA_ACCESS_SET) {
            move->current.vel.vx = 0;
            move->current.vel.vy = 0;
            move->current.vel.vz = 0;
            move->current.accel.vx = 0;
            move->current.accel.vy = 0;
            move->current.accel.vz = 0;
        }
        return ret;
    case CAMERA_MOVE_FIELD_GOAL:
        ret = CameraMoveAccessGoal(op, move, access);
        break;
    case CAMERA_MOVE_FIELD_MIN:
        ret = CameraAccessVector(op, &move->min, &move->nextMin, move->type, access);
        break;
    case CAMERA_MOVE_FIELD_MAX:
        ret = CameraAccessVector(op, &move->max, &move->nextMax, move->type, access);
        break;
    case CAMERA_MOVE_FIELD_MAX_VEL:
        ret = CameraAccessVector(op, &move->spring.maxVel, &move->nextSpring.maxVel, move->type, access);
        break;
    case CAMERA_MOVE_FIELD_MAX_ACCEL:
        ret = CameraAccessVector(op, &move->spring.maxAccel, &move->nextSpring.maxAccel, move->type, access);
        break;
    case CAMERA_MOVE_FIELD_GAIN:
        ret = CameraAccessVector(op, &move->spring.gain, &move->nextSpring.gain, move->type, access);
        break;
    case CAMERA_MOVE_FIELD_GOAL_SET:
        ret = CameraAccessReadOnlyVector(op, move->goalSet, NULL, move->type, access);
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

u8 CameraAccessReadOnlyVector(s32 op, s32 *src, VECTOR32 *next, u32 type, CameraAccess *access) {
    u8 ret;

    if (op == CAMERA_ACCESS_GET) {
        ret = CameraAccessGetVector((VECTOR32 *)src, next, type, access);
    } else {
        ret = 0;
    }
    return ret;
}

u8 CameraAccessVector(s32 op, VECTOR32 *p, VECTOR32 *next, u32 type, CameraAccess *access) {
    u8 ret;

    switch ((u32)op) {
    case CAMERA_ACCESS_GET:
        ret = CameraAccessGetVector(p, next, type, access);
        break;
    case CAMERA_ACCESS_SET:
        ret = CameraAccessSetVector(p, next, type, access);
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

u8 CameraMoveAccessGoal(s32 op, CameraMoveInfo *move, CameraAccess *access) {
    u8 ret;

    switch ((u32)op) {
    case CAMERA_ACCESS_GET:
        ret = CameraAccessGetVector(&move->goal, NULL, move->type, access);
        break;
    case CAMERA_ACCESS_SET:
        ret = CameraMoveSetGoal(move, access);
        break;
    case CAMERA_ACCESS_SET_DIRECTION:
        ret = CameraMoveSetGoalDirection(move, access);
        break;
    case CAMERA_ACCESS_ADD:
        ret = CameraMoveAddGoal(move, access);
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

u8 CameraAccessGetVector(VECTOR32 *src, VECTOR32 *unused, u32 type, CameraAccess *access) {
    s8 ok = 1;
    u8 ret;

    switch (type) {
    case CAMERA_VALUE_SCALAR:
        access->vec.vx = src->vx;
        break;
    case CAMERA_VALUE_VECTOR:
    case CAMERA_VALUE_ANGLE:
        access->vec = *src;
        break;
    default:
        ok = 0;
        break;
    }
    ret = ok;
    if (ret == 1) {
        access->src = src;
    }
    return ret;
}

u8 CameraAccessSetVector(VECTOR32 *dst, VECTOR32 *next, u32 type, CameraAccess *access) {
    u8 ret = 1;

    switch (type) {
    case CAMERA_VALUE_SCALAR:
        dst->vx = access->vec.vx;
        if (access->apply == 1 && next != NULL) {
            next->vx = access->vec.vx;
        }
        break;
    case CAMERA_VALUE_VECTOR:
    case CAMERA_VALUE_ANGLE:
        if (access->mask.vx == 1) {
            dst->vx = access->vec.vx;
        }
        if (access->mask.vy == 1) {
            dst->vy = access->vec.vy;
        }
        if (access->mask.vz == 1) {
            dst->vz = access->vec.vz;
        }
        if (access->apply == 1 && next != NULL) {
            if (access->mask.vx == 1) {
                next->vx = access->vec.vx;
            }
            if (access->mask.vy == 1) {
                next->vy = access->vec.vy;
            }
            if (access->mask.vz == 1) {
                next->vz = access->vec.vz;
            }
        }
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

u8 CameraMoveSetGoal(CameraMoveInfo *move, CameraAccess *access) {
    u8 ret = 1;

    switch ((u32)move->type) {
    case CAMERA_VALUE_SCALAR:
        CameraMoveSetGoalScalar(move, access);
        break;
    case CAMERA_VALUE_VECTOR:
        CameraMoveSetGoalVector(move, access);
        break;
    case CAMERA_VALUE_ANGLE:
        CameraMoveSetGoalAngle(move, access);
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

u8 CameraMoveSetGoalDirection(CameraMoveInfo *move, CameraAccess *access) {
    u8 ret = 1;

    if (move->type == CAMERA_VALUE_ANGLE) {
        CameraMoveSetGoalAngleFromDirection(move, access);
    } else {
        ret = 0;
    }
    return ret;
}

u8 CameraMoveAddGoal(CameraMoveInfo *move, CameraAccess *access) {
    u8 ret = 1;

    switch ((u32)move->type) {
    case CAMERA_VALUE_SCALAR:
        CameraMoveAddGoalScalar(move, access);
        break;
    case CAMERA_VALUE_VECTOR:
        CameraMoveAddGoalVector(move, access);
        break;
    case CAMERA_VALUE_ANGLE:
        CameraMoveAddGoalAngle(move, access);
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

u8 CameraMoveSetGoalScalar(CameraMoveInfo *move, CameraAccess *access) {
    s32 v = access->vec.vx;
    u8 ret = 1;

    move->goal.vx = v < move->min.vx ? move->min.vx : (v > move->max.vx ? move->max.vx : v);
    move->goalSet[0] = 1;
    if (access->apply == 1) {
        ret = CameraMoveHoldGoal(move, NULL);
    }
    return ret;
}

u8 CameraMoveSetGoalVector(CameraMoveInfo *move, CameraAccess *access) {
    u8 ret = 1;
    GOBJ_MATRIX m;
    s32 v;

    if (move->frameRef != NULL) {
        EGSFrameGetMatrix(*move->frameRef, 0, &m);
        EGSGeometry_ReverseTransformVector(&access->vec, &m, &access->vec);
    }
    if (access->mask.vx == 1) {
        v = access->vec.vx;
        move->goal.vx = v < move->min.vx ? move->min.vx : (v > move->max.vx ? move->max.vx : v);
        move->goalSet[0] = 1;
    }
    if (access->mask.vy == 1) {
        v = access->vec.vy;
        move->goal.vy = v < move->min.vy ? move->min.vy : (v > move->max.vy ? move->max.vy : v);
        move->goalSet[1] = 1;
    }
    if (access->mask.vz == 1) {
        v = access->vec.vz;
        move->goal.vz = v < move->min.vz ? move->min.vz : (v > move->max.vz ? move->max.vz : v);
        move->goalSet[2] = 1;
    }
    if (move->origin != NULL) {
        access->vec.vx -= move->origin->vx;
        access->vec.vy -= move->origin->vy;
        access->vec.vz -= move->origin->vz;
    }
    if (access->apply == 1) {
        ret = CameraMoveHoldGoal(move, &access->mask.vx);
    }
    return ret;
}

u8 CameraMoveSetGoalAngle(CameraMoveInfo *move, CameraAccess *access) {
    u8 ret = 1;
    s32 v;

    if (access->mask.vx == 1) {
        v = access->vec.vx;
        access->vec.vx = v < move->min.vx ? move->min.vx : (v > move->max.vx ? move->max.vx : v);
        if (access->vec.vx != move->goal.vx) {
            CameraWrapAngle(access->vec.vx, &move->goal.vx);
            CameraWrapAngle(move->current.value.vx, &move->current.value.vx);
            CameraUnwrapAngleNear(move->current.value.vx, move->goal.vx, &move->current.value.vx);
        }
        move->goalSet[0] = 1;
    }
    if (access->mask.vy == 1) {
        v = access->vec.vy;
        access->vec.vy = v < move->min.vy ? move->min.vy : (v > move->max.vy ? move->max.vy : v);
        if (access->vec.vy != move->goal.vy) {
            CameraWrapAngle(access->vec.vy, &move->goal.vy);
            CameraWrapAngle(move->current.value.vy, &move->current.value.vy);
            CameraUnwrapAngleNear(move->current.value.vy, move->goal.vy, &move->current.value.vy);
        }
        move->goalSet[1] = 1;
    }
    if (access->mask.vz == 1) {
        v = access->vec.vz;
        access->vec.vz = v < move->min.vz ? move->min.vz : (v > move->max.vz ? move->max.vz : v);
        if (access->vec.vz != move->goal.vz) {
            CameraWrapAngle(access->vec.vz, &move->goal.vz);
            CameraWrapAngle(move->current.value.vz, &move->current.value.vz);
            CameraUnwrapAngleNear(move->current.value.vz, move->goal.vz, &move->current.value.vz);
        }
        move->goalSet[2] = 1;
    }
    if (access->apply == 1) {
        ret = CameraMoveHoldGoal(move, &access->mask.vx);
    }
    return ret;
}

u8 CameraMoveSetGoalAngleFromDirection(CameraMoveInfo *move, CameraAccess *access) {
    GOBJ_MATRIX m;
    VECTOR32 v;

    if (move->frameRef != NULL) {
        EGSFrameGetMatrix(*move->frameRef, 0, &m);
        EGSGeometry_ReverseTransformVector(&access->vec, &m, &v);
    } else {
        v = access->vec;
    }
    if (access->mask.vx == 1) {
        EGSGeometryFIX_VectorGetAngleFromXZPlane(&v, &access->vec.vx);
    }
    if (access->mask.vy == 1) {
        if (v.vx == 0 && v.vz == 0) {
            access->vec.vy = move->goal.vy;
        } else {
            EGSGeometry_VectorGetXZAngleFromZAxis(&v, &access->vec.vy);
        }
    }
    if (access->mask.vz == 1) {
        access->vec.vz = move->goal.vz;
    }
    if (move->origin != NULL) {
        access->vec.vx -= move->origin->vx;
        access->vec.vy -= move->origin->vy;
        access->vec.vz -= move->origin->vz;
    }
    return CameraMoveSetGoalAngle(move, access);
}

u8 CameraMoveAddGoalScalar(CameraMoveInfo *move, CameraAccess *access) {
    access->vec.vx += move->goal.vx;
    return CameraMoveSetGoalScalar(move, access);
}

u8 CameraMoveAddGoalVector(CameraMoveInfo *move, CameraAccess *access) {
    access->vec.vx += move->goal.vx;
    access->vec.vy += move->goal.vy;
    access->vec.vz += move->goal.vz;
    return CameraMoveSetGoalVector(move, access);
}

u8 CameraMoveAddGoalAngle(CameraMoveInfo *move, CameraAccess *access) {
    access->vec.vx += move->goal.vx;
    access->vec.vy += move->goal.vy;
    access->vec.vz += move->goal.vz;
    return CameraMoveSetGoalAngle(move, access);
}

/* An angle wrapped into -0x800..0x800 (a full turn is 0x1000). */
void CameraWrapAngle(s32 angle, s32 *out) {
    if ((angle < 0 ? -angle : angle) > 0x1000) {
        EGSMath_ValueModulus(angle, 0x1000, &angle);
    }
    if (angle > 0x800) {
        angle -= 0x1000;
    } else if (angle < -0x800) {
        angle += 0x1000;
    }
    *out = angle;
}

/* angle, moved by a full turn if that brings it within half a turn of ref. */
void CameraUnwrapAngleNear(s32 angle, s32 ref, s32 *out) {
    s32 d = angle - ref;

    if (d > 0x800) {
        *out = angle - 0x1000;
    } else if (d < -0x800) {
        *out = angle + 0x1000;
    } else {
        *out = angle;
    }
}

u8 CameraMoveHoldGoal(CameraMoveInfo *move, s32 *mask) {
    u8 ret = 1;

    if (move->type == CAMERA_VALUE_SCALAR) {
        move->heldGoal.vx = move->goal.vx;
    } else if (mask != NULL) {
        if (mask[0] == 1) {
            move->heldGoal.vx = move->goal.vx;
        }
        if (mask[1] == 1) {
            move->heldGoal.vy = move->goal.vy;
        }
        if (mask[2] == 1) {
            move->heldGoal.vz = move->goal.vz;
        }
    } else {
        ret = 0;
    }
    return ret;
}

u8 CameraFrameInfoAccess(s32 op, CameraFrameInfo *info, u32 field, CameraAccess *access) {
    u8 ret = 1;

    if (info->frame != NULL || field == CAMERA_FRAME_FIELD_FRAME) {
        switch (field) {
        case CAMERA_FRAME_FIELD_FRAME:
            CameraAccessFramePointer(op, &info->frame, 0, access);
            break;
        case CAMERA_FRAME_FIELD_POS:
            CameraAccessFrameVector(op, &info->pos.value, 0, access);
            break;
        case CAMERA_FRAME_FIELD_VEL:
            CameraAccessFrameVector(op, &info->pos.vel, 0, access);
            break;
        case CAMERA_FRAME_FIELD_ACCEL:
            CameraAccessFrameVector(op, &info->pos.accel, 0, access);
            break;
        case CAMERA_FRAME_FIELD_ORIENTATION:
            CameraAccessFrameVector(op, &info->orientation, 0, access);
            break;
        case CAMERA_FRAME_FIELD_PARENT:
            CameraAccessFramePointer(op, &info->parent, 1, access);
            break;
        default:
            if (info->frame == access->frame) { /* the camera's own frame */
                switch ((s32)field) {
                case CAMERA_FRAME_FIELD_ANGLE:
                    CameraAccessFrameVector(op, &info->angle.value, 0, access);
                    break;
                case CAMERA_FRAME_FIELD_ANGLE_VEL:
                    CameraAccessFrameVector(op, &info->angle.vel, 0, access);
                    break;
                case CAMERA_FRAME_FIELD_ANGLE_ACCEL:
                    CameraAccessFrameVector(op, &info->angle.accel, 0, access);
                    break;
                default:
                    ret = 0;
                    break;
                }
            } else if (field == CAMERA_FRAME_FIELD_OFFSET) {
                CameraAccessFrameVector(op, &info->offset, 0, access);
            } else {
                ret = 0;
            }
            break;
        }
    } else {
        ret = 0;
    }
    return ret;
}

u8 CameraAccessFramePointer(s32 op, EGSFrame **p, u8 writable, CameraAccess *access) {
    u8 ret = 1;

    switch (op) {
    case CAMERA_ACCESS_GET:
        access->frame = *p;
        access->framePtr = p;
        break;
    case CAMERA_ACCESS_SET:
        if (writable == 1) {
            *p = access->frame;
        } else {
            ret = 0;
        }
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

u8 CameraAccessFrameVector(s32 op, VECTOR32 *p, u8 writable, CameraAccess *access) {
    u8 ret = 1;

    switch (op) {
    case CAMERA_ACCESS_GET:
        access->vec = *p;
        access->src = p;
        break;
    case CAMERA_ACCESS_SET:
        if (writable == 1) {
            *p = access->vec;
        } else {
            ret = 0;
        }
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

/* Per-frame update: follow the lead and watch frames, run the mode, spring every move. */
void CameraUpdate(Camera *cam) {
    SCRATCH_CALL1(CameraUpdateLeadFrame, cam);
    SCRATCH_CALL1(CameraUpdateWatchFrame, cam);
    cam->funcs->preUpdate(cam);
    SCRATCH_CALL1(CameraUpdateMoves, cam);
    cam->funcs->update(cam);
    SCRATCH_CALL1(CameraUpdateSelfFrame, cam);
    __asm__ volatile("nop"); /* load delay after restoring $sp */
}

void CameraMotionUpdate(CameraMotion *m, VECTOR32 *value, u8 full) {
    VECTOR32 oldValue;
    VECTOR32 oldVel;

    if (!full) {
        oldValue.vx = m->value.vx;
        oldVel.vx = m->vel.vx;
        m->value.vx = value->vx;
        m->vel.vx = (m->value.vx - oldValue.vx) << 12;
        m->accel.vx = m->vel.vx - oldVel.vx;
    } else {
        oldValue = m->value;
        oldVel = m->vel;
        m->value = *value;
        m->vel.vx = m->value.vx - oldValue.vx;
        m->vel.vy = m->value.vy - oldValue.vy;
        m->vel.vz = m->value.vz - oldValue.vz;
        EGSMath_VectorINTtoFIX(&m->vel, &m->vel);
        m->accel.vx = m->vel.vx - oldVel.vx;
        m->accel.vy = m->vel.vy - oldVel.vy;
        m->accel.vz = m->vel.vz - oldVel.vz;
    }
}

void CameraUpdateLeadFrame(Camera *cam) {
    VECTOR32 p;

    if (cam->lead.frame != NULL) {
        EGSFrameTransformPoint(&cam->lead.offset, cam->lead.frame, 0, &p);
        CameraMotionUpdate(&cam->lead.pos, &p, 1);
        EGSFrameGetOrientation(cam->lead.frame, 0, &cam->lead.orientation);
    }
}

void CameraUpdateWatchFrame(Camera *cam) {
    VECTOR32 p;

    if (cam->watch.frame != NULL) {
        EGSFrameTransformPoint(&cam->watch.offset, cam->watch.frame, 0, &p);
        CameraMotionUpdate(&cam->watch.pos, &p, 1);
        EGSFrameGetOrientation(cam->watch.frame, 0, &cam->watch.orientation);
    }
}

void CameraUpdateSelfFrame(Camera *cam) {
    VECTOR32 pos;
    VECTOR32 angle;
    VECTOR32 y;

    pos.vx = cam->self.frame->pos.vx;
    pos.vy = cam->self.frame->pos.vy;
    pos.vz = cam->self.frame->pos.vz;
    pos.vy = -pos.vy;
    CameraMotionUpdate(&cam->self.pos, &pos, 1);
    EGSFrameGetLocalZ(cam->self.frame, 0, &cam->self.orientation);
    EGSGeometryFIX_VectorGetAngleFromXZPlane(&cam->self.orientation, &angle.vx);
    EGSGeometry_VectorGetXZAngleFromZAxis(&cam->self.orientation, &angle.vy);
    angle.vz = 0;
    EGSFrameGetLocalY(cam->self.frame, 0, &y);
    if (y.vy < 0) {
        if (angle.vx >= 0) {
            angle.vx = 0x800 - angle.vx;
        } else {
            angle.vx = -0x800 - angle.vx;
        }
        if (angle.vy >= 0) {
            angle.vy -= 0x800;
        } else {
            angle.vy += 0x800;
        }
    }
    CameraMotionUpdate(&cam->self.angle, &angle, 1);
}

u8 CameraUpdateMoves(Camera *cam) {
    u8 ret = 1;
    s32 i;
    CameraMoveInfo *move;
    s32 full;

    for (i = 0; i < CAMERA_MOVE_MAX; i++) {
        move = &cam->move[i];
        if (move != NULL && move->active == 1) {
            full = move->type != CAMERA_VALUE_SCALAR;
            CameraMotionUpdate(&move->goalMotion, &move->goal, full);
            CameraMoveStep(move);
            if (!full) {
                if (move->goalSet[0] == 0) {
                    move->goal.vx = move->heldGoal.vx;
                } else {
                    move->goalSet[0] = 0;
                }
            } else {
                if (move->goalSet[0] == 0) {
                    move->goal.vx = move->heldGoal.vx;
                } else {
                    move->goalSet[0] = 0;
                }
                if (move->goalSet[1] == 0) {
                    move->goal.vy = move->heldGoal.vy;
                } else {
                    move->goalSet[1] = 0;
                }
                if (move->goalSet[2] == 0) {
                    move->goal.vz = move->heldGoal.vz;
                } else {
                    move->goalSet[2] = 0;
                }
            }
            move->min = move->nextMin;
            move->max = move->nextMax;
            EGSMiscMemcpy(&move->spring, &move->nextSpring, sizeof(CameraSpringParams) / sizeof(s32));
        }
    }
    return ret;
}


void CameraSpringStep(CameraSpring *s);
void CameraSpringStepXZ(CameraSpringVec *s);
void CameraSpringStepVector(CameraSpringVec *s);

/* Step one component of a move towards its motion target. */
#define CAMERA_SPRING1(move, c)                          \
    mCameraSpring.value = (move)->current.value.c;            \
    mCameraSpring.vel = (move)->current.vel.c;                \
    mCameraSpring.accel = (move)->current.accel.c;            \
    mCameraSpring.target = (move)->goalMotion.value.c;          \
    mCameraSpring.targetVel = (move)->goalMotion.vel.c;             \
    mCameraSpring.targetAccel = (move)->goalMotion.accel.c;           \
    mCameraSpring.maxVel = (move)->spring.maxVel.c;              \
    mCameraSpring.maxAccel = (move)->spring.maxAccel.c;            \
    mCameraSpring.gain = (move)->spring.gain.c;                \
    CameraSpringStep(&mCameraSpring);                          \
    (move)->current.value.c = mCameraSpring.value;            \
    (move)->current.vel.c = mCameraSpring.vel;                \
    (move)->current.accel.c = mCameraSpring.accel

#define CAMERA_SPRING_VEC(move, fn)                      \
    mCameraSpringVec.value = (move)->current.value;              \
    mCameraSpringVec.vel = (move)->current.vel;                  \
    mCameraSpringVec.accel = (move)->current.accel;              \
    mCameraSpringVec.target = (move)->goalMotion.value;            \
    mCameraSpringVec.targetVel = (move)->goalMotion.vel;               \
    mCameraSpringVec.targetAccel = (move)->goalMotion.accel;             \
    mCameraSpringVec.maxVel = (move)->spring.maxVel.vx;             \
    mCameraSpringVec.maxAccel = (move)->spring.maxAccel.vx;           \
    mCameraSpringVec.gain = (move)->spring.gain.vx;               \
    fn(&mCameraSpringVec);                                     \
    (move)->current.value = mCameraSpringVec.value;              \
    (move)->current.vel = mCameraSpringVec.vel;                  \
    (move)->current.accel = mCameraSpringVec.accel

u8 CameraMoveStep(CameraMoveInfo *move) {
    u8 ret = 1;

    if (move->active == 1) {
        if (move->type == CAMERA_VALUE_SCALAR) {
            CAMERA_SPRING1(move, vx);
        } else {
            switch (move->springMode) {
            case CAMERA_SPRING_VECTOR:
                CAMERA_SPRING_VEC(move, CameraSpringStepVector);
                break;
            case CAMERA_SPRING_XZ_Y:
                CAMERA_SPRING_VEC(move, CameraSpringStepXZ);
                CAMERA_SPRING1(move, vy);
                break;
            case CAMERA_SPRING_AXES:
                CAMERA_SPRING1(move, vx);
                CAMERA_SPRING1(move, vy);
                CAMERA_SPRING1(move, vz);
                break;
            default:
                ret = 0;
                break;
            }
        }
    }
    return ret;
}


static inline void CameraClampAbs(s32 *v, s32 max) {
    if (max >= 0) {
        if (max < *v) {
            *v = max;
        } else if (*v < -max) {
            *v = -max;
        }
    }
}

static inline void CameraClampAbsAlways(s32 *v, s32 max) {
    s32 x = *v;

    if (max >= 0 && (max < x || x < (max = -max))) {
        *v = max;
    } else {
        *v = x;
    }
}

void CameraSpringStep(CameraSpring *s) {
    s32 accel;
    s32 vel;
    s32 want;
    s32 v;

    if (s->value == s->target && s->vel == 0 && s->accel == 0) {
        return;
    }
    want = (s->target - s->value) * s->gain;
    accel = want - s->vel;
    CameraClampAbs(&accel, s->maxAccel);
    vel = s->vel + accel;
    if ((vel > 0 && want <= 0) || (vel < 0 && want >= 0)) {
        vel = 0;
    } else if ((vel > 0 && vel >= want) || (vel < 0 && vel <= want)) {
        vel = want;
    }
    CameraClampAbsAlways(&vel, s->maxVel);
    s->accel = vel - s->vel;
    s->vel = vel;
    v = vel;
    if (v >= 0) {
        v += 0xFFF;
    } else {
        v -= 0xFFF;
    }
    if (v >= 0) {
        v >>= 12;
    } else {
        v = -(-v >> 12);
    }
    s->value += v;
    {
        s32 unused[2]; /* the original frame has 8 more bytes above accel/vel */
    }
}


void GTEMath_VectorNormal(VECTOR32 *in, VECTOR32 *out);

/* 20.12 fixed point to integer, rounding away from zero. */
static inline s32 CameraFixRound(s32 x) {
    x = x >= 0 ? x + 0xFFF : x - 0xFFF;
    return x >= 0 ? x >> 12 : -(-x >> 12);
}


void CameraSpringStepXZ(CameraSpringVec *s) {
    VECTOR32 d;
    VECTOR32 dir;
    VECTOR32 step;
    CameraSpring sp;

    if (s->value.vx == s->target.vx && s->vel.vx == 0 && s->accel.vx == 0 &&
        s->value.vz == s->target.vz && s->vel.vz == 0 && s->accel.vz == 0) {
        return;
    }
    d.vx = s->target.vx - s->value.vx;
    d.vy = 0;
    d.vz = s->target.vz - s->value.vz;
    if (d.vx != 0 || d.vz != 0) {
        GTEMath_VectorNormal(&d, &dir);
        sp.value = 0;
        sp.target = EGSMathFIXMul(d.vx, dir.vx) + EGSMathFIXMul(d.vz, dir.vz);
        sp.vel = EGSMathFIXMul(s->vel.vx, dir.vx) + EGSMathFIXMul(s->vel.vz, dir.vz);
        sp.accel = EGSMathFIXMul(s->accel.vx, dir.vx) + EGSMathFIXMul(s->accel.vz, dir.vz);
        sp.maxVel = s->maxVel;
        sp.maxAccel = s->maxAccel;
        sp.gain = s->gain;
        CameraSpringStep(&sp);
        step.vx = EGSMathFIXMul(dir.vx, sp.vel);
        step.vy = dir.vy;
        step.vz = EGSMathFIXMul(dir.vz, sp.vel);
    } else {
        step.vx = 0;
        step.vy = 0;
        step.vz = 0;
    }
    s->accel.vx = step.vx - s->vel.vx;
    s->accel.vy = s->accel.vy;
    s->accel.vz = step.vz - s->vel.vz;
    s->vel.vx = step.vx;
    s->vel.vy = s->vel.vy;
    s->vel.vz = step.vz;
    step.vx = CameraFixRound(step.vx);
    step.vy = CameraFixRound(step.vy);
    step.vz = CameraFixRound(step.vz);
    s->value.vx += step.vx;
    s->value.vy = s->value.vy;
    s->value.vz += step.vz;
}

void CameraSpringStepVector(CameraSpringVec *s) {
    VECTOR32 d;
    VECTOR32 dir;
    VECTOR32 step;
    CameraSpring sp;

    if (s->value.vx == s->target.vx && s->vel.vx == 0 && s->accel.vx == 0 &&
        s->value.vy == s->target.vy && s->vel.vy == 0 && s->accel.vy == 0 &&
        s->value.vz == s->target.vz && s->vel.vz == 0 && s->accel.vz == 0) {
        return;
    }
    d.vx = s->target.vx - s->value.vx;
    d.vy = s->target.vy - s->value.vy;
    d.vz = s->target.vz - s->value.vz;
    if (d.vx != 0 || d.vy != 0 || d.vz != 0) {
        GTEMath_VectorNormal(&d, &dir);
        sp.value = 0;
        sp.target = EGSMathFIXMul(d.vx, dir.vx) + EGSMathFIXMul(d.vy, dir.vy) + EGSMathFIXMul(d.vz, dir.vz);
        sp.vel = EGSMathFIXMul(s->vel.vx, dir.vx) + EGSMathFIXMul(s->vel.vy, dir.vy) +
                 EGSMathFIXMul(s->vel.vz, dir.vz);
        sp.accel = EGSMathFIXMul(s->accel.vx, dir.vx) + EGSMathFIXMul(s->accel.vy, dir.vy) +
                   EGSMathFIXMul(s->accel.vz, dir.vz);
        sp.maxVel = s->maxVel;
        sp.maxAccel = s->maxAccel;
        sp.gain = s->gain;
        CameraSpringStep(&sp);
        step.vx = EGSMathFIXMul(dir.vx, sp.vel);
        step.vy = EGSMathFIXMul(dir.vy, sp.vel);
        step.vz = EGSMathFIXMul(dir.vz, sp.vel);
    } else {
        step.vx = 0;
        step.vy = 0;
        step.vz = 0;
    }
    s->accel.vx = step.vx - s->vel.vx;
    s->accel.vy = step.vy - s->vel.vy;
    s->accel.vz = step.vz - s->vel.vz;
    s->vel = step;
    step.vx = CameraFixRound(step.vx);
    step.vy = CameraFixRound(step.vy);
    step.vz = CameraFixRound(step.vz);
    s->value.vx += step.vx;
    s->value.vy += step.vy;
    s->value.vz += step.vz;
}

s32 CameraUpdateBeforeDisplay(void) {
    s32 i;
    EGSFrame *frame;

    for (i = 0; i < CAMERA_COUNT; i++) {
        if (gCameraList[i] != NULL) {
            frame = gCameraList[i]->display->frame;
            EGSFrameGetMatrix(frame, 0, &gCameraOriginalMatrices[i]);
            gCameraOriginalProjections[i] = gCameraList[i]->display->projection;
        }
    }
    for (i = 0; i < CAMERA_COUNT; i++) {
        if (gCameraList[i] != NULL) {
            CameraScaleForDisplay(gCameraList[i]);
        }
    }
    return 1;
}

s32 CameraUpdateAfterDisplay(void) {
    s32 i;

    for (i = 0; i < CAMERA_COUNT; i++) {
        if (gCameraList[i] != NULL) {
            EGSFrameSetMatrix(gCameraList[i]->display->frame, 0, &gCameraOriginalMatrices[i]);
            gCameraList[i]->display->projection = gCameraOriginalProjections[i];
        }
    }
    for (i = 0; i < CAMERA_COUNT; i++) {
        if (gCameraList[i] != NULL) {
            CameraUpdate(gCameraList[i]);
        }
    }
    return 1;
}

/* Display scale (6.75 in 20.12 fixed point). */
#define CAMERA_DISPLAY_SCALE 0x6C00

/* Scales the display frame's x and y axes up, and the projection distance down, for the
 * duration of the display (CameraUpdateAfterDisplay restores them). */
u8 CameraScaleForDisplay(Camera *cam) {
    VECTOR32 x;
    VECTOR32 y;
    VECTOR32 z;
    EGSFrame *frame = cam->display->frame;

    EGSFrameGetLocalAxes(frame, 0, &x, &y, &z);
    x.vx = EGSMathFIXMul(x.vx, CAMERA_DISPLAY_SCALE);
    x.vy = EGSMathFIXMul(x.vy, CAMERA_DISPLAY_SCALE);
    x.vz = EGSMathFIXMul(x.vz, CAMERA_DISPLAY_SCALE);
    y.vx = EGSMathFIXMul(y.vx, CAMERA_DISPLAY_SCALE);
    y.vy = EGSMathFIXMul(y.vy, CAMERA_DISPLAY_SCALE);
    y.vz = EGSMathFIXMul(y.vz, CAMERA_DISPLAY_SCALE);
    EGSFrameSetLocalAxes(frame, 0, &x, &y, &z);
    cam->display->projection = (cam->display->projection << 12) / CAMERA_DISPLAY_SCALE;
    return 1;
}
