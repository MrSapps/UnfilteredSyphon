#ifndef GAMECAM_H
#define GAMECAM_H

#include "common.h"
#include "system.h"
#include "camera.h"
#include "collision.h"

/* Game camera modes (GameCameraSetMode*, GameCameraCheckMode); the active mode with
 * the highest number wins. */
#define GAMECAM_MODE_NONE -1
#define GAMECAM_MODE_DEFAULT 0
#define GAMECAM_MODE_FIXED_DIRECTION 1
#define GAMECAM_MODE_FOLLOW_AND_WATCH 2
#define GAMECAM_MODE_GET_BEHIND 3
#define GAMECAM_MODE_SNAP_TO_WALL 4
#define GAMECAM_MODE_HANG 5
#define GAMECAM_MODE_WAIST 6
#define GAMECAM_MODE_HEAD 7
#define GAMECAM_MODE_STRAFE 8
#define GAMECAM_MODE_TARGET 9
#define GAMECAM_MODE_FIRST_PERSON 10
#define GAMECAM_MODE_RAIL 11
#define GAMECAM_MODE_ELEVATOR 12
#define GAMECAM_MODE_FIXED 13
#define GAMECAM_MODE_LOOK 14
#define GAMECAM_MODE_AIM 15
#define GAMECAM_MODE_SNIPER 16
#define GAMECAM_MODE_GRENADE 17
#define GAMECAM_MODE_INTERACTION 18
#define GAMECAM_MODE_SCRIPTED 19
#define GAMECAM_MODE_DEATH 20
#define GAMECAM_MODE_COUNT 21

/* GameCameraSetAction / GameCameraGetAction */
#define GAMECAM_ACTION_NONE 0
#define GAMECAM_ACTION_GET_BEHIND 5 /* swing behind the player */
#define GAMECAM_ACTION_AIM 7        /* aiming: the camera follows without easing */

/* How a scripted or death mode places the camera (GameCameraSetMode's scriptType) */
#define GAMECAM_SCRIPT_NONE 0
#define GAMECAM_SCRIPT_FOLLOW 1 /* follow the primary at the given lead/watch offsets */
#define GAMECAM_SCRIPT_FIXED 2  /* look from a fixed position (lead) */
#define GAMECAM_SCRIPT_HOLD 3   /* keep the current angle, no collision */
#define GAMECAM_SCRIPT_ORBIT 9  /* circle the primary */

/* Script camera position slot (mGameCam.slots), 0x14 bytes. */
typedef struct GameCamSlot {
    /* 0x00 */ s32 mode; /* -1 when free */
    /* 0x04 */ VECTOR pos;
} GameCamSlot; /* size 0x14 */

#define GAMECAM_SLOT_MAX 4

/* Camera shake (GameCameraShakeStart), 0x44 bytes, five slots. */
typedef struct GameCamShake {
    /* 0x00 */ u8 active;
    /* 0x04 */ s32 magnitude; /* <0: until stopped */
    /* 0x08 */ s32 rate;
    /* 0x0C */ VECTOR axis;
    /* 0x1C */ EGSFrame *frame; /* source: points at ownFrame, or a caller's frame */
    /* 0x20 */ EGSFrame ownFrame;
    /* 0x44 */
} GameCamShake;

/* Defined in gamecam.c */
extern struct Camera *gCamera; /* the game camera */
u8 GameCameraCheckMode(s32 mode);
void GameCameraCurrentModeGetDefaultDistance(s32 *out);
s32 GameCameraGetAction(void);
s32 GameCameraGetMode(void);
void GameCameraInit(void);
void GameCameraRequestGetBehind(void);
void GameCameraScrimInit(void);
void GameCameraSetAction(s32 action);
void GameCameraSetDefaultPitchAngle(s32 pitch);
void GameCameraUpdateLeadAndWatchOffsets(void);
void CAMERAObjDispatch(SysMsg *msg);
void GameCamCheckScriptCamDoneCallback(void (*done)());
void GameCamDeathViewCASAnimCB(s16 id, u32 anim);
void GameCameraActivateAndDisplay(u8 on, GameObjectRuntime *unused);
u8 GameCameraCheckJoystickMode(s32 mode);
Gobj *GameCameraGetPrimaryGobj(void);
void GameCameraRequestCutToBehind(void);
s32 GameCameraSetModeAim(u8 on, Gobj *primary, u8 cutRequest);
void GameCameraSetModeDeath(u8 on, s32 scriptType, Gobj *primary, Gobj *target, VECTOR *lead, VECTOR *watch, GameCamSlot *slot, u8 cut);
s32 GameCameraSetModeElevator(u8 on, Gobj *primary, u8 cutRequest);
s32 GameCameraSetModeFixed(u8 on, Gobj *primary, VECTOR *pos, GameCamSlot *slot, u8 cutRequest);
s32 GameCameraSetModeGrenade(u8 on, Gobj *primary, u8 cutRequest);
s32 GameCameraSetModeHang(u8 on, Gobj *primary, u8 cutRequest);
void GameCameraSetModeInteraction(u8 on, Gobj *primary, VECTOR *pos, GameCamSlot *slot, u8 cutRequest);
s32 GameCameraSetModeSniper(u8 on, Gobj *primary, u8 cutRequest);
s32 GameCameraSetModeTarget(u8 on, Gobj *primary, Gobj *target, u8 cutRequest);
void GameCameraSetScrimOnFlag(u8 on);
void GameCameraShakeModifyMagnitude(GameCamShake *shake, VECTOR *axis);
void GameCameraShakeStart(GameCamShake *shake, s32 magnitude, s32 rate, VECTOR *axis, EGSFrame *frame, VECTOR *pos);
void GameCameraShakeStop(GameCamShake *shake);

s32 GameCameraApplyMode(s32 mode, u8 on, s32 cut);
u8 GameCameraUpdateModeMask(s32 mode, u8 on, u8 *cut, s32 *top);
s32 GameCameraUpdateJoystickMode(s32 mode, u8 on);
u8 GameCameraSlotUpdate(u8 *on, s32 mode, VECTOR *pos, GameCamSlot *slot);
void GameCameraSetMode(s32 mode, s32 scriptType, Gobj *primary, Gobj *target, VECTOR *lead, VECTOR *watch, GameCamSlot *slot, u8 on, u8 cut);
void GameCameraModeSetDefaultDistance(s32 mode, s32 distance);
void GameCameraModeSetDefaultPitchAngle(s32 mode, s32 pitch);
EGSListNode *GameCameraSlotFind(s32 mode, VECTOR *pos, GameCamSlot *slot);
void iScrimRemoveVRAMScroll(void);
u8 GameCameraSlotAdd(s32 mode, VECTOR *pos, GameCamSlot *slot);
u8 GameCameraSlotRemove(s32 mode, VECTOR *pos, GameCamSlot *slot);
s32 GameCameraSetModeDefault(u8 on, Gobj *primary, u8 cut);
void GameCameraModeGetDefaultLeadOffset(s32 mode, VECTOR *out);
void GameCameraModeGetDefaultWatchOffset(s32 mode, VECTOR *out);
u8 GameCamCollide(VECTOR *cur, VECTOR *d, VECTOR *dir, VECTOR *pos);
void GameCameraCut(void);
s32 GameCameraUpdateAngle(void);
void GameCameraUpdateStub(void);
void GameCameraUpdateLeadOffset(void);
s32 GameCameraUpdatePosition(s32 unused);
s32 GameCameraUpdateWatch(VECTOR *out);
s32 GameCameraUpdateCollision(void);
void GameCameraApplyShakes(void);
void GameCameraScrimUpdate(void);
void GameCameraRequestCut(void);
void GameCameraSetModeScripted(u8 on, Gobj *primary, Gobj *target, u8 cut);

void GameCamProbeHitPlane(CollisionProbe *probe);
u8 GameCamPointInPoly(VECTOR *pos, CollisionFace *poly, s32 tolerance);
void GameCamProbeRespond(CollisionProbe *probe);
u8 GameCameraModeInit(Camera *cam);
s32 GameCameraModePreUpdate(Camera *cam);
s32 GameCameraModeUpdate(Camera *cam);
void GameCameraSetScrimScrollRate(s32 rate);

#endif /* GAMECAM_H */
