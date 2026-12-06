#ifndef NPC_H
#define NPC_H

#include "common.h"
#include "gobj.h"
#include "system.h"

/* Path point (LevelGetPathInfo), 0xC bytes. */
typedef struct NPCPathPoint {
    /* 0x0 */ s16 x, y, z;
    /* 0x6 */ u16 flags; /* bits 8-11: point action kind */
    /* 0x8 */ s8 links[3]; /* neighbouring points, -1 for none */
    /* 0xB */ u8 pad;
} NPCPathPoint;

/* NPC state hanging off GameObjectRuntime.npc. */
typedef struct NPC {
    /* 0x00 */ VECTOR dir; /* direction of travel along the path */
    /* 0x10 */ VECTOR lastSeenPos; /* where the player was last seen */
    /* 0x20 */ s32 flags;
    /* 0x24 */ struct NPCScriptStep *script; /* point action script */
    /* 0x28 */ s16 pcDist; /* sound radius threshold */
    /* 0x2A */ s16 pcDistFromPoint; /* player distance from the current path point */
    /* 0x2C */ s16 actionTimer;
    /* 0x2E */ s16 groundY;
    /* 0x30 */ s16 lastShotTick; /* gExeTick of the last shot (fire delay) */
    /* 0x32 */ s16 alertTimer;
    /* 0x34 */ s16 soundRadius; /* sound radius */
    /* 0x36 */ s16 shots;
    /* 0x38 */ s16 shotDelay; /* ticks between shots */
    /* 0x3A */ u8 pad3A[2];
    /* 0x3C */ s32 casAction; /* CAS action in progress, 0 when done */
    /* 0x40 */ u8 soundKind; /* sound kind */
    /* 0x41 */ u8 burstShots;
    /* 0x42 */ u8 scriptStep;
    /* 0x43 */ u8 curPoint;
    /* 0x44 */ u8 nextPoint;
    /* 0x45 */ u8 pathTicks;
    /* 0x46 */ u8 moveMode;
    /* 0x47 */ u8 nameMsgId;
    /* 0x48 */ u8 awareness;
    /* 0x49 */ u8 actionPoint;
    /* 0x4A */ u8 idleTicks;
    /* 0x4B */ u8 pointStance;
    /* 0x4C */ s8 slot; /* index into npcList and the per-slot pools */
    /* 0x4D */ u8 hitTimer;
    /* 0x4E */ u8 activeTicks;
    /* 0x4F */ u8 xaTimer; /* ticks until the next random XA line */
    /* 0x50 */ u8 unused50; /* never accessed */
    /* 0x51 */ u8 voice; /* row of mNPCXALines */
    /* 0x52 */ u8 pad52[2];
} NPC; /* size 0x54 */


/* NPC.flags */
#define NPC_FLAG_HOSTAGE_TAKER 0x10      /* targets its hostage (NPCPickHostageTarget) */
#define NPC_FLAG_GENERATED 0x20          /* made by a generator; deactivated when far away */
#define NPC_FLAG_SEES_PC 0x100           /* the player is in its view cone */
#define NPC_FLAG_ACTIVE 0x200            /* in npcList, thinks every frame */
#define NPC_FLAG_POINT_ACTION 0x400      /* running a point action script */
#define NPC_FLAG_NEXT_POINT 0x800        /* pick the next path point */
#define NPC_FLAG_SCRIPT_SHOOT 0x80000    /* the script step shoots */
#define NPC_FLAG_KNEEL_REQUESTED 0x200000
#define NPC_FLAG_LEAVE_PATH 0x4000000    /* alerted: leave the path */

/* NPC.awareness */
#define NPC_AWARE_NONE 0
#define NPC_AWARE_SUSPICIOUS 1
#define NPC_AWARE_ALERT 2


/* Generator table entry (generatorInfo[], 0x10 bytes). */
typedef struct NPCGenerator {
    /* 0x0 */ u16 flags; /* 0x7FF: count, 0x3800: cleared on enable (never read), 0x4000: enabled, 0x8000: perm */
    /* 0x2 */ u16 objFlags; /* GameObjectInfo flags for the NPCs, low 5 bits: kind */
    /* 0x4 */ u8 numPaths;
    /* 0x5 */ u8 numVariants; /* number of variants */
    /* 0x6 */ u8 pad06[2];
    /* 0x8 */ s32 *paths;
    /* 0xC */ u8 *models; /* model index per variant */
} NPCGenerator; /* size 0x10 */

/* NPC generator table, set up by init.c from the world file */
/* Generators to try per terrain sector (generatorActivationList[sector]) */
typedef struct NPCGenActivation {
    /* 0x0 */ s32 count;
    /* 0x4 */ u8 *gens;
} NPCGenActivation;

extern NPCGenActivation *generatorActivationList;
extern NPCGenerator *generatorInfo;

/* Defined in npc.c */
extern u8 NPCEndActivationFlag;
extern u8 copKilledByPCFlag;
extern s32 gNpcAllOnRadarFlag;
extern s16 getNPCIndex;
extern u8 npcGrenadeLandedCheck;
extern s16 npcGrenadeThrowerID;
extern s32 npcPCInvisibleFlag;
void LOSOverride(VECTOR *pos);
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
s32 NPCKill(s32 id, VECTOR *dir);
void NPCLosCheck(void);
void NPCPutAllOnRadar(s32 on);
void NPCPutFireOnNPCMove(s32 id);
void NPCRemoveDead(void);
void NPCSetShooting(s32 on);
void NPCActivate(s32 id);
void *NPCCombatModeCallback(void (*cb)());
void NPCCopDamagedCallback(s16 id, s16 by);
void NPCCopDeactivateWashingtonCallback(s16 id);
void NPCCopKilledWashington(s16 id, s16 by, s32 refId, s32 objective, s32 objective2);
void NPCDoAction(Gobj *obj);
void NPCDoDamage(Gobj *obj);
s32 NPCDoNoDamage(s16 id); /* stub: no NPC is damage-proof */
void NPCDropGun(s32 id);
void NPCDropPickupStuff(s32 id);
void NPCEnableGenerator(s32 id);
void NPCGenDispatch(SysMsg *msg);
void NPCGobjInit(Gobj *obj);
void NPCHazmatStart(s32 id);
void NPCInitHotBoxGenerator(s32 id);
void NPCObjDispatch(SysMsg *msg);
void NPCPickAimer(s32 id, s32 dist);
s32 NPCPickNPCTarget(s32 self);
void NPCPutFireOnNPCShow(s32 id);
void NPCRegPCSound(s16 id);
void NPCSetAwarenessLevel(Gobj *obj, s32 level, s32 unused, s32 notify);
void NPCSetChaseStopFlag(s32 id, s32 stop);
void *NPCSetCopDeactivateCallback(void (*cb)());
void NPCShootHostage(s32 id);
void NPCSoundGobj(s32 kind, s32 id, VECTOR *pos, s32 radius);
void npcGrenadeLanded(s32 which);
void npcSetLevelAlert(void);

s32 npcRequestKneel(Gobj *obj);
s32 npcRequestKneelRelease(Gobj *obj);
void doShootingLogic(Gobj *obj, s32 arg1);
void NPCInitSlot(Gobj *obj, s32 slot);
void *NPCSetInteractEnteredRangeCallback(void (*cb)());
void *NPCSetInteractExitedRangeCallback(void (*cb)());
void *NPCSetInteractOtherCallback(void (*cb)());
void NPCSoundFromPC(s32 kind, s32 radius);
void NPCSound(s32 kind, VECTOR *pos, s32 radius, s32 id);
void NPCKneel(Gobj *obj);
void NPCStand(Gobj *obj);
void NPCNavigateActionPath(Gobj *obj);
s32 NPCGetGrenadeLink(Gobj *obj);
void NPCHazmatKill(s32 id, s32 by);
u8 NPCGetMoveMode(Gobj *obj);
void NPCShoot(Gobj *obj);
void NPCSwitch(Gobj *obj);
void NPCOpenDoor(Gobj *obj);
void NPCOpenDoorMessage(Gobj *obj);
void NPCHazmatDone(Gobj *obj);
void NPCThrowGrenade(Gobj *obj);
void NPCRollTowardPath(Gobj *obj);
void NPCRollAwayFromPath(Gobj *obj);
void NPCWalkToPoint(Gobj *obj);
void NPCStrafeTowardPath(Gobj *obj);
void NPCStrafeAwayFromPath(Gobj *obj);
void doPointAction(Gobj *obj, s32 kind);
void NPCIQ(Gobj *obj);
void NPCDeadContactTheLiving(Gobj *dead);
s32 NPCViewConeCheck(Gobj *obj);
void NPCRestore(s32 id, u8 awareness, s32 flags, u8 point);
s32 NPCPickHostageTarget(s32 id, s32 release);
void NPCListAdd(Gobj *obj);
s32 NPCGenerate(s32 genIdx);
void NPCPutFireOnNPCHide(s32 id);
s32 NPCCreateGenerator(NPCGenerator *gen, s32 id, s32 path, u32 variant);
s32 NPCFindGobjIDForGenerator(void);
s32 NPCFindGeneratorPath(s32 idx);
void NPCSetLOSFirstSeen(Gobj *obj, s32 seen, s32 unused);
void NPCListDelete(Gobj *obj);
void npcHostageSetActivation(Gobj *obj, s32 activate);
void NPCGetNumActive(void);
void NPCIQEveryFrame(Gobj *obj);
void NPCAimAll(Gobj *obj);
void NPCInteractRangeCheck(Gobj *obj);
void NPCDeactivateGenerated(Gobj *obj);
void NPCRecordPlayerSighting(Gobj *obj);
void NPCPlayRandXA(Gobj *obj, s32 kind);
void NPCTryToDeactivate(s32 force, s32 unused1, s32 unused2);
void NPCDamaged(s32 id, s32 by);
void NPCTakeShot(Gobj *obj, s32 arg1);
void NPCLosUpdateOtherStuff(s32 id);

void NPCPathDeltaToAction(NPCPathPoint *path, Gobj *obj, VECTOR *target, VECTOR *out);
s32 getPointActionLink(NPCPathPoint *points, Gobj *obj);

#endif /* NPC_H */
