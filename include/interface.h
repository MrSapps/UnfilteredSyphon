#ifndef INTERFACE_H
#define INTERFACE_H

#include "common.h"

/* Interface modes (InterfaceSetMode); each of 1-7 has a mode animation step function. */
#define IFACE_MODE_NONE 0
#define IFACE_MODE_NORMAL 1      /* radar, meters, weapon icons, target cursor */
#define IFACE_MODE_SCOPE 2       /* sniper rifle scope */
#define IFACE_MODE_NIGHTVISION 3 /* nightvision rifle scope */
#define IFACE_MODE_MENU 4        /* in-game menu background */
#define IFACE_MODE_SCANNER 5     /* viral scanner (sniffer gauge) */
#define IFACE_MODE_BRIEFING 6    /* mission briefing text window */
#define IFACE_MODE_MEMCARD 7     /* memory card screen */
#define IFACE_MODE_CHANGING 9    /* gInterfaceCurrentMode while a change animates */

/* Defined in interface.c */
void (*InterfaceSetAddLevelSpecificNPCCallback(void (*cb)()))(); /* returns the previous callback */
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
s32 InterfaceSetMode(s32 mode); /* IFACE_MODE_*; returns the previous mode */
void InterfaceSetRadarWorldRadius(s32 radius);
void InterfaceSetSniperDoodads(s32 angle, s32 pitch, s32 zoom);
void InterfaceAddBomb(s32 id);
u8 InterfaceAnimate(void);
void InterfaceCountdownAbort(void);
void InterfaceForceOff(void);
void InterfaceRemoveNPC(s32 id);
void InterfaceSetChasePointerTarget(VECTOR *target);
void InterfaceStartCountdown(s16 seconds, s16 endSeconds, void (*done)());
void InterfaceStartCountdownAfterGameCam(s16 seconds, s16 endSeconds, void (*done)());
void InterfaceViralRadarInit(void);
void InterfaceWeaponSelect(u8 held, s32 dir);

void InterfaceSetup(void);
void InterfaceUpdate(void);
void InterfaceWeaponChange(void);
void InterfaceWeaponDisplayUpdate(void);

#endif /* INTERFACE_H */
