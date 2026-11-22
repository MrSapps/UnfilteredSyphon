#ifndef INTERFACE_H
#define INTERFACE_H

#include "common.h"

/* Defined in interface.c */
extern s32 gInterfaceCurrentMode;
extern u8 gInterfaceOn;
extern void *gInterfaceWindow;
extern u8 gSpareTextWindow;
void InterfaceAddNPC(s32 id);
s16 InterfaceCountdownGet(void);
void InterfaceCountdownReset(s32 ticks);
void InterfaceCountdownUpdate(void);
void InterfaceDeleteBomb(void);
u8 InterfaceRadarIsOn(void);
void InterfaceSetRadarWorldRadius(s32 radius);
void InterfaceSetSniperDoodads(s32 angle, s32 pitch, s32 zoom);
void InterfaceSetup(void);
void InterfaceUpdate(void);
void InterfaceWeaponChange(void);
void InterfaceWeaponDisplayUpdate(void);

#endif /* INTERFACE_H */
