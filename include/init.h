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

/* Object init handlers (the dispatchers in main.exe call them on MSG_INIT; type: the object type) */
void AUTOPICKUPObjInit(Gobj *rt);
void BOMBObjInit(Gobj *rt);
void COMPUTERObjInit(Gobj *rt, s32 type);
void DOORObjInit(Gobj *rt, s32 type);
void EFFECTSObjInit(); /* (Gobj *rt, s32 type): object.c calls it without the type */
void EFFECTS2ObjInit(Gobj *rt);
void ELEVATORObjInit(Gobj *rt, s32 type);
void FIREObjInit(Gobj *rt, s32 type);
void GENObjInit(Gobj *rt);
void GLASSObjInit(Gobj *rt, s32 type);
void INTERACTObjInit(Gobj *rt, s32 type);
void LASERObjInit(Gobj *rt);
void LIGHTObjInit(Gobj *rt, s32 type);
void PICKUPObjInit(Gobj *rt);
void ROTATINGObjInit(Gobj *rt);
void SWITCHObjInit(Gobj *rt, s32 type);
void TGTObjInit(Gobj *rt, s32 type);

#endif /* INIT_H */
