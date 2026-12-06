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
void BOMBObjDispatch(SysMsg *msg);
void COMPUTERObjDispatch(SysMsg *msg);
void DOORObjDispatch(SysMsg *msg);
void ELEVATORObjDispatch(SysMsg *msg);
void INTERACTObjDispatch(SysMsg *msg);
u8 IsWideDoor(Gobj *obj);
void ObjectBombDamagedCallback(s16 id, s16 by);
void ObjectBombDeath(s32 reason, s32 xa, s32 secondary);
void ObjectDetonateBomb(Gobj *obj);
void PICKUPObjDispatch(SysMsg *msg);
void PickupAddUseMsg(s16 objId, s16 msgId);
u8 PickupGetData(Gobj *obj);
void *PickupSetKeyCallback(void (*cb)());
void SWITCHObjDispatch(SysMsg *msg);
void *SetLockedStringCallback(void (*cb)());
void *SetUseStringCallback(void (*cb)());
void UseBeaconUpdate(Gobj *obj);
u8 UseObjectAlreadyInList(s16 objId);
void *UseSetBombCallback(void (*cb)());
void *UseSetComputerCallback(void (*cb)());
void *UseSetLevSpecObjCallback(void (*cb)());
void *UseSetSwitchCallback(void (*cb)());
extern s32 gLevelKeycards;
extern s32 gLevelKeycardsTaken;
extern u8 gDeviceDetonated;

void iPickupObjectTakenMsg(char *msg, s32 idx);
void iElevatorUpdate(Gobj *door, s32 type);
void iDoorUpdate(Gobj *door, s32 type);
void PickUpInventory(s16 objId);
void iDoorPlayOpenSound(Gobj *obj);
void iDoorUpdateOpenerSide(Gobj *obj, s32 openerId);
void iKeyRestore(Gobj *obj);
void iSwitchReactivate(Gobj *obj);
u8 PickupObjectIsNotMaxed(s32 objId);
void PickupObjectSet(); /* (s16 objId, u8 armor, u8 weapon, s16 amount, u8 showMsg); old-style: weapon.c and pickup.c (before the definition) call it with ints */

#endif /* PICKUP_H */
