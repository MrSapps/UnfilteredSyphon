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
    /* 0x101 */ u8 gravity; /* PhysicsGobjUpdate applies gravity */
    /* 0x102 */ u8 pad102[2];
    /* 0x104 */ s32 mass; /* 0x1000: 1.0 */
    /* 0x108 */ u8 moved;
    /* 0x109 */ u8 collides; /* collision update instead of free movement */
    /* 0x10A */ u8 pad10A[2];
    /* 0x10C */ VECTOR lowest;  /* lowest point of the bounding box (y grows downwards) */
    /* 0x11C */ VECTOR highest;
    /* 0x12C */ s32 height; /* of the ground below */
    /* 0x130 */ s32 restitution; /* ground contact (CollisionGobjBasicUpdate_NonHuman), 0x1000: 1.0 */
    /* 0x134 */ s32 friction;
    /* 0x138 */ s32 angularRestitution; /* spin reversed by this much on the ground */
    /* 0x13C */ s32 angularFriction; /* spin removed on the ground (0x1000: all) */
    /* 0x140 */ VECTOR edgeBase;   /* nearest end of the ground edge */
    /* 0x150 */ VECTOR edgeNormal; /* normal of the ground edge plane */
    /* 0x160 */ VECTOR detectorOffset; /* added to the frame-attached detectors' positions */
    /* 0x170 */ u8 stopTicks;   /* removed from the list after being still this long (0: never) */
    /* 0x171 */ u8 stillTicks;
    /* 0x172 */ u8 pad172[2];
    /* 0x174 */ s32 pathPoint;   /* path.c: point being moved towards */
    /* 0x178 */ s32 pathStalled; /* ticks since a point was last reached */
    /* 0x17C */ s32 pathReverse; /* walking the points backwards */
    /* 0x180 */ s32 unused180;   /* only cleared (MovementGobjInit) */
    /* 0x184 */ s32 unused184;
    /* 0x188 */ s32 unused188;
    /* 0x18C */ u8 pad18C[4];
    /* 0x190 */ s32 pathVelocity; /* per tick along the path */
    /* 0x194 */ VECTOR pendingMove; /* applied by GameSysProcessMoveRequests */
    /* 0x1A4 */ u32 edgeFlags; /* MOVE_EDGE_* */
    /* 0x1A8 */ struct CharacterMovement *charMove;
    /* 0x1AC */ void *physics; /* 8 bytes (PhysicsGobjInit), unused; set: PhysicsGobjUpdate applies gravity */
    /* 0x1B0 */ struct CollisionInfo *coll; /* set: FriendlyGobjUpdateBeforeCollision runs on it */
    /* 0x1B4 */ struct GameObjectRuntime *next; /* next object in the movement list (mMovementList) */
} MoveInfo; /* size 0x1B8 */

/* MoveInfo.edgeFlags. Bits 3-7 are set while friendly.c's face group (FriendlyGobjGetFoundEdge
 * kind) of the same number has a best face; bits 12-17 tell whether friendly.c's left/right probe
 * points (bones 8 and 2 while hanging) are within the best face's ends. */
#define MOVE_EDGE_WALL 0x2              /* a detector hit a wall this tick */
#define MOVE_EDGE_GROUND 0x4            /* standing on something (floor or steep slope) */
#define MOVE_EDGE_LEDGE 0x8             /* (1 << FRIENDLY_EDGE_LEDGE) */
#define MOVE_EDGE_LOW 0x10              /* (1 << FRIENDLY_EDGE_LOW) */
#define MOVE_EDGE_MID 0x20              /* (1 << FRIENDLY_EDGE_MID) */
#define MOVE_EDGE_JUMP 0x40             /* (1 << FRIENDLY_EDGE_JUMP) */
#define MOVE_EDGE_HIGH 0x80             /* (1 << FRIENDLY_EDGE_HIGH) */
#define MOVE_EDGE_AIRBORNE 0x100        /* off the ground (moving fast and not touching it) */
#define MOVE_EDGE_FALL_HARD 0x200       /* fell more than 0x510 */
#define MOVE_EDGE_LAND_HARD 0x400       /* landed after a long fall */
#define MOVE_EDGE_LAND 0x800            /* landed after a short fall */
#define MOVE_EDGE_MID_LEFT 0x1000
#define MOVE_EDGE_MID_RIGHT 0x2000
#define MOVE_EDGE_JUMP_LEFT 0x4000
#define MOVE_EDGE_JUMP_RIGHT 0x8000
#define MOVE_EDGE_HIGH_LEFT 0x10000
#define MOVE_EDGE_HIGH_RIGHT 0x20000
#define MOVE_EDGE_JUMP_REQUEST 0x40000  /* set by the player code, consumed by the movement code */
#define MOVE_EDGE_NEAR_GROUND 0x80000   /* slow, or on a steep slope: not on a floor, not quite airborne */
#define MOVE_EDGE_FLOOR 0x100000        /* on a walkable floor (normal.vy >= cos 45) */
#define MOVE_EDGE_FALLING 0x200000

/* MoveInfo.height, CharacterMovement.groundY: no ground below */
#define MOVE_NO_GROUND 0x80000001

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
