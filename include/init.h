#ifndef INIT_H
#define INIT_H

#include "common.h"
#include "cas.h"

/* Defined in init.c */
void ENTEROverlay(SysMsg *msg);
void InitAnimStruct(CASAction *slots, s32 count);
void LevelCreateGOBJ(s16 id, s32 hmd);
void ObjectSetupCar(s16 id);
extern u16 gLoadingString;

void CASAnimInit(void);

#endif /* INIT_H */
