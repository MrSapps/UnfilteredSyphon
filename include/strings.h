#ifndef STRINGS_H
#define STRINGS_H

#include "common.h"

/* Use/item ids: indices into gUseMsgs (weapons share the ids with gCurrentWeapon) */
#define USE_BOMB 0
#define USE_COMPUTER 1
#define USE_ELEVATOR 2
#define USE_SWITCH 4
#define USE_SILENCED_9MM 5
#define USE_9MM 6
#define USE_45 7
#define USE_SHOTGUN 8
#define USE_SHOTGUN2 9
#define USE_PK102 10
#define USE_M16 11
#define USE_HK5 12
#define USE_G18 13
#define USE_BIZ2 14
#define USE_K3G4 15
#define USE_NIGHTVISION_RIFLE 16
#define USE_SNIPER_RIFLE 17
#define USE_GRENADE 18
#define USE_GAS_GRENADE 19
#define USE_M79 20
#define USE_TASER 21
#define USE_FLASHLIGHT 22
#define USE_VIRAL_SCANNER 23
#define USE_FLAK_JACKET 24
#define USE_KEYCARD 25
#define USE_C4 26
#define USE_ANTIGEN 27
#define USE_MSG_COUNT 28

/* Defined in strings.c */
extern char *gAramovMsg;
extern char *gCBCDAgentMsg;
extern char *gCommArrayMsg;
extern char *gCountdownFmt;
extern char *gElevatorCallSwitchMsg;
extern char *gGameOverMsg;
extern char *gHeadShotMsg;
extern char *gLevelPrettyNames[];
extern char *gLoadedStringFmt;
extern char *gLoadingStringFmt;
extern char *gLockedMsg;
extern char *gNoTgtMsg;
extern char *gObjectiveAddedMsg;
extern char *gObjectiveInstructionsMsg;
extern char *gPowerSwitchMsg;
extern char *gRhoemerMsg;
extern char *gStringFillerText[];
extern char *gStringSnifferLock[];
extern char *gTargetFmt;
extern char *gTargetLockMsg;
extern char *gUseMsgs[];
extern char *gZoomFmt;
#ifndef STRINGS_C
/* TODO: char *[4] / char *[3]; interface.c still reads elements 0-2 through scalar
 * declarations (gStringSnifferSpareText, D_80107828, D_8010782C). */
/* TODO: char *; damage.c pairs it in a ?: with its void *D_801077F4 (= gUseMsgs[USE_FLAK_JACKET]) */
extern void *gBodyArmorHitMsg;
extern char *gStringSniperSpareText;
extern char *gStringSnifferSpareText;
#endif
void StringInitMessages(void);
void StringMaxedAmmoMsg(char *buf, s16 weapon, u8 named, u8 notShell);
void StringMissionCompletedMsg(char *buf);
char *StringSetUseMsg(s16 id);
void StringTakeAmmoMsg(char *buf, s16 count, s16 weapon, u8 named, u8 notShell);
void StringTakeObjectMsg(char *buf, s32 count, s16 id);
void StringUndamagedFlakJacket(char *buf);

#endif /* STRINGS_H */
