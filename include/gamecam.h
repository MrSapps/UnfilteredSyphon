#ifndef GAMECAM_H
#define GAMECAM_H

#include "common.h"

/* Defined in gamecam.c */
u8 GameCameraCheckMode(s32 mode);
void GameCameraCurrentModeGetDefaultDistance(s32 *out);
s32 GameCameraGetAction(void);
s32 GameCameraGetMode(void);
void GameCameraInit(void);
void GameCameraRequestGetBehind(void);
void GameCameraScrimInit(void);
void GameCameraSetAction(s32 action);
void GameCameraSetDefaultPitchAngle(s32 pitch);
void GameCameraUpdateLeadAndWatchOffsets(void);

#endif /* GAMECAM_H */
