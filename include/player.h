#ifndef PLAYER_H
#define PLAYER_H

#include "common.h"
#include "gobj.h"
#include "system.h"

/* Defined in player.c */
extern s32 gPlayerNumConsecutiveHits;
void PlayerConfirmOrders(void);
void PlayerFailMission(void);
void PlayerReinit(void);
void LoadPlayerAnimations(u8 gabe);
void PLAYERObjDispatch(SysMsg *msg);
void PlayerCameraModeCAS(s16 id, s32 action);
void PlayerChangeSniperWpnCAS(s16 id);
void PlayerChangeWpnCAS(s16 id, s32 action);
void PlayerClimbDownCAS(s16 id, s32 arg1);
void PlayerEdgeGrabCASAnimCB(s16 id, s32 action, s32 frame);
void PlayerFootCASAnimCB(s16 id);
void PlayerGrenadeCASAnimCB(s16 id);
void PlayerJumpCASAnimCB(s16 id, u32 action);
void PlayerLandCASAnimCB(s16 id);
void PlayerLeftFootCASAnimCB(s16 id, s32 arg1, s32 arg2);
void PlayerOpenDoorCASAnimCB(s16 id, s32 action);
void PlayerReloadCAS(s16 id);
void PlayerRightFootCASAnimCB(s16 id, s32 arg1, s32 arg2);
void PlayerShootCASAnimCB(s16 id, s32 action, s32 frame);
void PlayerUseCAS(s16 id, s32 action);

s32 PlayerCollisionInit(Gobj *gobj);
void iWeaponShootCB(void);
void PlayerFootCB(s16 id, s32 arg1, s32 arg2, u8 right);
void PlayerJumpFeet(Gobj *gobj, u32 action);
void WeaponThrowGrenade(Gobj *gobj, Gobj *target, s32 power, VECTOR *aim);
void iWeaponGrenadeCB(Gobj *grenade);
void PlayerFlashlightSet(u8 on);
void PlayerCreate(Gobj *gobj, struct EGSFrame **frameOut, MoveInfo *move);
void iPlayerShoot(Gobj *gobj, s32 action);

#endif /* PLAYER_H */
