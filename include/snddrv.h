#ifndef SNDDRV_H
#define SNDDRV_H

#include "common.h"

/* Defined in snddrv.c */
u8 GetGlobalExcite(void);
void PauseMusicUnderscore(s32 pause);
s32 PlayingXA(void);
void ReverbOff(void);
void ReverbOn(void);
void SetGlobalExcite(u8 level);
void SetMasterVolume(s32 which, s16 vol);
s16 SoundRegisterVABComplete(void);
void StopMusicUnderscore(void);
void StopXA(void);
void UnprepareXA(void);

#endif /* SNDDRV_H */
