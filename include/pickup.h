#ifndef PICKUP_H
#define PICKUP_H

#include "common.h"
#include "gobj.h"
#include "system.h"

/* Defined in pickup.c */
void AUTOPICKUPObjDispatch(SysMsg *msg);
void KeyDroppedByNPC(Gobj *npc);
void PickupInitData(void);
u8 PickupObjectTake(u8 manual);
void PickupRemoveUseMsg(s16 objId);
void PickupSetDataIDs(u8 data, s16 *armor, s16 *weapon);
void SetNextTickAllowMsgLongText(u32 tick);
s32 UseKey(void);
s32 UseLevelSpecificObject(void);
void UseMsgUpdate4FlashlightChange(void);
void UseObject(s16 objId);

#endif /* PICKUP_H */
