#ifndef CAMERA_H
#define CAMERA_H

#include "common.h"
#include "gobj.h"
#include "egsdisp.h"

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
    /* 0x00 */ VECTOR value;
    /* 0x10 */ VECTOR vel;
    /* 0x20 */ VECTOR accel;
    /* 0x30 */ VECTOR target;
    /* 0x40 */ VECTOR targetVel;
    /* 0x50 */ VECTOR targetAccel;
    /* 0x60 */ s32 maxVel;
    /* 0x64 */ s32 maxAccel;
    /* 0x68 */ s32 gain;
} CameraSpringVec;

/* A value with its per-frame velocity and acceleration (0x30 bytes). */
typedef struct CameraMotion {
    /* 0x00 */ VECTOR value;
    /* 0x10 */ VECTOR vel;
    /* 0x20 */ VECTOR accel;
} CameraMotion;

/* A frame the camera tracks: its own, the lead frame or the watch frame (0x8C bytes). */
typedef struct CameraFrameInfo {
    /* 0x00 */ EGSFrame *frame;
    /* 0x04 */ CameraMotion pos;
    /* 0x34 */ CameraMotion angle;
    /* 0x64 */ VECTOR orientation;
    /* 0x74 */ VECTOR offset; /* tracked point, in the frame's space */
    /* 0x84 */ EGSFrame *parent;
    /* 0x88 */ u8 unused88[4];
} CameraFrameInfo; /* size 0x8C */

/* CameraFrameInfo selectors (CameraAccessFrameInfo) */
#define CAMERA_FRAME_SELF 0
#define CAMERA_FRAME_LEAD 1
#define CAMERA_FRAME_WATCH 2

/* CameraFrameInfo fields (CameraAccessFrameInfo); the angle fields only for the camera's own frame */
#define CAMERA_FRAME_FIELD_FRAME 0
#define CAMERA_FRAME_FIELD_POS 1
#define CAMERA_FRAME_FIELD_VEL 2
#define CAMERA_FRAME_FIELD_ACCEL 3
#define CAMERA_FRAME_FIELD_ANGLE 4
#define CAMERA_FRAME_FIELD_ANGLE_VEL 5
#define CAMERA_FRAME_FIELD_ANGLE_ACCEL 6
#define CAMERA_FRAME_FIELD_ORIENTATION 7
#define CAMERA_FRAME_FIELD_OFFSET 8
#define CAMERA_FRAME_FIELD_PARENT 9

/* How fast a value may follow its goal, per component (0x30 bytes). */
typedef struct CameraSpringParams {
    /* 0x00 */ VECTOR maxVel;
    /* 0x10 */ VECTOR maxAccel;
    /* 0x20 */ VECTOR gain;
} CameraSpringParams;

struct CameraModeParams;

/* Request/result block of the move/frame accessors (Camera.access). */
typedef struct CameraAccess {
    /* 0x00 */ EGSFrame *frame; /* frame/parent fields; camera's own frame on entry */
    /* 0x04 */ EGSFrame **framePtr;
    /* 0x08 */ VECTOR vec;
    /* 0x18 */ VECTOR *src; /* vector fields: the field read */
    /* 0x1C */ VECTOR mask; /* which components of vec to write (1) */
    /* 0x2C */ u8 apply;      /* setting a goal: also make it the held goal */
    /* 0x2D */ u8 pad2D[3];
    /* 0x30 */ struct CameraModeParams *params; /* current mode's parameters */
} CameraAccess; /* size 0x34 */

/* CameraAccessMoveInfo / CameraAccessFrameInfo operations */
#define CAMERA_ACCESS_GET 0
#define CAMERA_ACCESS_SET 1
#define CAMERA_ACCESS_SET_DIRECTION 2 /* CAMERA_MOVE_FIELD_GOAL of an angle move: from a direction */
#define CAMERA_ACCESS_ADD 3           /* CAMERA_MOVE_FIELD_GOAL only */

/* One animated camera value (0x144 bytes): the goal is set every frame (or falls back to
 * the held goal) and current springs towards it. */
typedef struct CameraMoveInfo {
    /* 0x000 */ u8 active;
    /* 0x001 */ u8 pad001[3];
    /* 0x004 */ s32 type;       /* CAMERA_VALUE_* */
    /* 0x008 */ s32 springMode; /* CAMERA_SPRING_* */
    /* 0x00C */ CameraMotion current;
    /* 0x03C */ VECTOR goal;
    /* 0x04C */ VECTOR heldGoal;
    /* 0x05C */ CameraMotion goalMotion;
    /* 0x08C */ s32 goalSet[3]; /* per component: goal written this frame */
    /* 0x098 */ u8 pad098[4];
    /* 0x09C */ VECTOR min;
    /* 0x0AC */ VECTOR max;
    /* 0x0BC */ VECTOR nextMin;
    /* 0x0CC */ VECTOR nextMax;
    /* 0x0DC */ CameraSpringParams spring;
    /* 0x10C */ CameraSpringParams nextSpring;
    /* 0x13C */ VECTOR *origin;   /* goal is relative to this */
    /* 0x140 */ EGSFrame **frameRef; /* goal is in this frame's space */
} CameraMoveInfo; /* size 0x144 */

/* CameraMoveInfo.type */
#define CAMERA_VALUE_SCALAR 0 /* only vx */
#define CAMERA_VALUE_VECTOR 1
#define CAMERA_VALUE_ANGLE 2 /* angles, wrapped to +-0x800 */

/* CameraMoveInfo.springMode (vector moves) */
#define CAMERA_SPRING_VECTOR 0 /* along the line to the goal */
#define CAMERA_SPRING_XZ_Y 1   /* in the XZ plane, y on its own */
#define CAMERA_SPRING_AXES 2   /* each component on its own */

/* CameraMoveInfo fields (CameraAccessMoveInfo) */
#define CAMERA_MOVE_FIELD_CURRENT 0
#define CAMERA_MOVE_FIELD_GOAL 1
#define CAMERA_MOVE_FIELD_MIN 2
#define CAMERA_MOVE_FIELD_MAX 3
#define CAMERA_MOVE_FIELD_MAX_VEL 4
#define CAMERA_MOVE_FIELD_MAX_ACCEL 5
#define CAMERA_MOVE_FIELD_GAIN 6
#define CAMERA_MOVE_FIELD_GOAL_SET 7

/* The camera's moves (Camera.move) */
#define CAMERA_MOVE_POS 0         /* position the camera looks from */
#define CAMERA_MOVE_LEAD_OFFSET 1 /* offset from the lead point, camera-relative */
#define CAMERA_MOVE_WATCH 2       /* point looked at */
#define CAMERA_MOVE_EYE 3         /* position after collision: where the display frame goes */
#define CAMERA_MOVE_SPARE 4       /* inactive in every mode */
#define CAMERA_MOVE_DISTANCE 5
#define CAMERA_MOVE_ANGLE 6
#define CAMERA_MOVE_VIEW_ANGLE 7 /* view angle relative to the watch frame; vx is the pitch */
#define CAMERA_MOVE_FOV 8        /* projection angle */
#define CAMERA_MOVE_MAX 9

/* Read a move's goal / current value: a CAMERA_VALUE_SCALAR move only keeps vx. */
#define CAMERA_MOVE_GOAL(m, out)               \
    if ((m).type == CAMERA_VALUE_SCALAR) {     \
        (out).vx = (m).goal.vx;                \
    } else {                                   \
        (out) = (m).goal;                      \
    }
#define CAMERA_MOVE_CURRENT(m, out)            \
    if ((m).type == CAMERA_VALUE_SCALAR) {     \
        (out).vx = (m).current.value.vx;       \
    } else {                                   \
        (out) = (m).current.value;             \
    }

struct Camera;

/* How a camera mode sets up one of the moves (0x1C bytes). */
typedef struct CameraModeMove {
    /* 0x00 */ u8 active;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 springMode;
    /* 0x0C */ s32 moveIndex; /* move whose field is the origin, if moveField < 2 */
    /* 0x10 */ u32 moveField;
    /* 0x14 */ s32 frameIndex; /* -1: none */
    /* 0x18 */ s32 frameField; /* -1: none; CAMERA_FRAME_FIELD_FRAME: goal in that frame's space, else origin */
} CameraModeMove;

/* A camera mode: hooks plus the setup of every move. */
typedef struct CameraModeFuncs {
    /* 0x00 */ u8 (*init)(struct Camera *cam);
    /* 0x04 */ s32 (*preUpdate)(struct Camera *cam);
    /* 0x08 */ s32 (*update)(struct Camera *cam);
    /* 0x0C */ CameraModeMove moves[CAMERA_MOVE_MAX];
} CameraModeFuncs;

/* Per-mode parameters (Camera.access.params, 0x1B8 bytes). */
typedef struct CameraModeParams {
    /* 0x00 */ s32 distance;
    /* 0x04 */ s32 fov; /* unused */
    /* 0x08 */ CameraSpringParams spring[CAMERA_MOVE_MAX];
} CameraModeParams;

typedef struct Camera {
    /* 0x000 */ EGSCamera *display;
    /* 0x004 */ s32 mode;
    /* 0x008 */ CameraModeFuncs *funcs;
    /* 0x00C */ CameraFrameInfo self;
    /* 0x098 */ CameraFrameInfo lead;
    /* 0x124 */ CameraFrameInfo watch;
    /* 0x1B0 */ CameraMoveInfo move[CAMERA_MOVE_MAX];
    /* 0xD14 */ CameraAccess access;
} Camera; /* size 0xD48 */

#define CAMERA_COUNT 2

extern Camera *gCameraList[CAMERA_COUNT];

void SYSCameraInit(void);
u8 CameraInit(Camera *cam, EGSCamera *display, VECTOR *pos, VECTOR *angle, s32 fov, void *region,
              u8 priority, s32 unused, CameraModeFuncs *funcs, CameraModeParams *params, u8 activate, u8 show);
u8 CameraActivate(Camera *cam, u8 on);
u8 CameraDisplay(Camera *cam, u8 on);
u8 CameraActivateAndDisplay(Camera *cam, u8 on);
u8 CameraGetDisplay(Camera *cam, EGSCamera **out);
u8 CameraSetDisplayRegion(Camera *cam, void *region);
u8 CameraSetDisplayPriority(Camera *cam, u8 priority);
u8 CameraSetMode(Camera *cam, CameraModeFuncs *funcs, CameraModeParams *params);
void CameraSetLeadFrame(Camera *cam, EGSFrame *frame, VECTOR *offset);
void CameraSetWatchFrame(Camera *cam, EGSFrame *frame, VECTOR *offset);
void CameraSetLeadFrameOffset(Camera *cam, VECTOR *offset);
void CameraSetWatchFrameOffset(Camera *cam, VECTOR *offset);
u8 CameraSetParent(Camera *cam, Camera *parent);
u8 CameraAccessMoveInfo(Camera *cam, s32 op, s32 index, s32 field);
u8 CameraAccessFrameInfo(Camera *cam, s32 op, s32 which, s32 field);
s32 CameraUpdateBeforeDisplay(void);
s32 CameraUpdateAfterDisplay(void);

u8 CameraMoveSetGoalScalar(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveSetGoalVector(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveSetGoalAngle(CameraMoveInfo *move, CameraAccess *access);
u8 CameraAccessGetVector(VECTOR *src, VECTOR *unused, u32 type, CameraAccess *access);
u8 CameraMoveSetGoalAngleFromDirection(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveHoldGoal(CameraMoveInfo *move, s32 *mask);
void CameraWrapAngle(s32 angle, s32 *out);
void CameraUnwrapAngleNear(s32 angle, s32 ref, s32 *out);
u8 CameraMoveInfoAccess(s32 op, CameraMoveInfo *move, u32 field, CameraAccess *access);
u8 CameraAccessVector(s32 op, VECTOR *p, VECTOR *next, u32 type, CameraAccess *access);
u8 CameraMoveAccessGoal(s32 op, CameraMoveInfo *move, CameraAccess *access);
u8 CameraAccessReadOnlyVector(s32 op, s32 *src, VECTOR *next, u32 type, CameraAccess *access);
u8 CameraFrameInfoAccess(s32 op, CameraFrameInfo *info, u32 field, CameraAccess *access);
u8 CameraAccessFramePointer(s32 op, EGSFrame **p, u8 writable, CameraAccess *access);
u8 CameraAccessFrameVector(s32 op, VECTOR *p, u8 writable, CameraAccess *access);
u8 CameraAccessSetVector(VECTOR *dst, VECTOR *next, u32 type, CameraAccess *access);
u8 CameraMoveSetGoal(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveSetGoalDirection(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveAddGoal(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveAddGoalScalar(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveAddGoalVector(CameraMoveInfo *move, CameraAccess *access);
u8 CameraMoveAddGoalAngle(CameraMoveInfo *move, CameraAccess *access);
void CameraUpdateLeadFrame(Camera *cam);
void CameraUpdateWatchFrame(Camera *cam);
void CameraMotionUpdate(CameraMotion *m, VECTOR *value, u8 full);
u8 CameraScaleForDisplay(Camera *cam);
void CameraUpdate(Camera *cam);

void CameraSpringStep(CameraSpring *s);
void CameraSpringStepXZ(CameraSpringVec *s);
void CameraSpringStepVector(CameraSpringVec *s);

#endif /* CAMERA_H */
