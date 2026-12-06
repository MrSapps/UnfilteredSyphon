#ifndef JOYSTICK_H
#define JOYSTICK_H

#include "common.h"
#include "gobj.h"

/* Combined directional input per stick (JoyController.sticks, 0x3C bytes). */
typedef struct JoyStickState {
    /* 0x00 */ VECTOR dir;
    /* 0x10 */ VECTOR unit;
    /* 0x20 */ s32 len;
    /* 0x24 */ s32 srcX; /* JoyDirInfo index the x part came from, -1: none */
    /* 0x28 */ s32 srcZ;
    /* 0x2C */ VECTOR turn; /* camera stick (sticks[1]): camera turn; aim stick (sticks[3]): turn.vz counts the hold */
} JoyStickState;

/* Directional inputs (mJoy.dirs, 0x1C bytes each). */
typedef struct JoyDirInfo {
    /* 0x00 */ s32 xSticks; /* JoyController.sticks the x part feeds (bit n), bit 5: locked */
    /* 0x04 */ s32 zSticks; /* likewise for the z part */
    /* 0x08 */ VECTOR dir;
    /* 0x18 */ s32 type;    /* JoyDirDefault index within a set */
} JoyDirInfo;

/* Joystick controller state (the one instance is mJoy). */
typedef struct JoyController {
    /* 0x000 */ u8 initialized;
    /* 0x001 */ u8 pad001[3];
    /* 0x004 */ s32 mode; /* JOY_MODE_* */
    /* 0x008 */ s32 prevMode;
    /* 0x00C */ struct JoyBtnInfo *btns; /* mJoyBtnInfo[mode] */
    /* 0x010 */ u8 deactivated;
    /* 0x011 */ u8 menuDeactivated;
    /* 0x012 */ u8 pad012[2];
    /* 0x014 */ s32 walkButton; /* pad bit of the JOY_ACTION_WALK button */
    /* 0x018 */ u8 walkDown;
    /* 0x019 */ u8 pad019[3];
    /* 0x01C */ s32 action0Button; /* pad bit of the JOY_ACTION_0 button */
    /* 0x020 */ u8 action0Down;
    /* 0x021 */ u8 pad021[3];
    /* 0x024 */ s32 strafeRightButton;
    /* 0x028 */ s32 strafeLeftButton;
    /* 0x02C */ u8 strafeRightDown;
    /* 0x02D */ u8 strafeLeftDown;
    /* 0x02E */ u8 pad02E[2];
    /* 0x030 */ s32 strafe;    /* JOY_STRAFE_*: the last pressed of the two */
    /* 0x034 */ s32 unused034; /* only initialised (0xFD7) */
    /* 0x038 */ JoyDirInfo *dirs;
    /* 0x03C */ JoyStickState sticks[4];
    /* 0x12C */ struct JoyDirDefault *dirDefaults; /* 4 per set, indexed by JoyDirInfo.type */
    /* 0x130 */ u32 prevAimState;
    /* 0x134 */ u32 aimState; /* 0..5 */
    /* 0x138 */ s32 turnOverride; /* 3, 4: ...; cleared every frame by iJoyClearTurnOverride */
    /* 0x13C */ s32 holdoffTicks; /* counts down, never set */
    /* 0x140 */ u8 dirActive; /* 1: directional input stays off until released */
    /* 0x141 */ u8 pad141[3];
    /* 0x144 */ s32 sniperZoom; /* sniper zoom step, -0x2D..0x2D */
    /* 0x148 */ s32 panTicks;   /* first-person side pan, signed by direction, up to 20 */
    /* 0x14C */ s32 runTicks; /* 10 after a type 7 move, then counts down */
    /* 0x150 */ u8 invertY;
} JoyController;

#define JOY_MAPPED_BUTTONS 9 /* L2 R2 L1 R1 triangle circle cross square select: remapped through gJoyMap */

/* gJoyMap values: the action a button performs */
#define JOY_ACTION_0 0              /* L1 by default */
#define JOY_ACTION_USE 1            /* use/talk/radio (triangle by default) */
#define JOY_ACTION_WALK 2           /* R1 by default */
#define JOY_ACTION_STRAFE_LEFT 3    /* L2 by default */
#define JOY_ACTION_STRAFE_RIGHT 4   /* R2 by default */
#define JOY_ACTION_WEAPON_SELECT 8  /* select by default */

/* Defined in joystick.c */
extern char *gButtonStrings[];
extern s32 gJoyMap[];
void GameSysJoystick(void);
s32 GameSysJoystickGetMode(void);
void GameSysJoystickInit(void);
void JoystickActivate(void);
void JoystickDeactivate(void);
void JoystickDirInputDeactivate(s32 deactivate, u8 arg1);
u8 JoystickGetFlightControls(void);
u8 JoystickGobjIsInPureStrafe(Gobj *gobj);
u8 JoystickGobjIsWalkKeyPressed(Gobj *gobj);
u8 JoystickGobjShouldCollideWithEdges(Gobj *gobj);
void JoystickGobjTeleport(Gobj *gobj, VECTOR *pos, VECTOR *dir, s32 roll);
void JoystickGobjTurn(VECTOR *out);
s32 GameSysJoystickSetMode(s32 mode);
void JoystickDeactivateMenu(u8 deactivate);
u8 JoystickGobjIsInFullRetreat();
void JoystickSetFlightControls(u8 enable);

u8 JoystickIsDirInputDeactivated(void);
u8 JoystickGobjIsInFastWalkBack(Gobj *gobj);
void iJoyInitButtonsMode0(void);
void iJoyInitButtonsMode1(void);
void iJoyInitButtonsMode3(void);
void iJoyInitButtonsMode2(void);
void iJoyInitButtonsMode6(void);
void iJoyInitButtonsMode7(void);

void iJoyUpdate(JoyController *joy, u8 *pad);
s32 iJoyWeaponSelect(JoyController *joy);
s32 iJoyMoveStick(JoyController *joy);
s32 iJoyLookStick(JoyController *joy);
void iJoyPickCameraAction(JoyController *joy);
void iJoyUpdateAim(JoyController *joy);

#endif /* JOYSTICK_H */
