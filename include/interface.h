#ifndef INTERFACE_H
#define INTERFACE_H

#include "common.h"
#include "egsdisp.h"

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
extern EGSPolyF4 *gMenuPolys; /* menu background quads, [30] is the backdrop */
extern EGSLineF *gMenuLines;  /* menu outline lines */
/* (EGSPolyF4 *poly, DVECTOR pos, s32 w, s32 h): an old-style definition; callers pass pos as the
 * packed y << 16 | x word */
void InterfacePlaceQuad();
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

void iInterfaceRadarRemove(void);
void iInterfaceRadarAdd(void);
void iDeleteTargetCursor(void);
void InterfaceMetersUpdate(void);
void InterfaceCountdownDisplay(void);
u8 InterfaceModeNormalAnimate(u8 active);
u8 InterfaceModeScopeAnimate(u8 active);
u8 InterfaceModeNightvisionAnimate(u8 active);
u8 InterfaceModeMenuAnimate(u8 active);
u8 InterfaceModeScannerAnimate(u8 active);
u8 InterfaceModeBriefingAnimate(u8 active);
u8 InterfaceModeMemCardAnimate(u8 active);
void InterfaceWeaponSelectCreateIcons(s32 weapon);
void InterfaceTargetCursorUpdate(void);
void InterfaceRadarUpdate(void);
void iInterfaceDoSniffer(void);
void InterfaceScopeNoiseUpdate(void);
void InterfaceScannerFillerText(void);
void InterfaceTargetCursorDrawLarge(VECTOR *screen, s32 fresh);
void InterfaceTargetCursorDrawSmall(VECTOR *screen, s32 fresh);
void InterfaceTargetGetAimPoint(VECTOR *out);
void InterfaceTargetCursorClampMove(VECTOR *pos);
void InterfaceWeaponSelectDestroyIcons(void);
void InterfaceWeaponSelectScroll(s32 weapon, s32 dir);
void InterfaceRadarUpdatePlayerArrow(MATRIX *m);
void InterfaceRadarPulseThreatArrows(void);
EGSLineF *InterfaceShowLines(EGSLineF *lines, s32 count, s32 color, s32 trans);
void InterfaceHealthMeterTexture(struct EGSTexture *tex);
void InterfaceBuildMenuBackgroundPolys(struct EGSPolyF4 *poly); /* the menu backdrop quads */

#endif /* INTERFACE_H */
