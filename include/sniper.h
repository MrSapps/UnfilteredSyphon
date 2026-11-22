#ifndef SNIPER_H
#define SNIPER_H

#include "common.h"

/* Defined in sniper.c */
extern s32 gSniperBonesHit;
extern s16 gSniperGobjHit;
extern s32 gSniperMode;
extern s32 sWindowCount;
void SniperInit(void);
void SniperShoot(void);
void SniperUpdate(void);

#endif /* SNIPER_H */
