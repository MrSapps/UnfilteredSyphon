#ifndef GOBJ_H
#define GOBJ_H

#include "common.h"
#include "gameobj.h"
#include "egsframe.h"

/* Position or orientation state (MovementBasicInfo.cur/next, 0x40 bytes). */
typedef struct MovementState {
    /* 0x00 */ VECTOR pos;
    /* 0x10 */ VECTOR delta; /* pos change, << 12 */
    /* 0x20 */ VECTOR vel;
    /* 0x30 */ VECTOR accel; /* gravity is added here */
} MovementState;

/* Position or orientation bookkeeping (MoveInfo.translation/rotation, 0x80 bytes). */
typedef struct MovementBasicInfo {
    /* 0x00 */ MovementState cur;
    /* 0x40 */ MovementState next; /* becomes cur on MovementBasicInfoUpdateCurrent */
} MovementBasicInfo;

/* Per-object movement bookkeeping (GameObjectRuntime.move, 0x1B8 bytes, EGSMemMalloc'd;
 * movement.c). translation.cur.pos is the position, rotation.cur.pos the YXZ angles. */
typedef struct MoveInfo {
    /* 0x000 */ MovementBasicInfo translation;
    /* 0x080 */ MovementBasicInfo rotation;
    /* 0x100 */ u8 frozen; /* no position/velocity updates while set */
    /* 0x101 */ u8 gravity; /* gravity is applied */
    /* 0x102 */ u8 unk102[2];
    /* 0x104 */ s32 mass; /* 0x1000: 1.0 */
    /* 0x108 */ u8 moved;
    /* 0x109 */ u8 collides; /* collision update instead of free movement */
    /* 0x10A */ u8 unk10A[2];
    /* 0x10C */ VECTOR lowest;  /* lowest point of the bounding box (y grows downwards) */
    /* 0x11C */ VECTOR highest;
    /* 0x12C */ s32 height; /* of the ground below */
    /* 0x130 */ s32 unk130;
    /* 0x134 */ s32 unk134;
    /* 0x138 */ s32 unk138;
    /* 0x13C */ s32 unk13C;
    /* 0x140 */ VECTOR edgeBase;   /* nearest end of the ground edge */
    /* 0x150 */ VECTOR edgeNormal; /* normal of the ground edge plane */
    /* 0x160 */ VECTOR unk160;     /* added to attached detectors positions */
    /* 0x170 */ u8 stopTicks;   /* removed from the list after being still this long (0: never) */
    /* 0x171 */ u8 stillTicks;
    /* 0x172 */ u8 unk172[2];
    /* 0x174 */ s32 unk174;
    /* 0x178 */ s32 unk178;
    /* 0x17C */ s32 unk17C;
    /* 0x180 */ s32 unk180;
    /* 0x184 */ s32 unk184;
    /* 0x188 */ s32 unk188;
    /* 0x18C */ u8 unk18C[4];
    /* 0x190 */ s32 unk190;
    /* 0x194 */ VECTOR pendingMove; /* applied by GameSysProcessMoveRequests */
    /* 0x1A4 */ u32 edgeFlags; /* collision/edge state bits, 0x40000: jump requested */
    /* 0x1A8 */ struct CharacterMovement *charMove;
    /* 0x1AC */ s32 physics; /* nonzero: PhysicsGobjUpdate moves it */
    /* 0x1B0 */ struct CollisionInfo *coll; /* set: FriendlyGobjUpdateBeforeCollision runs on it */
    /* 0x1B4 */ struct GameObjectRuntime *next; /* next object in the movement list (mMovementList) */
} MoveInfo; /* size 0x1B8 */

typedef struct GameObjectRuntime Gobj;

/* An animation event/request record: which gobj, CAS action, request bytes, sub, anim set. */
typedef struct CASAnimEvent {
    /* 0x00 */ s32 id;
    /* 0x04 */ s32 action;
    /* 0x08 */ u8 req0;
    /* 0x09 */ u8 mode;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ s32 sub;
    /* 0x10 */ struct CASAnimSet *set;
} CASAnimEvent; /* size 0x14 */

/* Pending CAS action requests (also used for the global per-frame list); 0xAC bytes. */
typedef struct CASQueue {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 max;
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ s32 *items;
    /* 0x08 */ struct CASSlots {
        /* 0x00 */ s32 current;   /* slot in use, -1 when idle */
        /* 0x04 */ s32 action[3]; /* CAS action per slot, 0xFF when free */
        /* 0x10 */ s32 state[3];  /* 1: running, 2: finished */
        /* 0x1C */ s32 set[3];    /* anim set index */
        /* 0x28 */ u8 req[3][2];
        /* 0x2E */ u8 pad2E[2];
        /* 0x30 */ s32 sub[3];
        /* 0x3C */ CASAnimEvent events[2]; /* per body layer, passed to the anim event handler */
        /* 0x64 */ s16 numDeferred;
        /* 0x66 */ u8 pad66[2];
        /* 0x68 */ CASAnimEvent deferred[3]; /* sequence-start callbacks run after the request pass */
    } slots;
} CASQueue; /* size 0xAC */

typedef struct CASState {
    /* 0x00 */ u32 flags;
    /* 0x04 */ u32 flags2;
    /* 0x08 */ u8 active;
    /* 0x09 */ u8 mode;
    /* 0x0A */ u8 unk0A[2];
    /* 0x0C */ struct CASQueue *queue;
    /* 0x10 */ struct CASAnimSet *animSets; /* 99 sets, 0x2C bytes each */
    /* 0x14 */ void *actionTable;
} CASState;

#define GOBJ_POOL_SIZE 100
#define GOBJ_MOVE_REQUEST_MAX 30

#endif /* GOBJ_H */
