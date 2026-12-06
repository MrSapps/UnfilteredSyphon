#include "common.h"
#include "system.h"
#include "level.h"
#include "gameobj.h"
#include "gobj.h"
#include "game.h"
#include "interface.h"
#include "npc.h"
#include "particle.h"
#include "pickup.h"
#include "player.h"
#include "sniper.h"
#include "sound.h"
#include "target.h"
#include "terrain.h"
#include "weapon.h"
#include "egsdisp.h"
#include "camera.h"
#include "gamecam.h"

/* Path point (LevelGetPathInfo), 0xC bytes. */
typedef struct PathPoint {
    /* 0x0 */ s16 x, y, z;
    /* 0x6 */ u16 flags; /* bits 8-11: point action kind */
    /* 0x8 */ s8 links[3]; /* neighbouring points, -1 for none */
    /* 0xB */ u8 pad;
} PathPoint;

/* Random XA lines, mNPCXALines[voice][kind] */
typedef struct NPCXALines {
    /* 0x0 */ s16 *tracks;
    /* 0x4 */ u8 count;
    /* 0x5 */ u8 pad[3];
} NPCXALines;

/* MoveInfo.charMove (movement.c CharacterMovement, 0x128 bytes): the fields used here */
struct CharacterMovement {
    /* 0x00 */ u8 unk00[0x44];
    /* 0x44 */ u8 pathActive; /* walk from pathFrom to pathTo */
    /* 0x48 */ VECTOR pathFrom;
    /* 0x58 */ VECTOR pathTo;
    /* 0x68 */ u8 unk68[0xC0];
}; /* size 0x128 */

#define FIX_TO_INT(x) ((x) >= 0 ? (x) >> 12 : -(-(x) >> 12))

/* Path point actions (mPointActions[], indexed by the point's action kind). */
typedef struct PointAction {
    /* 0x0 */ s16 casAction; /* CAS action to request, 0 for none */
    /* 0x2 */ s16 pad;
    /* 0x4 */ void (*func)(Gobj *obj);
    /* 0x8 */ s32 unused; /* always 0 */
} PointAction;

/* Line of sight hit (cobj.c LOSHit) */
typedef struct LOSHitOwner {
    /* 0x00 */ u8 unk00[0x14];
    /* 0x14 */ u16 id; /* gameObjectsInfo index in the low 10 bits */
} LOSHitOwner;

typedef struct LOSHit {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u32 z;
    /* 0x08 */ s32 type; /* 0: terrain, 1: game object, 2: window */
    /* 0x0C */ void *box;
    /* 0x10 */ VECTOR normal;
    /* 0x20 */ VECTOR point;
    /* 0x30 */ u8 unk30[0x18];
    /* 0x48 */ LOSHitOwner *owner;
    /* 0x4C */ s32 *face; /* bits 16-21: surface damage fx */
} LOSHit;

/* Generator table entry (generatorInfo[], 0x10 bytes). */
typedef struct NPCGenerator {
    /* 0x0 */ u16 flags; /* 0x7FF: count, 0x3800: cleared on enable (never read), 0x4000: enabled, 0x8000: perm */
    /* 0x2 */ u16 objFlags; /* GameObjectInfo flags for the NPCs, low 5 bits: kind */
    /* 0x4 */ u8 numPaths;
    /* 0x5 */ u8 numVariants; /* number of variants */
    /* 0x6 */ u8 pad06[2];
    /* 0x8 */ s32 *paths;
    /* 0xC */ u8 *models; /* model index per variant */
} NPCGenerator;

#define NPC_SLOTS 6

/*
 * npc.c's data. .sdata, .sbss and .bss each in address order: cc1 emits the
 * uninitialised statics in first-declaration order, so this block comes before any
 * other declaration of them.
 */
static void (*mCombatModeCallback)() = NULL; /* combat mode callback */
static void (*mCopDeactivateCallback)(s16 id) = NULL; /* cop deactivate callback */
s32 gNpcAllOnRadarFlag = 0;
static s32 mNPCShootingEnabled = 1; /* NPCs may shoot */
s32 npcPCInvisibleFlag = 0;
static s32 mMoveModeStance = 0; /* NPCGetMoveMode: 1 kneel, -1 stand */
static char mNPCSourceFile[] = __FILE__; /* .sdata: the asserts of NPCGenDispatch/NPCObjDispatch */
static s32 mLastGeneratorNPC = 0; /* last generator NPC handed out */
static s32 mLastShotSlot = 0; /* last NPC slot given a shot */
static s32 mLosCheckIndex = 0; /* NPCLosCheck: npcList resume index */
static s32 mLosCheckPhase = -1; /* NPCLosCheck: phase (-1 camera, 0 target, 1 dead) */
static s32 mNPCUnused = 0; /* unreferenced */

/* .sbss: npc.c was assembled with aspsx 2.56, which word-aligns every .lcomm */
static u8 mGeneratorScanReverse;
static void (*mInteractEnteredRangeCallback)(); /* interact entered range callback */
static void (*mInteractExitedRangeCallback)(); /* interact exited range callback */
static void (*mInteractOtherCallback)(); /* interact other callback */
static u8 mInteractInRange[NPC_SLOTS];
static s32 mNPCUnused2;
static PathPoint *mPath; /* current NPC's path */
static s16 mActiveNPCId;
static s16 mStrafingNPCId;
static s16 mGeneratedNPCId;
static s16 mGeneratedTick;
static s16 mFirstGeneratorNPCId; /* first generator NPC object id */
static s16 mDeactivateCheckTick;
static s16 mNearestFaction1NPCId;
static s16 mNearestFaction0NPCId;
static u8 mFaction0AliveCount;
static u8 mFaction1AliveCount;
static u8 mCopDamagedXAPlayed; /* cop damaged XA played */
static u8 mNonCopDamagedByPC;
static s32 mEnabledGeneratorCount; /* enabled generator count */
/* 0x8011016C: psylink starts damage's .sbss 8-aligned (docs/psyq_build.md); the 4-byte
 * gap is a splat piece */

/* .bss */
static VECTOR mRetreatDir; /* NPCGetMoveMode retreat direction */
static VECTOR mGrenadeGoalMidpoint; /* NPCPointIQ goal midpoint */
static VECTOR mPointActionVector; /* getPointActionVector result */
static VECTOR mFaceTurnStep; /* NPCFaceDirection turn step */
static VECTOR mMoveDir; /* NPCIQEveryFrame movement direction */
static VECTOR mSpawnPoint; /* generator spawn point */
static VECTOR mSpawnPointScreen; /* ... on screen */
static TargetInfo mNPCTargets[NPC_SLOTS];
static MoveInfo mNPCMoves[NPC_SLOTS];
static struct CharacterMovement mNPCCharMoves[NPC_SLOTS];
static s32 mNPCShotTick[NPC_SLOTS];
static VECTOR mPCPos; /* player position as seen by NPCs */
static VECTOR mNPCPos; /* current NPC's position (y up) */
static VECTOR mLosOverridePos; /* LOS override position (pad is the active flag) */

/* commons this TU reaches through $gp */
u8 NPCEndActivationFlag;
u8 NPCNumActive;
s32 NPCNumActiveTick;
u8 NPCNumEnemyAlive;
s16 NPCPopRemoveID;
u8 copKilledByPCFlag;
u8 npcAlertByScream;
u8 npcGrenadeLandedCheck;
s32 npcVisibilityDistance;
s16 pointActionMoveMode;
s16 getNPCIndex;                  /* NPCGetNextID position in npcList */
s16 npcGrenadeThrowerID;
u16 grenadeWeaponRestore;
u16 npcNumGenerators;

/* Level data header, see level.c */
typedef struct NPCLevelData {
    /* 0x00 */ u8 unk00[0x52];
    /* 0x52 */ s16 maxActiveNPCs;
    /* 0x54 */ u8 unk54[0x2C];
    /* 0x80 */ u8 sectorAdj[1][15]; /* neighbouring sectors per sector */
} NPCLevelData;

/* Generators to try per terrain sector (generatorActivationList[]) */
typedef struct NPCGenActivation {
    /* 0x0 */ s32 count;
    /* 0x4 */ u8 *gens;
} NPCGenActivation;

/* NPCGenerator.flags as bitfields */
typedef struct NPCGenBits {
    u16 count : 11;
    u16 unused : 3; /* cleared by NPCEnableGenerator */
    u16 enabled : 1;
    u16 perm : 1;
} NPCGenBits;

extern void *gTerrSector; /* 0x3C bytes per sector */
extern s16 gGabeSector;
extern NPCGenActivation *generatorActivationList;

static inline void *TerrGetSector(s32 id) {
    return (id < gTerrSectorCount && id >= 0) ? (u8 *)gTerrSector + id * 0x3C : NULL;
}
extern NPCLevelData *gLevData;
extern u8 gPlayerOnFireFlag;

/* Point action script step, 0x14 bytes */
typedef struct NPCScriptStep {
    /* 0x00 */ s16 kind; /* index into mPointActions */
    /* 0x02 */ s16 duration;
    /* 0x04 */ s16 randomTime; /* mask: rand() & randomTime extra ticks */
    /* 0x06 */ u16 moveMode;
    /* 0x08 */ s16 shoot;
} NPCScriptStep; /* size 0xA */
extern NPCScriptStep look[];
extern NPCScriptStep disarmBomb[];
extern NPCScriptStep kneelStandShoot[];
extern NPCScriptStep kneelRollShootRoll[];
extern NPCScriptStep strafeOutStrafeBack[];
extern NPCScriptStep grenade[];
extern NPCScriptStep flipSwitch[];
extern NPCScriptStep openDoor[];
extern s32 gPlayerFlashlight;

/* Weapon an NPC carries, 0 for none (GameObjectInfo+0x24); f is a scratch s32 */
#define NPC_WEAPON(id, f)                                                              \
    (*(u8 *)&gameObjectsInfo[id].flags24 != 0                                          \
         ? *(u8 *)&gameObjectsInfo[id].flags24                                         \
         : ((f = GOBJ_INFO_WORD(&gameObjectsInfo[id]) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GRENADES ? (f == GOBJ_INFO_GAS_GRENADES ? 20 : 0) : 19))
extern s32 D_801457A4;

/* What a generated NPC was made from (genData[id - first generator NPC]) */
typedef struct NPCGenRecord {
    u8 gen;
    u8 path;
    u8 variant;
} NPCGenRecord;
extern NPCGenRecord genData[];

extern u8 gNPCLevelAlertFlag;
extern LOSHit *losHitsSorted[];
extern u32 losSortedCount;

extern s32 npcList[NPC_SLOTS]; /* object id per slot, -1 when free */
extern NPCGenerator *generatorInfo;
extern VECTOR grenadePos;
extern u8 iAnimationArray[];
extern u8 bone[][4]; /* fire bones */

s32 npcRequestKneel(Gobj *obj);
s32 npcRequestKneelRelease(Gobj *obj);
void doShootingLogic(Gobj *obj, s32 arg1);
void NPCInitSlot(Gobj *obj, s32 slot);
void *NPCCombatModeCallback(void (*cb)());
void *NPCSetInteractEnteredRangeCallback(void (*cb)());
void *NPCSetInteractExitedRangeCallback(void (*cb)());
void *NPCSetInteractOtherCallback(void (*cb)());
void GTEMath_VectorNormal(VECTOR *in, VECTOR *out);
void NPCSetAwarenessLevel(Gobj *obj, s32 level, s32 arg2, s32 arg3);
void NPCSoundFromPC(s32 kind, s32 radius);
void NPCSound(s32 kind, VECTOR *pos, s32 radius, s32 id);
void ParticleNPCFireHide(s16 id);
s32 NPCPointIQ(); /* (Gobj *obj, PathPoint *path), some callers leave out the path */
void NPCKneel(Gobj *obj);
void NPCStand(Gobj *obj);
void NPCNavigateActionPath(Gobj *obj);
void NPCPathDeltaToAction(PathPoint *path, Gobj *obj, VECTOR *target, VECTOR *out);
s32 getPointActionLink(PathPoint *points, Gobj *obj);
s32 NPCGetGrenadeLink(Gobj *obj);
s32 rcos(s32 a);
s32 rsin(s32 a);
void MovementGobjRegisterCharacterMovement(Gobj *obj, VECTOR *dir, s32 mode);
void ParticleBreath(s16 id);
void EGSGeometryFIX_VectorGetAngleFromXZPlane(VECTOR *dir, VECTOR *angles);
s32 ratan2(s32 y, s32 x);
int rand(void);
void GSActivateGameObject(Gobj *obj, void *camera, s32 arg2);
void GSDeactivateGameObject(Gobj *obj, void *display, void *sniperDisplay);
void SysExeTickQueueTimer(void (*fn)(), s32 ticks, void *arg);
void EGSGeometry_GetFuzzyXZDistancePoint2Point(VECTOR *a, VECTOR *b, u32 *dist);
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

/* .data */
static u16 mNPCHealthPerLevel[20] = { 100, 100, 100, 100, 100, 100, 100, 150, 150, 150, 150, 150, 150, 150, 200, 200, 200, 200, 200, 100 }; /* NPC health per level */
static u8 mNPCShotDelayShiftPerLevel[20] = { 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 0 };
static PointAction mPointActions[19] = {
    { 0, 0, NULL, 0 },
    { 0, 0, NPCKneel, 0 },
    { 0, 0, NPCStand, 0 },
    { 0, 0, NPCRollTowardPath, 0 },
    { 0, 0, NPCRollAwayFromPath, 0 },
    { 0, 0, NPCStrafeTowardPath, 0 },
    { 0, 0, NPCStrafeAwayFromPath, 0 },
    { 0, 0, NPCShoot, 0 },
    { 0, 0, NPCShoot, 0 },
    { 0, 0, NPCThrowGrenade, 0 },
    { 60, 0, NULL, 0 },
    { 0, 0, NPCSwitch, 0 },
    { 0, 0, NPCOpenDoor, 0 },
    { 0, 0, NPCOpenDoorMessage, 0 },
    { 21, 0, NULL, 0 },
    { 0, 0, NPCWalkToPoint, 0 },
    { 37, 0, NULL, 0 },
    { 0, 0, NPCHazmatDone, 0 },
    { 83, 0, NULL, 0 },
};
NPCScriptStep kneelStandShoot[5] = {
    { 1, 20, 0, 5, 1 },
    { 8, 30, 63, 5, 0 },
    { 2, 20, 0, 5, 1 },
    { 7, 30, 63, 5, 0 },
    { 0, 0, 0, 5, 0 },
};
NPCScriptStep kneelRollShootRoll[8] = {
    { 1, 20, 0, 5, 1 },
    { 8, 2, 0, 5, 0 },
    { 3, 32766, 0, 6, 1 },
    { 7, 40, 63, 5, 0 },
    { 4, 32766, 0, 6, 1 },
    { 15, 32766, 0, 6, 0 },
    { 8, 30, 63, 5, 0 },
    { 0, 0, 0, 5, 0 },
};
NPCScriptStep strafeOutStrafeBack[5] = {
    { 5, 32766, 0, 5, 0 },
    { 7, 40, 63, 5, 0 },
    { 6, 32766, 0, 5, 0 },
    { 8, 30, 63, 5, 0 },
    { 0, 0, 0, 5, 0 },
};
NPCScriptStep look[2] = {
    { 10, 120, 31, 5, 0 },
    { 0, 0, 0, 5, 0 },
};
NPCScriptStep openDoor[4] = {
    { 2, 20, 0, 5, 1 },
    { 12, 20, 0, 5, 1 },
    { 13, 1, 0, 5, 1 },
    { 0, 0, 0, 5, 0 },
};
NPCScriptStep flipSwitch[3] = {
    { 2, 20, 0, 5, 1 },
    { 11, 20, 0, 5, 1 },
    { 0, 0, 0, 5, 0 },
};
NPCScriptStep disarmBomb[3] = {
    { 18, 400, 0, 5, 1 },
    { 17, 20, 0, 5, 1 },
    { 0, 0, 0, 5, 0 },
};
NPCScriptStep grenade[4] = {
    { 16, 5, 0, 5, 1 },
    { 9, 32767, 0, 5, 1 },
    { 16, 5, 0, 5, 1 },
    { 0, 0, 0, 5, 0 },
};
static s16 mNPCXATracks[134] = {
    0x23D, 0x23E, 0x23F, 0x240, 0x23D, 0x23E, 0x23F, 0x240, 0x23C, 0x0, 0x1C9, 0x1CD,
    0x1D1, 0x1E9, 0x1E1, 0x201, 0x1C1, 0x1C5, 0x1C9, 0x1CD, 0x1D1, 0x0, 0x1F5, 0x0,
    0x1DD, 0x1F9, 0x103, 0x104, 0x105, 0x106, 0x102, 0x0, 0x107, 0x10F, 0x113, 0x0,
    0x109, 0x10B, 0x10D, 0x0, 0x109, 0x10B, 0x10D, 0x0, 0x118, 0x0, 0x183, 0x184,
    0x185, 0x0, 0x181, 0x182, 0x141, 0x142, 0x143, 0x144, 0x145, 0x14A, 0x14B, 0x17F,
    0x180, 0x0, 0x13F, 0x140, 0x13D, 0x13E, 0x153, 0x0, 0x150, 0x15E, 0x150, 0x15E,
    0xAC, 0xAD, 0xAE, 0x0, 0xAA, 0xAB, 0x12D, 0x12E, 0x12F, 0x0, 0x12B, 0x12C,
    0x13C, 0x0, 0x138, 0x0, 0x138, 0x0, 0x11A, 0x11B, 0x11C, 0x11D, 0x11E, 0x11F,
    0x119, 0x0, 0x1A4, 0x1A5, 0x1A2, 0x0, 0x1A6, 0x0, 0x1B0, 0x1B7, 0x1BD, 0x1BF,
    0x1B0, 0x1B7, 0x1BD, 0x1BF, 0x1A8, 0x1B9, 0x1B3, 0x0, 0x299, 0x29E, 0x296, 0x297,
    0x298, 0x0, 0x23D, 0x23E, 0x23F, 0x240, 0x290, 0x0, 0x28F, 0x290, 0x293, 0x294,
    0x295, 0x0,
};
static NPCXALines mNPCXALines[11][6] = {
    { { &mNPCXATracks[0], 4 }, { &mNPCXATracks[4], 5 }, { NULL, 2 }, { NULL, 2 }, { NULL, 2 }, { NULL, 2 } },
    { { &mNPCXATracks[10], 6 }, { &mNPCXATracks[16], 5 }, { &mNPCXATracks[22], 1 }, { NULL, 2 }, { NULL, 2 }, { &mNPCXATracks[24], 2 } },
    { { &mNPCXATracks[26], 4 }, { &mNPCXATracks[30], 1 }, { &mNPCXATracks[32], 3 }, { &mNPCXATracks[36], 3 }, { &mNPCXATracks[40], 3 }, { &mNPCXATracks[44], 1 } },
    { { &mNPCXATracks[46], 3 }, { &mNPCXATracks[50], 2 }, { NULL, 2 }, { NULL, 2 }, { NULL, 2 }, { NULL, 2 } },
    { { &mNPCXATracks[52], 9 }, { &mNPCXATracks[62], 2 }, { &mNPCXATracks[64], 3 }, { &mNPCXATracks[68], 2 }, { &mNPCXATracks[70], 2 }, { NULL, 2 } },
    { { &mNPCXATracks[72], 3 }, { &mNPCXATracks[76], 2 }, { NULL, 2 }, { NULL, 2 }, { NULL, 2 }, { NULL, 2 } },
    { { &mNPCXATracks[78], 3 }, { &mNPCXATracks[82], 2 }, { &mNPCXATracks[84], 1 }, { &mNPCXATracks[86], 1 }, { &mNPCXATracks[88], 1 }, { NULL, 2 } },
    { { &mNPCXATracks[90], 6 }, { &mNPCXATracks[96], 1 }, { NULL, 2 }, { NULL, 2 }, { NULL, 2 }, { NULL, 2 } },
    { { &mNPCXATracks[98], 2 }, { &mNPCXATracks[100], 1 }, { &mNPCXATracks[102], 1 }, { &mNPCXATracks[104], 4 }, { &mNPCXATracks[108], 4 }, { &mNPCXATracks[112], 3 } },
    { { &mNPCXATracks[122], 4 }, { &mNPCXATracks[122], 4 }, { NULL, 2 }, { &mNPCXATracks[116], 5 }, { &mNPCXATracks[116], 5 }, { &mNPCXATracks[116], 5 } },
    { { &mNPCXATracks[122], 4 }, { &mNPCXATracks[122], 4 }, { &mNPCXATracks[126], 1 }, { &mNPCXATracks[128], 5 }, { &mNPCXATracks[128], 5 }, { &mNPCXATracks[128], 5 } },
};
u8 bone[4][4] = { { 11, 9, 11, 13 }, { 5, 3, 5, 13 }, { 12, 10, 12, 14 }, { 6, 4, 6, 14 } }; /* fire bones */

/* Wake an NPC up: full awareness, and leave its path unless it is a stationary type */
#define NPC_ALERT(obj, npc)                                                                 \
    {                                                                                      \
        NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 0, 1);                                                \
        if ((npc)->curPoint != (npc)->nextPoint && GOBJ_TYPE((obj)->id) != 2) {             \
            (npc)->flags |= 0x4000000;                                                     \
        }                                                                                  \
    }
void doPointAction(Gobj *obj, s32 kind);
u8 GameSysIsTime(s16 tick, s32 period);
void WeaponSubRound(Gobj *obj);
void WeaponDoFiredCallback(s16 id, s32 weapon);
s32 TargetShoot(Gobj *obj, s32 arg1, s32 arg2);
void EGSAnimGunFlash2(GameObjectAnim *anim, s32 arg1, s32 arg2);
void DamageGOBJ(s16 by, s16 from, s16 id, s16 amount, s32 type);
void NPCIQ(Gobj *obj);
void NPCDeadContactTheLiving(Gobj *dead);
void NPCDropPickupStuff(s32 id);
s32 NPCViewConeCheck(Gobj *obj);
extern s32 gActivationDistance;
void LevelGetGameObjectMatrix(s16 id, MATRIX *m);
void EGSFrameSetMatrix(EGSFrame *frame, s32 arg1, MATRIX *m);
void NPCDoAction(Gobj *obj);
void NPCDoDamage(Gobj *obj);
void NPCActivate(s32 id);
void NPCRestore(s32 id, u8 awareness, s32 flags, u8 point);
extern void (*gObjectInteractionCallback)();
void AnimateGobjRequestAim(Gobj *obj, VECTOR *pos, s32 arg2, s32 arg3);
s32 NPCPickHostageTarget(s32 id, s32 release);
void TargetInitGobj(Gobj *obj, TargetInfo *target, s32 kind, u8 level);
void TargetAcquire(Gobj *obj, s32 arg1);
s32 TargetViewConeCheck(s16 id, VECTOR *from, VECTOR *dir, s32 range, s32 cone, VECTOR *eye);
void NPCListAdd(Gobj *obj);
void MovementAddGobj(Gobj *obj);
void CobjAddBulletCollisionBoxGobj(Gobj *obj, s32 arg1, s32 arg2, s32 arg3);
void CobjAddCollisionBoxGobj(Gobj *obj, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void WeaponReplace(Gobj *obj);
s32 NPCGenerate(s32 genIdx);
void EGSAnimHMDLinkModel(GameObjectAnim *anim, s32 model);
void NPCGobjInit(Gobj *obj);
void MovementGobjInit(Gobj *obj, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void MovementGobjInitCAS(Gobj *obj, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void PhysicsGobjBasicInit(Gobj *obj, s32 arg1, s32 arg2);
void CollisionGobjBasicInit(Gobj *obj, u32 flags, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
u8 EGSDisplayHMDInActiveSector(GameObjectAnim *anim);
void NPCSoundGobj(s32 kind, s32 id, VECTOR *pos, s32 radius);
void NPCDropGun(s32 id);
void NPCPutFireOnNPCShow(s32 id);
void NPCPutFireOnNPCHide(s32 id);
void ParticleNPCFireFade(s16 id);
s32 ParticleNPCFireMove(s16 id, VECTOR *pos, s32 arg2);
s32 NPCCreateGenerator(NPCGenerator *gen, s32 id, s32 path, u32 variant);
s32 EGSDisplayGetFuzzyFoggedOutDistance();
void EGSDisplayTransformWorldPointToScreen(VECTOR *in, void *camera, VECTOR *out);
s32 NPCFindGobjIDForGenerator(void);
s32 NPCFindGeneratorPath(s32 idx);
void EGSFrameSetPosition(EGSFrame *frame, s32 arg1, VECTOR *pos);
void EGSFrameUpdateHierarchy(EGSFrame *frame);
void EGSDisplayHMDCache(GameObjectAnim *anim, s32 arg1);
void MovementRemoveGobj(Gobj *obj);
void CobjRemoveBulletCollisionBoxGobj(Gobj *obj);
void CobjRemoveCollisionBoxGobj(Gobj *obj);
void NPCSetLOSFirstSeen(Gobj *obj, s32 seen, s32 unused);
void NPCListDelete(Gobj *obj);
void npcHostageSetActivation(Gobj *obj, s32 activate);
void NPCGetNumActive(void);
void PickupAddUseMsg(s16 id, s32 arg1);
void NPCIQEveryFrame(Gobj *obj);
void NPCAimAll(Gobj *obj);
void NPCInteractRangeCheck(Gobj *obj);
void NPCDeactivateGenerated(Gobj *obj);
void NPCRecordPlayerSighting(Gobj *obj);
void NPCPlayRandXA(Gobj *obj, s32 kind);
void NPCTryToDeactivate(s32 force, s32 unused1, s32 unused2);
void NPCDamaged(s32 id, s32 by);
void NPCTakeShot(Gobj *obj, s32 arg1);
void ParticleNPCFireShow(s16 id, VECTOR *pos, s32 size);
void InterfaceRemoveNPC(s16 id);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR *a, VECTOR *b, s32 *dist);
void LevelCreateGOBJ(s16 id, void *anims); /* init.ovl */
void PlayerCASInit(Gobj *obj, s32 arg1);
void WeaponDrop(Gobj *obj, s32 arg1);
s32 LevelGetPathInfo(s32 id, s32 *start, PathPoint **path);

/*
 * Walk the active NPCs:
 *     id = NPCGetFirstID();
 *     while (id >= 0) { ...; NPC_NEXT_ID(id, i); }
 */
static inline s32 NPCGetFirstID(void) {
    s32 i;
    s32 id;

    getNPCIndex = 0;
    for (i = 0; i < NPC_SLOTS; i++) {
        id = npcList[i];
        if (id >= 0) {
            getNPCIndex = i + 1;
            return id;
        }
    }
    return id;
}

#define NPC_SCAN_IDS(id, i)                  \
    for (; i < NPC_SLOTS; i++) {             \
        id = npcList[i];                     \
        if (id >= 0) {                       \
            getNPCIndex = i + 1;             \
            break;                           \
        }                                    \
    }
#define NPC_NEXT_ID(id, i) \
    id = -1;               \
    i = getNPCIndex;       \
    NPC_SCAN_IDS(id, i)

/* out = normalize(a - b) in the xz plane */
static inline void VecDiffFlatNorm(VECTOR *out, VECTOR *a, VECTOR *b) {
    out->vx = a->vx - b->vx;
    out->vy = a->vy - b->vy;
    out->vz = a->vz - b->vz;
    out->vy = 0;
    GTEMath_VectorNormal(out, out);
}

void NPCInitData(void) {
    NPCCombatModeCallback(0);
    NPCSetCopDeactivateCallback(0);
    NPCSetInteractEnteredRangeCallback(0);
    NPCSetInteractExitedRangeCallback(0);
    NPCSetInteractOtherCallback(0);
}

void NPCInit(void) {
    s32 i;

    for (i = 0; i < NPC_SLOTS; i++) {
        npcList[i] = -1;
        mInteractInRange[i] = 0;
    }
    NPCNumActive = 0;
    NPCNumActiveTick = 0;
    gNPCLevelAlertFlag = 0;
    mActiveNPCId = -1;
    mStrafingNPCId = -1;
    mGeneratedNPCId = -1;
    mFirstGeneratorNPCId = -1;
    mFaction0AliveCount = 0;
    mFaction1AliveCount = 0;
    mNearestFaction1NPCId = -1;
    mNearestFaction0NPCId = -1;
    copKilledByPCFlag = 0;
    mCopDamagedXAPlayed = 0;
    mNonCopDamagedByPC = 0;
    npcNumGenerators = 0;
    mNPCUnused2 = 0;
    mLosOverridePos.pad = 0;
    npcVisibilityDistance = 0;
    npcGrenadeLandedCheck = 0;
    npcAlertByScream = 0;
    NPCPopRemoveID = -1;
    NPCEndActivationFlag = 0;
}

void NPCPlayRandXA(Gobj *obj, s32 kind) {
    NPC *npc = (obj)->npc;
    s16 *tracks;
    s32 r;
    s32 offset;
    s32 timer;

    if (npc->xaTimer == 0) {
        tracks = mNPCXALines[npc->voice][kind].tracks;
        if (tracks != NULL) {
            r = rand() % mNPCXALines[npc->voice][kind].count;
            offset = 0;
            if (npc->voice == 1) {
                offset = obj->id & 3;
            }
            SysPlayXA(tracks[r] + offset, (s32)obj, 0);
            timer = (rand() & 0x3F) - 0x40;
            npc->xaTimer = timer;
            if (npc->voice >= 2) {
                npc->xaTimer = (u8)timer >> 1;
            }
        }
    }
}

void NPCInitHostageTaker(s32 id) {
    Gobj *cur = gameObjectsInfo[id].runtime;
    NPC *npc = (cur)->npc;
    s32 flags = npc->flags;
    s32 ref;
    GameObjectHealth *health;
    Gobj *taker = cur;

    if (!(flags & 0x1000000)) {
        npc->flags = flags | 0x10;
        (cur)->npc->flags |= 0x1000000;
        cur->activationRange = EGSDisplayGetFuzzyFoggedOutDistance() + 0x40;
    } else {
        npc->flags = flags & ~0x10;
        (cur)->npc->flags &= ~0x1000000;
        NPCSound(5, &cur->move->translation.cur.pos, 32000, cur->id);
    }
    (taker)->npc->nameMsgId = 99;
    taker->target->targetId = gameObjectsInfo[cur->id].refId;
    do {
    next:
        ref = gameObjectsInfo[cur->id].refId;
        if (ref >= 0) {
            cur = gameObjectsInfo[ref].runtime;
            npc = (cur)->npc;
            if (npc != NULL) {
                if (cur->healthInfo->health > 0) {
                    if (!(npc->flags & 0x1000000)) {
                        npc->flags |= 0x1000000;
                    } else {
                        npc->flags &= ~0x1000000;
                    }
                    if ((cur)->npc->flags & 0x1000000) {
                        (cur)->npc->flags |= 0x8000000;
                        cur->activationRange = 0xFF;
                        cur->flags23 |= GOBJ_FLAG23_DISABLED;
                        health = cur->healthInfo;
                        health->armor = 50;
                        health->health = 50;
                    } else {
                        (cur)->npc->flags &= ~0x8000000;
                        CASRequestAction(cur->id, 0x56);
                        cur->flags23 = (cur->flags23 & ~GOBJ_FLAG23_ALWAYS_ACTIVE) | 8;
                    }
                    (cur)->npc->nameMsgId &= ~1;
                    (cur)->npc->awareness = NPC_AWARE_NONE;
                    (cur)->npc->pathTicks = 0;
                    (cur)->npc->flags |= 8;
                    (cur)->npc->flags |= NPC_FLAG_SCRIPT_SHOOT;
                }
                goto next;
            }
        }
    } while (0);
}

void npcHostageSetActivation(Gobj *obj, s32 activate) {
    s32 ref;

    if ((obj)->npc->flags & NPC_FLAG_HOSTAGE_TAKER) {
    next:
        ref = gameObjectsInfo[obj->id].refId;
        if (ref >= 0) {
            obj = gameObjectsInfo[ref].runtime;
            if (obj->npc != NULL) {
                if (obj->healthInfo->health > 0) {
                    if (activate) {
                        obj->flags23 = (obj->flags23 & ~GOBJ_FLAG23_DISABLED) | 1;
                        GSActivateGameObject(obj, gCamera->display, 0);
                    } else {
                        obj->flags23 = (obj->flags23 & ~GOBJ_FLAG23_ALWAYS_ACTIVE) | 2;
                        GSDeactivateGameObject(obj, gCamera->display, 0);
                    }
                }
                goto next;
            }
        }
    }
}

s32 NPCPickHostageTarget(s32 id, s32 release) {
    Gobj *obj = gameObjectsInfo[id].runtime;
    Gobj *hostage;
    s32 target = -1;
    s32 ref;
    s32 flags;

    if (*(u8 *)&gameObjectsInfo[obj->id].flags24 != 0
        || ((flags = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GRENADES || (flags & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GAS_GRENADES) {
        hostage = obj;
        mActiveNPCId = id;
        do {
        next:
            ref = gameObjectsInfo[hostage->id].refId;
            if (ref >= 0) {
                hostage = gameObjectsInfo[ref].runtime;
                if (hostage->npc != NULL && hostage->healthInfo->health > 0) {
                    target = ref;
                } else {
                    goto next;
                }
            }
        } while (0);
        if (target < 0 && release) {
            (obj)->npc->flags &= ~1;
            (obj)->npc->flags &= ~NPC_FLAG_HOSTAGE_TAKER;
            (obj)->npc->flags &= ~0x1000000;
            target = gPlayerOffset;
            NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 1, 1);
            NPCRecordPlayerSighting(obj);
        }
    }
    return target;
}

void NPCShootHostage(s32 id) {
    Gobj *obj = gameObjectsInfo[id].runtime;

    (obj)->npc->flags |= 1;
    NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 1, 0);
    (obj)->npc->flags &= ~NPC_FLAG_SCRIPT_SHOOT;
}

/* xz dot product; the inline keeps &mRetreatDir a constant, so the loop in NPCPickNPCTarget
 * has no address pseudo to hoist */
static inline s32 VecDotXZ(VECTOR *a, VECTOR *b) {
    return a->vx * b->vx + a->vz * b->vz;
}

/* The first NPC scans are open-coded (NPC_SCAN_IDS with their own counter j) so they load
 * straight into id; `best` is addressable and initialised first; the D_8011015x stores come
 * before the best reloads; the early cop return shares the gPlayerOffset tail (goto player). */
s32 NPCPickNPCTarget(s32 self) {
    s32 best = 0x7FFFFFF;
    s32 copBest = 0x7FFFFFF;
    Gobj *obj = gameObjectsInfo[self].runtime;
    NPC *npc = (obj)->npc;
    s32 target = obj->target->targetId;
    s32 cop2Best = 0x7FFFFFF;
    VECTOR pos;
    s32 dist;
    s32 dist2;
    s32 d3;
    s32 d4;
    s32 id;
    s32 i;
    s32 j;
    Gobj *o;

    if (gSysInfo.level == LEVEL_WHOUSE) {
        if (obj->healthInfo->health > 0) {
            if (target < 0) {
                o = NULL;
            } else {
                o = gameObjectsInfo[target].runtime;
            }
            if (npc->flags & 0x2000000) {
                if (o == NULL || o->healthInfo->health <= 0 || (o->npc != NULL && !((o)->npc->flags & NPC_FLAG_ACTIVE))) {
                    target = -1;
                    npc->flags &= ~0x2000000;
                }
            } else {
                pos = obj->move->translation.cur.pos;
                getNPCIndex = 0;
                j = 0;
                NPC_SCAN_IDS(id, j)
                mFaction0AliveCount = 0;
                mFaction1AliveCount = 0;
                target = -1;
                if (npc->pcDist <= 480) {
                    target = gPlayerOffset;
                    best = npc->pcDist;
                }
                while (id >= 0) {
                    o = gameObjectsInfo[id].runtime;
                    if (o->healthInfo->health > 0 && ((o)->npc->flags & 1)) {
                        if (!((o)->npc->nameMsgId & 1)) {
                            mFaction0AliveCount++;
                        } else {
                            mFaction1AliveCount++;
                        }
                        if ((u8)!((obj)->npc->nameMsgId & 1) != (u8)!((o)->npc->nameMsgId & 1)) {
                            EGSGeometry_GetFuzzyDistancePoint2Point(&pos, &o->move->translation.cur.pos, &dist);
                            if (dist < best) {
                                target = id;
                                best = dist;
                            }
                        }
                    }
                    NPC_NEXT_ID(id, i);
                }
                if (target < 0) {
                    target = gPlayerOffset;
                }
            }
            npc->pointStance = 0;
        }
    } else if (gSysInfo.level == LEVEL_CATACOMB) {
        target = -1;
        if (obj->healthInfo->health > 0) {
            VECTOR other;

            mActiveNPCId = obj->id;
            pos = obj->move->translation.cur.pos;
            getNPCIndex = 0;
            j = 0;
            NPC_SCAN_IDS(id, j)
            while (id >= 0) {
                if (id != obj->id) {
                    o = gameObjectsInfo[id].runtime;
                    other = o->move->translation.cur.pos;
                    EGSGeometry_GetFuzzyDistancePoint2Point(&pos, &other, &dist2);
                    if (o->healthInfo->health != -1) {
                        VecDiffFlatNorm(&mRetreatDir, &pos, &other);
                        if ((VecDotXZ(&mRetreatDir, &npc->dir) < 0 || dist2 < 0x1E0) && dist2 < best) {
                            target = id;
                            best = dist2;
                        }
                    }
                }
                NPC_NEXT_ID(id, i);
            }
            npc->pointStance = 0;
            if (target < 0) {
                if (npc->burstShots != 0) {
                    npc->burstShots = 0;
                }
                return target;
            }
        }
    } else if (npc->flags & NPC_FLAG_HOSTAGE_TAKER) {
        target = NPCPickHostageTarget(self, 1);
    } else if (obj->healthInfo->health > 0) {
        VECTOR other;

        npc->alertTimer = 100;
        if (!((obj)->npc->nameMsgId & 1) && mNearestFaction0NPCId == self && copKilledByPCFlag) {
        player:
            target = gPlayerOffset;
        } else {
            other = obj->move->translation.cur.pos;
            getNPCIndex = 0;
            j = 0;
            NPC_SCAN_IDS(id, j)
            mFaction0AliveCount = 0;
            if ((obj)->npc->nameMsgId & 1) {
                if (gSysInfo.level != LEVEL_PARK || (obj->id & 1)) {
                    target = gPlayerOffset;
                    EGSGeometry_GetFuzzyDistancePoint2Point(&other, &gObjPlayer->move->translation.cur.pos, &best);
                } else {
                    target = -1;
                }
            } else {
                target = -1;
            }
            while (id >= 0) {
                o = gameObjectsInfo[id].runtime;
                if (o->healthInfo->health > 0 && ((o)->npc->flags & 1)) {
                    if (!((o)->npc->nameMsgId & 1)) {
                        mFaction0AliveCount++;
                        if ((o)->npc->pcDist < copBest) {
                            mNearestFaction0NPCId = o->id;
                            copBest = (o)->npc->pcDist;
                        }
                        if ((obj)->npc->nameMsgId & 1) {
                            EGSGeometry_GetFuzzyDistancePoint2Point(&other, &o->move->translation.cur.pos, &d3);
                            if (d3 < best) {
                                target = id;
                                best = d3;
                            }
                        }
                    } else {
                        if ((o)->npc->pcDist < cop2Best) {
                            mNearestFaction1NPCId = o->id;
                            cop2Best = (o)->npc->pcDist;
                        }
                        if (!((obj)->npc->nameMsgId & 1)) {
                            EGSGeometry_GetFuzzyDistancePoint2Point(&other, &o->move->translation.cur.pos, &d4);
                            if (d4 < best) {
                                target = id;
                                best = d4;
                            }
                        }
                    }
                }
                NPC_NEXT_ID(id, i);
            }
            if (target < 0) {
                if (((obj)->npc->nameMsgId & 1) || !copKilledByPCFlag) {
                    npcRequestKneelRelease(obj);
                    npc->burstShots = 0;
                    npc->pathTicks = 0;
                } else {
                    goto player;
                }
            }
        }
    }
    return target;
}

void NPCDamaged(s32 id, s32 by) {
    Gobj *obj;
    Gobj *attacker;

    if (id >= 0 && by >= 0) {
        obj = gameObjectsInfo[id].runtime;
        attacker = gameObjectsInfo[by].runtime;
        if (obj->kind == GOBJ_KIND_NPC && (attacker->kind == GOBJ_KIND_PLAYER || attacker->kind == GOBJ_KIND_NPC)) {
            obj->target->targetId = by;
            (obj)->npc->flags |= 0x2000000;
        }
    }
}

void NPCSound(s32 kind, VECTOR *pos, s32 radius, s32 srcId) {
    s32 id;
    s32 i;
    Gobj *obj;
    NPC *npc;
    s32 dist;

    id = NPCGetFirstID();
    if (radius >= 0xC80 || kind == 0) {
        while (id >= 0) {
            if (id != srcId) {
                npc = (gameObjectsInfo[id].runtime)->npc;
                npc->soundRadius = radius;
                npc->soundKind = kind;
            }
            NPC_NEXT_ID(id, i);
        }
    } else {
        while (id >= 0) {
            if (id != srcId) {
                obj = gameObjectsInfo[id].runtime;
                npc = (obj)->npc;
                if (npc->soundRadius == 0 && npc != NULL) {
                    EGSGeometry_GetFuzzyDistancePoint2Point(pos, &obj->move->translation.cur.pos, &dist);
                    if (dist < radius) {
                        npc->soundRadius = radius;
                        npc->soundKind = kind;
                    }
                }
            }
            NPC_NEXT_ID(id, i);
        }
    }
}

void NPCSoundFromPC(s32 kind, s32 radius) {
    s32 id;
    s32 i;
    NPC *npc;

    if (radius > 35000) {
        radius = 35000;
    }
    id = NPCGetFirstID();
    while (id >= 0) {
        npc = (gameObjectsInfo[id].runtime)->npc;
        if (npc != NULL && npc->soundRadius < radius && npc->pcDist < radius) {
            npc->soundRadius = radius;
            npc->soundKind = kind;
        }
        NPC_NEXT_ID(id, i);
    }
}

void NPCSoundGobj(s32 kind, s32 id, VECTOR *pos, s32 radius) {
    Gobj *obj;

    if (id >= 0) {
        obj = gameObjectsInfo[id].runtime;
        if (id == gPlayerOffset) {
            if (kind != 1) {
                NPCSoundFromPC(3, radius);
                return;
            }
            kind = 3;
        } else if (kind == 4) {
            (obj)->npc->soundRadius = radius;
            (obj)->npc->soundKind = kind;
        }
        if (id == gPlayerOffset || (obj->npc != NULL && (!((obj)->npc->flags & 1) || obj->target->targetId == gPlayerOffset))) {
            if (pos == NULL) {
                pos = &obj->move->translation.cur.pos;
            }
            NPCSound(kind, pos, radius, id);
        }
    }
}

void NPCRegPCSound(s16 id) {
    if (id == gPlayerOffset && !(gExeTick & 7) && gObjPlayer->cas->active != 2) {
        NPCSoundFromPC(2, 0x1E0);
    }
}

void NPCGobjInit(Gobj *obj) {
    NPC *npc = (obj)->npc;
    VECTOR pos;
    s32 start;
    s32 f;
    s32 refId;
    Gobj *ref;
    s32 type;
    u8 kind;
    s32 level;
    s32 w;
    s32 t;

    obj->kind = GOBJ_KIND_NPC;
    npc->curPoint = 0xFF;
    npc->actionPoint = 0xFF;
    npc->shotDelay = 20;
    npc->pcDist = 2400;
    npc->flags = 0;
    npc->nextPoint = 0;
    npc->dir.vz = 0;
    npc->dir.vy = 0;
    npc->dir.vx = 0;
    npc->moveMode = 5;
    LevelGetPathInfo(obj->id, &start, &mPath);
    if (mPath == NULL) {
        start = 99;
    } else if (start < 0) {
        start = 2;
    } else if (start >= 99) {
        start = 98;
    }
    npc->nameMsgId = start;
    npc->awareness = NPC_AWARE_NONE;
    npc->alertTimer = 100;
    npc->soundRadius = 0;
    npc->voice = 0;
    w = NPC_WEAPON(obj->id, f);
    t = gWeaponInfo[w].clipSize;
    npc->burstShots = 0;
    npc->restoreTick = 0;
    npc->shots = t;
    if (obj->id == gPlayerOffset || (GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_FLAK_JACKET)) {
        if (GOBJ_TYPE(obj->id) != GOBJ_TYPE_NPC_BOSS) {
            obj->healthInfo->armor = 600;
        } else {
            obj->healthInfo->armor = 2400;
        }
    }
    npc->pathTicks = 0;
    npc->actionTimer = 0;
    npc->scriptStep = 0;
    npc->flags |= NPC_FLAG_NEXT_POINT;
    NPCUninitSlot(obj);
    pos.vx = mPath->x;
    pos.vy = mPath->y;
    pos.vz = mPath->z;
    gameObjectsInfo[obj->id].matrix.t[0] = pos.vx;
    gameObjectsInfo[obj->id].matrix.t[1] = -pos.vy;
    gameObjectsInfo[obj->id].matrix.t[2] = pos.vz;
    if (obj->anim->frame->node == NULL) {
        obj->anim->frame->matrix.t[0] = pos.vx;
        obj->anim->frame->matrix.t[1] = -pos.vy;
        obj->anim->frame->matrix.t[2] = pos.vz;
    } else {
        EGSFrameSetPosition(obj->anim->frame, 0, &pos);
    }
    EGSFrameUpdateHierarchy(obj->anim->frame);
    npc->groundY = pos.vy;
    npc->pointStance = (u8)mPath->flags >> 4;
    obj->anim->unk00[0xB] &= ~0x20;
    if ((GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_DISABLED) && (GOBJ_TYPE(obj->id) != GOBJ_TYPE_SUBJECT || gSysInfo.level != LEVEL_WHOUSE)) {
        obj->flags23 |= GOBJ_FLAG23_DISABLED;
    } else {
        obj->flags23 &= ~GOBJ_FLAG23_DISABLED;
    }
    npc->xaTimer = rand() | 0xC0;
    if (GOBJ_TYPE(obj->id) != GOBJ_TYPE_BOSS) {
        PlayerCASInit(obj, gWeaponInfo[NPC_WEAPON(obj->id, f)].holdType);
    }
    npc->casAction = 0;
    refId = gameObjectsInfo[obj->id].refId;
    if (refId >= 0 && (ref = gameObjectsInfo[refId].runtime) != NULL) {
        type = GOBJ_TYPE(ref->id);
        if (type == GOBJ_TYPE_BOMB) {
            npc->nameMsgId = 0;
            npc->voice = 1;
            npc->flags |= 8;
        } else if ((obj)->npc->nameMsgId != 2 && (type == 0x37 || type == 0x2C)) {
            npc->flags |= 0x20000000;
        }
    }
    kind = npc->nameMsgId;
    if (kind < 2) {
        npc->nameMsgId = kind + 98;
        npc->flags |= 1;
        NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 1, 0);
        if (!((obj)->npc->nameMsgId & 1) && gSysInfo.level == LEVEL_SUBWAY) {
            npc->voice = 1;
        }
    } else {
        if (kind == 3) {
            npc->nameMsgId = 90;
            LevelSetLevelSpecificNpcID(obj->id);
        }
        if (npc->nameMsgId == 4) {
            npc->nameMsgId = 91;
            LevelSetLevelSpecificNpcID2(obj->id);
        }
        if (gSysInfo.level == LEVEL_SILO) {
            npc->voice = 8;
        }
        level = ((s32)GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_ALERT_LEVEL) >> 8;
        if (level >= 2) {
            NPCSetAwarenessLevel(obj, level - 1, 1, 0);
        }
    }
    if ((gSysInfo.level == LEVEL_CHURCH || gSysInfo.level == LEVEL_CHURCH2) && GOBJ_TYPE(obj->id) == GOBJ_TYPE_SUBJECT) {
        npc->voice = 9;
    }
    if (GOBJ_TYPE(obj->id) == GOBJ_TYPE_SCIENTIST) {
        npc->voice = 10;
    }
}

void NPCPutFireOnNPCShow(s32 id) {
    VECTOR pos;
    s32 size;
    s32 i;
    Gobj *obj = gameObjectsInfo[id].runtime;

    for (i = 0; i < 4; i++) {
        size = 0x400;
        if (!(i & 1)) {
            size = 0x200;
        }
        pos.vx = obj->anim->frames[bone[i][0]]->matrix.t[0];
        pos.vy = obj->anim->frames[bone[i][0]]->matrix.t[1];
        pos.vz = obj->anim->frames[bone[i][0]]->matrix.t[2];
        pos.vy = -pos.vy;
        ParticleNPCFireShow(obj->id | (i << 12), &pos, size);
    }
    if (obj->npc != NULL) {
        (obj)->npc->flags |= 4;
        if (obj->id != gTaserGobjID) {
            CASRequestAction(obj->id, 0x4F);
        }
    }
}

void NPCPutFireOnNPCHide(s32 id) {
    s32 i;
    Gobj *obj = gameObjectsInfo[id].runtime;

    for (i = 0; i < 4; i++) {
        ParticleNPCFireHide(obj->id | (i << 12));
    }
    if (obj->npc != NULL) {
        (obj)->npc->flags &= ~4;
    }
}

void NPCPutFireOnNPCMove(s32 id) {
    Gobj *obj = gameObjectsInfo[id].runtime;
    s32 done = 0;
    s32 i;
    s32 last;
    VECTOR pos;
    s16 pid;

    if (obj->npc != NULL) {
        if (!((obj)->npc->flags & 4)) {
            NPCPutFireOnNPCShow(id);
        }
        if (obj->healthInfo->health != -1) {
            (obj)->npc->alertTimer = 100;
            if (!gPlayerOnFireFlag && (obj)->npc->pcDist < 0x80) {
                SysPostMessage(MSG_DAMAGED, 4, GOBJ_ID_666, gPlayerOffset, 0, 0, 0, 0);
            }
        }
        last = (gExeTick + id) & 3;
        i = last;
    } else {
        i = 0;
        last = 3;
    }
    for (; i <= last; i++) {
        pos.vx = obj->anim->frames[bone[i][rand() & 3]]->matrix.t[0];
        pos.vy = obj->anim->frames[bone[i][rand() & 3]]->matrix.t[1];
        pos.vz = obj->anim->frames[bone[i][rand() & 3]]->matrix.t[2];
        pos.vy = -pos.vy;
        pid = id | (i << 12);
        done = ParticleNPCFireMove(pid, &pos, 0);
        if (obj->healthInfo->health == -1 || (id == gPlayerOffset && gPlayerOnFireFlag == 2)) {
            ParticleNPCFireFade(pid);
        }
    }
    if (done && obj->npc != NULL) {
        (obj)->npc->flags &= ~2;
    }
}

void NPCDeadContactTheLiving(Gobj *dead) {
    s32 id;
    s32 i;
    Gobj *obj;
    NPC *npc;
    s32 dist;
    VECTOR *pos = &dead->move->translation.cur.pos;

    id = NPCGetFirstID();
    while (id >= 0) {
        obj = gameObjectsInfo[id].runtime;
        if (obj->healthInfo->health > 0) {
            npc = (obj)->npc;
            if (npc != NULL) {
                EGSGeometry_GetFuzzyDistancePoint2Point(&obj->move->translation.cur.pos, pos, &dist);
                if (dist < 0x1E0 && npc->awareness != NPC_AWARE_ALERT) {
                    NPCSetAwarenessLevel(obj, NPC_AWARE_SUSPICIOUS, 0, 1);
                }
            }
        }
        NPC_NEXT_ID(id, i);
    }
}

s32 npcRequestKneel(Gobj *obj) {
    CASState *cas = obj->cas;
    NPC *npc = (obj)->npc;
    s32 ok = 0;

    if (!(cas->flags & 0x80) && cas->active != 2 && npc->nameMsgId >= 11 && GOBJ_TYPE(obj->id) != GOBJ_TYPE_SUBJECT
        && !npcGrenadeLandedCheck && !(npc->flags & NPC_FLAG_KNEEL_REQUESTED) && obj->target->targetId >= 0) {
        CASRequestAction(obj->id, 0xA);
        ok = 1;
        npc->flags |= NPC_FLAG_KNEEL_REQUESTED;
    }
    return ok;
}

s32 npcRequestKneelRelease(Gobj *obj) {
    NPC *npc = (obj)->npc;
    s32 ok = 0;

    if (obj->cas->active == 2 && GOBJ_TYPE(obj->id) != GOBJ_TYPE_SUBJECT && !(npc->flags & NPC_FLAG_KNEEL_REQUESTED)) {
        CASRequestAction(obj->id, 0xB);
        ok = 1;
        npc->flags |= NPC_FLAG_KNEEL_REQUESTED;
    }
    return ok;
}

void npcGrenadeLanded(s32 which) {
    s32 safe;
    Gobj *obj;
    s32 id;
    s32 i;
    VECTOR *grenade;
    s32 dist;
    NPC *npc;

    if (!(npcGrenadeLandedCheck & (which + 1))) {
        safe = 1;
        obj = NULL;
        grenade = &mGrenadeGobj[which]->move->translation.cur.pos;
        id = NPCGetFirstID();
        while (id >= 0) {
            obj = gameObjectsInfo[id].runtime;
            if (obj->healthInfo->health > 0 && (obj)->npc->awareness != NPC_AWARE_NONE) {
                EGSGeometry_GetFuzzyDistancePoint2Point(&obj->move->translation.cur.pos, grenade, &dist);
                if (dist < 0xA00) {
                    npc = (obj)->npc;
                    npc->pathTicks = 0;
                    npc->flags = (npc->flags | 0x4000000) & ~0x800000;
                    npcRequestKneelRelease(obj);
                    if (dist < 0x280) {
                        safe--;
                    }
                }
            }
            NPC_NEXT_ID(id, i);
        }
        npcAlertByScream = 0;
        npcGrenadeLandedCheck |= which + 1;
        if (which == 0 && !(rand() & 1) && safe >= 0 && safe == 0 && (obj)->npc->voice == 0) {
            if (!(rand() & 1)) {
                SysPlayXA(0x27B, (s32)obj, 0);
            } else {
                SysPlayXA(0x23A, (s32)obj, 0);
            }
        }
    }
}

/* K&R definition: some callers leave out the path. The two do-while(0) wrappers (range, name) only
 * raise range/npc global-alloc priority (flow.c loop-depth ref weight) to get the s-reg order. */
s32 NPCPointIQ(obj, path)
Gobj *obj;
PathPoint *path;
{
    VECTOR pt;
    s32 dist;
    s32 best;
    s32 d2;
    NPC *npc = (obj)->npc;
    VECTOR *goal = &npc->lastSeenPos;
    s32 range = 0;
    s32 skipKind = -1;
    s32 next;
    s32 cur;
    u32 kind;
    s32 i;
    s32 j;
    s32 k;
    s32 link;
    s32 link2;
    s32 start;
    u8 name;

    if (npcGrenadeLandedCheck) {
        if (npcGrenadeLandedCheck & 1) {
            EGSGeometry_GetFuzzyDistancePoint2Point(&mGrenadeGobj[0]->move->translation.cur.pos, &mNPCPos, &dist);
            if (dist < 0xA00) {
                goal = &mGrenadeGobj[0]->move->translation.cur.pos;
                do {
                    range = 0x780;
                } while (0);
            }
        } else if (npcGrenadeLandedCheck & 2) {
            EGSGeometry_GetFuzzyDistancePoint2Point(&mGrenadeGobj[1]->move->translation.cur.pos, &mNPCPos, &dist);
            if (dist < 0x500) {
                goal = &mGrenadeGobj[1]->move->translation.cur.pos;
                range = 0x3C0;
            }
        }
    } else if (npcAlertByScream) {
        EGSGeometry_GetFuzzyDistancePoint2Point(&grenadePos, &mNPCPos, &dist);
        if (dist < 0x3C0) {
            range = 32000;
            goal = &grenadePos;
        }
    }
    if (range == 0) {
        do {
            name = npc->nameMsgId;
        } while (0);
        if (name < 10) {
            range = 32000;
        } else if (npc->flags & 1) {
            if (gSysInfo.level == LEVEL_CATACOMB) {
                return path[npc->curPoint].links[0];
            }
            if (obj->target->targetId >= 0) {
                goal = &gameObjectsInfo[obj->target->targetId].runtime->move->translation.cur.pos;
                range = 32;
            } else {
                range = 32000;
            }
        } else {
            range = 32;
            if (npc->awareness != NPC_AWARE_SUSPICIOUS && gameObjectsInfo[gPlayerOffset].runtime->healthInfo->health > 0) {
                range = (100 - name) << 5;
            }
        }
    } else {
        mGrenadeGoalMidpoint.vx = (goal->vx + mPCPos.vx) >> 1;
        mGrenadeGoalMidpoint.vy = goal->vy;
        mGrenadeGoalMidpoint.vz = (goal->vz + mPCPos.vz) >> 1;
        goal = &mGrenadeGoalMidpoint;
    }
    next = npc->curPoint;
    pt.vx = path[next].x;
    pt.vy = path[next].y;
    pt.vz = path[next].z;
    EGSGeometry_GetFuzzyDistancePoint2Point(&pt, goal, &best);
    best = __builtin_abs(best - range);
    cur = next;
    if (((path[next].flags & 0xF00) >> 8) == 7) {
        skipKind = 7;
    }
    for (i = 0; i < 3; i++) {
        link = *(path[cur].links + i);
        kind = (path[link].flags & 0xF00) >> 8;
        if (link >= 0 && link != cur && kind != 1 && kind != skipKind) {
            pt.vx = path[link].x;
            pt.vy = path[link].y;
            pt.vz = path[link].z;
            EGSGeometry_GetFuzzyDistancePoint2Point(&pt, goal, &dist);
            dist = __builtin_abs(dist - range);
            for (j = 0; j < 3; j++) {
                link2 = *(path[link].links + j);
                if (link2 >= 0 && link2 != cur && link2 != link && link2 != 1 && link2 != skipKind) {
                    pt.vx = path[link2].x;
                    pt.vy = path[link2].y;
                    pt.vz = path[link2].z;
                    EGSGeometry_GetFuzzyDistancePoint2Point(&pt, goal, &d2);
                    d2 = __builtin_abs(d2 - range);
                    if (d2 < dist) {
                        dist = d2;
                    }
                }
            }
            if (dist < best) {
                next = link;
                best = dist;
                npc->flags &= ~0x40000;
            }
        }
    }
    if (next == cur) {
        if (GOBJ_TYPE(obj->id) == GOBJ_TYPE_SCIENTIST && obj->healthInfo->health < obj->healthInfo->armor && obj->id != gPlayerOffset
            && !(GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_FLAK_JACKET)
            && *(u8 *)&gameObjectsInfo[obj->id].flags24 == 0
            && (GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GRENADES
            && (GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GAS_GRENADES && !(npc->flags & 0x8000000)) {
            CASRequestAction(obj->id, 0x55);
        }
    }
    if (next == cur || next == npc->nextPoint) {
        if (npc->flags & 2) {
            DamageGOBJ(-1, -1, obj->id, 0x7FFF, 0x4C);
            return next;
        }
        if (npc->awareness == NPC_AWARE_SUSPICIOUS) {
            start = rand() & 3;
            for (i = 0; i < 3; i++) {
                k = start + i;
                if (k >= 3) {
                    k -= 3;
                }
                link = *(path[cur].links + k);
                kind = (path[link].flags & 0xF00) >> 8;
                if (link >= 0 && link != cur && kind != 1 && kind != 7) {
                    next = link;
                    npc->flags |= 0x40000;
                }
            }
            if (next == cur || next == npc->nextPoint) {
                NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 1, 0);
            }
            return next;
        }
        if (npc->awareness == NPC_AWARE_ALERT && range <= 0x3C0 && !(obj->target->flags & 2)) {
            VECTOR away;
            VECTOR to;

            away.vx = goal->vx - mNPCPos.vx;
            away.vy = goal->vy - mNPCPos.vy;
            away.vz = goal->vz - mNPCPos.vz;
            for (i = 0; i < 3; i++) {
                link = *(path[cur].links + i);
                kind = (path[link].flags & 0xF00) >> 8;
                if (link >= 0 && link != cur && kind != 1 && kind != skipKind) {
                    pt.vx = path[link].x;
                    pt.vy = path[link].y;
                    pt.vz = path[link].z;
                    to.vx = goal->vx - pt.vx;
                    to.vy = goal->vy - pt.vy;
                    to.vz = goal->vz - pt.vz;
                    if (to.vx * away.vx + to.vz * away.vz < 0) {
                        next = link;
                        npc->flags |= 0x40000;
                        break;
                    }
                }
            }
        }
    }
    return next;
}

s32 NPCPickNextPoint(Gobj *obj, PathPoint *path, s32 cur) {
    NPC *npc = (obj)->npc;
    s32 next = -1;
    s32 link;
    u32 kind;

    if (npc->awareness == NPC_AWARE_NONE || GOBJ_TYPE(obj->id) == GOBJ_TYPE_NPC_BOSS) {
        link = path[cur].links[0];
        kind = (path[link].flags & 0xF00) >> 8;
        if (link >= 0 && kind != 1 && kind != 7) {
            next = link;
        }
    } else {
        next = NPCPointIQ(obj, path);
    }
    if (next >= 0) {
        if (npc->curPoint != next) {
            npc->nextPoint = npc->curPoint;
            npc->curPoint = next;
            npc->actionPoint = 0xFF;
            return 1;
        }
        return 0;
    }
    return 0;
}

void NPCRethinkNextPoint(Gobj *obj, PathPoint *path) {
    NPC *npc = (obj)->npc;
    u8 next;
    u8 cur;

    if (!(npc->flags & 0x408)) {
        if (!(npc->flags & NPC_FLAG_NEXT_POINT)) {
            if (NPCPointIQ(obj, path) == npc->nextPoint) {
                next = npc->nextPoint;
                cur = npc->curPoint;
                npc->actionPoint = 0xFF;
                npc->curPoint = next;
                npc->nextPoint = cur;
                npc->dir.vx = -npc->dir.vx;
                npc->dir.vz = -npc->dir.vz;
            }
        } else {
            npc->pathTicks = 0;
        }
    }
}

void NPCRecordPlayerSighting(Gobj *obj) {
    NPC *npc = (obj)->npc;

    if (obj->healthInfo->health > 0 && (npc->awareness != NPC_AWARE_SUSPICIOUS || (obj->target->flags & 2))) {
        npc->lastSeenPos = mPCPos;
        npc->alertTimer = 100;
    }
}

void NPCSetAwarenessLevel(Gobj *obj, s32 level, s32 unused, s32 notify) {
    NPC *npc = (obj)->npc;
    s32 flags = npc->flags;

    if ((obj->healthInfo->health <= 0 || !(flags & 8)) && !npcPCInvisibleFlag) {
        NPCRecordPlayerSighting(obj);
        if (level != npc->awareness) {
            if (notify && level == 2 && mCombatModeCallback != NULL) {
                mCombatModeCallback(obj->id);
            }
            if (level != npc->awareness) {
                if (level == 2 || (flags & 1)) {
                    npc->awareness = NPC_AWARE_ALERT;
                    npcRequestKneelRelease(obj);
                    if (NPCNumActive >= 2 && !(rand() & 3)) {
                        if (npc->flags & NPC_FLAG_SEES_PC) {
                            NPCPlayRandXA(obj, 4);
                        } else {
                            NPCPlayRandXA(obj, 3);
                        }
                    }
                } else {
                    npc->awareness = NPC_AWARE_SUSPICIOUS;
                    npcRequestKneel(obj);
                }
            }
        }
    }
}

void npcSetLevelAlert(void) {
    s32 id;
    s32 i;
    Gobj *obj;

    id = NPCGetFirstID();
    while (id >= 0) {
        obj = gameObjectsInfo[id].runtime;
        if (obj->npc != NULL) {
            NPCSetAwarenessLevel(obj, NPC_AWARE_SUSPICIOUS, 0, 1);
        }
        NPC_NEXT_ID(id, i);
    }
    gNPCLevelAlertFlag = 1;
}

s32 NPCViewConeCheck(Gobj *obj) {
    s32 seen = 0;
    VECTOR *eye = &mPCPos;
    NPC *npc = (obj)->npc;
    VECTOR dir;
    VECTOR tpos;
    s32 dist;
    s32 range;
    s32 cone;
    s32 tid;
    s32 near;

    TargetAcquire(obj, 0);
    dist = npc->pcDist;
    if ((dist < npcVisibilityDistance - 0xA0 || ((npc->flags & 1) && obj->target->targetId != gPlayerOffset))
        && (obj->target->targetId != gPlayerOffset || !gPlayerFlashlight || dist >= 0xA00
            || (seen = 1, !(obj->target->flags & 2)))) {
        cone = 0x400;
        if (npc->awareness == NPC_AWARE_NONE) {
            cone = 0x2AA;
            near = (((npcVisibilityDistance - 0xA0) * 6) >> 4) + 0xA0;
            range = npcVisibilityDistance - near;
        } else {
            range = npcVisibilityDistance - 0xA0;
        }
        if (npc->awareness == NPC_AWARE_ALERT) {
            tid = obj->target->targetId;
            if (tid == gPlayerOffset) {
                dir.vx = npc->lastSeenPos.vx - mNPCPos.vx;
                dir.vy = npc->lastSeenPos.vy - mNPCPos.vy;
                dir.vz = npc->lastSeenPos.vz - mNPCPos.vz;
            } else if (tid >= 0) {
                dir.vx = gameObjectsInfo[tid].runtime->move->translation.cur.pos.vx - mNPCPos.vx;
                dir.vy = gameObjectsInfo[tid].runtime->move->translation.cur.pos.vy - mNPCPos.vy;
                dir.vz = gameObjectsInfo[tid].runtime->move->translation.cur.pos.vz - mNPCPos.vz;
                tpos = gameObjectsInfo[tid].runtime->move->translation.cur.pos;
                eye = &tpos;
            } else {
                dir.vx = (*obj->anim->frames)->matrix.m[0][2];
                dir.vy = (*obj->anim->frames)->matrix.m[1][2];
                dir.vz = (*obj->anim->frames)->matrix.m[2][2];
                dir.vy = -dir.vy;
                dir.vx = -dir.vx;
                dir.vz = -dir.vz;
            }
        } else {
            dir.vx = obj->anim->frame->matrix.m[0][2];
            dir.vy = obj->anim->frame->matrix.m[1][2];
            dir.vz = obj->anim->frame->matrix.m[2][2];
            dir.vy = 0;
        }
        GTEMath_VectorNormal(&dir, &dir);
        seen = TargetViewConeCheck(obj->id, &mNPCPos, &dir, range, cone, eye);
    }
    if (seen) {
        if (obj->target->flags & 2) {
            NPCRecordPlayerSighting(obj);
        } else {
            seen = 0;
        }
    }
    return seen;
}

void NPCSetShooting(s32 on) {
    mNPCShootingEnabled = on;
}

s32 NPCDebugGetNoDamageFlag(void) {
    return mNPCShootingEnabled == 0;
}

/* The awareness branch reloads npc->flags: the early `npc->moveMode = mode` store sits in the
 * block cse1 skips (AROUND) on its way to the awareness block, and invalidate_skipped_block
 * drops all memory equivalences for it (QImode store).  The 0x40000/0xB tests use the
 * `flags` local, and jump2 cross-jumps the early store into the shared `done` tail. */
u8 NPCGetMoveMode(Gobj *obj) {
    NPC *npc = (obj)->npc;
    u8 mode;
    s32 dist;
    s32 f;
    s32 flags;

    flags = npc->flags;
    if ((flags & 0x40000) && (mode = 6, obj->target->targetId >= 0)) {
        npc->moveMode = mode;
        goto ret;
    }
    if (flags & 0xB) {
        mode = 7;
        if (gSysInfo.level != LEVEL_CATACOMB) {
            goto done;
        }
        dist = 0xC80;
        if (obj->target->targetId >= 0) {
            EGSGeometry_GetFuzzyDistancePoint2Point(&mNPCPos, &gameObjectsInfo[obj->target->targetId].runtime->move->translation.cur.pos,
                                                    &dist);
        }
        if (*(u8 *)&gameObjectsInfo[obj->id].flags24 == 0
            && ((f = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GRENADES && (f & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GAS_GRENADES
            && (dist < 0x1E0 || gObjPlayer->target->threat >= 0xAB8)) {
            mode = 5;
            if (obj->target->targetId < 0) {
                goto retreat;
            }
            goto kneel;
        }
        if (obj->target->targetId < 0 || dist > 0x640) {
        retreat:
            VecDiffFlatNorm(&mRetreatDir, &mNPCPos, &mPCPos);
            if (mRetreatDir.vx * npc->dir.vx + mRetreatDir.vz * npc->dir.vz < 0 || npc->pcDist < 0x140) {
                mMoveModeStance = -1;
                mode = 7;
            } else {
                goto range;
            }
        } else {
        range:
            if (npc->pcDist > 0x640) {
                mode = 5;
            } else {
                mode = 6;
                if (npc->pcDist > 0x280) {
                kneel:
                    mMoveModeStance = 1;
                } else {
                    mode = npc->moveMode;
                }
            }
        }
        if ((*(u8 *)&gameObjectsInfo[obj->id].flags24 == 0
             && ((f = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GRENADES && (f & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GAS_GRENADES)
            || mMoveModeStance < 0) {
            if (mMoveModeStance > 0) {
                if (obj->cas->active != 2 && !(npc->flags & NPC_FLAG_KNEEL_REQUESTED)) {
                    CASRequestAction(obj->id, 0xA);
                    npc->flags |= NPC_FLAG_KNEEL_REQUESTED;
                }
            } else if (mMoveModeStance < 0) {
                npcRequestKneelRelease(obj);
            }
        }
    } else {
        mode = 6;
        if (npc->awareness != NPC_AWARE_NONE) {
            if (npc->pcDist < 800) {
                mode = 7;
                if ((npc->flags & 0x20000) && npc->nameMsgId >= 80 && (obj->id & 1) && !npcGrenadeLandedCheck) {
                    mode = 6;
                }
            } else {
                mode = 7;
            }
        }
    }
done:
    npc->moveMode = mode;
ret:
    return mode;
}

void NPCSetChaseStopFlag(s32 id, s32 stop) {
    Gobj *obj = gameObjectsInfo[id].runtime;
    NPC *npc = (obj)->npc;

    if (stop) {
        npc->flags |= 0x1000000;
    } else {
        npc->flags &= ~0x1000000;
    }
    if (stop) {
        npc->pointStance = 0;
        NPCKneel(obj);
    } else {
        npc->pointStance = 0;
        npc->burstShots = 0;
        NPCStand(obj);
    }
    NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 1, 0);
}

s32 NPCDoNoDamage(void) {
    return 0;
}

void NPCPutAllOnRadar(s32 on) {
    s32 i;
    s32 id;
    Gobj *obj;

    if (on != gNpcAllOnRadarFlag) {
        gNpcAllOnRadarFlag = on;
        id = NPCGetFirstID();
        while (id >= 0) {
            obj = gameObjectsInfo[id].runtime;
            if (!(obj->target->flags & 8)) {
                if (on) {
                    InterfaceAddNPC(obj->id);
                } else {
                    InterfaceRemoveNPC(obj->id);
                }
            }
            NPC_NEXT_ID(id, i);
        }
    }
}

void NPCSetLOSFirstSeen(Gobj *obj, s32 seen, s32 unused) {
    if (((obj->target->flags >> 3) & 1) != seen && GOBJ_TYPE(obj->id) != GOBJ_TYPE_CHOPPER) {
        if (!gNpcAllOnRadarFlag) {
            if (seen) {
                if (obj->healthInfo->health > 0) {
                    InterfaceAddNPC(obj->id);
                }
            } else {
                InterfaceRemoveNPC(obj->id);
            }
        }
        obj->target->flags = (obj->target->flags & ~8) | ((seen & 1) << 3);
    }
}

void doShootingLogic(Gobj *obj, s32 dist) {
    NPC *npc = (obj)->npc;
    s32 shoot = 0;
    s32 flags;
    s32 chance;
    Gobj *victim;
    VECTOR pos;
    s32 d;
    s32 mult;

    if (obj->target->targetId >= 0 && npc->burstShots == 0) {
        if (obj->id != gPlayerOffset) {
            if (*(u8 *)&gameObjectsInfo[obj->id].flags24 == 0
                && ((flags = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GRENADES && (flags & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GAS_GRENADES) {
                return;
            }
        } else if (gCurrentWeapon == 0) {
            return;
        }
        if (npc->pointStance != 1 && gSysInfo.level != LEVEL_PARK2 && obj->healthInfo->health > 0
            && (u32)npc->shotDelay < (u32)(gExeTick - obj->target->lastTick)) {
            if (npc->pointStance == 2) {
                shoot = 1;
            }
            if ((npc->flags & NPC_FLAG_SEES_PC) && obj->target->hitChance > 0) {
                chance = dist;
                if (chance < 21) {
                    chance = 10;
                }
                if (chance >= (rand() & 0x3F) + (rand() & 0x1F)
                    && gameObjectsInfo[gPlayerOffset].runtime->healthInfo->health > 0) {
                    shoot = 1;
                }
            } else if (obj->target->targetId >= 0 && obj->target->losVictim >= 0 && (obj->target->flags & 8)) {
                victim = gameObjectsInfo[obj->target->losVictim].runtime;
                if (victim->healthInfo->health > 0 && victim->npc == NULL) {
                    pos.vx = victim->anim->frame->matrix.t[0];
                    pos.vy = victim->anim->frame->matrix.t[1];
                    pos.vz = victim->anim->frame->matrix.t[2];
                    pos.vy = -pos.vy;
                    EGSGeometry_GetFuzzyDistancePoint2Point(&mNPCPos, &pos, &d);
                    if (d > 0x280) {
                        shoot = 1;
                    }
                }
            }
            if (shoot) {
                mult = 3;
                /* indexed by the object id, not its weapon: probably a bug in the original */
                if (!gWeaponInfo[obj->id].fireMode) {
                    mult = 1;
                }
                npc->burstShots = mult * ((rand() & 3) + 1);
                if (!(obj->cas->flags & 0x20)) {
                    npcRequestKneelRelease(obj);
                }
            }
        }
    }
}

void NPCShoot(Gobj *obj) {
    if ((obj)->npc->flags & NPC_FLAG_SEES_PC) {
        doShootingLogic(obj, 0);
    }
}

VECTOR *getPointActionVector(PathPoint *points, Gobj *obj) {
    VECTOR *v = NULL;
    VECTOR *p;
    NPC *npc = (obj)->npc;
    s32 i;
    s32 link;

    for (i = 0; i < 3; i++) {
        link = ((s8 *)points[npc->curPoint].links)[i];
        if (link >= 0 && ((points[link].flags & 0xF00) >> 8) == 1) {
            /* the do-while(0) ends cse1's block so p->vy/v->vz stay register-based;
             * loop.c then hoists p after the `== 1` constant */
            do {
                p = &mPointActionVector;
            } while (0);
            p->vx = points[link].x;
            p->vy = points[link].y;
            v = p;
            v->vz = points[link].z;
            break;
        }
    }
    if (v == NULL) {
        VECTOR *q = &mPointActionVector; /* local-alloc gives q $a0, so v prefers $a0 */
        q->vx = points[points[npc->curPoint].links[0]].x;
        mPointActionVector.vy = points[points[npc->curPoint].links[0]].y;
        mPointActionVector.vz = points[points[npc->curPoint].links[0]].z;
        v = q;
    }
    return v;
}

s32 getPointActionLink(PathPoint *points, Gobj *obj) {
    s32 found = -1;
    s32 link = -1;
    s32 i;

    for (i = 0; i < 3; i++) {
        if (((s8 *)points[(obj)->npc->curPoint].links)[i] >= 0) {
            link = points[(obj)->npc->curPoint].links[i];
            if (((points[link].flags & 0xF00) >> 8) == 1) {
                found = link;
                break;
            }
        }
    }
    if (found < 0) {
        found = link;
    }
    return found;
}

void NPCPathDeltaToAction(PathPoint *path, Gobj *obj, VECTOR *target, VECTOR *out) {
    VECTOR d;
    MoveInfo *move = obj->move;

    d.vx = target->vx - move->translation.cur.pos.vx;
    d.vy = 0;
    d.vz = target->vz - move->translation.cur.pos.vz;
    GTEMath_VectorNormal(&d, out);
}

void NPCKneel(Gobj *obj) {
    NPC *npc = (obj)->npc;

    if (!npcRequestKneel(obj)) {
        npc->actionTimer = 0;
    }
}

void NPCStand(Gobj *obj) {
    NPC *npc = (obj)->npc;

    if (!npcRequestKneelRelease(obj)) {
        npc->actionTimer = 0;
    }
}

void NPCSwitch(Gobj *obj) {
    s32 switchId = gameObjectsInfo[obj->id].refId;
    Gobj *sw = gameObjectsInfo[switchId].runtime;

    if (sw != NULL && !(sw->flags1 & 0x80)) {
        EGSGeometryFIX_VectorGetAngleFromXZPlane(&(obj)->npc->dir, &obj->move->rotation.next.pos);
        obj->move->rotation.next.pos.vy = ratan2((obj)->npc->dir.vx, (obj)->npc->dir.vz);
        obj->move->rotation.next.pos.vz = 0;
        CASRequestAction(obj->id, 0x2F);
        SysPostMessage(MSG_TOGGLE, 3, obj->id, switchId, 0, 0, 0, 0);
        if (gSysInfo.level == LEVEL_CATACOMB && ((obj)->npc->flags & 1)) {
            (obj)->npc->flags &= ~1;
            (obj)->npc->nameMsgId = 9;
        }
    }
}

void NPCOpenDoor(Gobj *obj) {
    Gobj *door = gameObjectsInfo[gameObjectsInfo[obj->id].refId].runtime;

    if (door != NULL && !(door->flags0 & GOBJ_FLAG0_USED)) {
        EGSGeometryFIX_VectorGetAngleFromXZPlane(&(obj)->npc->dir, &obj->move->rotation.next.pos);
        obj->move->rotation.next.pos.vy = ratan2((obj)->npc->dir.vx, (obj)->npc->dir.vz);
        obj->move->rotation.next.pos.vz = 0;
        CASRequestAction(obj->id, 0x30);
    }
}

void NPCOpenDoorMessage(Gobj *obj) {
    s32 id = obj->id;
    s32 doorId = gameObjectsInfo[id].refId;
    Gobj *door = gameObjectsInfo[doorId].runtime;

    if (door != NULL && !(door->flags0 & GOBJ_FLAG0_USED)) {
        SysPostMessage(MSG_OPEN, 3, id, doorId, 0, 0, 0, 0);
    }
}

void NPCHazmatDone(Gobj *obj) {
    CASRequestAction(obj->id, 0x3F);
    obj->flags23 = (obj->flags23 & ~GOBJ_FLAG23_ALWAYS_ACTIVE) | 8;
    SysPostMessage(MSG_USE_DEVICE, 3, obj->id, gameObjectsInfo[obj->id].refId, 0, 0, 0, 0);
    (obj)->npc->flags |= 0x1000000;
    SysPlayXA((rand() & 4) + 0x219 + (obj->id & 3), (s32)obj, 0);
}

s32 NPCGetGrenadeLink(Gobj *obj) {
    s32 found = -1;
    s32 i;
    s32 link;
    s32 dist;
    NPC *npc = (obj)->npc;

    for (i = 0; i < 3; i++) {
        link = ((s8 *)mPath[npc->curPoint].links)[i];
        if (link >= 0) {
            if ((((link + mPath)->flags & 0xF00) >> 8) == 1) {
                grenadePos.vx = (link + mPath)->x;
                grenadePos.vy = (link + mPath)->y;
                grenadePos.vz = (link + mPath)->z;
                EGSGeometry_GetFuzzyDistancePoint2Point(&mPCPos, &grenadePos, &dist);
                if (dist < 0x300) {
                    found = link;
                    break;
                }
            }
        }
    }
    return found;
}

void NPCThrowGrenade(Gobj *obj) {
    NPC *npc = (obj)->npc;
    s32 f;
    s32 r;
    s32 w;

    if (mGrenadeGobj[1]->flags0 && !(obj->cas->flags & 0x1000000)) {
        if (NPCGetGrenadeLink(obj) >= 0) {
            mGrenadeGobj[1]->flags0 = 0;
            npcGrenadeThrowerID = obj->id;
            npc->burstShots = 0;
            if (grenadePos.vy - mNPCPos.vy < 0x280) {
                grenadePos.vx = mPCPos.vx + (rand() & 0x3F) - 0x1F;
                grenadePos.vz = mPCPos.vz + (rand() & 0x3F) - 0x1F;
            } else {
                grenadePos.vy += 0x80;
            }
            mGrenadeGobj[1]->typeData = (GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GAS_GRENADES ? 19 : 20;
            NPCPathDeltaToAction(mPath, obj, &grenadePos, &npc->dir);
            CASRequestAction(obj->id, 0x3A);
            npc->restoreTick = gExeTick;
            NPCSetLOSFirstSeen(obj, 1, 0);
            r = rand();
            npc->shotDelay = gWeaponInfo[obj->id != gPlayerOffset ? NPC_WEAPON(obj->id, f) : gCurrentWeapon].fireDelay + 20 + (r & 0x1F);
            npc->burstShots = 0;
        } else {
            if ((*(u8 *)&gameObjectsInfo[obj->id].flags24 != 0 ? *(u8 *)&gameObjectsInfo[obj->id].flags24 == 19
                                                                : (GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GRENADES)
                || NPC_WEAPON(obj->id, f) == 20) {
                *(u8 *)&gameObjectsInfo[obj->id].flags24 = grenadeWeaponRestore;
            }
            npc->actionTimer = 0;
        }
    }
}

void NPCRollTowardPath(Gobj *obj) {
    NPC *npc = (obj)->npc;
    s32 link;
    VECTOR target;
    VECTOR cur;

    if (npc->actionTimer == 0x7FFE) {
        link = getPointActionLink(mPath, obj);
        target.vx = mPath[link].x;
        target.vy = mPath[link].y;
        target.vz = mPath[link].z;
        NPCPathDeltaToAction(mPath, obj, &target, &npc->dir);
        cur.vx = mPath[npc->curPoint].x;
        cur.vy = mPath[npc->curPoint].y;
        cur.vz = mPath[npc->curPoint].z;
        obj->move->charMove->pathActive = 1;
        obj->move->charMove->pathFrom = cur;
        obj->move->charMove->pathTo = target;
        npc->actionTimer = 0x7FFF;
        npc->actionPoint = link | 0x80;
        pointActionMoveMode = 5;
        npc->burstShots = 0;
        npc->flags |= 0x10000;
        return;
    }
    if (!(npc->flags & 0x10000)) {
        if (npc->actionPoint & 0x80) {
            CASRequestAction(obj->id, 0x2E);
            npc->actionPoint &= 0x7F;
        } else {
            npc->actionTimer = 0;
        }
    }
}

void NPCRollAwayFromPath(Gobj *obj) {
    NPC *npc = (obj)->npc;
    VECTOR target;
    VECTOR from;

    if (npc->actionTimer == 0x7FFE) {
        target.vx = mPath[npc->curPoint].x;
        target.vy = mPath[npc->curPoint].y;
        target.vz = mPath[npc->curPoint].z;
        NPCPathDeltaToAction(mPath, obj, &target, &npc->dir);
        from.vx = mPath[npc->actionPoint].x;
        from.vy = mPath[npc->actionPoint].y;
        from.vz = mPath[npc->actionPoint].z;
        obj->move->charMove->pathActive = 1;
        obj->move->charMove->pathFrom = from;
        obj->move->charMove->pathTo = target;
        npc->actionTimer = 0x7FFF;
        pointActionMoveMode = 5;
        npc->burstShots = 0;
        npc->flags |= 0x10000;
        return;
    }
    if (!(npc->flags & 0x10000)) {
        pointActionMoveMode = 5;
        if (!(obj->cas->flags & 0x400)) {
            if (npc->actionPoint != npc->curPoint) {
                npc->actionPoint = npc->curPoint;
                CASRequestAction(obj->id, 0x2E);
            } else {
                npc->actionTimer = 0;
            }
        }
    }
}

void NPCNavigateActionPath(Gobj *obj) {
    NPC *npc = (obj)->npc;
    VECTOR target;
    VECTOR pos;
    VECTOR d;
    VECTOR off;

    target.vx = mPath[npc->actionPoint].x;
    target.vy = mPath[npc->actionPoint].y;
    target.vz = mPath[npc->actionPoint].z;
    off.vx = FIX_TO_INT(obj->move->translation.next.delta.vx);
    off.vy = FIX_TO_INT(obj->move->translation.next.delta.vy);
    off.vz = FIX_TO_INT(obj->move->translation.next.delta.vz);
    pos.vx = obj->move->translation.next.pos.vx + off.vx;
    pos.vy = obj->move->translation.next.pos.vy + off.vy;
    pos.vz = obj->move->translation.next.pos.vz + off.vz;
    d.vx = target.vx - pos.vx;
    d.vy = 0;
    d.vz = target.vz - pos.vz;
    GTEMath_VectorNormal(&d, &d);
    if (npc->dir.vx * d.vx + npc->dir.vz * d.vz <= 0) {
        npc->actionTimer = 0;
    }
}

void NPCWalkToPoint(Gobj *obj) {
    NPC *npc = (obj)->npc;
    VECTOR pt;

    if (npc->actionTimer == 0x7FFE) {
        pt.vx = mPath[npc->curPoint].x;
        pt.vy = mPath[npc->curPoint].y;
        pt.vz = mPath[npc->curPoint].z;
        NPCPathDeltaToAction(mPath, obj, &pt, &npc->dir);
        npc->actionTimer = 0x7FFF;
        pointActionMoveMode = 5;
        npc->flags |= 0x10000;
    } else if (!(npc->flags & 0x10000)) {
        npc->moveMode = 6;
        NPCNavigateActionPath(obj);
    }
}

void NPCStrafeTowardPath(Gobj *obj) {
    NPC *npc = (obj)->npc;
    s32 link;
    VECTOR target;
    VECTOR cur;

    if (npc->actionTimer == 0x7FFE) {
        link = getPointActionLink(mPath, obj);
        target.vx = mPath[link].x;
        target.vy = mPath[link].y;
        target.vz = mPath[link].z;
        NPCPathDeltaToAction(mPath, obj, &target, &npc->dir);
        cur.vx = mPath[npc->curPoint].x;
        cur.vy = mPath[npc->curPoint].y;
        cur.vz = mPath[npc->curPoint].z;
        obj->move->charMove->pathActive = 1;
        obj->move->charMove->pathFrom = cur;
        obj->move->charMove->pathTo = target;
        npc->actionTimer = 0x7FFF;
        npc->actionPoint = link;
        pointActionMoveMode = 5;
        npc->flags |= 0x10000;
    } else if (!(npc->flags & 0x10000)) {
        pointActionMoveMode = 7;
        NPCNavigateActionPath(obj);
    }
    mActiveNPCId = obj->id;
    npc->burstShots = 0x7F;
}

void NPCStrafeAwayFromPath(Gobj *obj) {
    NPC *npc = (obj)->npc;
    VECTOR target;
    VECTOR from;

    if (npc->actionTimer == 0x7FFE) {
        target.vx = mPath[npc->curPoint].x;
        target.vy = mPath[npc->curPoint].y;
        target.vz = mPath[npc->curPoint].z;
        NPCPathDeltaToAction(mPath, obj, &target, &npc->dir);
        from.vx = mPath[npc->actionPoint].x;
        from.vy = mPath[npc->actionPoint].y;
        from.vz = mPath[npc->actionPoint].z;
        obj->move->charMove->pathActive = 1;
        obj->move->charMove->pathFrom = from;
        obj->move->charMove->pathTo = target;
        npc->actionTimer = 0x7FFF;
        npc->actionPoint = npc->curPoint;
        npc->flags |= 0x10000;
        pointActionMoveMode = 7;
        npc->burstShots = 0x7F;
        mActiveNPCId = obj->id;
        return;
    }
    if (!(npc->flags & 0x10000)) {
        npc->burstShots = 0x7F;
        pointActionMoveMode = 7;
        mActiveNPCId = obj->id;
        NPCNavigateActionPath(obj);
        if (npc->actionTimer <= 0) {
            npc->burstShots = 0;
            mStrafingNPCId = -1;
            npc->flags &= ~0x100000;
            npc->dir.vx = -npc->dir.vx;
            npc->dir.vz = -npc->dir.vz;
            npc->flags |= 0x10000;
        }
    }
}

void doPointAction(Gobj *obj, s32 kind) {
    if (mPointActions[kind].casAction != 0) {
        CASRequestAction(obj->id, mPointActions[kind].casAction);
    }
    if (mPointActions[kind].func != NULL) {
        mPointActions[kind].func(obj);
    }
}

INCLUDE_RODATA("asm/main/nonmatchings/npc", D_80012070);

/* gameObjectsInfo[].flags24 read as a struct member: the load may then move above the
 * grenadeWeaponRestore store */
typedef struct NPCInfoW {
    s32 raw;
} NPCInfoW;

void initPointAction(PathPoint *path, Gobj *obj, s32 kind) {
    NPC *npc = (obj)->npc;
    s32 flags = npc->flags;
    s32 action;
    s32 ref;
    Gobj *bomb;
    s32 f;

    npc->flags = flags | 0x800;
    action = path[npc->curPoint].flags & 0xF;
    if ((action == 0 && (action = kind) == 0) || gameObjectsInfo[gPlayerOffset].runtime->healthInfo->health <= 0) {
        goto none;
    }
    npc->flags = flags | 0xC00;
    if (npc->awareness == NPC_AWARE_NONE || action == kind) {
        if (action != 4) {
            if (action != 6) {
                npc->flags &= ~NPC_FLAG_POINT_ACTION;
                return;
            }
            npc->script = look;
        } else {
            if (!(npc->flags & 8)) {
                goto flip;
            }
            ref = gameObjectsInfo[obj->id].refId;
            bomb = gameObjectsInfo[ref].runtime;
            if (bomb == NULL || (bomb->flags1 & 0x80)) {
                goto skip;
            }
            npc->script = disarmBomb;
            SysPostMessage(MSG_TOGGLE, 3, obj->id, ref, 0, 0, 0, 0);
            npc->flags &= ~8;
            SysPlayXA((obj->id & 3) + 0x232, (s32)obj, 0);
        }
    } else {
        switch (action) {
        case 1:
            npc->script = kneelStandShoot;
            break;
        case 2:
            if (npc->awareness == NPC_AWARE_NONE || (npc->flags & NPC_FLAG_SEES_PC)) {
                goto skip;
            }
            npc->script = kneelRollShootRoll;
            npc->actionPoint = npc->curPoint;
            break;
        case 7:
            if (npc->awareness == NPC_AWARE_NONE || (npc->flags & NPC_FLAG_SEES_PC) || mStrafingNPCId >= 0) {
                goto skip;
            }
            npc->script = strafeOutStrafeBack;
            npc->actionPoint = npc->curPoint;
            npcRequestKneelRelease(obj);
            mActiveNPCId = obj->id;
            mStrafingNPCId = obj->id;
            break;
        case 3:
            if (npc->awareness != NPC_AWARE_ALERT || !mGrenadeGobj[1]->flags0 || NPCGetGrenadeLink(obj) < 0) {
                goto skip;
            }
            npcGrenadeThrowerID = obj->id;
            npc->burstShots = 0;
            if (!(*(u8 *)&gameObjectsInfo[obj->id].flags24 != 0 ? *(u8 *)&gameObjectsInfo[obj->id].flags24 == 19
                                                                 : (GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GRENADES)
                && NPC_WEAPON(obj->id, f) != 20) {
                grenadeWeaponRestore = *(u8 *)&gameObjectsInfo[obj->id].flags24;
                *(u8 *)&gameObjectsInfo[obj->id].flags24
                    = (((NPCInfoW *)&gameObjectsInfo[obj->id].flags24)->raw & 0x3000) != 0x2000 ? 19 : 20;
            }
            npc->script = grenade;
            break;
        skip:
            npc->flags &= ~NPC_FLAG_POINT_ACTION;
            break;
        case 4:
            if (gSysInfo.level == LEVEL_CATACOMB && GOBJ_TYPE(obj->id) == GOBJ_TYPE_SCIENTIST) {
                npc->flags &= ~NPC_FLAG_POINT_ACTION;
                (obj)->npc->flags |= 0x1000000;
                break;
            }
        flip:
            npc->script = flipSwitch;
            break;
        case 5:
            npc->script = openDoor;
            break;
        default:
        none:
            npc->flags &= ~NPC_FLAG_POINT_ACTION;
            return;
        }
    }
    if (npc->flags & NPC_FLAG_POINT_ACTION) {
        npc->flags &= ~NPC_FLAG_NEXT_POINT;
        npc->scriptStep = 0;
        npc->actionTimer = npc->script->duration;
        npc->moveMode = npc->script->moveMode;
        if (npc->script->shoot) {
            npc->flags |= NPC_FLAG_SCRIPT_SHOOT;
        } else {
            npc->flags &= ~NPC_FLAG_SCRIPT_SHOOT;
        }
        doPointAction(obj, npc->script->kind);
    }
}

void NPCRandomActions(Gobj *obj) {
    NPC *npc = (obj)->npc;
    u8 count;
    s32 flags;
    s32 r;

    if (GOBJ_TYPE(obj->id) != GOBJ_TYPE_SUBJECT && EGSDisplayHMDInActiveSector(obj->anim) && (obj->target->flags & 8)) {
        count = npc->idleTicks + 1;
        npc->idleTicks = count;
        if (*(u8 *)&gameObjectsInfo[obj->id].flags24 == 0
            && ((flags = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GRENADES && (flags & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GAS_GRENADES
            && npc->nameMsgId < 2) {
            if (count > 20 && !((obj)->npc->flags & 0x1000000)) {
                (obj)->npc->flags |= 0x1000000;
                CASRequestAction(obj->id, 0x55);
            }
        } else if (npc->idleTicks > 60 && !((obj)->npc->flags & 0x1000000) && !(npc->flags & NPC_FLAG_POINT_ACTION) && npc->burstShots == 0) {
            r = rand() & 7;
            if (r < 4) {
                if (obj->cas->active == 2) {
                    npcRequestKneelRelease(obj);
                } else {
                    npcRequestKneel(obj);
                }
            }
            if (r < 6) {
                NPCPlayRandXA(obj, 5);
                npc->idleTicks = 0;
                return;
            }
            if ((*(u8 *)&gameObjectsInfo[obj->id].flags24 != 0
                 || ((flags = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GRENADES || (flags & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GAS_GRENADES)
                && (obj->target->flags & 8) && (npc->flags & 0x20001) == 0x20000) {
                /* gWeaponInfo[obj->id]: by object id, not weapon (probably a bug in the original) */
                npc->burstShots = !gWeaponInfo[obj->id].fireMode ? 1 : 3;
            }
            npc->idleTicks = 0;
        }
    }
}

void NPCIQ(Gobj *obj) {
    NPC *npc = (obj)->npc;
    u8 timer = npc->xaTimer;
    s32 flags = npc->flags;
    s32 seen;
    s32 f;
    s32 flags2;

    if (timer != 0) {
        npc->xaTimer = timer - 1;
    }
    if (!(flags & 0x400)) {
        NPCGetMoveMode(obj);
    }
    if (GOBJ_TYPE(obj->id) == GOBJ_TYPE_NPC_BOSS) {
        NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 0, 0);
        mActiveNPCId = obj->id;
    }
    if ((flags & 0x20) && (obj)->npc->activeTicks > 80 && !EGSDisplayHMDInActiveSector(obj->anim)
        && obj->id != gObjPlayer->target->targetId) {
        NPCDeactivateGenerated(obj);
    } else {
        seen = flags & 0x100;
        if (npcPCInvisibleFlag) {
            seen = 0;
            npc->soundRadius = 0;
            npc->flags &= ~NPC_FLAG_SEES_PC;
        }
        if (npc->soundRadius > 0) {
            if (npc->awareness == NPC_AWARE_NONE) {
                NPC_ALERT(obj, npc);
            } else {
                if (npc->awareness == NPC_AWARE_SUSPICIOUS) {
                    NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 0, 0);
                } else {
                    NPCRecordPlayerSighting(obj);
                }
                if (gSysInfo.level == LEVEL_SILO && obj->id == gLevelSpecificNpcID) {
                    obj->flags23 = (obj->flags23 & ~GOBJ_FLAG23_ALWAYS_ACTIVE) | 8;
                    npc->nameMsgId = 8;
                    (obj)->npc->flags &= ~0x1000000;
                    npc->pathTicks = 0;
                }
            }
        }
        if (npc->awareness == NPC_AWARE_NONE && seen) {
            NPC_ALERT(obj, npc);
        }
        if (npc->awareness == NPC_AWARE_SUSPICIOUS) {
            if (seen) {
                NPC_ALERT(obj, npc);
            } else {
                if (--npc->alertTimer <= 0 && !(flags & 0x400)) {
                    NPCRecordPlayerSighting(obj);
                    if (flags & 0x40000) {
                        NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 1, 0);
                        npc->flags &= ~0x40000;
                    }
                }
                if (obj->cas->flags & 0x100) {
                    if (obj->id != gPlayerOffset) {
                        if (*(u8 *)&gameObjectsInfo[obj->id].flags24 == 0
                            && ((f = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GRENADES
                            && (f & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GAS_GRENADES) {
                            goto skip;
                        }
                    } else if (gCurrentWeapon == 0) {
                        goto skip;
                    }
                    if (obj->cas != NULL) {
                        CASRequestAction(obj->id, 0x2D);
                    }
                }
            skip:;
            }
        }
        if (npc->awareness == NPC_AWARE_ALERT) {
            if (!seen && (obj->target->flags & 8)) {
                if (--npc->alertTimer <= 0 && !(flags & 0x400)) {
                    NPCSetAwarenessLevel(obj, NPC_AWARE_SUSPICIOUS, 0, 0);
                }
            }
            if (!(obj->cas->flags & 0x100)
                && (*(u8 *)&gameObjectsInfo[obj->id].flags24 != 0
                    || ((f = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GRENADES || (f & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GAS_GRENADES)
                && obj->cas != NULL) {
                CASRequestAction(obj->id, 0x2B);
            }
            if (!(flags & 0x80000)) {
                doShootingLogic(obj, obj->target->hitChance);
            }
        }
        npc->soundRadius = 0;
    }
    flags2 = npc->flags;
    npc->flags = flags2 & ~0x800000;
    if (npc->awareness != NPC_AWARE_NONE && npc->pointStance != 1 && !(flags2 & 0x400) && GOBJ_TYPE(obj->id) != GOBJ_TYPE_NPC_BOSS
        && (*(u8 *)&gameObjectsInfo[obj->id].flags24 != 0
            || ((f = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GRENADES || (f & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GAS_GRENADES)) {
        if (npc->pcDist >= 0x60 && (npc->pcDist >= 0x140 || obj->target->targetId != gPlayerOffset || !(flags & 0x100))) {
            if (npc->awareness == NPC_AWARE_ALERT && !(flags & 0x800) && !npcGrenadeLandedCheck && (flags & 0x100)
                && npc->nameMsgId > 50
                && (obj->target->hitChance >= 80 || !(npc->flags & 0x20000) || npc->pcDist < (100 - npc->nameMsgId) << 5)
                && gameObjectsInfo[gPlayerOffset].runtime->healthInfo->health > 0) {
                if (!(npc->flags & 0x800000) && (obj->cas->flags & 8) && (obj)->npc->casAction == 0) {
                    CASRequestAction(obj->id, 0x4B);
                    (obj)->npc->casAction = 0x4B;
                }
                npc->flags |= 0x800000;
            }
        } else {
            npc->flags |= 0x800000;
        }
    }
}

s32 NPCFaceDirection(Gobj *obj, VECTOR *dir) {
    NPC *npc = (obj)->npc;
    VECTOR fwd;
    s32 ret = 1;
    s32 angle;
    s32 diff;

    fwd.vx = obj->anim->frame->matrix.m[0][2];
    fwd.vy = obj->anim->frame->matrix.m[1][2];
    fwd.vz = obj->anim->frame->matrix.m[2][2];
    fwd.vy = -fwd.vy;
    angle = ratan2(fwd.vz, fwd.vx);
    diff = ratan2(dir->vz, dir->vx) - angle;
    if (diff > 0x800) {
        diff -= 0x1000;
    }
    if (diff < -0x800) {
        diff += 0x1000;
    }
    if (ABS(diff) < 0x333) {
        npc->flags &= ~0x10000;
        EGSGeometryFIX_VectorGetAngleFromXZPlane(dir, &obj->move->rotation.next.pos);
        obj->move->rotation.next.pos.vy = ratan2(dir->vx, dir->vz);
        obj->move->rotation.next.pos.vz = 0;
        MovementGobjRegisterCharacterMovement(obj, 0, 5);
    } else {
        if (diff > 0) {
            angle += 0x333;
        } else {
            angle -= 0x333;
        }
        mFaceTurnStep.vx = rcos(angle);
        mFaceTurnStep.vy = 0;
        mFaceTurnStep.vz = rsin(angle);
        EGSGeometryFIX_VectorGetAngleFromXZPlane(&mFaceTurnStep, &obj->move->rotation.next.pos);
        obj->move->rotation.next.pos.vy = ratan2(mFaceTurnStep.vx, mFaceTurnStep.vz);
        obj->move->rotation.next.pos.vz = 0;
        MovementGobjRegisterCharacterMovement(obj, 0, 5);
        if (!(npc->flags & 0x10000)) {
            npc->dir = *dir;
            npc->flags |= 0x10000;
        }
        ret = 0;
    }
    return ret;
}

/* Levers that matched it: step/mode are s32 and `kind` is reused for the npc->flags re-reads,
 * but the script action is its own s32 (set once, so sched1's birthing boost orders its load
 * after moveMode's and leaves the unk2C load early); ?: threat split into if/else; the
 * targetId >= 0 arms each end in their own `v = &mMoveDir` + GTEMath_VectorNormal(v, v)
 * (jump2 cross-jumps them); the mode-5 path calls MovementGobjRegister.. in both arms;
 * NPCRethinkNextPoint takes (obj, path). The volatile flags re-read in the kind == 0 arm is
 * the one form found that reloads with unfolded ands. */
void NPCIQEveryFrame(Gobj *obj) {
    NPC *npc = (obj)->npc;
    s32 mode = npc->moveMode;
    VECTOR pt;
    VECTOR pos;
    VECTOR off;
    s32 step;
    s32 kind;
    u32 k;
    s32 action;
    Gobj *t;

    if (npc->awareness != NPC_AWARE_NONE && !((gExeTick + obj->id) & 0x1F)) {
        NPCSound(5, &obj->move->translation.cur.pos, 0x3C0, obj->id);
    }
    if (npc->flags & NPC_FLAG_POINT_ACTION) {
        step = npc->scriptStep;
        action = npc->script[step].kind;
        pointActionMoveMode = npc->script[step].moveMode;
        if (npc->actionTimer == 0x7FFF) {
            doPointAction(obj, npc->script[step].kind);
        } else {
            npc->actionTimer--;
        }
        if (npc->actionTimer <= 0) {
            step++;
            if (action == 0) {
                npc->actionTimer = 0;
                npc->scriptStep = 0;
                *(volatile s32 *)&npc->flags &= ~NPC_FLAG_POINT_ACTION;
                {
                    s32 f = npc->flags;
                    f |= 0x800;
                    f &= ~0x80000;
                    f &= ~0x2000;
                    npc->flags = f;
                }
            } else {
                npc->actionTimer = npc->script[step].duration;
                if (npc->script[step].randomTime != 0) {
                    npc->actionTimer += npc->script[step].randomTime & rand();
                }
                if (npc->script[step].shoot != 0) {
                    npc->flags |= NPC_FLAG_SCRIPT_SHOOT;
                } else {
                    npc->flags &= ~NPC_FLAG_SCRIPT_SHOOT;
                }
                if (npc->flags & NPC_FLAG_SCRIPT_SHOOT) {
                    npc->burstShots = 0;
                }
                doPointAction(obj, npc->script[step].kind);
                npc->scriptStep = step;
            }
        }
        mMoveDir = npc->dir;
        mode = pointActionMoveMode;
    }
    if (gSysInfo.level == LEVEL_SILO && obj->id == gLevelSpecificNpcID2) {
        if (mPCPos.vy < -900 || npc->awareness == NPC_AWARE_NONE) {
            npc->lastSeenPos.vx = 0x1ED4;
            npc->lastSeenPos.vy = -0x3F7;
            npc->lastSeenPos.vz = -0x2BE7;
            obj->target->targetId = -1;
            obj->target->targetPos.vx = npc->lastSeenPos.vx - (0x10 - ((rand() & 0x1F) << 5));
            obj->target->targetPos.vy = npc->lastSeenPos.vy;
            obj->target->targetPos.vz = npc->lastSeenPos.vz - (0x10 - ((rand() & 0x1F) << 5));
            obj->target->hitChance = 200;
            if (--npc->actionTimer <= 0) {
                npc->shotDelay = 0;
                NPCTakeShot(obj, 0x140);
                npc->shotDelay = 0xA0;
                npc->actionTimer = 10;
            }
            npc->burstShots = 0;
            obj->target->targetId = gPlayerOffset;
            if (npc->awareness != NPC_AWARE_NONE) {
                (obj)->npc->flags |= 0x1000000;
                npc->awareness = NPC_AWARE_NONE;
            }
            obj->target->threat = 0x1000;
        } else if (npc->burstShots == 0) {
            if (npc->actionTimer <= 0) {
                npc->shotDelay = 0;
                obj->target->threat = 0x1000;
                npc->burstShots = (rand() & 1) + 3 + (rand() & 1);
                npc->actionTimer = 60;
            } else {
                npc->actionTimer--;
                npc->shotDelay = 100;
                if (npc->actionTimer < 16) {
                    obj->target->threat = 0x1000;
                } else {
                    obj->target->threat = 0xE65;
                }
            }
        }
        mActiveNPCId = obj->id;
    }
    kind = npc->flags;
    if (!(kind & 0x400)) {
        if (mPath == NULL) {
            mode = 5;
        } else {
            if ((kind & 0x800000) || ((obj)->npc->flags & 0x1000000) || (kind & 0x10000)) {
                mode = 5;
            } else if (!(kind & 0x800)) {
                pt.vx = mPath[npc->curPoint].x;
                pt.vy = mPath[npc->curPoint].y;
                pt.vz = mPath[npc->curPoint].z;
                off.vx = FIX_TO_INT(obj->move->translation.next.delta.vx);
                off.vy = FIX_TO_INT(obj->move->translation.next.delta.vy);
                off.vz = FIX_TO_INT(obj->move->translation.next.delta.vz);
                pos.vx = obj->move->translation.next.pos.vx + off.vx;
                pos.vy = obj->move->translation.next.pos.vy + off.vy;
                pos.vz = obj->move->translation.next.pos.vz + off.vz;
                mMoveDir.vx = pt.vx - pos.vx;
                mMoveDir.vy = 0;
                mMoveDir.vz = pt.vz - pos.vz;
                if (npc->dir.vx * mMoveDir.vx + npc->dir.vz * mMoveDir.vz <= 0) {
                    npc->flags &= ~NPC_FLAG_LEAVE_PATH;
                    if (!(npc->flags & 0x40000) && npc->awareness != NPC_AWARE_SUSPICIOUS) {
                        initPointAction(mPath, obj, 0);
                    } else {
                        initPointAction(mPath, obj, 6);
                    }
                } else {
                    if (kind & 0x4000000) {
                        NPCRethinkNextPoint(obj, mPath);
                        npc->flags &= ~NPC_FLAG_LEAVE_PATH;
                    }
                    k = (mPath[npc->curPoint].flags & 0xF00) >> 8;
                    if (k == (mPath[npc->nextPoint].flags & 0xF00) >> 8) {
                        if (npc->awareness == NPC_AWARE_NONE) {
                            if (k == 3) {
                                mode = 7;
                            }
                        } else if (k == 2) {
                            npcRequestKneelRelease(obj);
                            mode = 6;
                        }
                    }
                }
            }
            kind = npc->flags;
            if (mode != 5 && (kind & 0x800)) {
                if (!(npc->pathTicks & 0x1F)) {
                    pt.vx = mPath[npc->curPoint].x;
                    pt.vy = mPath[npc->curPoint].y;
                    pt.vz = mPath[npc->curPoint].z;
                    npc->pointStance = (u8)mPath[npc->curPoint].flags >> 4;
                    if (NPCPickNextPoint(obj, mPath, npc->curPoint)) {
                        pos.vx = mPath[npc->curPoint].x;
                        pos.vy = mPath[npc->curPoint].y;
                        pos.vz = mPath[npc->curPoint].z;
                        obj->move->charMove->pathActive = 1;
                        obj->move->charMove->pathFrom = pt;
                        obj->move->charMove->pathTo = pos;
                        npc->dir.vx = pos.vx - mNPCPos.vx;
                        npc->dir.vy = 0;
                        npc->dir.vz = pos.vz - mNPCPos.vz;
                        npc->groundY = pt.vy;
                        obj->move->height = pt.vy;
                        GTEMath_VectorNormal(&npc->dir, &npc->dir);
                        mMoveDir = npc->dir;
                        npc->flags &= ~NPC_FLAG_NEXT_POINT;
                        if (npc->awareness != NPC_AWARE_NONE) {
                            k = (mPath[npc->curPoint].flags & 0xF00) >> 8;
                            if (k == (mPath[npc->nextPoint].flags & 0xF00) >> 8) {
                                npc->burstShots = 0;
                                switch (k) {
                                case 4:
                                    npcRequestKneel(obj);
                                    break;
                                case 5:
                                    EGSGeometryFIX_VectorGetAngleFromXZPlane(&npc->dir, &obj->move->rotation.next.pos);
                                    mode = 7;
                                    obj->move->rotation.next.pos.vy = ratan2(npc->dir.vx, npc->dir.vz);
                                    obj->move->rotation.next.pos.vz = 0;
                                    CASRequestAction(obj->id, 0x2E);
                                    break;
                                }
                            }
                        }
                    } else {
                        initPointAction(mPath, obj, 0);
                        mode = 5;
                        npc->pathTicks++;
                    }
                } else {
                    mode = 5;
                    npc->pathTicks++;
                }
            }
        }
    }
    kind = npc->flags;
    if (kind & 0x10000) {
        NPCFaceDirection(obj, &npc->dir);
    } else if (mode == 5) {
        if (npc->awareness == NPC_AWARE_ALERT && !(kind & 0x2000) && !(obj->cas->flags & 0x20000000)
            && (obj->target->flags & 8)) {
            if (obj->target->targetId < 0) {
                if (gSysInfo.level == LEVEL_SUBWAY) {
                    mMoveDir.vx = 0xDE7 - mNPCPos.vx;
                    mMoveDir.vz = 0x1BE7 - mNPCPos.vz;
                } else {
                    mMoveDir.vx = 0;
                    mMoveDir.vz = 0;
                }
                mMoveDir.vy = 0;
            } else if (obj->target->targetId != gPlayerOffset) {
                VECTOR *v;

                t = gameObjectsInfo[obj->target->targetId].runtime;
                v = &mMoveDir;
                v->vx = t->move->translation.cur.pos.vx - mNPCPos.vx;
                mMoveDir.vy = t->move->translation.cur.pos.vy - mNPCPos.vy;
                mMoveDir.vz = t->move->translation.cur.pos.vz - mNPCPos.vz;
                mMoveDir.vy = 0;
                GTEMath_VectorNormal(v, v);
            } else {
                VECTOR *v;

                v = &mMoveDir;
                v->vx = npc->lastSeenPos.vx - mNPCPos.vx;
                mMoveDir.vy = npc->lastSeenPos.vy - mNPCPos.vy;
                mMoveDir.vz = npc->lastSeenPos.vz - mNPCPos.vz;
                mMoveDir.vy = 0;
                GTEMath_VectorNormal(v, v);
            }
            MovementGobjRegisterCharacterMovement(obj, &mMoveDir, 5);
        } else {
            MovementGobjRegisterCharacterMovement(obj, NULL, 5);
        }
        if (npc->awareness == NPC_AWARE_ALERT && !(kind & 0x400) && npc->casAction == 0) {
            NPCRandomActions(obj);
        }
    } else {
        npc->idleTicks = 0;
        pt.vx = obj->anim->frame->matrix.m[0][2];
        pt.vy = obj->anim->frame->matrix.m[1][2];
        pt.vz = obj->anim->frame->matrix.m[2][2];
        pt.vy = -pt.vy;
        if (mode == 7 && (obj->cas->flags & 2) && !(kind & 0x400) && (obj)->npc->casAction == 0) {
            CASRequestAction(obj->id, 0x47);
            npc->casAction = 0x47;
        }
        mMoveDir.vy = 0;
        GTEMath_VectorNormal(&mMoveDir, &mMoveDir);
        MovementGobjRegisterCharacterMovement(obj, &mMoveDir, mode);
        if (!(obj->target->flags & 8) && obj->target->targetId == gPlayerOffset && npc->pcDist < 0x3C0) {
            NPCSetLOSFirstSeen(obj, 1, 0);
        }
    }
    CASRequestAction(obj->id, 4);
    if (particleBreathFlag && !((gExeTick + obj->id * 4) & 0x1F)) {
        ParticleBreath(obj->id);
    }
}

void NPCGenDispatch(SysMsg *msg) {
    s32 id = msg->to;
    Gobj *obj;
    NPC *npc;

    if (mFirstGeneratorNPCId < 0) {
        mFirstGeneratorNPCId = id;
    }
    if (generatorInfo != NULL) {
        gameObjectsInfo[id].path = 0;
        gameObjectsInfo[id].modelIndex = *generatorInfo->models;
        LevelCreateGOBJ(id, iAnimationArray);
        obj = gameObjectsInfo[id].runtime;
        if (obj->anim == NULL) {
            EGSDebugAssert(1, 0, mNPCSourceFile, 4000);
        }
        npc = EGSMemMalloc(sizeof(NPC));
        if (npc == NULL) {
            EGSDebugAssert(1, 0, mNPCSourceFile, 4002);
        }
        obj->activationRange = 0;
        obj->npc = npc;
        obj->flags20 |= GOBJ_FLAG20_UPDATE_WHILE_SHOWN;
        PlayerCASInit(obj, 0);
        npc->flags = 0x20;
    }
    mEnabledGeneratorCount = 0;
}

s32 NPCFindGobjIDForGenerator(void) {
    s32 i;
    Gobj *obj;

    for (i = 0; i < 5; i++) {
        mLastGeneratorNPC++;
        if (mLastGeneratorNPC >= 5) {
            mLastGeneratorNPC = 0;
        }
        obj = gameObjectsInfo[mFirstGeneratorNPCId + mLastGeneratorNPC].runtime;
        if (!((obj)->npc->flags & NPC_FLAG_ACTIVE)) {
            return obj->id;
        }
    }
    return -1;
}

s32 NPCFindGeneratorPath(s32 idx) {
    NPCGenerator *gen = &generatorInfo[idx];
    s32 n = gen->numPaths;
    s32 start = rand() % n;
    s32 i;
    s32 j;
    s32 p;
    s32 path;

    for (i = 0; i < n; i++) {
        p = i + start;
        if (p >= n) {
            p -= n;
        }
        path = gen->paths[p];
        for (j = 0; j < 5; j++) {
            if (gameObjectsInfo[mFirstGeneratorNPCId + j].runtime->healthInfo->health > 0
                && gameObjectsInfo[mFirstGeneratorNPCId + j].path == path) {
                p = -1;
            }
        }
        if (p >= 0) {
            return p;
        }
    }
    return -1;
}

void NPCGetNumActive(void) {
    s32 i;
    s32 id;
    Gobj *obj;

    do {
        if ((u32)(gExeTick - NPCNumActiveTick) >= 2) {
            NPCNumActive = 0;
            NPCNumEnemyAlive = 0;
            getNPCIndex = 0;
            i = 0;
            NPC_SCAN_IDS(id, i)
            while (id >= 0) {
                obj = gameObjectsInfo[id].runtime;
                NPCNumActive++;
                if (obj->healthInfo->health > 0 && obj->target->targetId == gPlayerOffset) {
                    NPCNumEnemyAlive++;
                }
                NPC_NEXT_ID(id, i);
            }
            NPCNumActiveTick = gExeTick;
        }
    } while (0);
}

s32 NPCCreateGenerator(NPCGenerator *gen, s32 id, s32 path, u32 variant) {
    GameObjectInfo *info = (GameObjectInfo *)(id * sizeof(GameObjectInfo) + (u32)gameObjectsInfo);
    s32 p = gen->paths[path];
    Gobj *obj = info->runtime;
    u8 model = gen->models[variant];
    s32 elite;
    s32 kind;
    s32 flags;
    GameObjectHealth *health;
    u16 hp;
    void *sniper;

    info->pathStart = 99;
    info->path = p;
    info->modelIndex = model;
    elite = 0;
    if (gSysInfo.level == LEVEL_WHOUSE) {
        kind = !(rand() & 1) ? 6 : 8;
    } else {
        kind = 9;
    }
    if ((gen->objFlags & 0x1F) == 1) {
        if (gSysInfo.level == LEVEL_WHOUSE && mFaction0AliveCount >= 3) {
            return 0;
        }
        if (gSysInfo.level == LEVEL_SUBWAY && mFaction0AliveCount >= 2) {
            return 0;
        }
        gameObjectsInfo[id].pathStart = 0;
        flags = (gen->objFlags & 0xFFE0) | kind;
    } else if ((gen->objFlags & 0x1F) == 15) {
        if (gSysInfo.level == LEVEL_WHOUSE && mFaction1AliveCount >= 3) {
            return 0;
        }
        if (gSysInfo.level == LEVEL_SUBWAY && mFaction1AliveCount >= 3) {
            return 0;
        }
        gameObjectsInfo[id].pathStart = 1;
        if (gSysInfo.level == LEVEL_PARK) {
            kind = 4;
        } else if (gSysInfo.level == LEVEL_SUBWAY) {
            kind = 2;
        }
        flags = (gen->objFlags & 0xFFE0) | kind;
    } else if ((gen->objFlags & 0x1F) == 3) {
        elite = 1;
        flags = gen->objFlags & 0xFFE0;
    } else {
        flags = gen->objFlags;
    }
    GOBJ_INFO_WORD(&gameObjectsInfo[id]) = flags & 0x7FFF;
    EGSAnimHMDLinkModel(obj->anim, *(s32 *)gameObjectsModelInfo[model].unk08);
    health = obj->healthInfo;
    hp = mNPCHealthPerLevel[gSysInfo.level];
    health->armor = hp;
    health->health = hp;
    NPCGobjInit(obj);
    if (elite) {
        health = obj->healthInfo;
        health->armor = 500;
        health->health = 500;
        (obj)->npc->flags |= 2;
    }
    (obj)->npc->flags |= NPC_FLAG_GENERATED;
    sniper = NULL;
    if (gSniperMode && (gCurrentWeapon == WEAPON_NIGHTVISION_RIFLE || gCurrentWeapon == WEAPON_SNIPER_RIFLE || gCurrentWeapon == WEAPON_VIRAL_SCANNER)) {
        sniper = gSniperCam.display;
    }
    obj->flags23 &= ~GOBJ_FLAG23_DISABLED;
    GSActivateGameObject(obj, gCamera->display, (s32)sniper);
    return 1;
}

s32 NPCGenerate(s32 genIdx) {
    s32 ret = 0;
    s32 dist;
    s32 force = (u32)gExeTick < 100;
    NPCGenerator *gen = &generatorInfo[genIdx];
    s32 id;
    Gobj *obj;
    s32 path;
    PathPoint *pt;
    s32 r;
    s32 slot;

    if (NPCNumActive < gLevData->maxActiveNPCs) {
        id = NPCFindGobjIDForGenerator();
        if (id >= 0) {
            obj = gameObjectsInfo[id].runtime;
            path = NPCFindGeneratorPath(genIdx);
            if (path >= 0) {
                pt = (PathPoint *)gen->paths[path];
                if (gSysInfo.level == LEVEL_CHOPPER) {
                    force = 1;
                    pt->y = D_801457A4;
                }
                mSpawnPoint.vx = pt->x;
                mSpawnPoint.vy = pt->y;
                mSpawnPoint.vz = pt->z;
                EGSGeometry_GetFuzzyDistancePoint2Point(&mSpawnPoint, &mPCPos, &dist);
                if (force || (u32)(dist - 0x3C1) < 0x1B7F) {
                    EGSDisplayTransformWorldPointToScreen(&mSpawnPoint, gCamera->display, &mSpawnPointScreen);
                    if (force || dist > 0x640 || mSpawnPointScreen.vz <= 0 || (u32)(mSpawnPointScreen.vx + 200) >= 0x249) {
                        r = rand() % gen->numVariants;
                        if (NPCCreateGenerator(gen, id, path, r)) {
                            ret = 1;
                            (obj)->npc->pcDist = dist;
                            slot = id - mFirstGeneratorNPCId;
                            NPCNumActiveTick = gExeTick;
                            mGeneratedTick = gExeTick;
                            NPCNumActive++;
                            mGeneratedNPCId = obj->id;
                            genData[slot].gen = genIdx;
                            genData[slot].path = path;
                            genData[slot].variant = r;
                        } else {
                            return 0;
                        }
                    }
                }
            }
        }
    } else {
        NPCRemoveDead();
    }
    return ret;
}

/* count-- done on the raw halfword: the bitfield form computes the new count before masking
 * out the other bits */
#define GEN_COUNT_DEC(gen)                                          \
    {                                                               \
        u16 v = *(u16 *)(gen);                                      \
        *(u16 *)(gen) = (v & 0xF800) | (((v & 0x7FF) - 1) & 0x7FF); \
    }

s32 NPCCheckGenerators(void) {
    s32 tried;
    s32 n;
    u8 *adj;
    s32 i;
    s32 end;
    s32 step;
    void *sector;
    s32 sectorId;
    NPCGenActivation *act;
    s32 j;
    s32 g;
    s32 bit;
    NPCGenBits *gen;

    if (mGeneratedNPCId >= 0 && (u32)(gExeTick - mGeneratedTick) < 21) {
        return 0;
    }
    tried = 0;
    i = 0;
    adj = gLevData->sectorAdj[gGabeSector];
    /* open-coded TerrGetSector: each failed test jumps straight out (no NULL join) */
    for (;;) {
        s32 id = adj[i];

        if (id >= gTerrSectorCount || id < 0 || (u8 *)gTerrSector + id * 0x3C == NULL) {
            break;
        }
        i++;
    }
    if (!(mGeneratorScanReverse & 1)) {
        n = -1;
        end = i;
        step = 1;
    } else {
        n = i - 1;
        end = -2;
        step = -1;
    }
    i = n;
    for (; i != end; i += step) {
        if (i == -1) {
            sector = TerrGetSector(gGabeSector);
            sectorId = gGabeSector;
        } else {
            sector = TerrGetSector(adj[i]);
            sectorId = adj[i];
        }
        if (sector == NULL) {
            break;
        }
        act = &generatorActivationList[sectorId];
        for (j = 0; j < act->count; j++) {
            if (!(mGeneratorScanReverse & 1)) {
                g = act->gens[j];
            } else {
                g = act->gens[act->count - j - 1];
            }
            bit = 1 << (g & 0x1F);
            if (!(tried & bit)) {
                gen = (NPCGenBits *)&generatorInfo[g];
                tried |= bit;
                if (gen->perm) {
                    if (gen->enabled && NPCGenerate(g)) {
                        GEN_COUNT_DEC(gen);
                        if (gen->count == 0) {
                            if (!gen->perm) {
                                gen->enabled = 0;
                            } else {
                                NPCDisableGenerator(g);
                            }
                        }
                        mGeneratorScanReverse++;
                        return 1;
                    }
                } else if (gNPCLevelAlertFlag && gen->count && (u32)gExeTick > 100 && NPCGenerate(g)) {
                    GEN_COUNT_DEC(gen);
                    if (gen->count == 0) {
                        if (!gen->perm) {
                            gen->enabled = 0;
                        } else {
                            NPCDisableGenerator(g);
                        }
                    }
                    mGeneratorScanReverse++;
                    return 1;
                }
            }
        }
    }
    return 0;
}

void NPCDeactivateGenerated(Gobj *obj) {
    void *disp;
    void *sniperDisp = NULL;

    CameraGetDisplay(gCamera, &disp);
    if (gSniperMode && (gCurrentWeapon == WEAPON_NIGHTVISION_RIFLE || gCurrentWeapon == WEAPON_SNIPER_RIFLE || gCurrentWeapon == WEAPON_VIRAL_SCANNER)) {
        CameraGetDisplay(&gSniperCam, &sniperDisp);
    }
    GSDeactivateGameObject(obj, disp, sniperDisp);
    gameObjectsInfo[obj->id].path = 0;
    (obj)->npc->flags &= ~NPC_FLAG_GENERATED;
}

void NPCInitTerrainGenerator(s32 id) {
    NPCGenerator *gen = &generatorInfo[id];

    if (!(gen->flags & 0x7FF)) {
        gen->flags |= 0x7FF;
    }
    gen->flags &= ~0x4000;
    npcNumGenerators++;
}

void NPCInitHotBoxGenerator(void) {
}

void NPCDisableGenerator(s32 id) {
    generatorInfo[id].flags &= ~0x4000;
    if (mEnabledGeneratorCount > 0) {
        mEnabledGeneratorCount--;
    }
}

void NPCEnableGenerator(s32 id) {
    NPCGenerator *gen = &generatorInfo[id];

    if (!(gen->flags & 0x4000) && (gen->flags & 0x7FF)) {
        gen->flags = (gen->flags & ~0x3800) | 0x4000;
        mEnabledGeneratorCount++;
    }
}

void NPCTryToDeactivate(s32 force, s32 unused1, s32 unused2) {
    s32 best = 0;
    s32 target = gObjPlayer->target->targetId;
    Gobj *victim = NULL;
    s32 id;
    s32 i;
    s32 type;
    s32 score;
    Gobj *obj;
    NPC *npc;

    if ((u32)(gExeTick - mDeactivateCheckTick) >= 6) {
        getNPCIndex = 0;
        {
            s32 j;

            for (j = 0; j < NPC_SLOTS; j++) {
                id = npcList[j];
                if (id >= 0) {
                    getNPCIndex = j + 1;
                    break;
                }
            }
        }
        while (id >= 0) {
            type = GOBJ_TYPE(id);
            obj = gameObjectsInfo[id].runtime;
            npc = (obj)->npc;
            if (type != 0x65 && type != GOBJ_TYPE_SUBJECT && id != gLevelSpecificNpcID && id != gLevelSpecificNpcID2
                && (force || (npc->flags & NPC_FLAG_GENERATED)
                    || (obj->healthInfo->health == -1 && obj->kind != GOBJ_KIND_CHOPPER && !(obj->anim->unk00[8] & 0x40))
                    || !EGSDisplayHMDInActiveSector(obj->anim))
                && id != target) {
                score = npc->pcDist;
                if (npc->flags & NPC_FLAG_GENERATED) {
                    score += 100;
                }
                if (!EGSDisplayHMDInActiveSector(obj->anim)) {
                    score += 1000000;
                } else {
                    if (obj->kind != GOBJ_KIND_CHOPPER && !(obj->anim->unk00[8] & 0x40)) {
                        score += 100000;
                    }
                    if (obj->healthInfo->health == -1) {
                        score += 10000;
                    }
                    if (!(npc->flags & NPC_FLAG_SEES_PC)) {
                        score += 1000;
                    }
                }
                if (best < score) {
                    best = score;
                    victim = obj;
                }
            }
            NPC_NEXT_ID(id, i);
        }
        if (victim != NULL) {
            mDeactivateCheckTick = gExeTick;
            (victim)->npc->burstShots = 0;
            if ((victim)->npc->flags & NPC_FLAG_GENERATED) {
                NPCDeactivateGenerated(victim);
                NPCPopRemoveID = victim->id;
                return;
            }
            victim->flags23 |= GOBJ_FLAG23_DISABLED;
            NPCPopRemoveID = victim->id;
        }
    }
}

void NPCRemoveDead(void) {
    s32 best = 0;
    Gobj *victim = NULL;
    s32 id;
    s32 i;
    Gobj *obj;
    s32 score;

    id = NPCGetFirstID();
    while (id >= 0) {
        obj = gameObjectsInfo[id].runtime;
        if (obj->healthInfo->health == -1 && obj->kind != GOBJ_KIND_CHOPPER && !(obj->anim->unk00[8] & 0x40)
            && id != gObjPlayer->target->targetId) {
            score = (obj)->npc->pcDist;
            if ((obj)->npc->flags & NPC_FLAG_GENERATED) {
                score += 100;
            }
            if (best < score) {
                best = score;
                victim = obj;
            }
        }
        NPC_NEXT_ID(id, i);
    }
    if (victim != NULL) {
        (victim)->npc->burstShots = 0;
        if ((victim)->npc->flags & NPC_FLAG_GENERATED) {
            NPCDeactivateGenerated(victim);
        } else {
            victim->flags23 |= GOBJ_FLAG23_DISABLED;
        }
    }
}

s32 NPCActivationOK(s32 id) {
    s32 ok = 1;
    s32 force;
    s32 type;

    if (NPCEndActivationFlag) {
        return 0;
    }
    if (mGeneratedNPCId >= 0) {
        if (mGeneratedNPCId == id) {
            mGeneratedNPCId = -1;
        } else {
            ok = 0;
        }
    } else if (gNPCLevelAlertFlag && gSysInfo.level == LEVEL_BASEEXT) {
        if (id == gLevelSpecificNpcID) {
            ok = 0;
            if (NPCPopRemoveID < 0) {
                force = 0;
                goto deactivate;
            }
        } else {
            ok = 0;
        }
    } else if (NPCNumActive >= gLevData->maxActiveNPCs) {
        if (NPCPopRemoveID < 0) {
            force = 0;
            if (gSysInfo.level == LEVEL_CHURCH || gSysInfo.level == LEVEL_CHURCH2 || gSysInfo.level == LEVEL_CATACOMB) {
                type = GOBJ_TYPE(id);
                if (type == 0x65 || type == 0x5C) {
                    force = 1;
                }
            }
        deactivate:
            NPCTryToDeactivate(force, id, ok);
        }
        ok = 0;
    } else {
        NPCNumActive++;
        NPCNumActiveTick = gExeTick;
    }
    return ok;
}

void NPCDoAction(Gobj *obj) {
    NPC *npc = (obj)->npc;
    s32 start;

    LevelGetPathInfo(obj->id, &start, &mPath);
    mNPCPos.vx = obj->anim->frame->matrix.t[0];
    mNPCPos.vy = obj->anim->frame->matrix.t[1];
    mNPCPos.vz = obj->anim->frame->matrix.t[2];
    mNPCPos.vy = -mNPCPos.vy;
    if (npc != NULL && (npc->flags & NPC_FLAG_ACTIVE)) {
        if (obj->healthInfo->health > 0) {
            NPCIQEveryFrame(obj);
            NPCAimAll(obj);
            if (GOBJ_TYPE(obj->id) == GOBJ_TYPE_SUBJECT) {
                NPCInteractRangeCheck(obj);
            }
        } else {
            npc->alertTimer--;
        }
        if (npc->flags & 4) {
            NPCPutFireOnNPCMove(obj->id);
        }
        if (npc->activeTicks < 0xFF) {
            npc->activeTicks++;
        }
        if (npc->hitTimer != 0) {
            npc->hitTimer--;
        }
    }
}

/* NPC_WEAPON with the 0x1000 test the other way round (NPCKill) */
#define NPC_WEAPON_ID(id, f)                                                           \
    (*(u8 *)&gameObjectsInfo[id].flags24 != 0                                          \
         ? *(u8 *)&gameObjectsInfo[id].flags24                                         \
         : ((f = GOBJ_INFO_WORD(&gameObjectsInfo[id]) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GRENADES ? 19 : (f == GOBJ_INFO_GAS_GRENADES ? 20 : 0)))

/* ((s8 *)p->links)[i]: the cast makes the address i + p, as the original has it. */
s32 NPCKill(s32 id, VECTOR *dir) {
    Gobj *obj = gameObjectsInfo[id].runtime;
    NPC *npc = (obj)->npc;
    s32 start;
    s32 ret;
    s32 i;
    s32 k;
    s32 link;
    s32 found;
    PathPoint *cur;
    s32 refId;
    Gobj *ref;
    s32 f;
    s32 type;

    LevelGetPathInfo(obj->id, &start, &mPath);
    NPCSoundGobj(4, id, NULL, 0x280);
    NPCSetLOSFirstSeen(obj, 0, 0);
    obj->flags23 &= ~GOBJ_FLAG23_ALWAYS_ACTIVE;
    CASRequestAction(obj->id, 0x2D);
    ret = 0;
    if (npc->burstShots != 0) {
        if (!gWeaponInfo[NPC_WEAPON(obj->id, f)].fireMode || (rand() & 1)) {
            npc->burstShots = 0;
        } else {
            obj->target->targetId = -1;
        }
    }
    /* the do-while(0) doubles cur's ref weight so it outranks found in global alloc */
    do {
        cur = (PathPoint *)(npc->curPoint * sizeof(PathPoint) + (u32)mPath);
    } while (0);
    found = -1;
    if (((cur->flags & 0xF00) >> 8) == 7) {
        VECTOR a;
        VECTOR b;

        link = -1;
        for (k = 0; k < 3; k++) {
            if (((s8 *)mPath[npc->curPoint].links)[k] != k && ((s8 *)mPath[npc->curPoint].links)[k] >= 0
                && ((mPath[((s8 *)mPath[npc->curPoint].links)[k]].flags & 0xF00) >> 8) == 7) {
                link = ((s8 *)mPath[npc->curPoint].links)[k];
                break;
            }
        }
        if (link >= 0) {
            b.vx = mPath[link].x;
            b.vy = mPath[link].y;
            b.vz = mPath[link].z;
            a.vx = mPath[npc->curPoint].x;
            a.vy = mPath[npc->curPoint].y;
            a.vz = mPath[npc->curPoint].z;
            dir->vx = b.vx - a.vx;
            dir->vy = 0;
            dir->vz = b.vz - a.vz;
            obj->move->charMove->pathActive = 1;
            obj->move->charMove->pathFrom = a;
            obj->move->charMove->pathTo = b;
            npc->groundY = b.vy;
            obj->move->height = b.vy;
            refId = gameObjectsInfo[obj->id].refId;
            ret = 15;
            if (refId >= 0 && (ref = gameObjectsInfo[refId].runtime) != NULL && (type = GOBJ_TYPE(ref->id)) == 0x37
                && !(npc->flags & 0x20000000)) {
                DamageGOBJ(obj->id, obj->id, ref->id, gWeaponInfo[NPC_WEAPON_ID(obj->id, f)].damageNear, 0x892);
                ret = 17;
            }
        }
    } else {
        VECTOR a;
        VECTOR b;

        for (i = 0; i < 3; i++) {
            if (((s8 *)cur->links)[i] != i && ((s8 *)cur->links)[i] >= 0
                && ((mPath[((s8 *)cur->links)[i]].flags & 0xF00) >> 8) == 1
                && (mPath[((s8 *)cur->links)[i]].flags & 0xF) == ((mPath[((s8 *)cur->links)[i]].flags & 0xF00) >> 8)) {
                found = ((s8 *)cur->links)[i];
                break;
            }
        }
        if (found >= 0) {
            a.vx = mPath[found].x;
            a.vy = mPath[found].y;
            a.vz = mPath[found].z;
            b = obj->move->translation.cur.pos;
            b.vy = a.vy;
            obj->move->charMove->pathActive = 1;
            obj->move->charMove->pathFrom = b;
            obj->move->charMove->pathTo = a;
            a.vy = 0;
            a.vx = b.vx - a.vx;
            a.vz = b.vz - a.vz;
            EGSGeometryFIX_VectorGetAngleFromXZPlane(&a, &obj->move->rotation.next.pos);
            ret = 17;
            obj->move->rotation.next.pos.vy = ratan2(a.vx, a.vz);
            obj->move->rotation.next.pos.vz = 0;
            refId = gameObjectsInfo[obj->id].refId;
            if (refId >= 0 && (ref = gameObjectsInfo[refId].runtime) != NULL && (type = GOBJ_TYPE(ref->id)) == 0x37
                && !(npc->flags & 0x20000000)) {
                DamageGOBJ(obj->id, obj->id, ref->id, gWeaponInfo[NPC_WEAPON_ID(obj->id, f)].damageNear, 0x892);
            }
        }
    }
    if (npc->flags & 0x400000) {
        CobjRemoveCollisionBoxGobj(obj);
        npc->flags &= ~0x400000;
    }
    return ret;
}

void NPCDropGun(s32 id) {
    s32 start;
    Gobj *obj = gameObjectsInfo[id].runtime;
    NPC *npc;

    if (obj->healthInfo->health > 0) {
        npc = (obj)->npc;
        if (npc->flags & NPC_FLAG_HOSTAGE_TAKER) {
            if (!(npc->flags & 0x8000000)) {
                WeaponDrop(obj, 1);
                CASRequestAction(obj->id, 0x25);
                CASRequestAction(obj->id, 0x55);
            }
        } else {
            LevelGetPathInfo(id, &start, &mPath);
            npc->idleTicks = 0;
            npc->pathTicks = 0;
            npc->nameMsgId &= 1;
            npc->flags |= NPC_FLAG_LEAVE_PATH;
            if (NPCPointIQ(obj, mPath) != npc->curPoint) {
                WeaponDrop(obj, 1);
                CASRequestAction(obj->id, 0x25);
            }
        }
    }
}

void NPCDoDamage(Gobj *obj) {
    GameObjectHealth *health = obj->healthInfo;
    s32 id = obj->id;
    NPC *npc = (obj)->npc;
    s32 amount = health->health * 64000;
    s32 armor = health->armor;

    if (armor < 100) {
        armor = 100;
    }
    NPCSoundGobj(4, id, NULL, amount / armor + 0x280);
    if (obj->healthInfo->health > 0 && npc->hitTimer == 0 && obj->healthInfo->damage != 0) {
        if (GOBJ_TYPE(obj->id) == GOBJ_TYPE_SUBJECT) {
            PickupRemoveUseMsg(obj->id);
        }
        mNPCPos.vx = obj->anim->frame->matrix.t[0];
        mNPCPos.vy = obj->anim->frame->matrix.t[1];
        mNPCPos.vz = obj->anim->frame->matrix.t[2];
        mNPCPos.vy = -mNPCPos.vy;
        NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 1, 0);
        if (npc->nameMsgId > 40 && !((obj)->npc->flags & 2)) {
            npc->nameMsgId -= 20;
        }
        NPCRecordPlayerSighting(obj);
        if ((npc->flags & NPC_FLAG_GENERATED) && obj->id != gPlayerOffset && !(GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_FLAK_JACKET)
            && NPCNumEnemyAlive == 1 && !((obj)->npc->flags & 1) && !(rand() & 7)) {
            NPCDropGun(obj->id);
        }
        npc->hitTimer = 20;
        if (rand() & 1) {
            NPCPlayRandXA(obj, 0);
            return;
        }
    } else if (npc->flags & 2) {
        SysStopXA();
        return;
    } else if (obj->healthInfo->health <= 0 || obj->healthInfo->damageType == 0x58) {
        return;
    }
    NPCPlayRandXA(obj, 1);
}

void NPCObjDispatch(SysMsg *msg) {
    Gobj *obj = gameObjectsInfo[msg->to].runtime;
    NPC *npc;
    MATRIX m;
    GameObjectHealth *health;
    s32 save;
    s32 slot;
    s32 refId;
    Gobj *ref;
    s32 type;

    switch (msg->id) {
    case MSG_INIT:
        if (obj->npc == NULL) {
            LevelCreateGOBJ(obj->id, iAnimationArray);
            npc = EGSMemMalloc(sizeof(NPC));
            if (npc == NULL) {
                EGSDebugAssert(1, 0, mNPCSourceFile, 4884);
            }
            obj->npc = npc;
            LevelGetGameObjectMatrix(obj->id, &m);
            npc->groundY = m.t[1];
            EGSFrameSetMatrix(obj->anim->frame, 0, &m);
            obj->flags20 |= GOBJ_FLAG20_UPDATE_WHILE_SHOWN;
            NPCGobjInit(obj);
            obj->activationRange = 0;
        }
        obj->typeData = -1;
        break;
    case MSG_UPDATE:
        if (!(obj->flags23 & GOBJ_FLAG23_DISABLED)) {
            NPCDoAction(obj);
        }
        (obj)->npc->flags &= ~NPC_FLAG_KNEEL_REQUESTED;
        break;
    case MSG_DAMAGED_QUIET:
        NPCDoDamage(obj);
        break;
    case MSG_DEACTIVATE:
        NPCDeactivate(obj->id);
        break;
    case MSG_ACTIVATE:
        NPCActivate(obj->id);
        if (obj->cas->active == 10) {
            CASRequestAction(obj->id, 0x3E);
        }
        CASRequestAction(obj->id, 5);
        break;
    case MSG_TRIGGER:
        if (obj->healthInfo->health > 0 && GOBJ_TYPE(obj->id) != GOBJ_TYPE_SUBJECT) {
            refId = gameObjectsInfo[obj->id].refId;
            if (refId >= 0 && (ref = gameObjectsInfo[refId].runtime) != NULL) {
                type = GOBJ_TYPE(ref->id);
                if (type == GOBJ_TYPE_BOMB && (ref->flags1 & 0x80)) {
                    break;
                }
            }
            obj->flags23 &= ~GOBJ_FLAG23_DISABLED;
        }
        break;
    case MSG_TOGGLE:
    case MSG_USE:
        if (!(obj->flags0 & GOBJ_FLAG0_USED)) {
            obj->flags0 |= GOBJ_FLAG0_USED;
            gObjectInteractionCallback(obj->id);
            UseObject(obj->id);
        }
        break;
    case MSG_SAVE_STATE:
        save = 0;
        health = obj->healthInfo;
        if (health->health > 0 && (obj)->npc->curPoint != 0xFF) {
            if (obj->flags23 & GOBJ_FLAG23_DISABLED) {
                health->health = -1;
            } else {
                save = (obj)->npc->flags;
                save |= 0x40;
                if (obj->flags0 & GOBJ_FLAG0_USED) {
                    save |= 0x80;
                } else {
                    save &= ~0x80;
                }
                if (save & 0x20) {
                    if (save & 0x200) {
                        slot = obj->id - mFirstGeneratorNPCId;
                        save = (save & 0xFF) | (genData[slot].gen << 8) | (genData[slot].path << 16)
                               | (genData[slot].variant << 24);
                    } else {
                        save = 0;
                    }
                }
                *(s32 *)msg->data[0] = save;
                *(s16 *)msg->data[1] = (obj)->npc->awareness | ((obj)->npc->curPoint << 8);
            }
        }
        if (((obj)->npc->flags & NPC_FLAG_GENERATED) && save == 0) {
            obj->healthInfo->health = -1;
        }
        break;
    case MSG_RESTORE_STATE: {
        s32 saved = *(s32 *)msg->data[0];

        if (saved != 0) {
            NPCRestore(obj->id, ((u8 *)msg->data[1])[0], saved, ((u8 *)msg->data[1])[1]);
        } else if (obj->healthInfo->health <= 0) {
            obj->healthInfo->health = -1;
            obj->flags23 |= GOBJ_FLAG23_DISABLED;
        }
        break;
    }
    }
}

void NPCPickAimer(s32 id, s32 dist) {
    Gobj *obj;
    NPC *npc;
    s32 limit;
    s32 flags;
    s32 wflags;

    if (gSysInfo.level != LEVEL_PARK2) {
        obj = gameObjectsInfo[id].runtime;
        npc = (obj)->npc;
        limit = 0x400;
        if (npc->flags & NPC_FLAG_HOSTAGE_TAKER) {
            mActiveNPCId = id;
        } else if (mActiveNPCId < 0 && (!(obj->cas->flags & 2) || NPCNumEnemyAlive == 1)
                   && obj->healthInfo->health > 0 && npc->awareness == NPC_AWARE_ALERT) {
            if ((obj->id != gPlayerOffset
                     ? (*(u8 *)&gameObjectsInfo[obj->id].flags24 != 0
                        || ((flags = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GRENADES
                        || (flags & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GAS_GRENADES)
                     : gCurrentWeapon != 0)
                && GOBJ_TYPE(id) != GOBJ_TYPE_AGENT && !(npc->flags & 0x2000)) {
                mActiveNPCId = id;
            }
        } else if (id == mActiveNPCId) {
            if (dist < 0x333 && (obj->cas->flags & 2) && NPCNumEnemyAlive >= 2) {
                mActiveNPCId = -1;
            }
            limit = 0x2000;
        }
        if (gWeaponInfo[NPC_WEAPON(obj->id, wflags)].holdType == WEAPON_HOLD_LONG) {
            limit = 0x200;
        }
        if (dist <= limit) {
            npc->flags |= 0x20000;
        } else {
            npc->flags &= ~0x20000;
        }
    }
}

void NPCAim(void) {
}

void NPCAimAll(Gobj *obj) {
    s32 tid = obj->target->targetId;
    VECTOR pos;
    Gobj *t;
    s32 hostage;
    s32 flags;

    if (mActiveNPCId == obj->id) {
        if (!(obj->cas->flags & 0x400) && (obj)->npc->hitTimer == 0) {
            if ((obj)->npc->flags & NPC_FLAG_HOSTAGE_TAKER) {
                hostage = NPCPickHostageTarget(obj->id, 0);
                if (hostage >= 0) {
                    tid = hostage;
                    obj->target->targetId = hostage;
                }
            }
            if (tid >= 0) {
                t = gameObjectsInfo[tid].runtime;
                if (t->anim != NULL && (t->npc == NULL || ((t)->npc->flags & NPC_FLAG_ACTIVE))) {
                    if (t->kind == GOBJ_KIND_PLAYER || t->kind == GOBJ_KIND_NPC) {
                        pos.vx = (*t->anim->frames)->matrix.t[0];
                        pos.vy = (*t->anim->frames)->matrix.t[1];
                        pos.vz = (*t->anim->frames)->matrix.t[2];
                        pos.vy = -pos.vy - 8;
                    } else {
                        pos.vx = t->anim->frame->matrix.t[0];
                        pos.vy = t->anim->frame->matrix.t[1];
                        pos.vz = t->anim->frame->matrix.t[2];
                        pos.vy = -pos.vy;
                    }
                    if (gSysInfo.level == LEVEL_SILO) {
                        AnimateGobjRequestAim(obj, &(obj)->npc->lastSeenPos, 1, 0);
                    } else {
                        AnimateGobjRequestAim(obj, &pos, 1, 0);
                    }
                }
            }
        }
    } else if ((obj)->npc->awareness == NPC_AWARE_ALERT && tid >= 0) {
        if (obj->id != gPlayerOffset) {
            if (*(u8 *)&gameObjectsInfo[obj->id].flags24 == 0
                && ((flags = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GRENADES && (flags & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GAS_GRENADES) {
                return;
            }
        } else if (gCurrentWeapon == 0) {
            return;
        }
        if (GOBJ_TYPE(obj->id) != GOBJ_TYPE_AGENT && !((obj)->npc->flags & 0x2000)) {
            t = gameObjectsInfo[tid].runtime;
            if (t->anim != NULL && (t->npc == NULL || ((t)->npc->flags & NPC_FLAG_ACTIVE))) {
                if (t->kind == GOBJ_KIND_PLAYER || t->kind == GOBJ_KIND_NPC) {
                    pos.vx = (*t->anim->frames)->matrix.t[0];
                    pos.vy = (*t->anim->frames)->matrix.t[1];
                    pos.vz = (*t->anim->frames)->matrix.t[2];
                    pos.vy = -pos.vy - 8;
                } else {
                    pos.vx = t->anim->frame->matrix.t[0];
                    pos.vy = t->anim->frame->matrix.t[1];
                    pos.vz = t->anim->frame->matrix.t[2];
                    pos.vy = -pos.vy;
                }
                if ((obj->target->flags & 2) || tid != gPlayerOffset) {
                    AnimateGobjRequestAim(obj, &pos, 1, 1);
                } else {
                    AnimateGobjRequestAim(obj, &(obj)->npc->lastSeenPos, 1, 1);
                }
            }
        }
    }
}

void LOSOverride(VECTOR *pos) {
    if (pos != NULL) {
        mLosOverridePos.vx = pos->vx;
        mLosOverridePos.vy = pos->vy;
        mLosOverridePos.vz = pos->vz;
        mLosOverridePos.pad = 1;
    } else {
        mLosOverridePos.pad = 0;
    }
}

/* Is the object linked to a key (type 0x1C)? */
static inline u8 NPCHasKey(Gobj *obj) {
    s32 ref = gameObjectsInfo[obj->id].refId;
    s32 ret = 0;

    if (ref != -1 && ref != GOBJ_ID_666) {
        ret = gameObjectsModelInfo[gameObjectsInfo[ref].modelIndex].type == 0x1C;
    }
    return ret;
}

void NPCDropPickupStuff(s32 id) {
    Gobj *obj = gameObjectsInfo[id].runtime;
    s32 flags;

    if (*(u8 *)&gameObjectsInfo[obj->id].flags24 != 0
        || ((flags = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id])) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GRENADES || (flags & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GAS_GRENADES
        || obj->id == gPlayerOffset || (flags & 0x4000)) {
        WeaponDrop(obj, 1);
    }
    if (NPCHasKey(obj)) {
        KeyDroppedByNPC(obj);
    }
}

void NPCLosUpdateOtherStuff(s32 id) {
    VECTOR point;
    s32 start;
    PathPoint *path;
    s32 dist;
    Gobj *obj;
    NPC *npc;
    Gobj *aimer;
    s32 flags;
    TargetInfo *target;
    s16 bonus;

    mPCPos = gameObjectsInfo[gPlayerOffset].runtime->move->translation.cur.pos;
    if (id == gPlayerOffset) {
        npcVisibilityDistance = gActivationDistance = EGSDisplayGetFuzzyFoggedOutDistance();
        if (gSysInfo.level == LEVEL_PARK) {
            npcVisibilityDistance = 0xA00;
        }
        NPCGetNumActive();
        if (gSysInfo.level != LEVEL_CHOPPER) {
            NPCCheckGenerators();
        }
        if (mActiveNPCId >= 0
            && ((aimer = gameObjectsInfo[mActiveNPCId].runtime)->healthInfo->health <= 0
                || ((aimer)->npc->awareness != NPC_AWARE_ALERT && !((aimer)->npc->flags & NPC_FLAG_HOSTAGE_TAKER)))
            && gSysInfo.level != LEVEL_SILO) {
            mActiveNPCId = -1;
        }
    } else {
        obj = gameObjectsInfo[id].runtime;
        npc = (obj)->npc;
        mNPCPos = obj->move->translation.cur.pos;
        LevelGetPathInfo(obj->id, &start, &path);
        point.vx = path[npc->curPoint].x;
        point.vy = path[npc->curPoint].y;
        point.vz = path[npc->curPoint].z;
        EGSGeometry_GetFuzzyDistancePoint2Point(&point, &mPCPos, &dist);
        npc->pcDistFromPoint = dist;
        EGSGeometry_GetFuzzyDistancePoint2Point(&mNPCPos, &mPCPos, &dist);
        npc->pcDist = dist;
        if (NPCViewConeCheck(obj)) {
            npc->flags |= NPC_FLAG_SEES_PC;
        } else {
            npc->flags &= ~NPC_FLAG_SEES_PC;
        }
        if (npcPCInvisibleFlag) {
            npc->flags &= ~NPC_FLAG_SEES_PC;
        }
        if (obj->anim->unk00[8] & 0x40) {
            npc->flags |= 0x4000;
        } else {
            npc->flags &= ~0x4000;
        }
        if (obj->healthInfo->health > 0) {
            NPCIQ(obj);
        } else {
            NPCDeadContactTheLiving(obj);
            if (obj->healthInfo->health == 0) {
                VECTOR pos;
                VECTOR pc;
                s32 d;

                pc = gameObjectsInfo[gPlayerOffset].runtime->move->lowest;
                pos.vx = obj->anim->frame->matrix.t[0];
                pos.vy = obj->anim->frame->matrix.t[1];
                pos.vz = obj->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
                EGSGeometry_GetFuzzyDistancePoint2Point(&pos, &pc, &d);
                npc->pcDist = d;
                if (d < 0xA0) {
                    NPCDropPickupStuff(obj->id);
                }
            } else if (obj->move->edgeFlags & 0x100000) {
                NPCDropPickupStuff(obj->id);
            }
        }
    }
    TargetCalcProb(id);
    if (id != gPlayerOffset) {
        Gobj *self = gameObjectsInfo[id].runtime;
        NPC *selfNpc = (self)->npc;

        flags = selfNpc->flags;
        if ((flags & 0x80010) == 0x10) {
            self->target->hitChance = 200;
        } else if ((flags & 0x20000000) && (target = self->target)->targetId == gameObjectsInfo[self->id].refId) {
            if (target->flags & 2) {
                target->hitChance = 200;
            }
        } else {
            bonus = self->target->hitChance;
            if (bonus > 0 && (selfNpc->flags & 1) && self->target->targetId != gPlayerOffset) {
                self->target->hitChance = bonus + 50;
            }
        }
    }
    if (gSysInfo.level != LEVEL_SILO) {
        TargetSetThreatLevel(id);
    }
}

void NPCTakeShot(Gobj *obj, s32 dist) {
    NPC *npc = (obj)->npc;
    s32 restore = -1;
    s32 weapon;
    TargetInfo *target;
    s32 hit;
    Gobj *victim;
    s32 r;
    s32 d;
    u32 damage;
    s32 f;

    weapon = obj->id != gPlayerOffset ? NPC_WEAPON(obj->id, f) : gCurrentWeapon;
    if (obj->target->hitChance > 0 && GameSysIsTime(npc->restoreTick, gWeaponInfo[weapon].fireDelay)) {
        target = obj->target;
        npc->restoreTick = gExeTick;
        NPCSoundGobj(0, obj->id, NULL, 32000);
        if (!(target->flags & 8) && obj->healthInfo->health > 0) {
            NPCSetLOSFirstSeen(obj, 1, 0);
        }
        if (--npc->burstShots == 0) {
            r = rand();
            npc->shotDelay = gWeaponInfo[obj->id != gPlayerOffset ? NPC_WEAPON(obj->id, f) : gCurrentWeapon].fireDelay
                         + (((r & 0x1F) + 20) >> mNPCShotDelayShiftPerLevel[gSysInfo.level]);
        }
        WeaponSubRound(obj);
        if (weapon != WEAPON_GRENADE && weapon != WEAPON_GAS_GRENADE) {
            WeaponDoFiredCallback(obj->id, weapon);
        }
        if (npc->hitTimer != 0
            || (obj->target->targetId != gPlayerOffset && gameObjectsInfo[obj->id].refId <= 0 && gSysInfo.level != LEVEL_CATACOMB)) {
            if (obj->target->targetId >= 0) {
                EGSGeometry_GetFuzzyDistancePoint2Point(&mNPCPos,
                                                        &gameObjectsInfo[obj->target->targetId].runtime->move->translation.cur.pos, &d);
                if (d > 0x140) {
                    restore = obj->target->targetId;
                    target->targetId = -1;
                }
            }
        }
        hit = TargetShoot(obj, 0, 0);
        CASRequestAction(obj->id, 0x15);
        {
            VECTOR pos = obj->move->translation.cur.pos; /* unused */
        }
        EGSAnimGunFlash2(obj->anim, 2, gWeaponInfo[NPC_WEAPON(obj->id, f)].flashColor);
        SysSoundSetShootingExciteLevel();
        if (restore < 0) {
            if (hit) {
                victim = gameObjectsInfo[obj->target->targetId].runtime;
                if (dist > 1920) {
                    dist = 1920;
                }
                if (dist <= 960) {
                    damage = gWeaponInfo[obj->id != gPlayerOffset ? NPC_WEAPON(obj->id, f) : gCurrentWeapon].damageNear;
                } else {
                    damage = gWeaponInfo[obj->id != gPlayerOffset ? NPC_WEAPON(obj->id, f) : gCurrentWeapon].damageFar;
                }
                DamageGOBJ(obj->id, obj->id, victim->id, damage, 0xF);
                mNPCShotTick[npc->slot] = gExeTick + 60;
                if (victim->id == gPlayerOffset) {
                    NPCPlayRandXA(obj, 2);
                }
            }
        } else {
            target->targetId = restore;
        }
    }
}

void NPCDoShootingSchedule(void) {
    s32 i;
    s32 id;
    Gobj *obj;
    NPC *npc;

    s32 flags;

    for (i = NPC_SLOTS - 1; i != -1; i--) {
        mLastShotSlot++;
        if (mLastShotSlot >= NPC_SLOTS) {
            mLastShotSlot = 0;
        }
        id = npcList[mLastShotSlot];
        if (id >= 0) {
            obj = gameObjectsInfo[id].runtime;
            if (obj->healthInfo->health != -1) {
                npc = (obj)->npc;
                flags = npc->flags;
                if (npc->burstShots && (flags & 0x20000) && (!(flags & 0x10000) || obj->id == mActiveNPCId)
                    && (obj->move->edgeFlags & 0x100000) && npc->casAction == 0) {
                    NPCTakeShot(obj, npc->pcDist);
                }
                return;
            }
        }
    }
}

/* Object id a line of sight hit belongs to, -1 for none */
static inline s32 LOSHitGobjId(LOSHit *hit) {
    if (hit == NULL) {
        return -1;
    }
    if (hit->type == 1) {
        return hit->owner->id & 0x3FF;
    }
    return -1;
}

s32 NPCLosToPCProcess(s32 self, s32 pc) {
    u32 i;
    s32 seen = 0;
    s32 id;

    for (i = 0; i < losSortedCount; i++) {
        id = LOSHitGobjId(losHitsSorted[i]);
        if (id != self) {
            if (id == pc) {
                seen = 1;
                break;
            }
            if (id < 0) {
                break;
            }
        }
    }
    return seen;
}

/* Line of sight request (los.c; same as player.c's) */
typedef struct LOSRequest {
    /* 0x00 */ VECTOR *from;
    /* 0x04 */ VECTOR *to;
    /* 0x08 */ Gobj *fromObj;
    /* 0x0C */ Gobj *toObj;
    /* 0x10 */ VECTOR *dir;
    /* 0x14 */ void *angles;
    /* 0x18 */ s32 distance;
    /* 0x1C */ u8 *noHit;
    /* 0x20 */ VECTOR *hitPos;
    /* 0x24 */ VECTOR *hitNormal;
    /* 0x28 */ void *hitInfo;
    /* 0x2C */ u8 *windowHit;
    /* 0x30 */ void *windowInfo;
} LOSRequest;

void _LOSPoint2Point(LOSRequest *req);
void _LOSPointAlongDirection(LOSRequest *req);
s16 LOSGetSortOrder(void);
s32 HMDLOSLoop(GameObjectAnim *anim);
void ChopperTargeting(void *threat, u8 *inSight); /* chopper.ovl */
void NPCLosUpdateOtherStuff(s32 id);

/* TargetInfo.flags as bitfields (bit 4 is stored through store_bit_field: value first) */
typedef struct TargetFlagBits {
    /* 0x01 */ u32 b0 : 1;
    /* 0x02 */ u32 b1 : 1;
    /* 0x04 */ u32 b2 : 1;
    /* 0x08 */ u32 b3 : 1;
    /* 0x10 */ u32 seesPlayer : 1;
} TargetFlagBits;
#define TARGET_FLAG_BITS(t) ((TargetFlagBits *)&(t)->flags)

/* obj is reused for the camera-check object and for the aimed-at target (one pseudo, s1). */
void NPCLosCheck(void) {
    VECTOR dir;
    VECTOR from;
    u8 inSight;
    s32 dist;
    u8 hitP2P;
    u8 hit;
    u8 hitWindow;
    s32 d2;
    Gobj *player;
    s32 tries;
    s32 done = 0;
    s32 id;
    s32 i;
    Gobj *obj;
    Gobj *self;
    TargetInfo *target;
    s32 forced;
    s32 hitId;
    u32 n;
    LOSHit *h;
    LOSHit *last;
    s32 type;

    tries = 2;
    if ((u32)gExeTick < 5) {
        return;
    }
    player = gameObjectsInfo[gPlayerOffset].runtime;
    for (;;) {
        getNPCIndex = mLosCheckIndex;
        NPC_NEXT_ID(id, i)
        if (id < 0) {
            getNPCIndex = 0;
            if (--tries == 0) {
                mLosCheckIndex = 0;
                goto update;
            }
            if (++mLosCheckPhase > 0) {
                mLosCheckPhase = -1;
            }
            if (id != gPlayerOffset) {
                id = gPlayerOffset;
            } else {
                i = 0;
                NPC_SCAN_IDS(id, i)
                if (id < 0) {
                    getNPCIndex = 0;
                    goto update;
                }
            }
        }
        obj = gameObjectsInfo[id].runtime;
        mLosCheckIndex = getNPCIndex;
        if (GOBJ_TYPE(obj->id) == GOBJ_TYPE_CHOPPER) {
            u32 was = obj->target->flags >> 3;

            ChopperTargeting(&obj->target->threat, &inSight);
            if ((was & 1) != inSight) {
                if (inSight) {
                    InterfaceAddNPC(obj->id);
                } else if (obj->npc != NULL) {
                    InterfaceRemoveNPC(obj->id);
                }
                obj->target->flags = (obj->target->flags & ~8) | ((inSight & 1) << 3);
            }
            if (!inSight) {
                player->target->targetId = -1;
            }
            mLosCheckIndex = getNPCIndex;
            return;
        }
        if (!EGSDisplayHMDInActiveSector(obj->anim)) {
            obj->target->flags &= ~2;
            goto update;
        }
        {
        VECTOR a;
        VECTOR b;

        if (obj->healthInfo->health <= 0 && mLosCheckPhase > 0) {
            if (id != gPlayerOffset) {
                b = gameObjectsInfo[gPlayerOffset].runtime->move->lowest;
                a.vx = obj->anim->frame->matrix.t[0];
                a.vy = obj->anim->frame->matrix.t[1];
                a.vz = obj->anim->frame->matrix.t[2];
                a.vy = -a.vy;
                EGSGeometry_GetFuzzyDistancePoint2Point(&a, &b, &dist);
                (obj)->npc->pcDist = dist;
            }
        } else if (mLosCheckPhase < 0) {
            {
            LOSRequest p2p;

            obj = gameObjectsInfo[id].runtime;
            b = obj->move->lowest;
            b.vy += 0x20;
            a.vx = gCamera->display->frame->matrix.t[0];
            a.vy = gCamera->display->frame->matrix.t[1];
            done = 1;
            a.vz = gCamera->display->frame->matrix.t[2];
            p2p.from = &a;
            p2p.to = &b;
            a.vy = -a.vy;
            p2p.fromObj = NULL;
            p2p.toObj = obj;
            p2p.noHit = &hitP2P;
            p2p.hitPos = NULL;
            p2p.hitNormal = NULL;
            p2p.hitInfo = NULL;
            p2p.windowHit = NULL;
            p2p.windowInfo = NULL;
            _LOSPoint2Point(&p2p);
            ((s16 *)obj->anim->unk14)[1] = obj->cas->active != 8 ? LOSGetSortOrder() : -1;
            if (hitP2P == 0 && losHitsSorted[0]->z < 0x80) {
                obj->anim->unk00[0xB] &= ~0x40;
                if (obj->healthInfo->health == -1) {
                    obj->anim->unk00[0xB] &= ~0x20;
                }
            } else {
                obj->anim->unk00[0xB] |= 0x40;
                if (hitP2P && id != gPlayerOffset && (obj->anim->unk00[8] & 0x40) && obj->healthInfo->health > 0) {
                    NPCSetLOSFirstSeen(obj, 1, 1);
                }
                if (obj->healthInfo->health <= 0) {
                    obj->anim->unk00[0xB] |= 0x20;
                }
            }
            }
        } else if (mLosCheckPhase == 0) {
            LOSRequest p2p;

            last = NULL;
            hitWindow = 0;
            hit = 0;
            self = gameObjectsInfo[id].runtime;
            target = self->target;
            forced = 0;
            if (id != gPlayerOffset) {
                if (target->targetId != gPlayerOffset && id != gObjPlayer->target->targetId
                    && ((self)->npc->flags & 0x10000000)) {
                    type = GOBJ_TYPE(id);
                    if (type != GOBJ_TYPE_COP && type != GOBJ_TYPE_AGENT && type != GOBJ_TYPE_SUBJECT) {
                        forced = 1;
                    }
                }
                if (!((self)->npc->flags & 0x10000000)) {
                    (self)->npc->flags |= 0x10000000;
                } else {
                    (self)->npc->flags &= ~0x10000000;
                }
            }
            if (forced) {
                {
                LOSRequest ray;

                from.vx = (*self->anim->frames)->matrix.t[0];
                from.vy = (*self->anim->frames)->matrix.t[1];
                from.vz = (*self->anim->frames)->matrix.t[2];
                from.vy = -from.vy - 8;
                dir.vx = (*gObjPlayer->anim->frames)->matrix.t[0];
                dir.vy = (*gObjPlayer->anim->frames)->matrix.t[1];
                dir.vz = (*gObjPlayer->anim->frames)->matrix.t[2];
                dir.vy = -dir.vy - 8;
                dir.vx -= from.vx;
                dir.vy -= from.vy;
                dir.vz -= from.vz;
                ray.from = &from;
                ray.dir = &dir;
                ray.distance = 0x1900;
                ray.fromObj = NULL;
                ray.toObj = NULL;
                ray.noHit = &hit;
                ray.hitPos = NULL;
                ray.hitNormal = NULL;
                ray.hitInfo = NULL;
                ray.windowHit = NULL;
                ray.windowInfo = NULL;
                _LOSPointAlongDirection(&ray);
                if (!hit) {
                    hit = NPCLosToPCProcess(id, gPlayerOffset);
                }
                done = 1;
                TARGET_FLAG_BITS(target)->seesPlayer = hit;
                }
            } else {
                if (self->target->targetId >= 0) {
                    obj = gameObjectsInfo[self->target->targetId].runtime;
                    if (obj != NULL
                        && ((obj->anim->frames != NULL && self->anim->frames != NULL)
                            || (((self)->npc->flags & 0x20000000) && obj->id == gameObjectsInfo[self->id].refId))) {
                        if (obj->id == gPlayerOffset && mLosOverridePos.pad) {
                            dir.vx = mLosOverridePos.vx;
                            dir.vy = mLosOverridePos.vy;
                            dir.vz = mLosOverridePos.vz;
                        } else if (obj->kind == GOBJ_KIND_PLAYER || obj->kind == GOBJ_KIND_NPC) {
                            dir.vx = (*obj->anim->frames)->matrix.t[0];
                            dir.vy = (*obj->anim->frames)->matrix.t[1];
                            dir.vz = (*obj->anim->frames)->matrix.t[2];
                            dir.vy = -dir.vy - 8;
                        } else {
                            dir.vx = obj->anim->frame->matrix.t[0];
                            dir.vy = obj->anim->frame->matrix.t[1];
                            dir.vz = obj->anim->frame->matrix.t[2];
                            dir.vy = -dir.vy;
                        }
                        from.vx = (*self->anim->frames)->matrix.t[0];
                        from.vy = (*self->anim->frames)->matrix.t[1];
                        from.vz = (*self->anim->frames)->matrix.t[2];
                        done = 1;
                        from.vy = -from.vy - 8;
                        dir.vx -= from.vx;
                        dir.vy -= from.vy;
                        dir.vz -= from.vz;
                    }
                }
                if (!done) {
                    done = 1;
                    if (self->kind == GOBJ_KIND_PLAYER || self->kind == GOBJ_KIND_NPC) {
                        from.vx = (*self->anim->frames)->matrix.t[0];
                        from.vy = (*self->anim->frames)->matrix.t[1];
                        from.vz = (*self->anim->frames)->matrix.t[2];
                        from.vy = -from.vy - 8;
                        if (self->id == gPlayerOffset && (self->cas->flags & 0x2000000)) {
                            dir.vx = gCamera->display->frame->matrix.m[0][2];
                            dir.vy = gCamera->display->frame->matrix.m[1][2];
                            dir.vz = gCamera->display->frame->matrix.m[2][2];
                            dir.vy = 0;
                        } else if ((self->cas->flags & 0x1000120) == 0x120) {
                            /* head bone frame, converted to GTE (y-down) axes */
                            s16 m[3][3];

                            m[0][0] = self->anim->frames[8]->matrix.m[0][0];
                            m[0][1] = -self->anim->frames[8]->matrix.m[0][1];
                            m[0][2] = self->anim->frames[8]->matrix.m[0][2];
                            m[1][0] = -self->anim->frames[8]->matrix.m[1][0];
                            m[1][1] = self->anim->frames[8]->matrix.m[1][1];
                            m[1][2] = -self->anim->frames[8]->matrix.m[1][2];
                            m[2][0] = self->anim->frames[8]->matrix.m[2][0];
                            m[2][1] = -self->anim->frames[8]->matrix.m[2][1];
                            m[2][2] = self->anim->frames[8]->matrix.m[2][2];
                            dir.vx = m[0][1];
                            dir.vy = m[1][1];
                            dir.vz = m[2][1];
                            dir.vx = -dir.vx;
                            dir.vy = -dir.vy;
                            dir.vz = -dir.vz;
                        } else {
                            dir.vx = self->anim->frame->matrix.m[0][2];
                            dir.vy = self->anim->frame->matrix.m[1][2];
                            dir.vz = self->anim->frame->matrix.m[2][2];
                            dir.vy = -dir.vy;
                        }
                    } else {
                        from.vx = self->anim->frame->matrix.t[0];
                        from.vy = self->anim->frame->matrix.t[1];
                        from.vz = self->anim->frame->matrix.t[2];
                        from.vy = -from.vy;
                        dir.vx = self->anim->frame->matrix.m[0][2];
                        dir.vy = self->anim->frame->matrix.m[1][2];
                        dir.vz = self->anim->frame->matrix.m[2][2];
                        dir.vy = -dir.vy;
                    }
                    obj = NULL;
                }
                {
                    LOSRequest ray;

                    ray.from = &from;
                    ray.dir = &dir;
                    ray.distance = 0x1900;
                    ray.noHit = &hit;
                    ray.hitPos = &target->targetPos;
                    ray.hitNormal = &target->targetNormal;
                    ray.windowHit = &hitWindow;
                    ray.fromObj = NULL;
                    ray.toObj = NULL;
                    ray.hitInfo = NULL;
                    ray.windowInfo = &p2p;
                    _LOSPointAlongDirection(&ray);
                }
                for (n = 0; n < losSortedCount; n++) {
                    h = losHitsSorted[n];
                    hitId = LOSHitGobjId(h);
                    if (hitId == id) {
                        continue;
                    }
                    last = h;
                    if (hitId >= 0) {
                        Gobj *g = gameObjectsInfo[hitId].runtime;

                        if (obj != NULL && hitId == obj->id) {
                            if (g->kind == GOBJ_KIND_PLAYER || g->kind == GOBJ_KIND_NPC) {
                                HMDLOSLoop(g->anim);
                            }
                            target->targetPos = last->point;
                            target->targetNormal = last->normal;
                            hit = 1;
                            last = n + 1 < losSortedCount ? losHitsSorted[n + 1] : NULL;
                            break;
                        }
                        if (g->kind != GOBJ_KIND_NPC || HMDLOSLoop(g->anim)) {
                            hit = 0;
                            break;
                        }
                    } else if (h->type != 2) {
                        hit = 0;
                        break;
                    }
                }
                if (last != NULL) {
                    target->losPos = last->point;
                    target->losNormal = last->normal;
                    target->dmgFX = *last->face >> 16 & 0x3F;
                    if (last->type == 1) {
                        target->losVictim = last->owner->id & 0x3FF;
                    } else {
                        target->losVictim = -1;
                    }
                } else {
                    GTEMath_VectorNormal(&dir, &dir);
                    target->losNormal.vx = dir.vx;
                    target->losNormal.vy = dir.vy;
                    target->losNormal.vz = dir.vz;
                    target->losPos.vx = from.vx + dir.vx;
                    target->losPos.vy = from.vy + dir.vy;
                    target->losPos.vz = from.vz + dir.vz;
                    target->losVictim = -1;
                    target->dmgFX = 0x19;
                }
                if (obj->id == gPlayerOffset && mLosOverridePos.pad && !hit) {
                    EGSGeometry_GetFuzzyDistancePoint2Point(&from, &target->losPos, &d2);
                    if ((self)->npc->pcDist < d2) {
                        hit = 1;
                    }
                }
                target->flags = (target->flags & ~2) | ((hit & 1) << 1);
                target->hitId = obj->id;
                if (hitWindow && (u8)(s32)p2p.to == 2) {
                    target->shotGobj = ((s16 *)p2p.from)[1];
                } else {
                    target->shotGobj = -1;
                }
                if (obj->id == gPlayerOffset) {
                    if (hit && (self->anim->unk00[8] & 0x40)) {
                        NPCSetLOSFirstSeen(self, 1, 1);
                    }
                    if (!hit) {
                        hit = NPCLosToPCProcess(id, gPlayerOffset);
                    }
                    TARGET_FLAG_BITS(target)->seesPlayer = hit;
                } else if (self->id == gPlayerOffset) {
                    if (hit && target->losVictim >= 0) {
                        Gobj *seen = gameObjectsInfo[target->losVictim].runtime;

                        if (seen->kind == GOBJ_KIND_NPC) {
                            if ((obj)->npc->awareness != NPC_AWARE_NONE) {
                                npcRequestKneel(obj);
                            }
                            if ((seen)->npc->awareness != NPC_AWARE_NONE) {
                                npcRequestKneelRelease(seen);
                            }
                        }
                    }
                    if (obj != NULL) {
                        if (!hit) {
                            hit = NPCLosToPCProcess(gPlayerOffset, id);
                        }
                        TARGET_FLAG_BITS(obj->target)->seesPlayer = hit;
                    }
                }
            }
        }
        }
        if (done) {
            break;
        }
    }
update:
    if (id >= 0) {
        NPCLosUpdateOtherStuff(id);
        if (npcAlertByScream) {
            npcAlertByScream--;
        }
    }
    NPCDoShootingSchedule();
}

void NPCInitSlot(Gobj *obj, s32 slot) {
    VECTOR from;
    VECTOR to;
    s32 start;

    (obj)->npc->slot = slot;
    TargetInitGobj(obj, &mNPCTargets[slot], 2, 2);
    obj->target->kind = 1;
    obj->target->unusedB4 = 0;
    obj->target->unusedB8 = 0;
    obj->move = &mNPCMoves[slot];
    MovementGobjInit(obj, 0, 0, 0, 0);
    obj->move->charMove = &mNPCCharMoves[slot];
    MovementGobjInitCAS(obj, 0x75C0, 0x18500, 0x1000, 0x333, 0x333, 0);
    PhysicsGobjBasicInit(obj, -1, 1);
    CollisionGobjBasicInit(obj, 0x80000001, 0, 0, -1, -1);
    mNPCShotTick[slot] = 0xA0;
    LevelGetPathInfo(obj->id, &start, &mPath);
    from.vx = mPath[(obj)->npc->nextPoint].x;
    from.vy = mPath[(obj)->npc->nextPoint].y;
    from.vz = mPath[(obj)->npc->nextPoint].z;
    to.vx = mPath[(obj)->npc->curPoint].x;
    to.vy = mPath[(obj)->npc->curPoint].y;
    to.vz = mPath[(obj)->npc->curPoint].z;
    obj->move->charMove->pathActive = 1;
    obj->move->charMove->pathFrom = from;
    obj->move->charMove->pathTo = to;
    (obj)->npc->flags &= ~NPC_FLAG_POINT_ACTION;
    (obj)->npc->pathTicks = 0;
    mInteractInRange[slot] = 0;
}

void NPCUninitSlot(Gobj *obj) {
    (obj)->npc->slot = -1;
    obj->target = NULL;
    obj->move = NULL;
}

void NPCListAdd(Gobj *obj) {
    s32 slot = -1;
    s32 i;

    for (i = 0; i < NPC_SLOTS; i++) {
        if (npcList[i] < 0) {
            slot = i;
            break;
        }
    }
    npcList[slot] = obj->id;
    NPCInitSlot(obj, slot);
}

void NPCListDelete(Gobj *obj) {
    npcList[(obj)->npc->slot] = -1;
    NPCUninitSlot(obj);
}

void NPCActivate(s32 id) {
    Gobj *obj = gameObjectsInfo[id].runtime;
    NPC *npc = (obj)->npc;
    s32 ref;
    Gobj *hostage;

    if (!(npc->flags & NPC_FLAG_ACTIVE) && npc != NULL) {
        if (npc->curPoint == 0xFF) {
            npc->curPoint = 0;
        }
        EGSDisplayHMDCache(obj->anim, 1);
        NPCListAdd(obj);
        MovementAddGobj(obj);
        CobjAddBulletCollisionBoxGobj(obj, 1, 0, 0);
        WeaponReplace(obj);
        if (!(npc->flags & 0x400000)) {
            CobjAddCollisionBoxGobj(obj, 1, 0, 1, 0);
            npc->flags |= 0x400000;
        }
        if (gNPCLevelAlertFlag && !(GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_ALERT_LEVEL)) {
            NPCSetAwarenessLevel(obj, NPC_AWARE_SUSPICIOUS, 0, 0);
        }
        npc->flags |= NPC_FLAG_ACTIVE;
        obj->anim->unk00[0xB] &= ~0x40;
        NPCSetLOSFirstSeen(obj, 0, 0);
        if (npc->flags & 2) {
            npc->awareness = NPC_AWARE_ALERT;
            NPCPutFireOnNPCShow(id);
            SysPlayXA(0x288, (s32)obj, 0);
        }
        npc->lastSeenPos = mPCPos;
        npc->activeTicks = 0;
        npc->hitTimer = 0;
        if (gSysInfo.level == LEVEL_SILO) {
            obj->flags23 |= GOBJ_FLAG23_ALWAYS_ACTIVE;
            npc->actionTimer = 60;
            npc->shotDelay = 60;
            if (id != gLevelSpecificNpcID) {
                npc->nameMsgId = 11;
            }
        }
        if (npc->flags & 0x8000000) {
            if (obj->healthInfo->health > 0) {
                CASRequestAction(id, 0x55);
            }
        } else {
            ref = gameObjectsInfo[obj->id].refId;
            hostage = gameObjectsInfo[ref].runtime;
            if (ref >= 0 && hostage != NULL && hostage->npc != NULL) {
                npcHostageSetActivation(obj, 1);
            }
        }
        if (id == gLevelSpecificNpcID) {
            npc->xaTimer = 0;
            if (gSysInfo.level == LEVEL_SUBWAY) {
                npc->voice = 2;
            } else if (gSysInfo.level == LEVEL_PARK) {
                npc->voice = 6;
            } else if (gSysInfo.level == LEVEL_SUBWAY3) {
                npc->voice = 7;
            } else {
                npc->voice = 3;
            }
        } else if (id == gLevelSpecificNpcID2) {
            npc->xaTimer = 0;
            if (gSysInfo.level == LEVEL_MUSEUM) {
                npc->voice = 5;
            } else if (gSysInfo.level == LEVEL_MUSEUM2) {
                npc->voice = 7;
            } else {
                npc->voice = 4;
            }
        } else if (obj->id == gPlayerOffset || (GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_FLAK_JACKET)) {
            npc->flags |= 0x40000000;
        }
        if (gNpcAllOnRadarFlag) {
            InterfaceAddNPC(id);
        }
    }
}

void NPCDeactivate(s32 id) {
    Gobj *obj = gameObjectsInfo[id].runtime;
    NPC *npc = (obj)->npc;
    s32 flags;
    s32 ref;
    Gobj *hostage;

    if (npc->flags & NPC_FLAG_ACTIVE) {
        if (npc != NULL) {
            if (NPCPopRemoveID == id) {
                NPCPopRemoveID = -1;
            }
            if (gNpcAllOnRadarFlag) {
                InterfaceRemoveNPC(obj->id);
            }
            EGSDisplayHMDCache(obj->anim, 0);
            MovementRemoveGobj(obj);
            WeaponDrop(obj, 0);
            CobjRemoveBulletCollisionBoxGobj(obj);
            if (npc->flags & 0x400000) {
                CobjRemoveCollisionBoxGobj(obj);
                npc->flags &= ~0x400000;
            }
            NPCSetLOSFirstSeen(obj, 0, 0);
            NPCListDelete(obj);
            flags = npc->flags;
            npc->flags = flags & ~0x200;
            if (flags & 4) {
                NPCPutFireOnNPCHide(id);
            }
            if (!(npc->flags & NPC_FLAG_GENERATED) && obj->healthInfo->health == -1) {
                obj->flags23 |= GOBJ_FLAG23_DISABLED;
            }
            ref = gameObjectsInfo[obj->id].refId;
            hostage = gameObjectsInfo[ref].runtime;
            if (ref >= 0 && hostage != NULL && hostage->npc != NULL) {
                npcHostageSetActivation(obj, 0);
            }
        }
        if (mCopDeactivateCallback != NULL && GOBJ_TYPE(id) == GOBJ_TYPE_COP) {
            mCopDeactivateCallback(id);
        }
    }
    if (obj->id == mActiveNPCId) {
        mActiveNPCId = -1;
    }
    if (obj->id == mStrafingNPCId) {
        mStrafingNPCId = -1;
    }
    NPCGetNumActive();
}

void NPCRestore(s32 id, u8 awareness, s32 flags, u8 point) {
    Gobj *obj = gameObjectsInfo[id].runtime;
    NPC *npc = (obj)->npc;
    VECTOR pos;
    s32 start;
    s32 gen;

    if (!(flags & 0x40)) {
        obj->flags23 |= GOBJ_FLAG23_DISABLED;
        return;
    }
    obj->flags23 &= ~GOBJ_FLAG23_DISABLED;
    if (flags & 0x80) {
        obj->flags0 |= GOBJ_FLAG0_USED;
    } else {
        obj->flags0 &= ~GOBJ_FLAG0_USED;
    }
    if ((flags & 0x20) && id >= 0) {
        gen = (flags >> 8) & 0xFF;
        if (gen != 0xFF) {
            NPCCreateGenerator(&generatorInfo[gen], id, (flags >> 16) & 0xFF, (u32)flags >> 24);
        }
    }
    LevelGetPathInfo(id, &start, &mPath);
    if (point != 0) {
        pos.vx = mPath[point].x;
        pos.vy = mPath[point].y;
        pos.vz = mPath[point].z;
        gameObjectsInfo[id].matrix.t[0] = pos.vx;
        gameObjectsInfo[id].matrix.t[1] = pos.vy;
        gameObjectsInfo[id].matrix.t[2] = pos.vz;
        EGSFrameSetPosition(obj->anim->frame, 0, &pos);
        EGSFrameUpdateHierarchy(obj->anim->frame);
    }
    npc->awareness = awareness;
    npc->curPoint = point;
    npc->nextPoint = point;
    npc->flags = (npc->flags & ~0x3F) | (flags & 0x3F);
    if (awareness) {
        npc->lastSeenPos.vx = gObjPlayer->anim->frame->matrix.t[0];
        npc->lastSeenPos.vy = gObjPlayer->anim->frame->matrix.t[1];
        npc->lastSeenPos.vz = gObjPlayer->anim->frame->matrix.t[2];
        npc->lastSeenPos.vy = -npc->lastSeenPos.vy;
        npc->awareness = NPC_AWARE_ALERT;
    }
    npc->restoreTick = gExeTick;
}

s32 NPCAddGobjToRadar(s32 id) {
    s32 slot = -1;
    s32 i;
    Gobj *obj = gameObjectsInfo[id].runtime;

    for (i = 0; i < NPC_SLOTS; i++) {
        if (npcList[i] < 0) {
            slot = i;
            break;
        }
    }
    npcList[slot] = id;
    obj->target = &mNPCTargets[slot];
    obj->move = &mNPCMoves[slot];
    return slot;
}

void NPCDeleteGobjFromRadar(s32 id, s32 slot) {
    npcList[slot] = -1;
}

void NPCCopDeactivateWashingtonCallback(s16 id) {
    s32 ref = gameObjectsInfo[id].refId;

    if (ref != -1 && ref != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[ref].modelIndex].type == GOBJ_TYPE_BOMB
        && !(gameObjectsInfo[ref].runtime->flags1 & 0x80)) {
        DamageDestroyImmediately(-1, id);
    }
}

void NPCHazmatProximityCheck(Gobj *arg) {
    Gobj *obj = arg;
    VECTOR me;
    VECTOR pc;
    u32 dist;

    if (obj->healthInfo->health > 0) {
        pc = gObjPlayer->move->translation.cur.pos;
        me = obj->move->translation.cur.pos;
        EGSGeometry_GetFuzzyXZDistancePoint2Point(&me, &pc, &dist);
        if (dist < 0xF00) {
            SysExeTickQueueTimer(NPCHazmatProximityCheck, 2, arg);
            return;
        }
        NPCHazmatKill(obj->id, obj->id);
    }
}

void NPCHazmatStart(s32 id) {
    Gobj *obj = gameObjectsInfo[id].runtime;

    obj->flags23 &= ~GOBJ_FLAG23_DISABLED;
    GSActivateGameObject(obj, gCamera->display, 0);
    obj->flags23 |= GOBJ_FLAG23_ALWAYS_ACTIVE;
    SysExeTickQueueTimer(NPCHazmatProximityCheck, 10, obj);
}

void NPCHazmatStop(s32 id) {
    Gobj *obj = gameObjectsInfo[id].runtime;

    obj->flags23 = (obj->flags23 & ~GOBJ_FLAG23_ALWAYS_ACTIVE) | 8;
    SysExeTickQueueTimer(NPCHazmatProximityCheck, 0, obj);
}

void NPCHazmatKill(s32 id, s32 by) {
    Gobj *obj = gameObjectsInfo[id].runtime;

    NPCHazmatStop(id);
    if (obj->healthInfo->health > 0) {
        DamageDestroyImmediately(id, by);
    }
}

void NPCCopDamagedCallback(s16 id, s16 by) {
    s32 type = GOBJ_TYPE(id);

    if (!mCopDamagedXAPlayed && (type == GOBJ_TYPE_COP || type == GOBJ_TYPE_AGENT)) {
        mCopDamagedXAPlayed = 1;
        SysPlayXA(0x7F, (s32)gameObjectsInfo[id].runtime, 0);
    }
}

void NPCCopKilledWashington(s16 id, s16 by, s32 refId, s32 objective, s32 objective2) {
    if (by == gPlayerOffset) {
        if (gObjectives == NULL || !(gObjectives->parametersFailed & (1 << objective))) {
            if (++gLevelInnocentsKilled == 1) {
                if (refId != -1 && !(gameObjectsInfo[refId].runtime->flags1 & 0x80) && refId != GOBJ_ID_666
                    && gameObjectsModelInfo[gameObjectsInfo[refId].modelIndex].type == GOBJ_TYPE_BOMB) {
                    NPCHazmatKill(id, by);
                    if (gObjectives != NULL) {
                        gObjectives->objectivesFailed |= 1 << objective2;
                    }
                }
                if (SysSoundIsXAPlaying()) {
                    SysStopXA();
                }
                LevelMissionFailed((s16)objective, 0x80, 0);
            }
        }
    } else if (refId != -1) {
        if (!(gameObjectsInfo[refId].runtime->flags1 & 0x80) && refId != GOBJ_ID_666
            && gameObjectsModelInfo[gameObjectsInfo[refId].modelIndex].type == GOBJ_TYPE_BOMB
            && (gObjectives == NULL || !(gObjectives->objectivesFailed & (1 << objective2)))) {
            if (SysSoundIsXAPlaying()) {
                SysStopXA();
            }
            NPCHazmatKill(id, by);
            LevelMissionFailed((s16)objective2, 0x7A, 1);
        }
    }
}

void NPCDamagedByPC(s32 id) {
    Gobj *obj = gameObjectsInfo[id].runtime;
    s32 type;

    if (gSysInfo.level != LEVEL_WHOUSE) {
        if ((obj)->npc->flags & 1) {
            type = GOBJ_TYPE(id);
            if (type != GOBJ_TYPE_COP && type != GOBJ_TYPE_AGENT && type != GOBJ_TYPE_SUBJECT) {
                mNonCopDamagedByPC = 1;
            } else if (gSysInfo.level == LEVEL_SUBWAY && !copKilledByPCFlag && obj->healthInfo->health <= 0) {
                copKilledByPCFlag = 1;
            }
        }
    } else {
        NPCDamaged(id, gPlayerOffset);
    }
    NPCSetAwarenessLevel(obj, NPC_AWARE_ALERT, 0, 1);
}

s32 NPCGetCamera(s32 id) {
    s32 ret;
    s32 cam = ObjectInvisibleMatchToRefID(id, 0x77);

    ret = -1;
    if (id != cam) {
        ret = cam;
    }
    return ret;
}

void *NPCCombatModeCallback(void (*cb)()) {
    void *old = mCombatModeCallback;
    mCombatModeCallback = cb;
    return old;
}

void *NPCSetCopDeactivateCallback(void (*cb)()) {
    void *old = mCopDeactivateCallback;
    mCopDeactivateCallback = (void (*)(s16))cb;
    return old;
}

void *NPCSetInteractEnteredRangeCallback(void (*cb)()) {
    void *old = mInteractEnteredRangeCallback;
    mInteractEnteredRangeCallback = cb;
    return old;
}

void *NPCSetInteractExitedRangeCallback(void (*cb)()) {
    void *old = mInteractExitedRangeCallback;
    mInteractExitedRangeCallback = cb;
    return old;
}

void *NPCSetInteractOtherCallback(void (*cb)()) {
    void *old = mInteractOtherCallback;
    mInteractOtherCallback = cb;
    return old;
}

void NPCInteractRangeCheck(Gobj *obj) {
    VECTOR pos;
    VECTOR pc;
    s32 dist;
    u8 was;

    if (!(obj->flags0 & GOBJ_FLAG0_USED)) {
        pc = gObjPlayer->move->lowest;
        pos.vx = obj->anim->frame->matrix.t[0];
        pos.vy = obj->anim->frame->matrix.t[1];
        pos.vz = obj->anim->frame->matrix.t[2];
        pos.vy = -pos.vy;
        EGSGeometry_GetFuzzyDistancePoint2Point(&pos, &pc, &dist);
        was = mInteractInRange[(obj)->npc->slot];
        mInteractInRange[(obj)->npc->slot] = dist < 0xA0;
        if (dist < 0x140) {
            (obj)->npc->flags |= 0x1000000;
        } else {
            (obj)->npc->flags &= ~0x1000000;
        }
        if (was != mInteractInRange[(obj)->npc->slot]) {
            if (was) {
                if (mInteractExitedRangeCallback != NULL) {
                    mInteractExitedRangeCallback(obj->id);
                }
                PickupRemoveUseMsg(obj->id);
                SysPostMessage(MSG_USE_CANCEL, 3, obj->id, gPlayerOffset, 0, 0, 0, 0);
            } else {
                if (mInteractEnteredRangeCallback != NULL) {
                    mInteractEnteredRangeCallback(obj->id);
                }
                PickupAddUseMsg(obj->id, 3);
                SysPostMessage(MSG_TOGGLE, 4, obj->id, gPlayerOffset, 0, 0, 0, 0);
            }
        } else if (mInteractOtherCallback != NULL) {
            mInteractOtherCallback(obj->id);
        }
    }
}

