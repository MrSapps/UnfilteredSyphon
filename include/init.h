#ifndef INIT_H
#define INIT_H

#include "common.h"
#include "cas.h"
#include "gobj.h"

/* Defined in init.c */
void ENTEROverlay(SysMsg *msg);
void InitAnimStruct(CASAction *slots, s32 count);
void LevelCreateGOBJ(s16 id, s32 hmd);
void ObjectSetupCar(s16 id);
extern u16 gLoadingString;

void CASAnimInit(void);

void UseObjectTeleportCameraSetup(Gobj *rt);
void ObjectMakeMinimumBox(Gobj *rt, s32 w, s32 h, s32 d);
void ObjectRaiseTopOfBoxIfTooShort(Gobj *rt, s32 h);

#endif /* INIT_H */
