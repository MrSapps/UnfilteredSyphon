#ifndef CAMERA_H
#define CAMERA_H

#include "common.h"
#include "gobj.h"

/* Display-side camera owned by the EGS display code (egsdisp.c's gCameraArray entry,
 * 0xF4 bytes); only the head is used here. */
typedef struct EGSCamera {
    /* 0x00 */ EGSFrame *frame;
    /* 0x04 */ u16 projection; /* projection distance */
    /* 0x06 */ u16 flags;      /* EGS_CAMERA_* */
    /* 0x08 */ u8 priority;
    /* 0x09 */ u8 index;
    /* 0x0A */ u8 otShift;
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ void *region;
    /* 0x10 */ u8 bgColor[3];
    /* 0x13 */ u8 unk13;
    /* 0x14 */ s32 id;
} EGSCamera;

/* EGSCamera.flags */
#define EGS_CAMERA_DISPLAYED 1
#define EGS_CAMERA_GAME 8

/* A value with its per-frame velocity and acceleration (0x30 bytes). */
typedef struct CameraMotion {
    /* 0x00 */ VECTOR32 value;
    /* 0x10 */ VECTOR32 vel;
    /* 0x20 */ VECTOR32 accel;
} CameraMotion;

/* A frame the camera tracks: its own, the lead frame or the watch frame (0x8C bytes). */
typedef struct CameraFrameInfo {
    /* 0x00 */ EGSFrame *frame;
    /* 0x04 */ CameraMotion pos;
    /* 0x34 */ CameraMotion angle;
    /* 0x64 */ VECTOR32 orientation;
    /* 0x74 */ VECTOR32 offset; /* tracked point, in the frame's space */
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
    /* 0x00 */ VECTOR32 maxVel;
    /* 0x10 */ VECTOR32 maxAccel;
    /* 0x20 */ VECTOR32 gain;
} CameraSpringParams;

struct CameraModeParams;

/* Request/result block of the move/frame accessors (Camera.access). */
typedef struct CameraAccess {
    /* 0x00 */ EGSFrame *frame; /* frame/parent fields; camera's own frame on entry */
    /* 0x04 */ EGSFrame **framePtr;
    /* 0x08 */ VECTOR32 vec;
    /* 0x18 */ VECTOR32 *src; /* vector fields: the field read */
    /* 0x1C */ VECTOR32 mask; /* which components of vec to write (1) */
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
    /* 0x03C */ VECTOR32 goal;
    /* 0x04C */ VECTOR32 heldGoal;
    /* 0x05C */ CameraMotion goalMotion;
    /* 0x08C */ s32 goalSet[3]; /* per component: goal written this frame */
    /* 0x098 */ u8 pad098[4];
    /* 0x09C */ VECTOR32 min;
    /* 0x0AC */ VECTOR32 max;
    /* 0x0BC */ VECTOR32 nextMin;
    /* 0x0CC */ VECTOR32 nextMax;
    /* 0x0DC */ CameraSpringParams spring;
    /* 0x10C */ CameraSpringParams nextSpring;
    /* 0x13C */ VECTOR32 *origin;   /* goal is relative to this */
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
u8 CameraInit(Camera *cam, EGSCamera *display, VECTOR32 *pos, VECTOR32 *angle, s32 fov, void *region,
              u8 priority, s32 unused, CameraModeFuncs *funcs, CameraModeParams *params, u8 activate, u8 show);
u8 CameraActivate(Camera *cam, u8 on);
u8 CameraDisplay(Camera *cam, u8 on);
u8 CameraActivateAndDisplay(Camera *cam, u8 on);
u8 CameraGetDisplay(Camera *cam, EGSCamera **out);
u8 CameraSetDisplayRegion(Camera *cam, void *region);
u8 CameraSetDisplayPriority(Camera *cam, u8 priority);
u8 CameraSetMode(Camera *cam, CameraModeFuncs *funcs, CameraModeParams *params);
void CameraSetLeadFrame(Camera *cam, EGSFrame *frame, VECTOR32 *offset);
void CameraSetWatchFrame(Camera *cam, EGSFrame *frame, VECTOR32 *offset);
void CameraSetLeadFrameOffset(Camera *cam, VECTOR32 *offset);
void CameraSetWatchFrameOffset(Camera *cam, VECTOR32 *offset);
u8 CameraSetParent(Camera *cam, Camera *parent);
u8 CameraAccessMoveInfo(Camera *cam, s32 op, s32 index, s32 field);
u8 CameraAccessFrameInfo(Camera *cam, s32 op, s32 which, s32 field);
s32 CameraUpdateBeforeDisplay(void);
s32 CameraUpdateAfterDisplay(void);

#endif /* CAMERA_H */
