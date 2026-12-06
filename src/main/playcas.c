#include "common.h"
#include "npc.h"
#include "onevector.h"
#include "level.h"
#include "gobj.h"
#include "cas.h"
#include "playcas.h"

/*
 * playcas.c's .data (docs/data_migration.md): the player's CAS collision boxes,
 * animation callback lists and action sequences, and gActionInfo (the player's
 * CASAnimSet table) pointing at them.
 */
void NPCActionDoneCAS(s16 id, s32 action);
void CollisionGobjReleaseModeGrabCAS();
void DamageDeathCAS();
void DamageGobjCAS();
void GameCamDeathViewCASAnimCB();
void MovementGobjCrouchCAS();
void MovementGobjJumpCAS();
void MovementGobjMoveCAS();
void NPCRegPCSound();
void PlayerCameraModeCAS();
void PlayerChangeSniperWpnCAS();
void PlayerChangeWpnCAS();
void PlayerClimbDownCAS();
void PlayerEdgeGrabCASAnimCB();
void PlayerFootCASAnimCB();
void PlayerGrenadeCASAnimCB();
void PlayerJumpCASAnimCB();
void PlayerLandCASAnimCB();
void PlayerLeftFootCASAnimCB();
void PlayerOpenDoorCASAnimCB();
void PlayerReloadCAS();
void PlayerRightFootCASAnimCB();
void PlayerShootCASAnimCB();
void PlayerUseCAS();
void SoundPlayXACASAnimCB();
void TargetAcquireCAS();
void TargetAcquireNoneCAS();
void TargetAimCAS();
void TargetSetCAS();
void WeaponPlayReloadSndCASAnimCB();
extern CASSequence seq_auto_target[];
extern CASSequence seq_target_cycle[];
extern CASSequence seq_stand[];
extern CASSequence seq_walk[];
extern CASSequence seq_run[];
extern CASSequence seq_turn_left[];
extern CASSequence seq_turn_right[];
extern CASSequence seq_kneel[];
extern CASSequence seq_stkn[];
extern CASSequence seq_kneel_rel[];
extern CASSequence seq_cwkn_transition[];
extern CASSequence seq_kncw_transition[];
extern CASSequence seq_strn_transition[];
extern CASSequence seq_rnst_transition[];
extern CASSequence seq_death_gunshot[];
extern CASSequence seq_death_riddled[];
extern CASSequence seq_death_explosion[];
extern CASSequence seq_death_gas[];
extern CASSequence seq_death_fall[];
extern CASSequence seq_death_fire[];
extern CASSequence seq_death_land[];
extern CASSequence seq_death_headshot[];
extern CASSequence seq_death_electrocute[];
extern CASSequence seq_death_resurrect[];
extern CASSequence seq_shoot[];
extern CASSequence seq_pul4[];
extern CASSequence seq_pul8[];
extern CASSequence seq_climb_down[];
extern CASSequence seq_crouch_climb_down[];
extern CASSequence seq_jump[];
extern CASSequence seq_pickup[];
extern CASSequence seq_kneel_switch[];
extern CASSequence seq_switch[];
extern CASSequence seq_open_door_fwd[];
extern CASSequence seq_open_door_rel[];
extern CASSequence seq_jack[];
extern CASSequence seq_pickup_table[];
extern CASSequence seq_change_weapon[];
extern CASSequence seq_aim[];
extern CASSequence seq_grab_ledge[];
extern CASSequence seq_hang[];
extern CASSequence seq_shim_right[];
extern CASSequence seq_shim_left[];
extern CASSequence seq_release_ledge[];
extern CASSequence seq_ledge_drop[];
extern CASSequence seq_roll[];
extern CASSequence seq_fall[];
extern CASSequence seq_land[];
extern CASSequence seq_shallow_land[];
extern CASSequence seq_use_rel[];
extern CASSequence seq_draw_none[];
extern CASSequence seq_draw_grenade[];
extern CASSequence seq_draw_1H[];
extern CASSequence seq_draw_2H[];
extern CASSequence seq_reload[];
extern CASSequence seq_reload_shotgun[];
extern CASSequence seq_side_step_L[];
extern CASSequence seq_side_step_R[];
extern CASSequence seq_fire_walk[];
extern CASSequence seq_surrender[];
extern CASSequence seq_flee[];
extern CASSequence seq_radio[];
extern CASSequence seq_radio_stand[];
extern CASSequence seq_radio_rel[];
extern CASSequence seq_radio_stand_rel[];

CASModelData gBoxStand = { { -0x20, -0x60, -0x80, 0, 0x20, 0x60, 0x80, 0 } };
CASModelData gBoxKneel = { { -0x20, -0x60, -0x80, 0, 0x20, 0x40, 0x80, 0 } };
CASModelData gBoxCrouch = { { -0x20, -0x40, -0x80, 0, 0x20, 0x60, 0x80, 0 } };
CASModelData gBoxRoll = { { -0x20, -0x60, -0x80, 0, 0x20, 0, 0x80, 0 } };
CASEvent iCallbackAIM[2] = {
    { 1, { 0 }, 1, PlayerShootCASAnimCB },
    { 0 },
};
CASEvent iCallbackJP1[16] = {
    { 1, { 0 }, 1, PlayerFootCASAnimCB },
    { 1, { 0 }, 2, PlayerFootCASAnimCB },
    { 1, { 0 }, 3, PlayerFootCASAnimCB },
    { 1, { 0 }, 4, PlayerFootCASAnimCB },
    { 1, { 0 }, 5, PlayerFootCASAnimCB },
    { 1, { 0 }, 6, PlayerFootCASAnimCB },
    { 1, { 0 }, 7, PlayerFootCASAnimCB },
    { 1, { 0 }, 8, PlayerFootCASAnimCB },
    { 1, { 0 }, 9, PlayerFootCASAnimCB },
    { 1, { 0 }, 0xA, PlayerJumpCASAnimCB },
    { 1, { 0 }, 0xB, PlayerFootCASAnimCB },
    { 1, { 0 }, 0xC, PlayerFootCASAnimCB },
    { 1, { 0 }, 0xD, PlayerFootCASAnimCB },
    { 1, { 0 }, 0xE, PlayerFootCASAnimCB },
    { 1, { 0 }, 0xF, PlayerFootCASAnimCB },
    { 0 },
};
CASEvent iCallbackPul4[4] = {
    { 1, { 0 }, 1, PlayerEdgeGrabCASAnimCB },
    { 1, { 0 }, 2, PlayerEdgeGrabCASAnimCB },
    { 1, { 0 }, 9, PlayerEdgeGrabCASAnimCB },
    { 0 },
};
CASEvent iCallbackPul8[3] = {
    { 1, { 0 }, 1, PlayerEdgeGrabCASAnimCB },
    { 1, { 0 }, 2, PlayerEdgeGrabCASAnimCB },
    { 0 },
};
CASEvent iCallbackClimbA[5] = {
    { 1, { 0 }, 1, PlayerEdgeGrabCASAnimCB },
    { 1, { 0 }, 0xA, PlayerEdgeGrabCASAnimCB },
    { 1, { 0 }, 0x15, PlayerEdgeGrabCASAnimCB },
    { 1, { 0 }, 0x1B, PlayerEdgeGrabCASAnimCB },
    { 0 },
};
CASEvent iCallbackShimL[3] = {
    { 1, { 0 }, 1, PlayerEdgeGrabCASAnimCB },
    { 1, { 0 }, 8, PlayerEdgeGrabCASAnimCB },
    { 0 },
};
CASEvent iCallbackShimR[3] = {
    { 1, { 0 }, 1, PlayerEdgeGrabCASAnimCB },
    { 1, { 0 }, 8, PlayerEdgeGrabCASAnimCB },
    { 0 },
};
CASEvent iCallbackIdle13[2] = {
    { 1, { 0 }, 1, PlayerEdgeGrabCASAnimCB },
    { 0 },
};
CASEvent iCallbackSTLOB[2] = {
    { 1, { 0 }, 0xF, PlayerGrenadeCASAnimCB },
    { 0 },
};
CASEvent iCallbackWKLOB[2] = {
    { 1, { 0 }, 0xD, PlayerGrenadeCASAnimCB },
    { 0 },
};
CASEvent iCallbackRNLOB[2] = {
    { 1, { 0 }, 0xD, PlayerGrenadeCASAnimCB },
    { 0 },
};
CASEvent iCallbackKNLOB[2] = {
    { 1, { 0 }, 0x1A, PlayerGrenadeCASAnimCB },
    { 0 },
};
CASEvent iCallbackCWLOB[2] = {
    { 1, { 0 }, 0xF, PlayerGrenadeCASAnimCB },
    { 0 },
};
CASEvent iCallbackWK[3] = {
    { 1, { 0 }, 0xB, PlayerLeftFootCASAnimCB },
    { 1, { 0 }, 0x17, PlayerRightFootCASAnimCB },
    { 0 },
};
CASEvent iCallbackCW[3] = {
    { 1, { 0 }, 3, PlayerLeftFootCASAnimCB },
    { 1, { 0 }, 0xD, PlayerRightFootCASAnimCB },
    { 0 },
};
CASEvent iCallbackRN[3] = {
    { 1, { 0 }, 7, PlayerLeftFootCASAnimCB },
    { 1, { 0 }, 0xE, PlayerRightFootCASAnimCB },
    { 0 },
};
CASEvent iCallbackLAND[2] = {
    { 1, { 0 }, 1, PlayerLandCASAnimCB },
    { 0 },
};
CASEvent iCallbackKIKDR[2] = {
    { 1, { 0 }, 0x19, PlayerOpenDoorCASAnimCB },
    { 0 },
};
CASEvent iCallbackDeathCamGunshot[2] = {
    { 1, { 0 }, 1, GameCamDeathViewCASAnimCB },
    { 0 },
};
CASEvent iCallbackReloadSnd_STRLD1B[3] = {
    { 1, { 0 }, 6, WeaponPlayReloadSndCASAnimCB },
    { 1, { 0 }, 0x13, WeaponPlayReloadSndCASAnimCB },
    { 0 },
};
CASEvent iCallbackReloadSnd_RN1RLD[3] = {
    { 1, { 0 }, 5, WeaponPlayReloadSndCASAnimCB },
    { 1, { 0 }, 9, WeaponPlayReloadSndCASAnimCB },
    { 0 },
};
CASEvent iCallbackReloadSnd_ST2RLD_RN2RLD_KN2RLD[3] = {
    { 1, { 0 }, 4, WeaponPlayReloadSndCASAnimCB },
    { 1, { 0 }, 0xB, WeaponPlayReloadSndCASAnimCB },
    { 0 },
};
CASEvent iCallbackReloadSnd_WK1RLD_WK2RLD[3] = {
    { 1, { 0 }, 6, WeaponPlayReloadSndCASAnimCB },
    { 1, { 0 }, 0x12, WeaponPlayReloadSndCASAnimCB },
    { 0 },
};
CASEvent iCallbackReloadSnd_CW2RLD[3] = {
    { 1, { 0 }, 6, WeaponPlayReloadSndCASAnimCB },
    { 1, { 0 }, 0xF, WeaponPlayReloadSndCASAnimCB },
    { 0 },
};
CASEvent iCallbackSurrender[2] = {
    { 1, { 0 }, 0x32, SoundPlayXACASAnimCB },
    { 0 },
};
CASSequence seq_auto_target[13] = {
    { 1, 0x18, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0, TargetAcquireCAS, 0 },
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 0, 0, 0, TargetAcquireNoneCAS, 0 },
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2A, TargetAcquireCAS, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2A, TargetAcquireCAS, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2A, TargetAcquireCAS, 0 },
    { 5, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireNoneCAS, 0 },
    { 6, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2A, TargetAcquireCAS, 0 },
    { 7, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2A, TargetAcquireCAS, 0 },
    { 8, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2A, TargetAcquireCAS, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2A, TargetAcquireCAS, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2A, TargetAcquireCAS, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2A, TargetAcquireCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_target_cycle[13] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireNoneCAS, 0 },
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireCAS, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireCAS, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireCAS, 0 },
    { 5, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireNoneCAS, 0 },
    { 6, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireCAS, 0 },
    { 7, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireCAS, 0 },
    { 8, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireCAS, 0 },
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireNoneCAS, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireCAS, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireCAS, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAcquireCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_stand[17] = {
    { 1, 1, 2, 6, { 0x71, 0x70, 0xFF }, { -1, -1, 0 }, 3, 0, 0, 0, NULL, 0 },
    { 1, 0x18, 0, 4, { 0xFF, 0x70, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 1, 0x1D, 0, 0, { 0xFF, 0xFF, 0x9C }, { 0, 0, -1 }, 1, 0, 0, 0, NULL, 0 },
    { 2, 8, 2, 0x24, { 0x72, 0x70, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 2, 1, 2, 0x24, { 0x71, 0x70, 0xFF }, { -1, -1, 0 }, 3, 0, 0, 0, NULL, 0 },
    { 3, 8, 2, 0x24, { 0x73, 0x70, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 3, 1, 2, 0x24, { 0x2E, 0x70, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 4, 1, 2, 0x24, { 0x71, 0x70, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 5, 0x1D, 0, 0, { 0xFF, 0xFF, 0x9B }, { 0, 0, -1 }, 1, 0, 0, 0, NULL, 0 },
    { 5, 1, 2, 0x24, { 0x2F, 0x35, 0xFF }, { -1, -1, 0 }, 3, 0, 0, 0, NULL, 0 },
    { 5, 0x18, 0, 4, { 0xFF, 0x35, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 6, 8, 2, 0x24, { 0x36, 0x35, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 6, 1, 2, 0x24, { 0x30, 0x35, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 7, 8, 2, 0x24, { 0x37, 0x35, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 7, 1, 2, 0x24, { 0x31, 0x35, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 8, 1, 2, 0x24, { 0x2F, 0x35, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_walk[17] = {
    { 1, 0x1D, 0, 0, { 0xFF, 0xFF, 0x9D }, { 0, 0, -1 }, 1, 0, 0, 0, NULL, 0 },
    { 2, 0x1E, 0, 0, { 0xFF, 0xFF, 0x9C }, { 0, 0, -1 }, 1, 0, 0, 0, NULL, 0 },
    { 1, 0, 2, 0, { 0x8B, 0x8A, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 2, 9, 0, 0, { 0x8C, 0x8A, 0xFF }, { 0, 0, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 2, 8, 2, 0, { 0x8C, 0x8A, 0xFF }, { -1, -1, 0 }, 3, 0, 0, 0, NULL, 0 },
    { 2, 0, 2, 0, { 0x8B, 0x8A, 0xFF }, { -1, -1, 0 }, 4, 0, 0, 0, NULL, 0 },
    { 3, 9, 0, 0, { 0x8F, 0x8A, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 3, 8, 2, 0, { 0x8F, 0x8A, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 3, 0, 2, 0, { 0x8E, 0x8A, 0xFF }, { -1, -1, 0 }, 3, 0, 0, 0, NULL, 0 },
    { 4, 0, 2, 0, { 0x8B, 0x8A, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 5, 0, 2, 4, { 2, 1, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 6, 8, 2, 4, { 4, 1, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 6, 0, 2, 4, { 3, 1, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 7, 8, 2, 4, { 6, 1, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 7, 0, 2, 4, { 5, 1, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 8, 0, 2, 4, { 2, 1, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_run[17] = {
    { 1, 0x1D, 0, 0, { 0xFF, 0xFF, 0x9D }, { 0, 0, -1 }, 1, 0, 0, 0, NULL, 0 },
    { 2, 0x1E, 0, 0, { 0xFF, 0xFF, 0x9C }, { 0, 0, -1 }, 1, 0, 0, 0, NULL, 0 },
    { 1, 0, 2, 0, { 0x5A, 0x59, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 2, 9, 0, 0, { 0x5B, 0x59, 0xFF }, { 0, 0, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 2, 8, 2, 0, { 0x5B, 0x59, 0xFF }, { -1, -1, 0 }, 3, 0, 0, 0, NULL, 0 },
    { 2, 0, 2, 0, { 0x5A, 0x59, 0xFF }, { -1, -1, 0 }, 4, 0, 0, 0, NULL, 0 },
    { 3, 9, 0, 0, { 0x5E, 0x59, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 3, 8, 2, 0, { 0x5E, 0x59, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 3, 0, 2, 0, { 0x5D, 0x59, 0xFF }, { -1, -1, 0 }, 3, 0, 0, 0, NULL, 0 },
    { 4, 0, 2, 0, { 0x5A, 0x59, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 5, 0, 2, 4, { 2, 1, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 6, 8, 2, 4, { 4, 1, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 6, 0, 2, 4, { 3, 1, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 7, 8, 2, 4, { 6, 1, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 7, 0, 2, 4, { 5, 1, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 8, 0, 2, 4, { 2, 1, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_turn_left[13] = {
    { 1, 1, 2, 2, { 0x71, 0x88, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 2, 1, 2, 2, { 0x71, 0x88, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 2, 8, 2, 2, { 0x72, 0x88, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 3, 1, 2, 2, { 0x2E, 0x88, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 3, 8, 2, 2, { 0x73, 0x88, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 4, 1, 2, 2, { 0x71, 0x88, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 5, 1, 2, 2, { 0x2F, 0x4E, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 6, 1, 2, 2, { 0x30, 0x4E, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 6, 8, 2, 2, { 0x36, 0x4E, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 7, 1, 2, 2, { 0x31, 0x4E, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 7, 8, 2, 2, { 0x37, 0x4E, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 8, 1, 2, 2, { 0x2F, 0x4E, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_turn_right[13] = {
    { 1, 1, 2, 2, { 0x71, 0x89, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 2, 1, 2, 2, { 0x71, 0x89, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 2, 8, 2, 2, { 0x72, 0x89, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 3, 1, 2, 2, { 0x2E, 0x89, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 3, 8, 2, 2, { 0x73, 0x89, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 4, 1, 2, 2, { 0x71, 0x89, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 5, 1, 2, 2, { 0x2F, 0x4F, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 6, 1, 2, 2, { 0x30, 0x4F, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 6, 8, 2, 2, { 0x36, 0x4F, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 7, 1, 2, 2, { 0x31, 0x4F, 0xFF }, { -1, -1, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 7, 8, 2, 2, { 0x37, 0x4F, 0xFF }, { -1, -1, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 8, 1, 2, 2, { 0x2F, 0x4F, 0xFF }, { -1, -1, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_kneel[5] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, NULL, 0 },
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 6, 0, NULL, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 7, 0, NULL, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 8, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_stkn[5] = {
    { 5, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 0, 0, 0, MovementGobjCrouchCAS, 0 },
    { 6, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 0, 0, 0, MovementGobjCrouchCAS, 0 },
    { 7, 0, 0, 0, { 0xFF, 0xFF, 0x7B }, { 0, 0, 0 }, 0xFF, 0, 0, 0, MovementGobjCrouchCAS, 0 },
    { 8, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 0, 0, 0, MovementGobjCrouchCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_kneel_rel[16] = {
    { 1, 0, 2, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 1, 1, 1, 0, NULL, 0 },
    { 2, 0, 2, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 1, 1, 2, 0, NULL, 0 },
    { 3, 0, 2, 0, { 0xFF, 0xFF, 0x4C }, { 0, 0, 0 }, 1, 1, 3, 0, NULL, 0 },
    { 4, 0, 2, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 1, 1, 4, 0, NULL, 0 },
    { 6, 0xB, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0xB, NULL, 0 },
    { 7, 0xB, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0xB, NULL, 0 },
    { 8, 0xB, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0xB, NULL, 0 },
    { 5, 1, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 1, 1, 0, NULL, 0 },
    { 6, 1, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 1, 2, 0, NULL, 0 },
    { 7, 1, 0, 0, { 0xFF, 0xFF, 0x4C }, { 0, 0, 0 }, 2, 1, 3, 0, NULL, 0 },
    { 8, 1, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 1, 4, 0, NULL, 0 },
    { 5, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 3, 1, 1, 0, NULL, 0 },
    { 8, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 3, 1, 4, 0, NULL, 0 },
    { 6, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 3, 1, 2, 0, NULL, 0 },
    { 7, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 3, 1, 3, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_cwkn_transition[5] = {
    { 5, 0, 2, 0, { 0xFF, 0xFF, 0x11 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 6, 0, 2, 0, { 0xFF, 0xFF, 0x11 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 7, 0, 2, 0, { 0xFF, 0xFF, 0x11 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 8, 0, 2, 0, { 0xFF, 0xFF, 0x11 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_kncw_transition[5] = {
    { 5, 0, 2, 0, { 0xFF, 0xFF, 0x3B }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 6, 0, 2, 0, { 0xFF, 0xFF, 0x3C }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 7, 0, 2, 0, { 0xFF, 0xFF, 0x3D }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 8, 0, 2, 0, { 0xFF, 0xFF, 0x3B }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_strn_transition[5] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0x80 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0x80 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0x81 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0x80 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_rnst_transition[5] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0x6C }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0x6C }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0x6D }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0x6C }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_death_gunshot[27] = {
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0xF, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0xF, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0xF, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0xF, CollisionGobjReleaseModeGrabCAS, 0 },
    { 1, 1, 0, 0, { 0xFF, 0xFF, 0x1D }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x1D }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x1D }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x1D }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 1, 2, 0, 0, { 0xFF, 0xFF, 0x1B }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 2, 0, 0, { 0xFF, 0xFF, 0x1B }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 2, 0, 0, { 0xFF, 0xFF, 0x1B }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 2, 0, 0, { 0xFF, 0xFF, 0x1B }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 1, 3, 0, 0, { 0xFF, 0xFF, 0x1B }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 3, 0, 0, { 0xFF, 0xFF, 0x1B }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 3, 0, 0, { 0xFF, 0xFF, 0x1B }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 3, 0, 0, { 0xFF, 0xFF, 0x1B }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 5, 1, 0, 0, { 0xFF, 0xFF, 0x1A }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 6, 1, 0, 0, { 0xFF, 0xFF, 0x1A }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 7, 1, 0, 0, { 0xFF, 0xFF, 0x1A }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 8, 1, 0, 0, { 0xFF, 0xFF, 0x1A }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 5, 3, 0, 0, { 0xFF, 0xFF, 0x1C }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 8, 3, 0, 0, { 0xFF, 0xFF, 0x1C }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 6, 3, 0, 0, { 0xFF, 0xFF, 0x1C }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 7, 3, 0, 0, { 0xFF, 0xFF, 0x1C }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 0x36, 0, 0, 0, { 0xFF, 0xFF, 0x1A }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 0, 0, 0, 0, { 0xFF, 0xFF, 0x1D }, { 0, 0, 0 }, 2, 6, 0x31, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_death_riddled[26] = {
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x13, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x13, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x13, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x13, CollisionGobjReleaseModeGrabCAS, 0 },
    { 1, 1, 0, 0, { 0xFF, 0xFF, 0x21 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x21 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x21 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x21 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 1, 2, 0, 0, { 0xFF, 0xFF, 0x1F }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 2, 0, 0, { 0xFF, 0xFF, 0x1F }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 2, 0, 0, { 0xFF, 0xFF, 0x1F }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 2, 0, 0, { 0xFF, 0xFF, 0x1F }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 1, 3, 0, 0, { 0xFF, 0xFF, 0x1F }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 3, 0, 0, { 0xFF, 0xFF, 0x1F }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 3, 0, 0, { 0xFF, 0xFF, 0x1F }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 3, 0, 0, { 0xFF, 0xFF, 0x1F }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 5, 1, 0, 0, { 0xFF, 0xFF, 0x1E }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 6, 1, 0, 0, { 0xFF, 0xFF, 0x1E }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 7, 1, 0, 0, { 0xFF, 0xFF, 0x1E }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 8, 1, 0, 0, { 0xFF, 0xFF, 0x1E }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 5, 3, 0, 0, { 0xFF, 0xFF, 0x20 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 8, 3, 0, 0, { 0xFF, 0xFF, 0x20 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 6, 3, 0, 0, { 0xFF, 0xFF, 0x20 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 7, 3, 0, 0, { 0xFF, 0xFF, 0x20 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 0, 0, 0, 0, { 0xFF, 0xFF, 0x21 }, { 0, 0, 0 }, 2, 6, 0x31, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_death_explosion[26] = {
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x11, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x11, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x11, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x11, CollisionGobjReleaseModeGrabCAS, 0 },
    { 1, 1, 0, 0, { 0xFF, 0xFF, 0x15 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x15 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x15 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x15 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 1, 2, 0, 0, { 0xFF, 0xFF, 0x13 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 2, 0, 0, { 0xFF, 0xFF, 0x13 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 2, 0, 0, { 0xFF, 0xFF, 0x13 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 2, 0, 0, { 0xFF, 0xFF, 0x13 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 1, 3, 0, 0, { 0xFF, 0xFF, 0x13 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 3, 0, 0, { 0xFF, 0xFF, 0x13 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 3, 0, 0, { 0xFF, 0xFF, 0x13 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 3, 0, 0, { 0xFF, 0xFF, 0x13 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 5, 1, 0, 0, { 0xFF, 0xFF, 0x12 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 6, 1, 0, 0, { 0xFF, 0xFF, 0x12 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 7, 1, 0, 0, { 0xFF, 0xFF, 0x12 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 8, 1, 0, 0, { 0xFF, 0xFF, 0x12 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 5, 3, 0, 0, { 0xFF, 0xFF, 0x14 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 8, 3, 0, 0, { 0xFF, 0xFF, 0x14 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 6, 3, 0, 0, { 0xFF, 0xFF, 0x14 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 7, 3, 0, 0, { 0xFF, 0xFF, 0x14 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 0, 0, 0, 0, { 0xFF, 0xFF, 0x15 }, { 0, 0, 0 }, 2, 6, 0x31, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_death_gas[26] = {
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x13, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x13, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x13, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0x13, CollisionGobjReleaseModeGrabCAS, 0 },
    { 1, 1, 0, 0, { 0xFF, 0xFF, 0x19 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x19 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x19 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x19 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 1, 2, 0, 0, { 0xFF, 0xFF, 0x17 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 2, 0, 0, { 0xFF, 0xFF, 0x17 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 2, 0, 0, { 0xFF, 0xFF, 0x17 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 2, 0, 0, { 0xFF, 0xFF, 0x17 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 1, 3, 0, 0, { 0xFF, 0xFF, 0x17 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 2, 3, 0, 0, { 0xFF, 0xFF, 0x17 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 3, 3, 0, 0, { 0xFF, 0xFF, 0x17 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 4, 3, 0, 0, { 0xFF, 0xFF, 0x17 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 5, 1, 0, 0, { 0xFF, 0xFF, 0x16 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 6, 1, 0, 0, { 0xFF, 0xFF, 0x16 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 7, 1, 0, 0, { 0xFF, 0xFF, 0x16 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 8, 1, 0, 0, { 0xFF, 0xFF, 0x16 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 5, 3, 0, 0, { 0xFF, 0xFF, 0x18 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 8, 3, 0, 0, { 0xFF, 0xFF, 0x18 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 6, 3, 0, 0, { 0xFF, 0xFF, 0x18 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 7, 3, 0, 0, { 0xFF, 0xFF, 0x18 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 0, 0, 0, 0, { 0xFF, 0xFF, 0x19 }, { 0, 0, 0 }, 2, 6, 0x31, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_death_fall[2] = {
    { 0, 0, 0, 0, { 0xFF, 0xFF, 0x26 }, { 0, 0, 0 }, 0xFF, 6, 0x31, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_death_fire[2] = {
    { 0, 0, 0, 0, { 0xFF, 0xFF, 0x22 }, { 0, 0, 0 }, 0xFF, 6, 0x31, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_death_land[2] = {
    { 0, 0, 0, 0, { 0xFF, 0xFF, 0x27 }, { 0, 0, 0 }, 0xFF, 6, 0x31, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_death_headshot[3] = {
    { 0, 0x14, 0, 0, { 0xFF, 0xFF, 0x24 }, { 0, 0, 0 }, 1, 6, 0x31, 0, NULL, 0 },
    { 0, 0, 0, 0, { 0xFF, 0xFF, 0x25 }, { 0, 0, 0 }, 2, 6, 0x31, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_death_electrocute[30] = {
    { 1, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x31, 0, NULL, 0 },
    { 2, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x32, 0, NULL, 0 },
    { 3, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x33, 0, NULL, 0 },
    { 4, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x34, 0, NULL, 0 },
    { 0x1D, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x31, 0, NULL, 0 },
    { 0x1E, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x32, 0, NULL, 0 },
    { 0x1F, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x33, 0, NULL, 0 },
    { 0x20, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x34, 0, NULL, 0 },
    { 0x21, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x31, 0, NULL, 0 },
    { 0x22, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x32, 0, NULL, 0 },
    { 0x23, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x33, 0, NULL, 0 },
    { 0x24, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x34, 0, NULL, 0 },
    { 0x29, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x31, 0, NULL, 0 },
    { 0x2A, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x32, 0, NULL, 0 },
    { 0x2B, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x33, 0, NULL, 0 },
    { 0x2C, 0, 0, 0, { 0x2D, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x34, 0, NULL, 0 },
    { 5, 0, 0, 0, { 0x30, 0x35, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x31, 0, NULL, 0 },
    { 6, 0, 0, 0, { 0x30, 0x35, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x32, 0, NULL, 0 },
    { 7, 0, 0, 0, { 0x30, 0x35, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x33, 0, NULL, 0 },
    { 8, 0, 0, 0, { 0x30, 0x35, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x34, 0, NULL, 0 },
    { 0x31, 0x14, 0, 0, { 0xFF, 0xFF, 0x24 }, { 0, 0, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 0x32, 0x14, 0, 0, { 0xFF, 0xFF, 0x24 }, { 0, 0, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 0x33, 0x14, 0, 0, { 0xFF, 0xFF, 0x24 }, { 0, 0, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 0x34, 0x14, 0, 0, { 0xFF, 0xFF, 0x24 }, { 0, 0, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 0x31, 0, 0, 0, { 0xFF, 0xFF, 0x25 }, { 0, 0, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 0x32, 0, 0, 0, { 0xFF, 0xFF, 0x25 }, { 0, 0, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 0x33, 0, 0, 0, { 0xFF, 0xFF, 0x25 }, { 0, 0, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 0x34, 0, 0, 0, { 0xFF, 0xFF, 0x25 }, { 0, 0, 0 }, 2, 0, 0, 0, NULL, 0 },
    { 0x36, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 6, 0x31, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_death_resurrect[9] = {
    { 0x31, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 5, 0, NULL, 0 },
    { 0x31, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 1, 0, NULL, 0 },
    { 0x32, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 6, 0, NULL, 0 },
    { 0x32, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 2, 0, NULL, 0 },
    { 0x33, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 7, 0, NULL, 0 },
    { 0x33, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 3, 0, NULL, 0 },
    { 0x34, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 8, 0, NULL, 0 },
    { 0x34, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 4, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_shoot[12] = {
    { 2, 1, 0, 0, { 0x72, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0x73, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 2, 2, 0, 0, { 0x8C, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 2, 0, 0, { 0x8F, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 2, 3, 0, 0, { 0x5B, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 3, 0, 0, { 0x5E, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 4, 1, 0, 0, { 0x7C, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 4, 2, 0, 0, { 0x98, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 4, 3, 0, 0, { 0x66, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 8, 1, 0, 0, { 0x41, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 8, 3, 0, 0, { 0xD, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_pul4[17] = {
    { 1, 1, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 1, 2, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 2, 2, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 3, 2, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 4, 2, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 1, 3, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 2, 3, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 3, 3, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 4, 3, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 1, 1, 0x20, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 1, 2, 0x20, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 1, 3, 0x20, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0x53 }, { 0, 0, 0 }, 0xFF, 1, 4, 0x20, CollisionGobjReleaseModeGrabCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_pul8[9] = {
    { 1, 1, 0, 0, { 0xFF, 0xFF, 0x54 }, { 0, 0, 0 }, 0xFF, 0, 0, 0x19, NULL, 0 },
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x54 }, { 0, 0, 0 }, 0xFF, 0, 0, 0x19, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x54 }, { 0, 0, 0 }, 0xFF, 0, 0, 0x19, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x54 }, { 0, 0, 0 }, 0xFF, 0, 0, 0x19, NULL, 0 },
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0x54 }, { 0, 0, 0 }, 0xFF, 0, 0, 0x19, NULL, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0x54 }, { 0, 0, 0 }, 0xFF, 8, 0x1A, 0x19, NULL, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0x54 }, { 0, 0, 0 }, 0xFF, 8, 0x1B, 0x19, NULL, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0x54 }, { 0, 0, 0 }, 0xFF, 8, 0x1C, 0x19, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_climb_down[7] = {
    { 6, 0, 0, 0, { 0xFF, 0xFF, 0 }, { 0, 0, 0 }, 0xFF, 5, 0x12, 0, PlayerClimbDownCAS, 0 },
    { 7, 0, 0, 0, { 0xFF, 0xFF, 0 }, { 0, 0, 0 }, 0xFF, 5, 0x13, 0, PlayerClimbDownCAS, 0 },
    { 8, 0, 0, 0, { 0xFF, 0xFF, 0 }, { 0, 0, 0 }, 0xFF, 5, 0x14, 0, PlayerClimbDownCAS, 0 },
    { 0x16, 1, 0, 0, { 0xFF, 0xFF, 0 }, { 0, 0, 0 }, 0xFF, 5, 0x12, 0, PlayerClimbDownCAS, 0 },
    { 0x17, 1, 0, 0, { 0xFF, 0xFF, 0 }, { 0, 0, 0 }, 0xFF, 5, 0x13, 0, PlayerClimbDownCAS, 0 },
    { 0x18, 1, 0, 0, { 0xFF, 0xFF, 0 }, { 0, 0, 0 }, 0xFF, 5, 0x14, 0, PlayerClimbDownCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_crouch_climb_down[7] = {
    { 6, 0, 0, 0, { 0xFF, 0xFF, 0x11 }, { 0, 0, -3 }, 0xFF, 5, 0x12, 0x5D, NULL, 0 },
    { 7, 0, 0, 0, { 0xFF, 0xFF, 0x11 }, { 0, 0, -3 }, 0xFF, 5, 0x13, 0x5D, NULL, 0 },
    { 8, 0, 0, 0, { 0xFF, 0xFF, 0x11 }, { 0, 0, -3 }, 0xFF, 5, 0x14, 0x5D, NULL, 0 },
    { 0x12, 0, 0, 0, { 0xFF, 0xFF, 0 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, PlayerClimbDownCAS, 0 },
    { 0x13, 0, 0, 0, { 0xFF, 0xFF, 0 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, PlayerClimbDownCAS, 0 },
    { 0x14, 0, 0, 0, { 0xFF, 0xFF, 0 }, { 0, 0, 0 }, 0xFF, 0, 0, 0, PlayerClimbDownCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_jump[5] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0x33 }, { 0, 0, 0 }, 0xFF, 4, 0xD, 0, NULL, 0 },
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0x33 }, { 0, 0, 0 }, 0xFF, 4, 0xE, 0, NULL, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0x33 }, { 0, 0, 0 }, 0xFF, 4, 0xF, 0, NULL, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0x33 }, { 0, 0, 0 }, 0xFF, 4, 0x10, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_pickup[30] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 5, 0x11, 0x24, NULL, 0 },
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 5, 0x12, 0x24, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x7B }, { 0, 0, 0 }, 0xFF, 5, 0x13, 0x24, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 5, 0x14, 0x24, NULL, 0 },
    { 1, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x24, NULL, 0 },
    { 2, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x24, NULL, 0 },
    { 3, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x24, NULL, 0 },
    { 4, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x24, NULL, 0 },
    { 1, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x24, NULL, 0 },
    { 2, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x24, NULL, 0 },
    { 3, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x24, NULL, 0 },
    { 4, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x24, NULL, 0 },
    { 5, 1, 0, 0, { 0x42, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0x24, PlayerUseCAS, 0 },
    { 6, 1, 0, 0, { 0x43, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 0xA, 0x24, PlayerUseCAS, 0 },
    { 7, 1, 0, 0, { 0x44, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 0xB, 0x24, PlayerUseCAS, 0 },
    { 8, 1, 0, 0, { 0x42, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 0xC, 0x24, PlayerUseCAS, 0 },
    { 0x11, 0xB, 0, 0, { 0x23, 0xFF, 0xFF }, { -1, 0, 0 }, 1, 0, 0, 0, NULL, 0 },
    { 0x11, 1, 0, 0, { 0x42, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 3, 9, 0x24, PlayerUseCAS, 0 },
    { 0x12, 1, 0, 0, { 0x43, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 3, 0xA, 0x24, PlayerUseCAS, 0 },
    { 0x13, 1, 0, 0, { 0x44, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 3, 0xB, 0x24, PlayerUseCAS, 0 },
    { 0x14, 1, 0, 0, { 0x42, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 3, 0xC, 0x24, PlayerUseCAS, 0 },
    { 9, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0x23, NULL, 0 },
    { 0xA, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0x23, NULL, 0 },
    { 0xB, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0x23, NULL, 0 },
    { 0xC, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0x23, NULL, 0 },
    { 9, 0, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 0, 0, 0x23, NULL, 0 },
    { 0xA, 1, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 0, 0, 0x23, NULL, 0 },
    { 0xB, 1, 0, 0, { 0xFF, 0xFF, 0x4C }, { 0, 0, 0 }, 2, 0, 0, 0x23, NULL, 0 },
    { 0xC, 1, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 0, 0, 0x23, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_kneel_switch[21] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 5, 0x11, 0x3F, NULL, 0 },
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 5, 0x12, 0x3F, NULL, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0x7B }, { 0, 0, 0 }, 0xFF, 5, 0x13, 0x3F, NULL, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 5, 0x14, 0x3F, NULL, 0 },
    { 5, 0, 0, 0, { 0x42, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0x3F, PlayerUseCAS, 0 },
    { 6, 0, 0, 0, { 0x43, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 0xA, 0x3F, PlayerUseCAS, 0 },
    { 7, 0, 0, 0, { 0x44, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 0xB, 0x3F, PlayerUseCAS, 0 },
    { 8, 0, 0, 0, { 0x42, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 0xC, 0x3F, PlayerUseCAS, 0 },
    { 0x11, 0, 0, 0, { 0x42, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0x3F, PlayerUseCAS, 0 },
    { 0x12, 0, 0, 0, { 0x43, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 0xA, 0x3F, PlayerUseCAS, 0 },
    { 0x13, 0, 0, 0, { 0x44, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 0xB, 0x3F, PlayerUseCAS, 0 },
    { 0x14, 0, 0, 0, { 0x42, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 0xC, 0x3F, PlayerUseCAS, 0 },
    { 9, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0x23, NULL, 0 },
    { 0xA, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0x23, NULL, 0 },
    { 0xB, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0x23, NULL, 0 },
    { 0xC, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 0, 0, 0x23, NULL, 0 },
    { 9, 0, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 0, 0, 0x23, NULL, 0 },
    { 0xA, 0, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 0, 0, 0x23, NULL, 0 },
    { 0xB, 0, 0, 0, { 0xFF, 0xFF, 0x4C }, { 0, 0, 0 }, 2, 0, 0, 0x23, NULL, 0 },
    { 0xC, 0, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 0, 0, 0x23, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_switch[17] = {
    { 1, 1, 0, 0, { 0x86, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 5, 0x11, 0x2F, NULL, 0 },
    { 2, 1, 0, 0, { 0x86, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 5, 0x12, 0x2F, NULL, 0 },
    { 3, 1, 0, 0, { 0x87, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 5, 0x13, 0x2F, NULL, 0 },
    { 4, 1, 0, 0, { 0x86, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 5, 0x14, 0x2F, NULL, 0 },
    { 1, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2F, NULL, 0 },
    { 2, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2F, NULL, 0 },
    { 3, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2F, NULL, 0 },
    { 4, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2F, NULL, 0 },
    { 1, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2F, NULL, 0 },
    { 2, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2F, NULL, 0 },
    { 3, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2F, NULL, 0 },
    { 4, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x2F, NULL, 0 },
    { 0x11, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerUseCAS, 0 },
    { 0x12, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, PlayerUseCAS, 0 },
    { 0x13, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, PlayerUseCAS, 0 },
    { 0x14, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, PlayerUseCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_open_door_fwd[5] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0x34 }, { 0, 0, 0 }, 0xFF, 5, 0x11, 0x31, NULL, 0 },
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0x34 }, { 0, 0, 0 }, 0xFF, 5, 0x12, 0x31, NULL, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0x34 }, { 0, 0, 0 }, 0xFF, 5, 0x13, 0x31, NULL, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0x34 }, { 0, 0, 0 }, 0xFF, 5, 0x14, 0x31, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_open_door_rel[5] = {
    { 0x11, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerUseCAS, 0 },
    { 0x12, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, PlayerUseCAS, 0 },
    { 0x13, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, PlayerUseCAS, 0 },
    { 0x14, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, PlayerUseCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_jack[7] = {
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x51 }, { 0, 0, 0 }, 0xFF, 5, 0x12, 0x32, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x52 }, { 0, 0, 0 }, 0xFF, 5, 0x13, 0x32, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x51 }, { 0, 0, 0 }, 0xFF, 5, 0x14, 0x32, NULL, 0 },
    { 0x12, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, PlayerUseCAS, 0 },
    { 0x13, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, PlayerUseCAS, 0 },
    { 0x14, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, PlayerUseCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_pickup_table[17] = {
    { 1, 1, 0, 0, { 0xFF, 0xFF, 0x51 }, { 0, 0, 0 }, 0xFF, 5, 0x11, 0x40, NULL, 0 },
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x51 }, { 0, 0, 0 }, 0xFF, 5, 0x12, 0x40, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x52 }, { 0, 0, 0 }, 0xFF, 5, 0x13, 0x40, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x51 }, { 0, 0, 0 }, 0xFF, 5, 0x14, 0x40, NULL, 0 },
    { 1, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x40, NULL, 0 },
    { 2, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x40, NULL, 0 },
    { 3, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x40, NULL, 0 },
    { 4, 2, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x40, NULL, 0 },
    { 1, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x40, NULL, 0 },
    { 2, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x40, NULL, 0 },
    { 3, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x40, NULL, 0 },
    { 4, 3, 0, 0, { 0xFF, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0x40, NULL, 0 },
    { 0x11, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerUseCAS, 0 },
    { 0x12, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, PlayerUseCAS, 0 },
    { 0x13, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, PlayerUseCAS, 0 },
    { 0x14, 1, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, PlayerUseCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_change_weapon[31] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerChangeWpnCAS, 0 },
    { 2, 1, 0, 0, { 0x7D, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerChangeWpnCAS, 0 },
    { 3, 1, 0, 0, { 0x7E, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerChangeWpnCAS, 0 },
    { 4, 1, 0, 0, { 0x7D, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerChangeWpnCAS, 0 },
    { 2, 2, 0, 0, { 0x99, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerChangeWpnCAS, 0 },
    { 3, 2, 0, 0, { 0x9A, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerChangeWpnCAS, 0 },
    { 4, 2, 0, 0, { 0x99, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerChangeWpnCAS, 0 },
    { 2, 3, 0, 0, { 0x6A, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerChangeWpnCAS, 0 },
    { 3, 3, 0, 0, { 0x6B, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerChangeWpnCAS, 0 },
    { 4, 3, 0, 0, { 0x6A, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, PlayerChangeWpnCAS, 0 },
    { 5, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, PlayerChangeWpnCAS, 0 },
    { 6, 1, 0, 0, { 0x46, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, PlayerChangeWpnCAS, 0 },
    { 7, 1, 0, 0, { 0x47, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, PlayerChangeWpnCAS, 0 },
    { 8, 1, 0, 0, { 0x45, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, PlayerChangeWpnCAS, 0 },
    { 6, 2, 0, 0, { 0xF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, PlayerChangeWpnCAS, 0 },
    { 7, 2, 0, 0, { 0x10, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, PlayerChangeWpnCAS, 0 },
    { 8, 2, 0, 0, { 0xE, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, PlayerChangeWpnCAS, 0 },
    { 6, 3, 0, 0, { 0xF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, PlayerChangeWpnCAS, 0 },
    { 7, 3, 0, 0, { 0x10, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, PlayerChangeWpnCAS, 0 },
    { 8, 3, 0, 0, { 0xE, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, PlayerChangeWpnCAS, 0 },
    { 9, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0, PlayerChangeWpnCAS, 0 },
    { 0xA, 1, 0, 0, { 0x7D, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0, PlayerChangeWpnCAS, 0 },
    { 0xB, 1, 0, 0, { 0x7E, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0, PlayerChangeWpnCAS, 0 },
    { 0xC, 1, 0, 0, { 0x7D, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0, PlayerChangeWpnCAS, 0 },
    { 0xA, 2, 0, 0, { 0x99, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0, PlayerChangeWpnCAS, 0 },
    { 0xB, 2, 0, 0, { 0x9A, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0, PlayerChangeWpnCAS, 0 },
    { 0xC, 2, 0, 0, { 0x99, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0, PlayerChangeWpnCAS, 0 },
    { 0xA, 3, 0, 0, { 0x6A, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0, PlayerChangeWpnCAS, 0 },
    { 0xB, 3, 0, 0, { 0x6B, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0, PlayerChangeWpnCAS, 0 },
    { 0xC, 3, 0, 0, { 0x6A, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 3, 9, 0, PlayerChangeWpnCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_aim[10] = {
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAimCAS, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAimCAS, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAimCAS, 0 },
    { 6, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAimCAS, 0 },
    { 7, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAimCAS, 0 },
    { 8, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAimCAS, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAimCAS, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAimCAS, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, TargetAimCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_grab_ledge[17] = {
    { 0x21, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x19, 0, NULL, 0 },
    { 0x22, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1A, 0, NULL, 0 },
    { 0x23, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1B, 0, NULL, 0 },
    { 0x24, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1C, 0, NULL, 0 },
    { 0xD, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x19, 0, NULL, 0 },
    { 0xE, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1A, 0, NULL, 0 },
    { 0xF, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1B, 0, NULL, 0 },
    { 0x10, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1C, 0, NULL, 0 },
    { 0x11, 1, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x19, 0, NULL, 0 },
    { 0x12, 1, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1A, 0, NULL, 0 },
    { 0x13, 1, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1B, 0, NULL, 0 },
    { 0x14, 1, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1C, 0, NULL, 0 },
    { 0x2D, 1, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x19, 0, NULL, 0 },
    { 0x2E, 1, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1A, 0, NULL, 0 },
    { 0x2F, 1, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1B, 0, NULL, 0 },
    { 0x30, 1, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 8, 0x1C, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_hang[5] = {
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0x2C }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_shim_right[5] = {
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0x6E }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0x6E }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0x6E }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0x6E }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_shim_left[5] = {
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0x6F }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0x6F }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0x6F }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0x6F }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_release_ledge[9] = {
    { 0x11, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, NULL, 0 },
    { 0x12, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 0x13, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 0x14, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, CollisionGobjReleaseModeGrabCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_ledge_drop[5] = {
    { 0x19, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0xD, 0x2D, 0x33, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0xD, 0x2E, 0x33, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0xD, 0x2F, 0x33, CollisionGobjReleaseModeGrabCAS, 0 },
    { 0x1C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0xD, 0x30, 0x33, CollisionGobjReleaseModeGrabCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_roll[25] = {
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x82 }, { 0, 0, 0 }, 0xFF, 9, 0x1E, 0x2E, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x83 }, { 0, 0, 0 }, 0xFF, 9, 0x1F, 0x2E, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x82 }, { 0, 0, 0 }, 0xFF, 9, 0x20, 0x2E, NULL, 0 },
    { 2, 2, 0, 0, { 0xFF, 0xFF, 0x82 }, { 0, 0, 0 }, 0xFF, 9, 0x1E, 0x2E, NULL, 0 },
    { 3, 2, 0, 0, { 0xFF, 0xFF, 0x83 }, { 0, 0, 0 }, 0xFF, 9, 0x1F, 0x2E, NULL, 0 },
    { 4, 2, 0, 0, { 0xFF, 0xFF, 0x82 }, { 0, 0, 0 }, 0xFF, 9, 0x20, 0x2E, NULL, 0 },
    { 2, 3, 0, 0, { 0xFF, 0xFF, 0x67 }, { 0, 0, 0 }, 0xFF, 9, 0x1E, 0x2E, NULL, 0 },
    { 3, 3, 0, 0, { 0xFF, 0xFF, 0x69 }, { 0, 0, 0 }, 0xFF, 9, 0x1F, 0x2E, NULL, 0 },
    { 4, 3, 0, 0, { 0xFF, 0xFF, 0x67 }, { 0, 0, 0 }, 0xFF, 9, 0x20, 0x2E, NULL, 0 },
    { 6, 1, 0, 0, { 0xFF, 0xFF, 0x49 }, { 0, 0, 0 }, 0xFF, 9, 0x1E, 0x2E, NULL, 0 },
    { 7, 1, 0, 0, { 0xFF, 0xFF, 0x4A }, { 0, 0, 0 }, 0xFF, 9, 0x1F, 0x2E, NULL, 0 },
    { 8, 1, 0, 0, { 0xFF, 0xFF, 0x48 }, { 0, 0, 0 }, 0xFF, 9, 0x20, 0x2E, NULL, 0 },
    { 6, 2, 0, 0, { 0xFF, 0xFF, 0x49 }, { 0, 0, 0 }, 0xFF, 9, 0x1E, 0x2E, NULL, 0 },
    { 7, 2, 0, 0, { 0xFF, 0xFF, 0x4A }, { 0, 0, 0 }, 0xFF, 9, 0x1F, 0x2E, NULL, 0 },
    { 8, 2, 0, 0, { 0xFF, 0xFF, 0x48 }, { 0, 0, 0 }, 0xFF, 9, 0x20, 0x2E, NULL, 0 },
    { 6, 3, 0, 0, { 0xFF, 0xFF, 0x49 }, { 0, 0, 0 }, 0xFF, 9, 0x1E, 0x2E, NULL, 0 },
    { 7, 3, 0, 0, { 0xFF, 0xFF, 0x4A }, { 0, 0, 0 }, 0xFF, 9, 0x1F, 0x2E, NULL, 0 },
    { 8, 3, 0, 0, { 0xFF, 0xFF, 0x48 }, { 0, 0, 0 }, 0xFF, 9, 0x20, 0x2E, NULL, 0 },
    { 0x1E, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 6, 0, NPCActionDoneCAS, 0 },
    { 0x1F, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 7, 0, NPCActionDoneCAS, 0 },
    { 0x20, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 8, 0, NPCActionDoneCAS, 0 },
    { 0x1E, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 6, 0xB, NPCActionDoneCAS, 0 },
    { 0x1F, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 7, 0xB, NPCActionDoneCAS, 0 },
    { 0x20, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 8, 0xB, NPCActionDoneCAS, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_fall[41] = {
    { 1, 1, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x21, 0, NULL, 0 },
    { 2, 1, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x22, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0xFF, 0x96 }, { 0, 0, 0 }, 0xFF, 0xA, 0x23, 0, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x24, 0, NULL, 0 },
    { 1, 2, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x21, 0, NULL, 0 },
    { 2, 2, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x22, 0, NULL, 0 },
    { 3, 2, 0, 0, { 0xFF, 0xFF, 0x96 }, { 0, 0, 0 }, 0xFF, 0xA, 0x23, 0, NULL, 0 },
    { 4, 2, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x24, 0, NULL, 0 },
    { 1, 3, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x21, 0, NULL, 0 },
    { 2, 3, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x22, 0, NULL, 0 },
    { 3, 3, 0, 0, { 0xFF, 0xFF, 0x64 }, { 0, 0, 0 }, 0xFF, 0xA, 0x23, 0, NULL, 0 },
    { 4, 3, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x24, 0, NULL, 0 },
    { 5, 1, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x21, 0, NULL, 0 },
    { 6, 1, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x22, 0, NULL, 0 },
    { 7, 1, 0, 0, { 0xFF, 0xFF, 0x96 }, { 0, 0, 0 }, 0xFF, 0xA, 0x23, 0, NULL, 0 },
    { 8, 1, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x24, 0, NULL, 0 },
    { 5, 2, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x21, 0, NULL, 0 },
    { 6, 2, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x22, 0, NULL, 0 },
    { 7, 2, 0, 0, { 0xFF, 0xFF, 0x96 }, { 0, 0, 0 }, 0xFF, 0xA, 0x23, 0, NULL, 0 },
    { 8, 2, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x24, 0, NULL, 0 },
    { 5, 3, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x21, 0, NULL, 0 },
    { 6, 3, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x22, 0, NULL, 0 },
    { 7, 3, 0, 0, { 0xFF, 0xFF, 0x96 }, { 0, 0, 0 }, 0xFF, 0xA, 0x23, 0, NULL, 0 },
    { 8, 3, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x24, 0, NULL, 0 },
    { 0xD, 1, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x21, 0, NULL, 0 },
    { 0xE, 1, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x22, 0, NULL, 0 },
    { 0xF, 1, 0, 0, { 0xFF, 0xFF, 0x96 }, { 0, 0, 0 }, 0xFF, 0xA, 0x23, 0, NULL, 0 },
    { 0x10, 1, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x24, 0, NULL, 0 },
    { 0xD, 2, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x21, 0, NULL, 0 },
    { 0xE, 2, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x22, 0, NULL, 0 },
    { 0xF, 2, 0, 0, { 0xFF, 0xFF, 0x96 }, { 0, 0, 0 }, 0xFF, 0xA, 0x23, 0, NULL, 0 },
    { 0x10, 2, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x24, 0, NULL, 0 },
    { 0xD, 3, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0xA, 0x21, 0, NULL, 0 },
    { 0xE, 3, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x22, 0, NULL, 0 },
    { 0xF, 3, 0, 0, { 0xFF, 0xFF, 0x64 }, { 0, 0, 0 }, 0xFF, 0xA, 0x23, 0, NULL, 0 },
    { 0x10, 3, 0, 0, { 0xFF, 0xFF, 0x94 }, { 0, 0, 0 }, 0xFF, 0xA, 0x24, 0, NULL, 0 },
    { 0x2D, 0, 0, 0, { 0xFF, 0xFF, 0x2A }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x2E, 0, 0, 0, { 0xFF, 0xFF, 0x2A }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x2F, 0, 0, 0, { 0xFF, 0xFF, 0x2A }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 0x30, 0, 0, 0, { 0xFF, 0xFF, 0x2A }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_land[25] = {
    { 0x21, 1, 0, 0, { 0xFF, 0xFF, 0x95 }, { 0, 0, 0 }, 0xFF, 0xC, 0x29, 0x21, NULL, 0 },
    { 0x22, 1, 0, 0, { 0xFF, 0xFF, 0x95 }, { 0, 0, 0 }, 0xFF, 0xC, 0x2A, 0x21, NULL, 0 },
    { 0x23, 1, 0, 0, { 0xFF, 0xFF, 0x97 }, { 0, 0, 0 }, 0xFF, 0xC, 0x2B, 0x21, NULL, 0 },
    { 0x24, 1, 0, 0, { 0xFF, 0xFF, 0x95 }, { 0, 0, 0 }, 0xFF, 0xC, 0x2C, 0x21, NULL, 0 },
    { 0x21, 2, 0, 0, { 0xFF, 0xFF, 0x95 }, { 0, 0, 0 }, 0xFF, 0xC, 0x29, 0x21, NULL, 0 },
    { 0x22, 2, 0, 0, { 0xFF, 0xFF, 0x95 }, { 0, 0, 0 }, 0xFF, 0xC, 0x2A, 0x21, NULL, 0 },
    { 0x23, 2, 0, 0, { 0xFF, 0xFF, 0x97 }, { 0, 0, 0 }, 0xFF, 0xC, 0x2B, 0x21, NULL, 0 },
    { 0x24, 2, 0, 0, { 0xFF, 0xFF, 0x95 }, { 0, 0, 0 }, 0xFF, 0xC, 0x2C, 0x21, NULL, 0 },
    { 0x21, 3, 0, 0, { 0xFF, 0xFF, 0x63 }, { 0, 0, 0 }, 0xFF, 0xC, 0x29, 0x21, NULL, 0 },
    { 0x22, 3, 0, 0, { 0xFF, 0xFF, 0x63 }, { 0, 0, 0 }, 0xFF, 0xC, 0x2A, 0x21, NULL, 0 },
    { 0x23, 3, 0, 0, { 0xFF, 0xFF, 0x65 }, { 0, 0, 0 }, 0xFF, 0xC, 0x2B, 0x21, NULL, 0 },
    { 0x24, 3, 0, 0, { 0xFF, 0xFF, 0x63 }, { 0, 0, 0 }, 0xFF, 0xC, 0x2C, 0x21, NULL, 0 },
    { 0x2D, 0, 0, 0, { 0xFF, 0xFF, 0x2B }, { 0, 0, 0 }, 0xFF, 0xC, 0x29, 0x21, NULL, 0 },
    { 0x2E, 0, 0, 0, { 0xFF, 0xFF, 0x2B }, { 0, 0, 0 }, 0xFF, 0xC, 0x2A, 0x21, NULL, 0 },
    { 0x2F, 0, 0, 0, { 0xFF, 0xFF, 0x2B }, { 0, 0, 0 }, 0xFF, 0xC, 0x2B, 0x21, NULL, 0 },
    { 0x30, 0, 0, 0, { 0xFF, 0xFF, 0x2B }, { 0, 0, 0 }, 0xFF, 0xC, 0x2C, 0x21, NULL, 0 },
    { 0x29, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, NULL, 0 },
    { 0x2A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 0x2B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 0x2C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { 0x29, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, NULL, 0 },
    { 0x2A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 0x2B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 0x2C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_shallow_land[13] = {
    { 0x29, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, NULL, 0 },
    { 0x2A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 0x2B, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 0x2C, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { 0x21, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, NULL, 0 },
    { 0x22, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 0x23, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 0x24, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { 0x2D, 0, 0, 0, { 0xFF, 0xFF, 0x2B }, { 0, 0, 0 }, 0xFF, 1, 1, 0, NULL, 0 },
    { 0x2E, 0, 0, 0, { 0xFF, 0xFF, 0x2B }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 0x2F, 0, 0, 0, { 0xFF, 0xFF, 0x2B }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 0x30, 0, 0, 0, { 0xFF, 0xFF, 0x2B }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_use_rel[8] = {
    { 0xA, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 6, 0, NULL, 0 },
    { 0xB, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 7, 0, NULL, 0 },
    { 0xC, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 8, 0, NULL, 0 },
    { 9, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 1, 0, NULL, 0 },
    { 0xA, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 2, 0, NULL, 0 },
    { 0xB, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 3, 0, NULL, 0 },
    { 0xC, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 4, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_draw_none[7] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, NULL, 0 },
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, NULL, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, NULL, 0 },
    { 5, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, NULL, 0 },
    { 6, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, NULL, 0 },
    { 7, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 5, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_draw_grenade[25] = {
    { 1, 1, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 4, 0, NULL, 0 },
    { 1, 9, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 1, 4, 0, PlayerChangeSniperWpnCAS, 0 },
    { 1, 2, 0, 0, { 0x92, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { 1, 3, 0, 0, { 0x61, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { 2, 1, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 4, 0, NULL, 0 },
    { 2, 9, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 1, 4, 0, PlayerChangeSniperWpnCAS, 0 },
    { 2, 2, 0, 0, { 0x92, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { 2, 3, 0, 0, { 0x61, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 4, 0, NULL, 0 },
    { 3, 9, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 1, 4, 0, PlayerChangeSniperWpnCAS, 0 },
    { 3, 2, 0, 0, { 0x92, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { 3, 3, 0, 0, { 0x61, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { 5, 1, 0, 0, { 0x3E, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 8, 0, NULL, 0 },
    { 5, 9, 0, 0, { 0x3E, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 8, 0, PlayerChangeSniperWpnCAS, 0 },
    { 5, 2, 0, 0, { 0xA, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 8, 0, NULL, 0 },
    { 5, 3, 0, 0, { 0xA, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 8, 0, NULL, 0 },
    { 6, 1, 0, 0, { 0x3E, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 8, 0, NULL, 0 },
    { 6, 9, 0, 0, { 0x3E, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 8, 0, PlayerChangeSniperWpnCAS, 0 },
    { 6, 2, 0, 0, { 0xA, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 8, 0, NULL, 0 },
    { 6, 3, 0, 0, { 0xA, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 8, 0, NULL, 0 },
    { 7, 1, 0, 0, { 0x3E, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 8, 0, NULL, 0 },
    { 7, 9, 0, 0, { 0x3E, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 8, 0, PlayerChangeSniperWpnCAS, 0 },
    { 7, 2, 0, 0, { 0xA, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 8, 0, NULL, 0 },
    { 7, 3, 0, 0, { 0xA, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 8, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_draw_1H[25] = {
    { 1, 1, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 2, 0, NULL, 0 },
    { 1, 9, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 1, 2, 0, PlayerChangeSniperWpnCAS, 0 },
    { 1, 2, 0, 0, { 0x92, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 1, 3, 0, 0, { 0x61, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 5, 1, 0, 0, { 0x3F, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 6, 0, NULL, 0 },
    { 5, 9, 0, 0, { 0x3F, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 6, 0, PlayerChangeSniperWpnCAS, 0 },
    { 5, 2, 0, 0, { 0xB, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 6, 0, NULL, 0 },
    { 5, 3, 0, 0, { 0xB, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 6, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 2, 0, NULL, 0 },
    { 3, 9, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 1, 2, 0, PlayerChangeSniperWpnCAS, 0 },
    { 3, 2, 0, 0, { 0x92, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 3, 3, 0, 0, { 0x61, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 7, 1, 0, 0, { 0x3F, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 6, 0, NULL, 0 },
    { 7, 9, 0, 0, { 0x3F, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 6, 0, PlayerChangeSniperWpnCAS, 0 },
    { 7, 2, 0, 0, { 0xB, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 6, 0, NULL, 0 },
    { 7, 3, 0, 0, { 0xB, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 6, 0, NULL, 0 },
    { 4, 1, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 2, 0, NULL, 0 },
    { 4, 9, 0, 0, { 0x76, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 1, 2, 0, PlayerChangeSniperWpnCAS, 0 },
    { 4, 2, 0, 0, { 0x92, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 4, 3, 0, 0, { 0x61, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 8, 1, 0, 0, { 0x3F, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 6, 0, NULL, 0 },
    { 8, 9, 0, 0, { 0x3F, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 6, 0, PlayerChangeSniperWpnCAS, 0 },
    { 8, 2, 0, 0, { 0xB, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 6, 0, NULL, 0 },
    { 8, 3, 0, 0, { 0xB, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 6, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_draw_2H[25] = {
    { 1, 1, 0, 0, { 0x77, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 3, 0, NULL, 0 },
    { 1, 9, 0, 0, { 0x77, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 1, 3, 0, PlayerChangeSniperWpnCAS, 0 },
    { 1, 2, 0, 0, { 0x93, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 1, 3, 0, 0, { 0x62, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 2, 1, 0, 0, { 0x77, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 3, 0, NULL, 0 },
    { 2, 9, 0, 0, { 0x77, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 1, 3, 0, PlayerChangeSniperWpnCAS, 0 },
    { 2, 2, 0, 0, { 0x93, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 2, 3, 0, 0, { 0x62, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 4, 1, 0, 0, { 0x77, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 1, 3, 0, NULL, 0 },
    { 4, 9, 0, 0, { 0x77, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 1, 3, 0, PlayerChangeSniperWpnCAS, 0 },
    { 4, 2, 0, 0, { 0x93, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 4, 3, 0, 0, { 0x62, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 5, 1, 0, 0, { 0x40, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 7, 0, NULL, 0 },
    { 5, 1, 0, 0, { 0x40, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 7, 0, PlayerChangeSniperWpnCAS, 0 },
    { 5, 2, 0, 0, { 0xC, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 7, 0, NULL, 0 },
    { 5, 3, 0, 0, { 0xC, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 7, 0, NULL, 0 },
    { 6, 1, 0, 0, { 0x40, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 7, 0, NULL, 0 },
    { 6, 1, 0, 0, { 0x40, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 7, 0, PlayerChangeSniperWpnCAS, 0 },
    { 6, 2, 0, 0, { 0xC, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 7, 0, NULL, 0 },
    { 6, 3, 0, 0, { 0xC, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 7, 0, NULL, 0 },
    { 8, 1, 0, 0, { 0x40, 0xFF, 0xFF }, { 0, 0, 0 }, 2, 2, 7, 0, NULL, 0 },
    { 8, 1, 0, 0, { 0x40, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 7, 0, PlayerChangeSniperWpnCAS, 0 },
    { 8, 2, 0, 0, { 0xC, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 7, 0, NULL, 0 },
    { 8, 3, 0, 0, { 0xC, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 2, 7, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_reload[13] = {
    { 2, 1, 0, 0, { 0x7F, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 2, 2, 0, 0, { 0x8D, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 2, 3, 0, 0, { 0x5C, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0x75, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 2, 0, 0, { 0x91, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 3, 0, 0, { 0x60, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 6, 1, 0, 0, { 0x39, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 6, 2, 0, 0, { 8, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 6, 3, 0, 0, { 8, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 7, 1, 0, 0, { 0x3A, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 7, 2, 0, 0, { 9, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 7, 3, 0, 0, { 9, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_reload_shotgun[7] = {
    { 3, 1, 0, 0, { 0x74, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 2, 0, 0, { 0x90, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 3, 0, 0, { 0x5F, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 7, 1, 0, 0, { 0x38, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 7, 2, 0, 0, { 7, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 7, 3, 0, 0, { 7, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_side_step_L[5] = {
    { 1, 1, 0, 0, { 0xFF, 0x78, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 2, 1, 0, 0, { 0xFF, 0x78, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0x78, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0x78, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_side_step_R[5] = {
    { 1, 1, 0, 0, { 0xFF, 0x79, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 2, 1, 0, 0, { 0xFF, 0x79, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 3, 1, 0, 0, { 0xFF, 0x79, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { 4, 1, 0, 0, { 0xFF, 0x79, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_fire_walk[2] = {
    { 0, 0, 0, 0, { 0xFF, 0xFF, 0x28 }, { 0, 0, -1 }, 0xFF, 0xE, 0x35, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_surrender[11] = {
    { 1, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 1, 5, 0x11, 0x55, NULL, 0 },
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 1, 5, 0x11, 0x55, NULL, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0x7B }, { 0, 0, 0 }, 1, 5, 0x11, 0x55, NULL, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 1, 5, 0x11, 0x55, NULL, 0 },
    { 5, 0, 0, 0, { 0xFF, 0xFF, 0x50 }, { 0, 0, 0 }, 1, 0xF, 0x36, 0x55, NULL, 0 },
    { 6, 0, 0, 0, { 0xFF, 0xFF, 0x50 }, { 0, 0, 0 }, 1, 0xF, 0x36, 0x55, NULL, 0 },
    { 7, 0, 0, 0, { 0xFF, 0xFF, 0x50 }, { 0, 0, 0 }, 1, 0xF, 0x36, 0x55, NULL, 0 },
    { 8, 0, 0, 0, { 0xFF, 0xFF, 0x50 }, { 0, 0, 0 }, 1, 0xF, 0x36, 0x55, NULL, 0 },
    { 0x11, 0, 0, 0, { 0xFF, 0xFF, 0x50 }, { 0, 0, 0 }, 1, 0xF, 0x36, 0x55, NULL, 0 },
    { 0, 0, 0, 0, { 0xFF, 0xFF, 0x85 }, { 0, 0, -1 }, 2, 0xF, 0x36, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_flee[3] = {
    { 0x36, 0, 0, 0, { 0xFF, 0xFF, 0x29 }, { 0, 0, 0 }, 0xFF, 5, 0x11, 0x56, NULL, 0 },
    { 0x11, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 1, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_radio[16] = {
    { 2, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 5, 0x12, 0x5B, NULL, 0 },
    { 3, 0, 0, 0, { 0xFF, 0xFF, 0x7B }, { 0, 0, 0 }, 0xFF, 5, 0x13, 0x5B, NULL, 0 },
    { 4, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 0xFF, 5, 0x14, 0x5B, NULL, 0 },
    { 0xA, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 2, 5, 0x12, 0x5B, NULL, 0 },
    { 0xB, 0, 0, 0, { 0xFF, 0xFF, 0x7B }, { 0, 0, 0 }, 2, 5, 0x13, 0x5B, NULL, 0 },
    { 0xC, 0, 0, 0, { 0xFF, 0xFF, 0x7A }, { 0, 0, 0 }, 2, 5, 0x14, 0x5B, NULL, 0 },
    { 0xA, 0x14, 0, 0, { 0x57, 0x35, 0xFF }, { 0, 0, 0 }, 1, 0x10, 0x38, 0, NULL, 0 },
    { 0xB, 0x14, 0, 0, { 0x58, 0x35, 0xFF }, { 0, 0, 0 }, 1, 0x10, 0x39, 0, NULL, 0 },
    { 0xC, 0x14, 0, 0, { 0x57, 0x35, 0xFF }, { 0, 0, 0 }, 1, 0x10, 0x3A, 0, NULL, 0 },
    { 6, 0, 0, 0, { 0x57, 0x35, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x38, 0, NULL, 0 },
    { 7, 0, 0, 0, { 0x58, 0x35, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x39, 0, NULL, 0 },
    { 8, 0, 0, 0, { 0x57, 0x35, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x3A, 0, NULL, 0 },
    { 0x12, 0, 0, 0, { 0x57, 0x35, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x38, 0, NULL, 0 },
    { 0x13, 0, 0, 0, { 0x58, 0x35, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x39, 0, NULL, 0 },
    { 0x14, 0, 0, 0, { 0x57, 0x35, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x3A, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_radio_stand[7] = {
    { 2, 0, 0, 0, { 0x55, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x38, 0, NULL, 0 },
    { 3, 0, 0, 0, { 0x56, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x39, 0, NULL, 0 },
    { 4, 0, 0, 0, { 0x55, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x3A, 0, NULL, 0 },
    { 0xA, 0, 0, 0, { 0x55, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x38, 0, NULL, 0 },
    { 0xB, 0, 0, 0, { 0x56, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x39, 0, NULL, 0 },
    { 0xC, 0, 0, 0, { 0x55, 0x70, 0xFF }, { 0, 0, 0 }, 0xFF, 0x10, 0x3A, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_radio_rel[7] = {
    { 0x38, 0, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 1, 2, 0, NULL, 0 },
    { 0x39, 0, 0, 0, { 0xFF, 0xFF, 0x4C }, { 0, 0, 0 }, 2, 1, 3, 0, NULL, 0 },
    { 0x3A, 0, 0, 0, { 0xFF, 0xFF, 0x4B }, { 0, 0, 0 }, 2, 1, 4, 0, NULL, 0 },
    { 0x38, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 6, 0xB, NULL, 0 },
    { 0x39, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 7, 0xB, NULL, 0 },
    { 0x3A, 0x14, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 1, 2, 8, 0xB, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASSequence seq_radio_stand_rel[4] = {
    { 0x38, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 2, 0, NULL, 0 },
    { 0x39, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 3, 0, NULL, 0 },
    { 0x3A, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 1, 4, 0, NULL, 0 },
    { -1, 0, 0, 0, { 0xFF, 0xFF, 0xFF }, { 0, 0, 0 }, 0xFF, 0, 0, 0, NULL, 0 },
};
CASAnimSet gActionInfo[99] = {
    { 0, 0, { 0 }, 0, 0, 0, 0, NULL, NULL, 0, &gBoxStand },
    { 2, 1, { 0 }, 0, 0, 0, 0, seq_stand, NULL, 0, &gBoxStand },
    { 0x106, 2, { 0 }, 0, 0x20000, 0, 0, seq_auto_target, NULL, 0, NULL },
    { 0x106, 3, { 0 }, 0, 0x20000, 0x10000000, 0, seq_target_cycle, NULL, 0, NULL },
    { 0x14316, 4, { 0 }, 0, 0xC0080, 0, 0, NULL, MovementGobjMoveCAS, 0, NULL },
    { 6, 5, { 0 }, 0, 0x83400, 2, 0xC, seq_stand, NULL, 0, NULL },
    { 6, 6, { 0 }, 0, 0x8083400, 4, 0xA, seq_walk, NULL, 0, NULL },
    { 6, 7, { 0 }, 0, 0x8003400, 8, 6, seq_run, NPCRegPCSound, 0, NULL },
    { 6, 8, { 0 }, 0, 0x8240C, 0, 0, seq_turn_left, NULL, 0, NULL },
    { 6, 9, { 0 }, 0, 0x8240C, 0, 0, seq_turn_right, NULL, 0, NULL },
    { 0x306, 0xA, { 0 }, 0, 0x102800, 0x100000, 0, seq_kneel, MovementGobjCrouchCAS, 0, &gBoxStand },
    { 0, 0xB, { 0 }, 0, 0x2000, 0, 0x100000, seq_kneel_rel, NPCActionDoneCAS, 0, &gBoxStand },
    { 0x106, 0xC, { 0 }, 0, 0xC020200, 0x200, 0x10, NULL, NULL, 0, NULL },
    { 0, 0xD, { 0 }, 0, 0, 0, 0x210, NULL, NULL, 0xB, NULL },
    { 0, 0xE, { 0 }, 0, 0x40000, 0, 0, NULL, DamageGobjCAS, 0, NULL },
    { 0, 0xF, { 0 }, 0, 0, 0x40000, 0, seq_death_gunshot, DamageDeathCAS, 0x20, NULL },
    { 0, 0x10, { 0 }, 0, 0, 0x40000, 0, seq_death_riddled, DamageDeathCAS, 0x20, NULL },
    { 0, 0x11, { 0 }, 0, 0, 0x40000, 0, seq_death_explosion, DamageDeathCAS, 0x20, NULL },
    { 0, 0x12, { 0 }, 0, 0, 0x40000, 0, seq_death_gas, DamageDeathCAS, 0x20, NULL },
    { 0, 0x13, { 0 }, 0, 0, 0, 0, seq_death_fall, NULL, 0x20, NULL },
    { 0, 0x14, { 0 }, 0, 0, 0, 0, seq_death_land, DamageDeathCAS, 0x20, NULL },
    { 0x106, 0x15, { 0 }, 0, 0x23400, 0, 0, NULL, NULL, 7, NULL },
    { 0x106, 0x16, { 0 }, 0, 0x1001400, 0, 0, NULL, NULL, 8, NULL },
    { 0x12, 0x17, { 0 }, 0, 0x1002000, 0, 0, NULL, MovementGobjJumpCAS, 0, NULL },
    { 0x12, 0x18, { 0 }, 0, 0, 0, 0x1000000, seq_jump, NULL, 0, NULL },
    { 0x132, 0x19, { 0 }, 0, 0, 0, 0, seq_pul4, NULL, 0, NULL },
    { 0x132, 0x1A, { 0 }, 0, 0x200000, 0, 0, seq_pul8, NULL, 0, NULL },
    { 0xA4, 0x1B, { 0 }, 0, 0x200, 0, 0, seq_climb_down, NULL, 0, NULL },
    { 0x2432, 0x1C, { 0 }, 0, 0x1000000, 0, 0, seq_grab_ledge, PlayerCameraModeCAS, 0, NULL },
    { 0x100, 0x1D, { 0 }, 0, 0, 0, 0x8100, seq_shim_left, NULL, 0, NULL },
    { 0x100, 0x1E, { 0 }, 0, 0, 0, 0x8100, seq_shim_right, NULL, 0, NULL },
    { 0x100, 0x1F, { 0 }, 0, 0, 2, 0x8000, seq_hang, PlayerCameraModeCAS, 0, NULL },
    { 0x122, 0x20, { 0 }, 0, 0, 0, 0, seq_release_ledge, PlayerCameraModeCAS, 0, NULL },
    { 0, 0x21, { 0 }, 0, 0x40000, 0, 0x18000, seq_land, PlayerCameraModeCAS, 0, NULL },
    { 0x106, 0x22, { 0 }, 0, 0x80800, 0x802, 0, NULL, PlayerUseCAS, 0, NULL },
    { 0, 0x23, { 0 }, 0, 0, 0, 0x800, seq_use_rel, PlayerUseCAS, 0, NULL },
    { 0x2E, 0x24, { 0 }, 0, 0, 2, 0xC, seq_pickup, NULL, 0, NULL },
    { 0xE, 0x25, { 0 }, 0, 0x3000, 0, 0, seq_change_weapon, NULL, 0, NULL },
    { 6, 0x26, { 0 }, 0, 0x1000, 0, 0, seq_draw_none, NULL, 0, NULL },
    { 6, 0x27, { 0 }, 0, 0x1000, 0, 0, seq_draw_grenade, NULL, 0, NULL },
    { 6, 0x28, { 0 }, 0, 0x1000, 0, 0, seq_draw_1H, NULL, 0, NULL },
    { 6, 0x29, { 0 }, 0, 0x1000, 0, 0, seq_draw_2H, NULL, 0, NULL },
    { 0x106, 0x2A, { 0 }, 0, 0x60000, 0, 0, seq_aim, NULL, 0, NULL },
    { 0, 0x2B, { 0 }, 0, 0, 0x100, 0, NULL, TargetSetCAS, 0, NULL },
    { 0, 0x2C, { 0 }, 0, 0, 0, 0x100, NULL, TargetSetCAS, 0, NULL },
    { 0, 0x2D, { 0 }, 0, 0, 0, 0, NULL, TargetSetCAS, 0, NULL },
    { 0x206, 0x2E, { 0 }, 0, 0x1003C00, 0, 0, seq_roll, NULL, 0, &gBoxStand },
    { 0x26, 0x2F, { 0 }, 0, 0, 2, 0xC, seq_switch, NPCActionDoneCAS, 0, NULL },
    { 2, 0x30, { 0 }, 0, 0, 0, 0, seq_open_door_fwd, NPCActionDoneCAS, 0, NULL },
    { 0x20, 0x31, { 0 }, 0, 0, 0, 0, seq_open_door_rel, NULL, 0, NULL },
    { 0x22, 0x32, { 0 }, 0, 0, 0, 0, seq_jack, NULL, 0, NULL },
    { 0x2012, 0x33, { 0 }, 0, 0x1008000, 0x8000, 0x800000, seq_fall, NULL, 0, NULL },
    { 6, 0x34, { 0 }, 0, 0x3800, 0, 0, NULL, PlayerChangeWpnCAS, 0, NULL },
    { 0x110, 0x35, { 0 }, 0, 0, 0x200000, 0, NULL, NULL, 0, NULL },
    { 0, 0x36, { 0 }, 0, 0, 0x400000, 0, NULL, NULL, 0, NULL },
    { 0, 0x37, { 0 }, 0, 0, 0, 0x600000, NULL, NULL, 0, NULL },
    { 4, 0x38, { 0 }, 0x100000, 0, 0, 0, seq_cwkn_transition, NULL, 0, &gBoxStand },
    { 4, 0x39, { 0 }, 0x100000, 0, 0, 0, seq_kncw_transition, NULL, 0, &gBoxStand },
    { 0x106, 0x3A, { 0 }, 0, 0x1002400, 0, 0, seq_shoot, NULL, 0, NULL },
    { 0x106, 0x3B, { 0 }, 0, 0x1002400, 0, 0, seq_shoot, NULL, 0, NULL },
    { 0x106, 0x3C, { 0 }, 0, 0x1000000, 0x10, 0, NULL, NULL, 0xB, NULL },
    { 6, 0x3D, { 0 }, 0, 0, 0, 0, seq_reload, NPCActionDoneCAS, 0, NULL },
    { 0, 0x3E, { 0 }, 0, 0x40000, 0, 0x18000, seq_shallow_land, PlayerCameraModeCAS, 0, NULL },
    { 0x2E, 0x3F, { 0 }, 0, 0, 0, 0, seq_kneel_switch, NULL, 0, NULL },
    { 0x22, 0x40, { 0 }, 0, 0, 2, 0xC, seq_pickup_table, NPCActionDoneCAS, 0, NULL },
    { 0, 0x41, { 0 }, 0, 0, 0, 0x10000000, NULL, TargetAcquireNoneCAS, 0, NULL },
    { 6, 0x42, { 0 }, 0, 0x2000000, 0x2000000, 0, NULL, NULL, 0x1E, NULL },
    { 0, 0x43, { 0 }, 0, 0, 0, 0x2000000, NULL, NULL, 0x1E, NULL },
    { 0x122, 0x44, { 0 }, 0, 0, 0x10000, 0, seq_ledge_drop, PlayerCameraModeCAS, 0, NULL },
    { 0x106, 0x45, { 0 }, 0, 0x1002400, 0x20, 0, NULL, NULL, 0, NULL },
    { 2, 0x46, { 0 }, 0, 0x20000000, 0, 0, NULL, NULL, 0, NULL },
    { 0, 0x47, { 0 }, 0, 0x20000000, 0, 0, seq_strn_transition, NPCActionDoneCAS, 0, NULL },
    { 2, 0x48, { 0 }, 0, 0, 0, 0, seq_side_step_L, NULL, 0, NULL },
    { 2, 0x49, { 0 }, 0, 0, 0, 0, seq_side_step_R, NULL, 0, NULL },
    { 2, 0x4A, { 0 }, 0, 0, 0, 0, NULL, NULL, 0, NULL },
    { 0, 0x4B, { 0 }, 0, 0, 0, 0, seq_rnst_transition, NPCActionDoneCAS, 0, NULL },
    { 0, 0x4C, { 0 }, 0, 0, 0, 0, seq_death_fire, DamageDeathCAS, 0x20, NULL },
    { 4, 0x4D, { 0 }, 0, 0x2000, 0, 0, seq_stkn, NPCActionDoneCAS, 0, NULL },
    { 6, 0x4E, { 0 }, 0, 0, 0, 0, NULL, PlayerReloadCAS, 0, NULL },
    { 0, 0x4F, { 0 }, 0, 0, 0, 0, seq_fire_walk, NULL, 0, NULL },
    { 0, 0x50, { 0 }, 0, 0x800, 0x800, 0, seq_death_electrocute, NULL, 0, NULL },
    { 0, 0x51, { 0 }, 0, 0x40, 0, 0x800, seq_death_electrocute, DamageDeathCAS, 0x20, NULL },
    { 0, 0x52, { 0 }, 0, 0x40, 0, 0x800, seq_death_resurrect, NULL, 0, NULL },
    { 0, 0x53, { 0 }, 0, 0, 0x800, 0, seq_pickup, NULL, 0x14, NULL },
    { 6, 0x54, { 0 }, 0, 0, 0, 0, seq_reload_shotgun, NPCActionDoneCAS, 0, NULL },
    { 0x26, 0x55, { 0 }, 0, 0, 0, 0, seq_surrender, NULL, 0, NULL },
    { 0x8020, 0x56, { 0 }, 0, 0, 0, 0, seq_flee, NULL, 0, NULL },
    { 0, 0x57, { 0 }, 0, 0, 0x20000000, 0, NULL, NULL, 0, NULL },
    { 0, 0x58, { 0 }, 0, 0, 0, 0, seq_death_headshot, DamageDeathCAS, 0x20, NULL },
    { 0, 0x59, { 0 }, 0, 0, 0x40000000, 0, NULL, NULL, 0, NULL },
    { 0, 0x5A, { 0 }, 0, 0, 0, 0, NULL, NULL, 0, &gBoxStand },
    { 0x2E, 0x5B, { 0 }, 0, 0, 2, 0xC, seq_radio, NULL, 0x2B, NULL },
    { 0x10020, 0x5C, { 0 }, 0, 0, 2, 0xC, seq_radio_rel, NULL, 0, NULL },
    { 0xA4, 0x5D, { 0 }, 0, 0x200, 0, 0, seq_crouch_climb_down, NULL, 0, NULL },
    { 0x206, 0x5E, { 0 }, 0, 0x1003C00, 0, 0, NULL, NULL, 0x28, NULL },
    { 0, 0x5F, { 0 }, 0, 0, 0x40000, 0, seq_death_explosion, DamageDeathCAS, 0x20, NULL },
    { 0, 0x60, { 0 }, 0, 0, 0x40, 0, seq_death_headshot, NULL, 0, NULL },
    { 0x2A, 0x61, { 0 }, 0, 0, 0x80000002, 0xC, seq_radio_stand, NULL, 0x2B, NULL },
    { 0x10020, 0x62, { 0 }, 0, 0, 2, 0x8000000C, seq_radio_stand_rel, NULL, 0, NULL },
};

extern u8 gCASAnimInfo[];
void CASInit(s16 id, void *actions, void *anims, s32 count);
void CASReset(s16 id);

void PlayerCASInit(Gobj *gobj, s32 mode) {
    if (gobj->cas == NULL) {
        CASInit(gobj->id, gActionInfo, gCASAnimInfo, 20);
    } else {
        CASReset(gobj->id);
    }
    gobj->cas->active = 1;
    if (mode == 2) {
        gobj->cas->mode = 3;
    } else if (mode == 1) {
        gobj->cas->mode = 2;
    } else if (mode == 0) {
        gobj->cas->mode = 1;
    } else if (mode == 4) {
        gobj->cas->mode = 4;
    }
}

/* CAS callback: an NPC finished an action. */
void NPCActionDoneCAS(s16 id, s32 action) {
    NPC *npc;

    if (id != gPlayerOffset) {
        switch (action) {
        case 0x0A:
        case 0x0B:
        case 0x2E:
        case 0x2F:
        case 0x30:
        case 0x3D:
        case 0x47:
        case 0x4B:
        case 0x54:
            npc = gameObjectsInfo[id].runtime->npc;
            if (npc != NULL && npc->casAction == action) {
                npc->casAction = 0;
            }
            break;
        }
    }
}
