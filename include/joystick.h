#ifndef JOYSTICK_H
#define JOYSTICK_H

#include "common.h"
#include "gobj.h"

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

#endif /* JOYSTICK_H */
