#ifndef SOUND_H
#define SOUND_H

#include "common.h"

/* Defined in sound.c */
extern s32 xaLevelStartIndex[];
s32 CanIHaveTheCDPlease(s32 pos, s16 chan, s32 arg);
void SysInitMenuSoundBank(void);
void SysSoundPlayPeriodicSong(s32 song, s32 arg1);
void SysSoundSetShootingExciteLevel(void);
s32 WhereIsThisFilePlease(char *name);

#endif /* SOUND_H */
