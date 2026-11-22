#ifndef JOYSTICK_H
#define JOYSTICK_H

#include "common.h"
#include "gobj.h"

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
void JoystickGobjTeleport(Gobj *gobj, s32 x, s32 y, s32 z);
void JoystickGobjTurn(VECTOR32 *out);

#endif /* JOYSTICK_H */
