#ifndef STRINGS_H
#define STRINGS_H

#include "common.h"

/* Defined in strings.c */
extern void *gAramovMsg;
extern void *gBodyArmorHitMsg;
extern void *gCBCDAgentMsg;
extern void *gCommArrayMsg;
extern char *gCountdownFmt;
extern void *gElevatorCallSwitchMsg;
extern void *gGameOverMsg;
extern void *gHeadShotMsg;
extern char *gLevelPrettyNames[];
extern char *gLoadedStringFmt;
extern char *gLoadingStringFmt;
extern void *gLockedMsg;
extern void *gNoTgtMsg;
extern void *gObjectiveAddedMsg;
extern void *gObjectiveInstructionsMsg;
extern void *gPowerSwitchMsg;
extern void *gRhoemerMsg;
extern char *gStringFillerText[];
extern char *gStringSnifferLock[];
extern char *gStringSnifferSpareText;
extern char *gStringSniperSpareText;
extern char *gTargetFmt;
extern char *gTargetLockMsg;
extern char *gUseMsgs[];
extern char *gZoomFmt;
void StringInitMessages(void);
void StringMaxedAmmoMsg(char *buf, s16 weapon, u8 arg2, u8 arg3);
void StringMissionCompletedMsg(char *buf);
char *StringSetUseMsg(s16 id);
void StringTakeAmmoMsg(char *buf, s16 count, s16 weapon, u8 arg3, u8 arg4);
void StringTakeObjectMsg(char *buf, s32 count, s16 id);
void StringUndamagedFlakJacket(char *buf);

#endif /* STRINGS_H */
