#include "common.h"
#include "onevector.h"
#include "gameobj.h"
#include "gobj.h"
#include "scratch.h"
#include "collision.h"
#include "friendly.h"
#include "joystick.h"
#include "level.h"
#include "movement.h"
#include "system.h"

static const VECTOR mMovementZeroVector = { 0, 0, 0, 0 };

/* MovementGobjReset request. */
typedef struct MovementResetInfo {
    /* 0x0 */ u32 type; /* 0: matrix, 1: position + rotation matrix, 2: position + YXZ angles, 3: teleport */
    /* 0x4 */ VECTOR *pos;
    /* 0x8 */ VECTOR *dir;
    /* 0xC */ s32 roll; /* type 3: EGSFrameSetOrientation roll around dir */
} MovementResetInfo;



/* Nearly zero, for the "has it stopped" checks. */
#define IN_RANGE(x) ((u32)((x) + 0x2000) <= 0x4000)

/* Objects whose model is hidden/inactive, or that are explicitly frozen, are not moved. */
#define GOBJ_MOVEMENT_FROZEN(gobj)                                                             \
    ((((gobj)->anim->model->flags & GOBJ_MODEL_FLAG_400000) &&                                 \
      (((gobj)->anim->unk00[8] & 0x10) || (gobj)->move == NULL)) ||                            \
     (gobj)->move->frozen)

/* .sdata */
static s32 mMovementUnusedHead = 0; /* unreferenced; between weapon.c's and movement.c's .sdata */
static Gobj *mMovementList = NULL; /* objects with movement */
static s32 mMovementUnused = 0; /* unreferenced; that it is movement.c's is a guess */
extern s32 gCASJoystickGobjID;

s32 MovementBasicInfoReset(MovementBasicInfo *info, VECTOR *pos);
s32 MovementBasicInfoUpdate(MovementBasicInfo *info, VECTOR *pos);
s32 MovementBasicInfoUpdateCurrent(MovementBasicInfo *info);
s32 MovementGobjLookAtFrame(Gobj *gobj, EGSFrame *target, s32 roll);
void EGSFrameSetOrientation(EGSFrame *frame, s32 arg1, VECTOR *dir, s32 roll);
void EGSGeometryFIX_VectorGetAngleFromXZPlane(VECTOR *v, VECTOR *out);
s32 ratan2(s32 y, s32 x);
void MovementGobjReset(Gobj *gobj, MovementResetInfo *info);
s32 MovementGobjInitCAS(Gobj *gobj, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6);
void CollisionGobjBasicInit(Gobj *gobj, s32 a, s32 b, s32 c, s32 d, s32 e);
s32 MovementCharacterUpdateBounds(Gobj *gobj);
s32 MovementCharacterRelative(s16 id, s32 arg1);
s32 MovementWorldRelative(s16 id, s32 arg1);
void MovementCharacterTurn(Gobj *gobj, VECTOR *out);

void EGSAnimGetBox(GameObjectAnim *anim, s32 arg1, VECTOR *box);
void EGSFrameSetMatrix(EGSFrame *frame, s32 arg1, void *m);
void EGSFrameSetPosition(EGSFrame *frame, s32 arg1, VECTOR *pos);
void EGSFrameSetRotationMatrix(EGSFrame *frame, s32 arg1, void *m);
void EGSFrameSetRotationYXZ(EGSFrame *frame, s32 arg1, VECTOR *angles);
void EGSGeometry_RotationMatrixToAngleYXZ(MATRIX *m, VECTOR *angles);
void MovementGobjUpdateBounds(Gobj *gobj);
void EGSGeometry_GetBoxPoints(VECTOR *box, SVECTOR *points, MATRIX *m);

#define MOVE_TYPE_STILL(t) ((t) == 5 || (t) == 8 || (t) == 9)
#define MOVE_TYPE_MOVING(t) ((t) == 6 || (t) == 7)
s32 MovementCharacterEdgeActions(Gobj *gobj);
void EGSFrameUpdateHierarchy(void *frame);
void iMovementUpdate7(void);
void iMovementUpdate1(void);
void iMovementUpdate1_2(void);
void iMovementUpdate3(void);
void iMovementUpdate4(void);
void AnimateProcess(s32 arg0);
void PhysicsGobjBasicInit(Gobj *gobj, s32 arg1, s32 arg2);
void PhysicsGobjUpdate(Gobj *gobj);
void CollisionGobjUpdate(Gobj *gobj);
s32 MovementRemoveGobj(Gobj *gobj);
s32 MovementAddGobj(Gobj *gobj);
/* Required: physics.c's VECTOR gPhysicsGravityAcceleration read as three scalars (D_800FE5E8/EC
 * are its .vy/.vz). The original does lui+lw per component inside iMovementUpdate3's loop;
 * with the VECTOR (physics.h) loop.c hoists its address into $s2 and the TU grows 4 bytes. */
extern s32 gPhysicsGravityAcceleration;
extern s32 D_800FE5E8;
extern s32 D_800FE5EC;

/* Movement has (nearly) stopped. Same test as museum.c's PathIsStopped. */
static inline u8 MovementIsStopped(MoveInfo *move) {
    if (((move->moved && (move->edgeFlags & MOVE_EDGE_FLOOR)) || !move->gravity) &&
        IN_RANGE(move->translation.cur.vel.vx) && IN_RANGE(move->translation.cur.vel.vy) &&
        IN_RANGE(move->translation.cur.vel.vz) && IN_RANGE(move->rotation.cur.vel.vx) &&
        IN_RANGE(move->rotation.cur.vel.vy) && IN_RANGE(move->rotation.cur.vel.vz)) {
        return 1;
    }
    return 0;
}
void EGSFrameLookAtPoint(EGSFrame *frame, s32 arg1, VECTOR *point, s32 roll);
void EGSFrameLookAt(EGSFrame *frame, EGSFrame *target, s32 roll);
s32 MovementGobjUpdatePosition(Gobj *gobj, u8 translation, u8 rotation);

s32 MovementGobjSetOrientation(Gobj *gobj, VECTOR *dir, s32 roll) {
    if (gobj == NULL) {
        return 0;
    }
    if (gobj->move == NULL) {
        EGSFrameSetOrientation(gobj->anim->frame, 0, dir, roll);
    } else {
        EGSGeometryFIX_VectorGetAngleFromXZPlane(dir, &(gobj)->move->rotation.next.pos);
        (gobj)->move->rotation.next.pos.vy = ratan2(dir->vx, dir->vz);
        (gobj)->move->rotation.next.pos.vz = roll;
    }
    return 1;
}

s32 MovementGobjLookAtGobj(Gobj *gobj, Gobj *target, s32 roll) {
    if (gobj == NULL || target == NULL) {
        return 0;
    }
    MovementGobjLookAtFrame(gobj, target->anim->frame, roll);
    return 1;
}

s32 MovementGobjLookAtAnim(Gobj *gobj, GameObjectAnim *anim, s32 roll) {
    if (gobj == NULL || anim == NULL) {
        return 0;
    }
    MovementGobjLookAtFrame(gobj, anim->frame, roll);
    return 1;
}

s32 MovementGobjLookAtFrame(Gobj *gobj, EGSFrame *target, s32 roll) {
    VECTOR pos;
    VECTOR tgt;
    VECTOR dir;

    if (gobj == NULL || target == NULL) {
        return 0;
    }
    if (gobj->move == NULL) {
        EGSFrameLookAt(gobj->anim->frame, target, roll);
    } else {
        pos = (gobj)->move->translation.cur.pos;
        tgt.vx = target->matrix.t[0];
        tgt.vy = target->matrix.t[1];
        tgt.vz = target->matrix.t[2];
        tgt.vy = -tgt.vy;
        dir.vx = tgt.vx - pos.vx;
        dir.vy = tgt.vy - pos.vy;
        dir.vz = tgt.vz - pos.vz;
        EGSGeometryFIX_VectorGetAngleFromXZPlane(&dir, &(gobj)->move->rotation.next.pos);
        (gobj)->move->rotation.next.pos.vy = ratan2(dir.vx, dir.vz);
        (gobj)->move->rotation.next.pos.vz = roll;
    }
    return 1;
}

s32 MovementGobjLookAtPoint(Gobj *gobj, VECTOR *point, s32 roll) {
    VECTOR pos;
    VECTOR dir;

    if (gobj == NULL) {
        return 0;
    }
    if (gobj->move == NULL) {
        EGSFrameLookAtPoint(gobj->anim->frame, 0, point, roll);
    } else {
        pos = (gobj)->move->translation.cur.pos;
        dir.vx = point->vx - pos.vx;
        dir.vy = point->vy - pos.vy;
        dir.vz = point->vz - pos.vz;
        EGSGeometryFIX_VectorGetAngleFromXZPlane(&dir, &(gobj)->move->rotation.next.pos);
        (gobj)->move->rotation.next.pos.vy = ratan2(dir.vx, dir.vz);
        (gobj)->move->rotation.next.pos.vz = roll;
    }
    return 1;
}

s32 MovementGobjGetPosition(Gobj *gobj, VECTOR *out) {
    MoveInfo *move;

    if (gobj == NULL) {
        return 0;
    }
    move = (gobj)->move;
    if (move == NULL) {
        out->vx = gobj->anim->frame->matrix.t[0];
        out->vy = gobj->anim->frame->matrix.t[1];
        out->vz = gobj->anim->frame->matrix.t[2];
        out->vy = -out->vy;
    } else {
        *out = move->translation.cur.pos;
    }
    return 1;
}

s32 MovementBasicInfoReset(MovementBasicInfo *info, VECTOR *pos) {
    if (pos != NULL) {
        info->cur.pos = *pos;
        info->next.pos = *pos;
    }
    info->cur.delta.vx = 0;
    info->cur.delta.vy = 0;
    info->cur.delta.vz = 0;
    info->cur.vel.vx = 0;
    info->cur.vel.vy = 0;
    info->cur.vel.vz = 0;
    info->cur.accel.vx = 0;
    info->cur.accel.vy = 0;
    info->cur.accel.vz = 0;
    info->next.delta.vx = 0;
    info->next.delta.vy = 0;
    info->next.delta.vz = 0;
    info->next.vel.vx = 0;
    info->next.vel.vy = 0;
    info->next.vel.vz = 0;
    info->next.accel.vx = 0;
    info->next.accel.vy = 0;
    info->next.accel.vz = 0;
    return 1;
}

s32 MovementBasicInfoUpdate(MovementBasicInfo *info, VECTOR *pos) {
    info->next.pos = *pos;
    info->next.delta.vx = info->next.pos.vx - info->cur.pos.vx;
    info->next.delta.vy = info->next.pos.vy - info->cur.pos.vy;
    info->next.delta.vz = info->next.pos.vz - info->cur.pos.vz;
    info->next.delta.vx <<= 12;
    info->next.delta.vy <<= 12;
    info->next.delta.vz <<= 12;
    info->next.vel = info->next.delta;
    info->next.accel.vx = info->next.vel.vx - info->cur.vel.vx;
    info->next.accel.vy = info->next.vel.vy - info->cur.vel.vy;
    info->next.accel.vz = info->next.vel.vz - info->cur.vel.vz;
    return 1;
}

s32 MovementBasicInfoUpdateCurrent(MovementBasicInfo *info) {
    info->cur.pos = info->next.pos;
    info->cur.delta = info->next.delta;
    info->cur.vel = info->next.vel;
    info->cur.accel = info->next.accel;
    return 1;
}

s32 MovementGobjTranslationInfoReset(Gobj *gobj, VECTOR *pos) {
    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    MovementBasicInfoReset(&(gobj)->move->translation, pos);
    return 1;
}

s32 MovementGobjRotationInfoReset(Gobj *gobj, VECTOR *pos) {
    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    MovementBasicInfoReset(&(gobj)->move->rotation, pos);
    return 1;
}

s32 MovementGobjTranslationInfoUpdateCurrent(Gobj *gobj) {
    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    MovementBasicInfoUpdateCurrent(&(gobj)->move->translation);
    return 1;
}

s32 MovementGobjRotationInfoUpdateCurrent(Gobj *gobj) {
    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    MovementBasicInfoUpdateCurrent(&(gobj)->move->rotation);
    return 1;
}

s32 MovementGobjTranslationInfoUpdate(Gobj *gobj, VECTOR *pos) {
    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    MovementBasicInfoUpdate(&(gobj)->move->translation, pos);
    return 1;
}

s32 MovementGobjRotationInfoUpdate(Gobj *gobj, VECTOR *pos) {
    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    MovementBasicInfoUpdate(&(gobj)->move->rotation, pos);
    return 1;
}

void MovementGobjReset(Gobj *gobj, MovementResetInfo *info) {
    MoveInfo *move;
    EGSFrame *frame;
    VECTOR pos;
    VECTOR angles;
    MATRIX m;
    MATRIX *fm;

    if (gobj == NULL || gobj->move == NULL) {
        return;
    }
    move = (gobj)->move;
    frame = gobj->anim->frame;
    switch (info->type) {
        case 0:
            if (info->pos != NULL) {
                EGSFrameSetMatrix(frame, 0, info->pos);
            }
            break;
        case 1:
            if (info->pos != NULL) {
                EGSFrameSetPosition(frame, 0, info->pos);
            }
            if (info->dir != NULL) {
                EGSFrameSetRotationMatrix(frame, 0, info->dir);
            }
            break;
        case 2:
            if (info->pos != NULL) {
                EGSFrameSetPosition(frame, 0, info->pos);
            }
            if (info->dir != NULL) {
                EGSFrameSetRotationYXZ(frame, 0, info->dir);
            }
            break;
        case 3:
            if (info->pos != NULL) {
                EGSFrameSetPosition(frame, 0, info->pos);
            }
            if (info->dir != NULL) {
                EGSFrameSetOrientation(frame, 0, info->dir, info->roll);
            }
            break;
    }
    if (*(s32 *)((u8 *)frame + 0x20) != 0) {
        EGSFrameUpdateHierarchy(frame);
    }
    pos.vx = frame->matrix.t[0];
    pos.vy = frame->matrix.t[1];
    pos.vz = frame->matrix.t[2];
    pos.vy = -pos.vy;
    MovementBasicInfoReset(&move->translation, &pos);
    fm = (MATRIX *)frame;
    m.m[0][0] = fm->m[0][0];
    m.m[0][1] = -fm->m[0][1];
    m.m[0][2] = fm->m[0][2];
    m.m[1][0] = -fm->m[1][0];
    m.m[1][1] = fm->m[1][1];
    m.m[1][2] = -fm->m[1][2];
    m.m[2][0] = fm->m[2][0];
    m.m[2][1] = -fm->m[2][1];
    m.m[2][2] = fm->m[2][2];
    EGSGeometry_RotationMatrixToAngleYXZ(&m, &angles);
    MovementBasicInfoReset(&move->rotation, &angles);
    move->frozen = 0;
    MovementGobjUpdateBounds(gobj);
    move->moved = 0;
    move->edgeFlags = 0;
    move->edgeBase.vx = 0;
    move->edgeBase.vy = 0;
    move->edgeBase.vz = 0;
    move->edgeNormal.vx = 0;
    move->edgeNormal.vy = 0x1000;
    move->edgeNormal.vz = 0;
    move->height = MOVE_NO_GROUND;
}

s32 MovementGobjInit(Gobj *gobj, VECTOR *from, VECTOR *pos, VECTOR *dir, u8 addToList) {
    MoveInfo **pmove;
    MoveInfo *move;
    MovementResetInfo info;

    if (gobj == NULL) {
        return 0;
    }
    pmove = (MoveInfo **)&gobj->move;
    if (*pmove == NULL && (*pmove = EGSMemMalloc(sizeof(MoveInfo))) == NULL) {
        return 0;
    }
    PhysicsGobjBasicInit(gobj, -1, 0);
    (*pmove)->collides = 0;
    (*pmove)->detectorOffset.vx = 0;
    (*pmove)->detectorOffset.vy = 0;
    (*pmove)->detectorOffset.vz = 0;
    (*pmove)->stopTicks = 0;
    (*pmove)->stillTicks = 0;
    move = *pmove;
    move->pathPoint = 0;
    move->pathStalled = 0;
    move->pathReverse = 0;
    move->unused180 = 0;
    move->unused184 = 0;
    move->unused188 = 0;
    move->pathVelocity = 0;
    move->pendingMove.vx = 0;
    move->pendingMove.vy = 0;
    move->pendingMove.vz = 0;
    (*pmove)->charMove = NULL;
    (*pmove)->physics = 0;
    (*pmove)->coll = 0;
    (*pmove)->next = NULL;
    if (addToList == 1) {
        MovementAddGobj(gobj);
    }
    if (from != NULL) {
        info.type = 0;
        info.pos = from;
        MovementGobjReset(gobj, &info);
    } else {
        info.type = 2;
        info.pos = pos;
        info.dir = dir;
        MovementGobjReset(gobj, &info);
    }
    return 1;
}

void SYSMovementInit(void) {
    mMovementList = NULL;
}

/* Push onto the head of the movement list. */
#define MOVEMENT_LIST_PUSH(gobj)                \
    do {                                        \
        (gobj)->move->next = mMovementList;          \
        mMovementList = (gobj);                    \
    } while (0)

s32 MovementAddGobj(Gobj *gobj) {
    Gobj *it;

    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    if (mMovementList == NULL) {
        mMovementList = gobj;
        return 1;
    }
    for (it = mMovementList; it != NULL; it = (it)->move->next) {
        if (it == gobj) {
            return 0;
        }
    }
    MOVEMENT_LIST_PUSH(gobj);
    return 1;
}

s32 MovementRemoveGobj(Gobj *gobj) {
    Gobj *it;
    Gobj *prev;

    if (gobj == NULL || gobj->move == NULL) {
        return 0;
    }
    for (it = mMovementList, prev = NULL; it != gobj && it != NULL; it = (it)->move->next) {
        prev = it;
    }
    if (it == NULL) {
        return 0;
    }
    if (prev == NULL) {
        mMovementList = (gobj)->move->next;
    } else {
        (prev)->move->next = (gobj)->move->next;
    }
    return 1;
}

/* Bounding heights of a character from its bone frames (lowest / highest). */
s32 MovementCharacterUpdateBounds(Gobj *gobj) {
    VECTOR p;
    EGSFrame *f;
    s32 min;
    s32 max;
    s32 i;

    if ((gobj->kind == GOBJ_KIND_PLAYER || gobj->kind == GOBJ_KIND_NPC) &&
        (gobj->anim->model->flags & GOBJ_MODEL_FLAG_400000) && !(gobj->anim->unk00[8] & 0x10) &&
        gobj->move != NULL) {
        f = gobj->anim->frames[0];
        p.vx = f->matrix.t[0];
        p.vy = f->matrix.t[1];
        p.vz = f->matrix.t[2];
        p.vy = -p.vy;
        min = max = p.vy;
        for (i = 1; i < 15; i++) {
            f = gobj->anim->frames[i];
            p.vx = f->matrix.t[0];
            p.vy = f->matrix.t[1];
            p.vz = f->matrix.t[2];
            p.vy = -p.vy;
            if (p.vy < min) {
                min = p.vy;
            } else if (max < p.vy && i != 8 && i != 2 && i != 9 && i != 3 && i != 7 && i != 1) {
                max = p.vy;
            }
        }
        (gobj)->move->lowest.vx = (gobj)->move->translation.cur.pos.vx;
        (gobj)->move->lowest.vy = min;
        (gobj)->move->lowest.vz = (gobj)->move->translation.cur.pos.vz;
        (gobj)->move->highest.vx = (gobj)->move->translation.cur.pos.vx;
        (gobj)->move->highest.vy = max;
        (gobj)->move->highest.vz = (gobj)->move->translation.cur.pos.vz;
    } else {
        p = (gobj)->move->translation.cur.pos;
        (gobj)->move->lowest = p;
        (gobj)->move->highest = p;
    }
    return 1;
}

/*
 * Static inline in the original (inlined into iMovementUpdate1_2); global with an
 * out-of-line copy here since asm MovementGobjReset still calls it.
 */
inline void MovementGobjUpdateBounds(Gobj *gobj) {
    MoveInfo *move = (gobj)->move;
    VECTOR lowest;
    struct {
        VECTOR box[2];
        SVECTOR points[8];
    } bp;
    MATRIX m;
    MATRIX *src;
    VECTOR *low;
    VECTOR *b;
    s32 t;
    s32 i;

    if (gobj->kind == GOBJ_KIND_PLAYER || gobj->kind == GOBJ_KIND_NPC) {
        MovementCharacterUpdateBounds(gobj);
        return;
    }
    if (move->collides != 3) {
        return;
    }
    low = &lowest;
    src = (MATRIX *)gobj->anim->frame;
    m.m[0][0] = src->m[0][0];
    m.m[0][1] = -src->m[0][1];
    m.m[0][2] = src->m[0][2];
    m.m[1][0] = -src->m[1][0];
    m.m[1][1] = src->m[1][1];
    m.m[1][2] = -src->m[1][2];
    m.m[2][0] = src->m[2][0];
    m.m[2][1] = -src->m[2][1];
    m.m[2][2] = src->m[2][2];
    m.t[0] = src->t[0];
    m.t[1] = -src->t[1];
    m.t[2] = src->t[2];
    b = bp.box;
    EGSAnimGetBox(gobj->anim, 0, b);
    t = bp.box[0].vy;
    bp.box[0].vy = -bp.box[1].vy;
    bp.box[1].vy = -t;
    EGSGeometry_GetBoxPoints(b, bp.points, &m);
    lowest.vx = bp.points[0].vx;
    lowest.vy = bp.points[0].vy;
    lowest.vz = bp.points[0].vz;
    for (i = 1; i < 8; i++) {
        if ((bp.points + i)->vy < low->vy) {
            low->vx = bp.points[i].vx;
            low->vy = bp.points[i].vy;
            low->vz = bp.points[i].vz;
        }
    }
    move->lowest = lowest;
}

#define FIX_TO_INT(x) ((x) >= 0 ? (x) >> 12 : -(-(x) >> 12))
#define FIX_TO_INT3(x) ((x) >= 0 ? (x) >> 3 : -(-(x) >> 3))
#define WRAP_ANGLE(a)              \
    if ((a) > 0x800) {             \
        (a) -= 0x1000;             \
    } else if ((a) < -0x800) {     \
        (a) += 0x1000;             \
    }

s32 MovementGobjUpdatePosition(Gobj *gobj, u8 translation, u8 rotation) {
    MoveInfo *move = (gobj)->move;
    VECTOR delta;
    VECTOR pos;
    VECTOR zero = mMovementZeroVector;

    if (translation) {
        pos = move->translation.next.pos;
        delta = move->translation.next.delta;
        move->translation.cur.delta = delta;
        if (delta.vx != 0 || delta.vy != 0 || delta.vz != 0) {
            delta.vx = FIX_TO_INT(delta.vx);
            delta.vy = FIX_TO_INT(delta.vy);
            delta.vz = FIX_TO_INT(delta.vz);
            pos.vx += delta.vx;
            pos.vy += delta.vy;
            pos.vz += delta.vz;
            move->translation.next.pos = pos;
        }
        if (pos.vx != move->translation.cur.pos.vx || pos.vy != move->translation.cur.pos.vy ||
            pos.vz != move->translation.cur.pos.vz) {
            EGSFrameSetPosition(gobj->anim->frame, 0, &pos);
            move->translation.cur.pos = pos;
        }
        move->translation.next.delta = zero;
    }
    if (rotation) {
        pos = move->rotation.next.pos;
        delta = move->rotation.next.delta;
        move->rotation.cur.delta = delta;
        if (delta.vx != 0 || delta.vy != 0 || delta.vz != 0) {
            delta.vx = FIX_TO_INT(delta.vx);
            delta.vy = FIX_TO_INT(delta.vy);
            delta.vz = FIX_TO_INT(delta.vz);
            pos.vx += delta.vx;
            WRAP_ANGLE(pos.vx);
            pos.vy += delta.vy;
            WRAP_ANGLE(pos.vy);
            pos.vz += delta.vz;
            WRAP_ANGLE(pos.vz);
            move->rotation.next.pos = pos;
        }
        pos = move->rotation.next.pos;
        if (pos.vx != move->rotation.cur.pos.vx || pos.vy != move->rotation.cur.pos.vy ||
            pos.vz != move->rotation.cur.pos.vz) {
            EGSFrameSetRotationYXZ(gobj->anim->frame, 0, &pos);
            move->rotation.cur.pos = pos;
        }
        move->rotation.next.delta = zero;
    }
    return 1;
}

s32 MovementGobjUpdateVelocity(Gobj *gobj, u8 translation, u8 rotation) {
    MoveInfo *move = (gobj)->move;
    VECTOR vel;
    VECTOR accel;
    VECTOR zero = mMovementZeroVector;

    if (translation) {
        vel = move->translation.next.vel;
        accel = move->translation.next.accel;
        if (accel.vx != 0 || accel.vy != 0 || accel.vz != 0) {
            vel.vx += accel.vx;
            vel.vy += accel.vy;
            vel.vz += accel.vz;
            move->translation.next.vel = vel;
        }
        move->translation.cur.vel = vel;
        move->translation.cur.accel = accel;
        move->translation.next.accel = zero;
    }
    if (rotation) {
        vel = move->rotation.next.vel;
        accel = move->rotation.next.accel;
        if (accel.vx != 0 || accel.vy != 0 || accel.vz != 0) {
            vel.vx += accel.vx;
            vel.vy += accel.vy;
            vel.vz += accel.vz;
            move->rotation.next.vel = vel;
        }
        move->rotation.cur.vel = vel;
        move->rotation.cur.accel = accel;
        move->rotation.next.accel = zero;
    }
    return 1;
}

s32 MovementGobjUpdateMovement(Gobj *gobj, u8 translation, u8 rotation) {
    MoveInfo *move = (gobj)->move;

    if (translation) {
        move->translation.next.delta.vx += move->translation.next.vel.vx;
        move->translation.next.delta.vy += move->translation.next.vel.vy;
        move->translation.next.delta.vz += move->translation.next.vel.vz;
        move->translation.next.delta.vx += move->translation.next.accel.vx;
        move->translation.next.delta.vy += move->translation.next.accel.vy;
        move->translation.next.delta.vz += move->translation.next.accel.vz;
    }
    if (rotation) {
        move->rotation.next.delta.vx += move->rotation.next.vel.vx;
        move->rotation.next.delta.vy += move->rotation.next.vel.vy;
        move->rotation.next.delta.vz += move->rotation.next.vel.vz;
        move->rotation.next.delta.vx += move->rotation.next.accel.vx;
        move->rotation.next.delta.vy += move->rotation.next.accel.vy;
        move->rotation.next.delta.vz += move->rotation.next.accel.vz;
    }
    return 1;
}

void iMovementUpdate1(void) {
    Gobj *gobj;
    GameObjectAnim *anim;
    MoveInfo *move;
    s16 frozen;

    for (gobj = mMovementList; gobj != NULL; gobj = move->next) {
        anim = gobj->anim;
        move = (gobj)->move;
        frozen = ((anim->model->flags & GOBJ_MODEL_FLAG_400000) && ((anim->unk00[8] & 0x10) || move == NULL)) ||
                 move->frozen;
        if (!frozen) {
            MovementGobjUpdatePosition(gobj, 0, 1);
            MovementGobjUpdateVelocity(gobj, 0, 1);
            MovementGobjUpdateMovement(gobj, 0, 1);
        } else {
            MovementBasicInfoReset(&move->rotation, NULL);
        }
    }
}

void iMovementUpdate1_1(void) {
    Gobj *gobj;
    MoveInfo *move;
    EGSFrame *frame;

    for (gobj = mMovementList; gobj != NULL; gobj = move->next) {
        frame = gobj->anim->frame;
        move = (gobj)->move;
        if (*(s32 *)((u8 *)frame + 0x20) != 0) {
            EGSFrameUpdateHierarchy(frame);
        }
    }
}

/*
 * Copy of MovementGobjUpdateBounds inlined only here: b = bp.box is set before the early returns, so
 * integrate.c's constant-equivalence (killed at the first label) does not fold it into the
 * call args; b stays a pseudo and loop.c hoists it (s2). The point compares go through
 * (bp.points + i) (fp+64 based giv) instead of a user-variable pts.
 */
static inline void iMovementLowest(Gobj *gobj) {
    MoveInfo *move = (gobj)->move;
    VECTOR lowest;
    struct {
        VECTOR box[2];
        SVECTOR points[8];
    } bp;
    MATRIX m;
    MATRIX *src;
    VECTOR *low;
    VECTOR *b;
    s32 t;
    s32 i;

    b = bp.box;
    if (gobj->kind == GOBJ_KIND_PLAYER || gobj->kind == GOBJ_KIND_NPC) {
        MovementCharacterUpdateBounds(gobj);
        return;
    }
    if (move->collides != 3) {
        return;
    }
    low = &lowest;
    src = (MATRIX *)gobj->anim->frame;
    m.m[0][0] = src->m[0][0];
    m.m[0][1] = -src->m[0][1];
    m.m[0][2] = src->m[0][2];
    m.m[1][0] = -src->m[1][0];
    m.m[1][1] = src->m[1][1];
    m.m[1][2] = -src->m[1][2];
    m.m[2][0] = src->m[2][0];
    m.m[2][1] = -src->m[2][1];
    m.m[2][2] = src->m[2][2];
    m.t[0] = src->t[0];
    m.t[1] = -src->t[1];
    m.t[2] = src->t[2];
    EGSAnimGetBox(gobj->anim, 0, b);
    t = bp.box[0].vy;
    bp.box[0].vy = -bp.box[1].vy;
    bp.box[1].vy = -t;
    EGSGeometry_GetBoxPoints(b, bp.points, &m);
    lowest.vx = bp.points[0].vx;
    lowest.vy = bp.points[0].vy;
    lowest.vz = bp.points[0].vz;
    for (i = 1; i < 8; i++) {
        if ((bp.points + i)->vy < low->vy) {
            low->vx = bp.points[i].vx;
            low->vy = bp.points[i].vy;
            low->vz = bp.points[i].vz;
        }
    }
    move->lowest = lowest;
}

void iMovementUpdate1_2(void) {
    Gobj *gobj;
    MoveInfo *move;

    for (gobj = mMovementList; gobj != NULL; gobj = move->next) {
        move = (gobj)->move;
        iMovementLowest(gobj);
    }
}

void iMovementUpdate2(void) {
    Gobj *gobj;
    MoveInfo *move;

    for (gobj = mMovementList; gobj != NULL; gobj = move->next) {
        move = (gobj)->move;
        if (move->coll != 0) {
            FriendlyGobjUpdateBeforeCollision(gobj);
        }
    }
}

void iMovementUpdate3(void) {
    Gobj *gobj;
    MoveInfo *move;
    s16 frozen;

    for (gobj = mMovementList; gobj != NULL; gobj = move->next) {
        move = (gobj)->move;
        frozen = GOBJ_MOVEMENT_FROZEN(gobj);
        if (!frozen) {
            if (move->collides) {
                if (move->coll == 0) {
                    if (gobj->kind == GOBJ_KIND_PLAYER || gobj->kind == GOBJ_KIND_NPC) {
                        CollisionGobjBasicUpdate_Human(gobj);
                    } else {
                        CollisionGobjBasicUpdate_NonHuman(gobj);
                    }
                } else {
                    CollisionGobjUpdate(gobj);
                }
            } else {
                MovementGobjUpdatePosition(gobj, 1, 0);
                MovementGobjUpdateVelocity(gobj, 1, 0);
                MovementGobjUpdateMovement(gobj, 1, 0);
            }
            move->moved = 1;
        } else {
            MovementBasicInfoReset(&move->translation, NULL);
            move->edgeFlags = 0;
            move->moved = 0;
        }
        if (move->physics == 0) {
            if (move->gravity) {
                (gobj)->move->translation.next.accel.vx += gPhysicsGravityAcceleration;
                (gobj)->move->translation.next.accel.vy += D_800FE5E8;
                (gobj)->move->translation.next.accel.vz += D_800FE5EC;
            }
        } else {
            PhysicsGobjUpdate(gobj);
        }
    }
}

void iMovementUpdate4(void) {
    Gobj *gobj;
    MoveInfo *move;

    for (gobj = mMovementList; gobj != NULL; gobj = move->next) {
        move = (gobj)->move;
        if (move->coll != 0) {
            SPAD_ENTER();
            EGSFrameUpdateHierarchy(gobj->anim->frame);
            SPAD_LEAVE();
            SPAD_ENTER();
            MovementCharacterUpdateBounds(gobj);
            SPAD_LEAVE();
            FriendlyGobjUpdateAfterCollision(gobj);
        }
    }
}

void iMovementUpdate5(void) {
    Gobj *gobj;
    MoveInfo *move;

    for (gobj = mMovementList; gobj != NULL; gobj = move->next) {
        move = (gobj)->move;
        if (gobj->cas != NULL) {
            MovementCharacterEdgeActions(gobj);
        }
    }
}

static inline s32 iMovementFrozen(Gobj *gobj, MoveInfo *move) {
    s32 frozen = 0;
    if (((gobj->anim->model->flags & GOBJ_MODEL_FLAG_400000) &&
         ((gobj->anim->unk00[8] & 0x10) || gobj->move == NULL)) ||
        move->frozen) {
        frozen = 1;
    }
    return frozen;
}

/*
 * GOBJ_MOVEMENT_FROZEN as an inline with a `frozen = 0; if (..) frozen = 1;` result (a3 + v0 copy).
 * MovementIsStopped(gobj->move) (not `move`): the reloaded arg is CSE'd into a copy of move that
 * the vel tests use after the first label (a2).
 */
void iMovementUpdate7(void) {
    Gobj *gobj;
    Gobj *next;
    MoveInfo *move;

    for (gobj = mMovementList; gobj != NULL; gobj = next) {
        move = (gobj)->move;
        next = move->next;
        if (move->stopTicks != 0) {
            if (MovementIsStopped(gobj->move) && !(s16)iMovementFrozen(gobj, move)) {
                move->stillTicks++;
            } else {
                move->stillTicks = 0;
            }
            if (move->stillTicks >= move->stopTicks) {
                MovementRemoveGobj(gobj);
            }
        }
    }
}

s32 MovementUpdateAfterDisplay(void) {
    SPAD_ENTER();
    iMovementUpdate1();
    SPAD_LEAVE();
    AnimateProcess(1);
    SPAD_ENTER();
    iMovementUpdate1_1();
    SPAD_LEAVE();
    SPAD_ENTER();
    iMovementUpdate1_2();
    SPAD_LEAVE();
    iMovementUpdate2();
    SPAD_ENTER();
    iMovementUpdate3();
    SPAD_LEAVE();
    iMovementUpdate4();
    SPAD_ENTER();
    iMovementUpdate5();
    SPAD_LEAVE();
    AnimateProcess(0);
    return 1;
}

s32 MovementUpdateBeforeDisplay(void) {
    SPAD_ENTER();
    iMovementUpdate7();
    SPAD_LEAVE();
    __asm__ volatile("nop"); /* load delay: $sp is used right away */
    return 1;
}

s32 MovementGobjGetCASInfo(Gobj *gobj, CharacterMovement **out) {
    if (gobj == NULL) {
        return 0;
    }
    *out = (gobj)->move->charMove;
    return 1;
}

s32 MovementGobjGetCharacterMovement(Gobj *gobj, VECTOR *vel, s32 *type) {
    CharacterMovement *cm;

    if (gobj == NULL || gobj->move == NULL || (cm = (gobj)->move->charMove) == NULL) {
        return 0;
    }
    *vel = cm->vel;
    *type = (gobj)->move->charMove->type;
    return 1;
}

s32 MovementGobjRegisterCharacterMovement(Gobj *gobj, VECTOR *vel, s32 type) {
    CharacterMovement *cm;
    s32 prev;

    if (gobj == NULL || gobj->move == NULL || (gobj)->move->charMove == NULL) {
        return 0;
    }
    cm = (gobj)->move->charMove;
    if (vel == NULL) {
        cm->vel.vx = 0;
        cm->vel.vy = 0;
        cm->vel.vz = 0;
    } else {
        cm->vel = *vel;
    }
    if (cm->vel.vx == 0 && cm->vel.vy == 0 && cm->vel.vz == 0) {
        type = 5;
    }
    prev = cm->type;
    cm->type = type;
    cm->prevType = prev;
    return 1;
}

s32 MovementGobjInitCAS(Gobj *gobj, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6) {
    MoveInfo *move;
    CharacterMovement **cm;

    if (gobj == NULL) {
        return 0;
    }
    move = (gobj)->move;
    if (move == NULL) {
        return 0;
    }
    cm = &move->charMove;
    if (move->charMove == NULL) {
        *cm = EGSMemMalloc(sizeof(CharacterMovement));
        if (*cm == NULL) {
            return 0;
        }
    }
    (*cm)->turnSpeedStill = a4;
    (*cm)->turnSpeedMoving = a5;
    (*cm)->input.vx = 0;
    (*cm)->input.vy = 0;
    (*cm)->input.vz = 0;
    (*cm)->vel.vx = 0;
    (*cm)->vel.vy = 0;
    (*cm)->vel.vz = 0;
    (*cm)->speed = 0;
    (*cm)->faceDir.vx = 0;
    (*cm)->faceDir.vy = 0;
    (*cm)->faceDir.vz = 0;
    (*cm)->type = 5;
    (*cm)->prevType = 5;
    (*cm)->edgeDirty = 1;
    (*cm)->edge0.vx = 0;
    (*cm)->edge0.vy = 0;
    (*cm)->edge0.vz = 0;
    (*cm)->edge1.vx = 0;
    (*cm)->edge1.vy = 0;
    (*cm)->edge1.vz = 0;
    (*cm)->edgeLen = 0;
    (*cm)->edgeDir.vx = 0;
    (*cm)->edgeDir.vy = 0;
    (*cm)->edgeDir.vz = 0;
    (*cm)->foundEdge.pt.vx = 0;
    (*cm)->foundEdge.pt.vy = 0;
    (*cm)->foundEdge.pt.vz = 0;
    (*cm)->foundEdge.dir.vx = 0;
    (*cm)->foundEdge.dir.vy = 0;
    (*cm)->foundEdge.dir.vz = 0;
    (*cm)->foundEdge.normal.vx = 0;
    (*cm)->foundEdge.normal.vy = 0;
    (*cm)->foundEdge.normal.vz = 0;
    (*cm)->pushZ = 0;
    (*cm)->pushY = 0;
    (*cm)->aimTick[0] = 0;
    (*cm)->aimTick[1] = 0;
    (*cm)->aimTick[2] = 0;
    (*cm)->aimAngle[0].vx = 0;
    (*cm)->aimAngle[0].vy = 0;
    (*cm)->aimAngle[0].vz = 0;
    (*cm)->aimAngle[1].vx = 0;
    (*cm)->aimAngle[1].vy = 0;
    (*cm)->aimAngle[1].vz = 0;
    (*cm)->aimAngle[2].vx = 0;
    (*cm)->aimAngle[2].vy = 0;
    (*cm)->aimAngle[2].vz = 0;
    (*cm)->aimAngle[3].vx = 0;
    (*cm)->aimAngle[3].vy = 0;
    (*cm)->aimAngle[3].vz = 0;
    (*cm)->groundY = MOVE_NO_GROUND;
    (*cm)->drawShadow = 0;
    return 1;
}

void EGSGeometry_AngleInterpolate(s32 from, s32 to, s32 step, u8 mode, s32 *out, s32 *remain);

static inline void MovementValueArctan(s32 y, s32 x, s32 *out) {
    *out = ratan2(y, x);
}

void ShadowRequestDraw(Gobj *gobj);
void MovementGobjBank(Gobj *gobj);
/* Character movement: edge/fall reactions, banking, joystick facing. */
/* Turn the yaw towards a direction (snappier while in active state 8). */
static inline void MovementTurnTowards(Gobj *gobj, VECTOR *v, u8 mode) {
    VECTOR dir = *v;
    s32 speed;
    s32 target;
    s32 step;
    s32 remain;

    if (dir.vx != 0 || dir.vy != 0 || dir.vz != 0) {
        /* mode set in both arms: the modified param gets its own pseudo, jump2 cross-jumps the two
         * `mode = 0` into one (s1, in the ratan2 delay slot), and CSE cannot see its value past
         * the join, so the call keeps `andi a3,s1,0xFF` as in the original */
        if (gobj->cas->active == 8) {
            speed = 0x11C;
            mode = 0;
        } else {
            speed = 0x71;
            mode = 0;
        }
        MovementValueArctan(dir.vx, dir.vz, &target);
        EGSGeometry_AngleInterpolate((gobj)->move->rotation.cur.pos.vy, target, speed, mode, &step, &remain);
        (gobj)->move->rotation.next.delta.vy = step << 12;
    }
}

s32 MovementCharacterEdgeActions(Gobj *gobj) {
    MoveInfo *move = (gobj)->move;
    u32 flags = move->edgeFlags;
    CharacterMovement *cm = move->charMove;
    s32 isFirstPerson;

    if (flags & MOVE_EDGE_LAND_HARD) {
        CASRequestAction(gobj->id, 0x14);
        (gobj)->move->edgeFlags &= ~MOVE_EDGE_LAND_HARD;
    } else if (flags & MOVE_EDGE_FALL_HARD) {
        CASRequestAction(gobj->id, 0x13);
    } else if ((flags & (MOVE_EDGE_JUMP_LEFT | MOVE_EDGE_JUMP_RIGHT)) == (MOVE_EDGE_JUMP_LEFT | MOVE_EDGE_JUMP_RIGHT) &&
               ((flags & MOVE_EDGE_AIRBORNE) || (gobj->cas->flags & 0x800000) ||
                ((gobj->cas->flags & 0x1000) && move->translation.cur.vel.vy >= 0)) &&
               (!(gobj->cas->flags & 0x10000) || (gobj)->move->translation.cur.vel.vy <= -0x1D709) &&
               gobj->cas->active != 8 && FriendlyGobjGetFoundEdge(gobj, FRIENDLY_EDGE_JUMP)) {
        CASRequestAction(gobj->id, 0x1C);
    } else if (((gobj)->move->edgeFlags & (MOVE_EDGE_MID_LEFT | MOVE_EDGE_MID_RIGHT)) == (MOVE_EDGE_MID_LEFT | MOVE_EDGE_MID_RIGHT) && (gobj->cas->flags & 0x1000) &&
               (gobj)->move->translation.cur.vel.vy >= 0 && FriendlyGobjGetFoundEdge(gobj, FRIENDLY_EDGE_MID)) {
        CASRequestAction(gobj->id, 0x19);
    } else {
        if ((gobj)->move->translation.cur.vel.vy <= 0 &&
            (((gobj)->move->edgeFlags & MOVE_EDGE_AIRBORNE) || (gobj->cas->flags & 0x800000) ||
             ((gobj)->move->edgeFlags & MOVE_EDGE_NEAR_GROUND)) &&
            !(gobj->cas->flags & 0x1000) && gobj->cas->active != 8) {
            CASRequestAction(gobj->id, 0x33);
        }
        if ((gobj->cas->flags & 0x8000) && gobj->cas->active != 0xC) {
            if ((gobj)->move->edgeFlags & MOVE_EDGE_LAND) {
                CASRequestAction(gobj->id, 0x21);
            } else if ((gobj)->move->edgeFlags & MOVE_EDGE_FLOOR) {
                CASRequestAction(gobj->id, 0x3E);
            }
        }
    }
    if (gobj->id == gCASJoystickGobjID) {
        if (gobj->cas->active == 2 && (gobj->cas->flags & 0xC) && ((gobj)->move->edgeFlags & MOVE_EDGE_LEDGE) &&
            FriendlyGobjGetFoundEdge(gobj, FRIENDLY_EDGE_LEDGE)) {
            CASRequestAction(gobj->id, 0x5D);
        }
        if (gobj->id == gCASJoystickGobjID && gobj->cas->active == 8 && ((gobj)->move->edgeFlags & MOVE_EDGE_JUMP)) {
            FriendlyGobjGetFoundEdge(gobj, FRIENDLY_EDGE_JUMP);
        }
    }
    MovementGobjBank(gobj);
    if (gobj->id == gCASJoystickGobjID &&
        ((isFirstPerson = gobj->cas->flags & 0x1000) ||
         (gobj != NULL && gobj->move != NULL && (gobj)->move->coll != 0 &&
          (gobj)->move->coll->mode == COLL_MODE_GRAB)) &&
        gobj != NULL && gobj->move != NULL && (gobj)->move->charMove != NULL) {
        if (isFirstPerson) {
            cm->faceDir.vx = -cm->foundEdge.normal.vx;
            cm->faceDir.vy = -cm->foundEdge.normal.vy;
            cm->faceDir.vz = -cm->foundEdge.normal.vz;
        }
        MovementTurnTowards(gobj, &cm->faceDir, 0);
    }
    if (cm->drawShadow) {
        ShadowRequestDraw(gobj);
    }
    return 1;
}

void MovementGobjTeleport(Gobj *gobj, VECTOR *pos, VECTOR *dir, s32 roll) {
    MovementResetInfo info;

    if (gobj != NULL && gobj->move != NULL && (gobj)->move->charMove != NULL) {
        info.type = 3;
        info.pos = pos;
        info.dir = dir;
        info.roll = roll;
        MovementGobjReset(gobj, &info);
        MovementGobjInitCAS(gobj, 0, 0, 0, 0, 0, 0);
        CollisionGobjBasicInit(gobj, MOVE_NO_GROUND, -1, -1, -1, -1);
    }
}

void MovementGobjTeleport_ByXZLookAtPoint(Gobj *gobj, VECTOR *pos, VECTOR *lookAt, s32 arg3) {
    VECTOR cur;
    VECTOR dir;

    if (lookAt != NULL) {
        if (pos == NULL) {
            cur = (gobj)->move->translation.cur.pos;
            pos = &cur;
        }
        dir.vx = lookAt->vx - pos->vx;
        dir.vy = lookAt->vy - pos->vy;
        dir.vz = lookAt->vz - pos->vz;
        dir.vy = 0;
        MovementGobjTeleport(gobj, pos, &dir, arg3);
    } else {
        MovementGobjTeleport(gobj, pos, NULL, arg3);
    }
}

s32 MovementCharacterRelative(s16 id, s32 arg1) {
    Gobj *gobj = gameObjectsInfo[id].runtime;
    CharacterMovement *cm;
    VECTOR input;

    if (gobj == NULL || gobj->move == NULL || (gobj)->move->charMove == NULL) {
        return 0;
    }
    cm = (gobj)->move->charMove;
    input = cm->input;
    if (input.vx == 0 && input.vy == 0 && input.vz == 0) {
        if (gobj->cas->active == 8) {
            CASRequestAction(gobj->id, 0x1F);
        }
    } else if (MOVE_TYPE_STILL(cm->type)) {
        if (input.vz > 0) {
            if (!(gobj->cas->flags & 0x200000)) {
                CASRequestAction(gobj->id, 0x1A);
            }
        } else if (input.vz < 0) {
            if (!(gobj->cas->flags & 0x400000)) {
                CASRequestAction(gobj->id, 0x44);
            }
        }
    } else if (input.vx < 0) {
        if (gobj->cas->active == 8) {
            if ((gobj)->move->edgeFlags & MOVE_EDGE_JUMP_RIGHT) {
                CASRequestAction(gobj->id, 0x1D);
            } else {
                CASRequestAction(gobj->id, 0x1F);
            }
        }
    } else if (input.vx > 0) {
        if (gobj->cas->active == 8) {
            if ((gobj)->move->edgeFlags & MOVE_EDGE_JUMP_LEFT) {
                CASRequestAction(gobj->id, 0x1E);
            } else {
                CASRequestAction(gobj->id, 0x1F);
            }
        }
    }
    return 1;
}

s32 EGSMath_VectorModulus(VECTOR *v, s32 *out);

static inline void MovementClampAbs(s32 *v, s32 max) {
    s32 x = *v;

    if (max < x) {
        *v = max;
    } else if (x < -max) {
        *v = -max;
    } else {
        *v = x;
    }
}

/* Bank (roll) a moving object into its turns, or level it out. */
void MovementGobjBank(Gobj *gobj) {
    VECTOR angle;
    VECTOR add = mMovementZeroVector;
    VECTOR d;
    s32 speed;

    d.vx = FIX_TO_INT((gobj)->move->rotation.next.delta.vx);
    d.vy = FIX_TO_INT((gobj)->move->rotation.next.delta.vy);
    d.vz = FIX_TO_INT((gobj)->move->rotation.next.delta.vz);
    angle.vx = (gobj)->move->rotation.next.pos.vx + d.vx;
    WRAP_ANGLE(angle.vx);
    angle.vy = (gobj)->move->rotation.next.pos.vy + d.vy;
    WRAP_ANGLE(angle.vy);
    angle.vz = (gobj)->move->rotation.next.pos.vz + d.vz;
    WRAP_ANGLE(angle.vz);
    angle.vz <<= 12;
    if ((gobj->cas->flags & 8) && gobj->cas->active == 1 && !((gobj)->move->edgeFlags & MOVE_EDGE_AIRBORNE)) {
        d = (gobj)->move->translation.cur.vel;
        d.vy = 0;
        EGSMath_VectorModulus(&d, &speed);
        if (angle.vz > 0x4FA4F ? speed >= 0x3321 : speed > 0xB320) {
            VECTOR rv;
            s32 bank;

            rv = (gobj)->move->rotation.cur.vel;
            bank = -rv.vy * 4;
            MovementClampAbs(&bank, 0xC16C1);
            add.vz = bank - angle.vz;
            add.vz = FIX_TO_INT3(add.vz);
        } else {
            add.vz = angle.vz >= 0 ? -(angle.vz >> 1) : -angle.vz >> 1;
        }
    } else {
        add.vz = angle.vz >= 0 ? -(angle.vz >> 1) : -angle.vz >> 1;
    }
    (gobj)->move->rotation.next.delta.vx += add.vx;
    (gobj)->move->rotation.next.delta.vy += add.vy;
    (gobj)->move->rotation.next.delta.vz += add.vz;
}

/* Turn a character towards its movement direction. */
void MovementCharacterTurn(Gobj *gobj, VECTOR *out) {
    MoveInfo *move = (gobj)->move;
    CharacterMovement *cm = move->charMove;
    VECTOR angle;
    VECTOR d;
    s32 target;
    s32 step;
    s32 remain;
    s32 yaw;
    s32 speed;

    if ((move->edgeFlags & (MOVE_EDGE_AIRBORNE | MOVE_EDGE_GROUND)) != MOVE_EDGE_GROUND) {
        return;
    }
    if (gobj == gameObjectsInfo[gCASJoystickGobjID].runtime) {
        JoystickGobjTurn(out);
        return;
    }
    *out = cm->vel;
    if (out->vx == 0 && out->vy == 0 && out->vz == 0) {
        return;
    }
    d.vx = FIX_TO_INT((gobj)->move->rotation.next.delta.vx);
    d.vy = FIX_TO_INT((gobj)->move->rotation.next.delta.vy);
    d.vz = FIX_TO_INT((gobj)->move->rotation.next.delta.vz);
    angle.vx = (gobj)->move->rotation.next.pos.vx + d.vx;
    WRAP_ANGLE(angle.vx);
    angle.vy = (gobj)->move->rotation.next.pos.vy + d.vy;
    WRAP_ANGLE(angle.vy);
    angle.vz = (gobj)->move->rotation.next.pos.vz + d.vz;
    WRAP_ANGLE(angle.vz);
    yaw = angle.vy;
    MovementValueArctan(out->vx, out->vz, &target);
    if ((gobj->cas->flags & 0x4000000) ||
        (MOVE_TYPE_STILL(cm->type) && !MOVE_TYPE_STILL(cm->prevType)) || gobj->cas->active == 9) {
        speed = 0;
    } else if (MOVE_TYPE_STILL(cm->type) && MOVE_TYPE_STILL(cm->prevType)) {
        speed = cm->turnSpeedStill;
    } else {
        speed = cm->turnSpeedMoving;
    }
    EGSGeometry_AngleInterpolate(yaw, target, speed, 1, &step, &remain);
    step <<= 12;
    if (speed == 0x1000) {
        (gobj)->move->rotation.next.delta.vy += step;
    } else {
        (gobj)->move->rotation.next.vel.vy += step;
    }
}

s32 MovementWorldRelative(s16 id, s32 arg1) {
    Gobj *gobj = gameObjectsInfo[id].runtime;
    CharacterMovement *cm;
    VECTOR dir;

    if (gobj == NULL) {
        return 0;
    }
    if (gobj->move == NULL || (gobj)->move->charMove == NULL) {
        return 0;
    }
    cm = (gobj)->move->charMove;
    MovementCharacterTurn(gobj, &dir);
    if (gobj->cas->flags & 0x100000) {
        if (MOVE_TYPE_MOVING(cm->prevType) && MOVE_TYPE_STILL(cm->type)) {
            CASRequestAction(gobj->id, 0x38);
        } else if (MOVE_TYPE_STILL(cm->prevType) && MOVE_TYPE_MOVING(cm->type)) {
            CASRequestAction(gobj->id, 0x39);
        } else if (MOVE_TYPE_STILL(cm->type) && gobj->id != gCASJoystickGobjID) {
            CASRequestAction(gobj->id, 5);
        } else {
            CASRequestAction(gobj->id, cm->type);
        }
    } else if (MOVE_TYPE_STILL(cm->type) && gobj->id != gCASJoystickGobjID) {
        CASRequestAction(gobj->id, 5);
    } else {
        CASRequestAction(gobj->id, cm->type);
    }
    return 1;
}

void MovementGobjMoveCAS(s16 id, s32 arg1) {
    CASState *cas = gameObjectsInfo[id].runtime->cas;

    if (cas->active == 8) {
        SPAD_ENTER();
        MovementCharacterRelative(id, arg1);
        SPAD_LEAVE();
    } else if (!(cas->flags & 0x80000)) {
        SPAD_ENTER();
        MovementWorldRelative(id, arg1);
        SPAD_LEAVE();
    }
    __asm__ volatile("nop"); /* load delay after restoring $sp */
}

void MovementGobjJumpCAS(s16 id) {
    Gobj *gobj = gameObjectsInfo[id].runtime;
    s32 action = 0;

    if (gobj != NULL && gobj->move != NULL && (gobj)->move->charMove != NULL) {
        if (!((gobj)->move->edgeFlags & MOVE_EDGE_JUMP_REQUEST)) {
            if (((gobj)->move->edgeFlags & (MOVE_EDGE_JUMP_LEFT | MOVE_EDGE_JUMP_RIGHT)) == (MOVE_EDGE_JUMP_LEFT | MOVE_EDGE_JUMP_RIGHT) && FriendlyGobjGetFoundEdge(gobj, FRIENDLY_EDGE_JUMP)) {
                action = 0x1A;
            } else if (((gobj)->move->edgeFlags & (MOVE_EDGE_MID_LEFT | MOVE_EDGE_MID_RIGHT)) == (MOVE_EDGE_MID_LEFT | MOVE_EDGE_MID_RIGHT) && FriendlyGobjGetFoundEdge(gobj, FRIENDLY_EDGE_MID)) {
                action = 0x19;
            } else if (((gobj)->move->edgeFlags & (MOVE_EDGE_HIGH_LEFT | MOVE_EDGE_HIGH_RIGHT)) == (MOVE_EDGE_HIGH_LEFT | MOVE_EDGE_HIGH_RIGHT) && FriendlyGobjGetFoundEdge(gobj, FRIENDLY_EDGE_HIGH)) {
                action = 0x18;
            }
            if (action != 0) {
                CASRequestAction(gobj->id, action);
            }
        }
        (gobj)->move->edgeFlags &= ~MOVE_EDGE_JUMP_REQUEST;
    }
}

void MovementGobjCrouchCAS(s16 id, s32 action) {
    Gobj *gobj = gameObjectsInfo[id].runtime;
    s32 type;

    if (action == 0x4D) {
        if (gobj->cas->flags & 2) {
            if (((gobj)->move->edgeFlags & MOVE_EDGE_LEDGE) && FriendlyGobjGetFoundEdge(gobj, FRIENDLY_EDGE_LEDGE)) {
                CASRequestAction(id, 0x1B);
            }
        } else if (!(gobj->cas->flags & 0x100000)) {
            CASRequestAction(id, 0xB);
        }
    } else {
        type = (gobj)->move->charMove->type;
        if (type == 5 || type == 8 || type == 9) {
            CASRequestAction(id, 0x4D);
        }
    }
}
