#ifndef NPC_H
#define NPC_H

#include "common.h"
#include "gobj.h"

/* Defined in npc.c */
extern u8 NPCEndActivationFlag;
extern u8 copKilledByPCFlag;
extern s32 gNpcAllOnRadarFlag;
extern s16 getNPCIndex;
extern u8 npcGrenadeLandedCheck;
extern s16 npcGrenadeThrowerID;
extern s32 npcPCInvisibleFlag;
void LOSOverride(VECTOR32 *pos);
s32 NPCActivationOK(s32 id);
s32 NPCAddGobjToRadar(s32 id);
void NPCAim(void);
s32 NPCCheckGenerators(void);
void NPCDamagedByPC(s32 id);
void NPCDeactivate(s32 id);
s32 NPCDebugGetNoDamageFlag(void);
void NPCDisableGenerator(s32 id);
void NPCHazmatStop(s32 id);
void NPCInit(void);
void NPCInitData(void);
void NPCInitHostageTaker(s32 id);
void NPCInitTerrainGenerator(s32 id);
s32 NPCKill(s32 id, VECTOR32 *dir);
void NPCLosCheck(void);
void NPCPutAllOnRadar(s32 on);
void NPCPutFireOnNPCMove(s32 id);
void NPCRemoveDead(void);
void NPCSetShooting(s32 on);

#endif /* NPC_H */
