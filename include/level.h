#ifndef LEVEL_H
#define LEVEL_H

#include "common.h"
#include "gameobj.h"

/* Hooks level overlays install from their init function. */
void DamageSetDamagedCallback(void (*cb)(s16 id, s16 by));
void DamageSetDestroyedCallback(void (*cb)(s16 id, s16 by));
s32 (*LevelSetEOLCallback(s32 (*cb)()))(); /* cb returns nonzero to allow the end of level */
void *UseSetBombCallback(void (*cb)()); /* returns the previous callback */
void *UseSetLevSpecObjCallback(void (*cb)()); /* returns the previous callback */
void *UseSetSwitchCallback(void (*cb)()); /* returns the previous callback */
void *UseSetComputerCallback(void (*cb)()); /* returns the previous callback */
void ObjectSetQuipObjectCallback(void (*cb)());
void ObjectSetSpecialObjectCallback(void (*cb)());
void *SetLockedStringCallback(void (*cb)()); /* returns the previous callback */
void *SetUseStringCallback(void (*cb)()); /* returns the previous callback */

void NPCCopDamagedCallback(s16 id, s16 by);
void ObjectBombDamagedCallback(s16 id, s16 by);
void NPCCopKilledWashington(s16 id, s16 by, s32 refId, s32 arg3, s32 arg4);
void ObjectBombDeath(s32 reason, s32 xa, s32 secondary, s32 id);
void ObjectBigExplosionFX(s16 id, void *pos, s32 radius, s32 arg3, s32 arg4);
void DamageRadius(s16 id, void *pos, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void NPCHazmatStart(s32 id);
void SysPlayXA(s32 track, s32 arg1, s32 arg2);
void InterfaceCountdownAbort(void);

/*
 * Objectives and mission parameters of a level (SaveObjectivesNTimersReinit installs the
 * overlay's table as gObjectives; the bit masks are saved in continue points). Objectives
 * must be done, parameters must not be broken; each list has one bit per entry in the masks.
 */
typedef struct LevelObjectives {
    /* 0x00 */ s32 objectiveCount;
    /* 0x04 */ char **objectiveTexts;
    /* 0x08 */ s32 parameterCount;
    /* 0x0C */ char **parameterTexts;
    /* 0x10 */ u32 completed;        /* objectives done */
    /* 0x14 */ u32 objectivesFailed; /* objectives that can no longer be done */
    /* 0x18 */ u32 objectivesAdded;  /* objectives given to the player so far (listed in the menu) */
    /* 0x1C */ u32 objectivesOnMap;  /* objectives with a marker on the menu's map */
    /* 0x20 */ u32 parametersFailed; /* parameters broken */
    /* 0x24 */ u32 parametersAdded;  /* parameters given to the player so far */
} LevelObjectives;

#define OBJ_BIT(n) (1 << (n)) /* LevelObjectives mask bit of objective/parameter n */

/* LevelMissionFailed() isObjective: what failed */
#define FAILED_PARAM 0     /* a mission parameter was broken */
#define FAILED_OBJECTIVE 1 /* a primary objective can no longer be done */

/* LevelMissionFailed() xa: an XA_* line, or */
#define LEVEL_XA_NONE -1    /* no voice-over */
#define LEVEL_XA_DEFAULT -2 /* the generic mission-failed voice-over */

/* Mission briefing shown while the level loads (gBriefings; the menu shows it too). */
typedef struct Briefing {
    /* 0x00 */ char *heading[3]; /* place, location, date and time */
    /* 0x0C */ s32 pageCount;
    /* 0x10 */ char **pages;
} Briefing;

extern Briefing *gBriefings;

#define LEVEL_ZOOM_POINTS 4
#define LEVEL_MAX_SECTORS 128
#define LEVEL_SECTOR_LINKS 15

/* Sector table at the end of LevelData */
typedef struct LevelSectors {
    /* 0x00 */ u8 unk00[0xC];
    /* 0x0C */ s32 count;
    /* 0x10 */ s32 gabeSector; /* the player's sector (start, then saved by continue points) */
    /* 0x14 */ u8 links[LEVEL_MAX_SECTORS][LEVEL_SECTOR_LINKS]; /* per sector: linked sectors,
                                                                   0xFF = itself, 0xFE = none */
} LevelSectors; /* size 0x794 */

/* Level data: \<LEVEL>\<LEVEL>.DAT, or its copy in DLF.RFF (gLevData, the levdata buffer) */
typedef struct LevelData {
    /* 0x00 */ u8 fogOn;            /* camera depth cue fog */
    /* 0x01 */ u8 terrainFogShift;  /* EGSDisplaySetTerrainFog */
    /* 0x02 */ s16 terrainFogStart; /* 0: 0x7FF */
    /* 0x04 */ u8 fogColor[4];
    /* 0x08 */ u8 flashlightColor[3];
    /* 0x0B */ u8 terrain; /* SetupTerrain kind */
    /* 0x0C */ s32 zoomPoints[LEVEL_ZOOM_POINTS][4]; /* x, y, z, sector */
    /* 0x4C */ s16 engageStep; /* target score step of the NPC profile */
    /* 0x4E */ s16 collideX;
    /* 0x50 */ s16 collideZ;
    /* 0x52 */ s16 maxActiveNPCs;
    /* 0x54 */ s16 scrimSrcX; /* VRAM of the scrim texture, 0: no scrolling */
    /* 0x56 */ s16 scrimSrcY;
    /* 0x58 */ s16 scrimDstX; /* VRAM scratch column for the scroll */
    /* 0x5A */ s16 scrimDstY;
    /* 0x5C */ u8 unk5C[0x10];
    /* 0x6C */ LevelSectors sectors;
} LevelData; /* size 0x800 */

/* Header of \<LEVEL>\DLF.RFF (the level's data file); the offsets are from its start. */
typedef struct LevelLoadHeader {
    /* 0x00 */ s32 permHog;     /* permanent hog; everything from here on is freed on restart */
    /* 0x04 */ s32 hanHog;      /* level animations hog ... */
    /* 0x08 */ s32 cacheOffset; /* ... up to the terrain cache (equal: no animations) */
    /* 0x0C */ s32 worldOffset; /* <LEVEL>.BIN */
    /* 0x10 */ s32 levData;     /* <LEVEL>.DAT */
    /* 0x14 */ u8 unk14[0x18];
    /* 0x2C */ s32 headerCopy;  /* where the header is kept once loaded */
    /* 0x30 */ u8 *base;        /* set when loaded: address of the file */
    /* 0x34 */ u32 preloadCount;
    /* 0x38 */ u8 preload[0x30]; /* sector of each preloaded terrain cache block */
    /* 0x68 */ s32 menuHogOffset;
    /* 0x6C */ u8 unk6C[0x4C];
} LevelLoadHeader; /* size 0xB8 */

extern LevelObjectives *gObjectives;
extern u8 gMissionFailed;
void LevelObjectiveComplete(s16 objective);
void LevelObjectiveAdd(s32 objective, s32 arg1);
void WeaponAdd(s32 weapon, s32 count);
void WeaponRemove(s32 weapon);
u16 TextStatusMessage(void *msg, s32 ticks); /* returns the text string id */
void InterfaceStartCountdown(s32 seconds, s32 arg1, void (*done)());
void SysPlaySong(s32 arg0, s32 song, s32 arg2, s32 arg3);

int ObjectInvisibleMatchToRefID(s16 id, s32 type);
extern s32 gPlayerFlashlight;

void InterfaceViralRadarInit(void);
void SaveObjectivesNTimersReinit(LevelObjectives *objectives, s32 *timer);
void SysStopSong(s32 arg0, s32 song);
GameObjectRuntime *ObjectMatchToRefID(s16 id, s32 type);
extern u8 gUsingSndBigFire;
extern s32 gLevelInnocentsKilled;
extern s16 gDefaultLevelDmgFX;
extern void (*gSysMovieDoneCallback)(void);

/* NPC state hanging off GameObjectRuntime.npc */
extern s16 gLevelSpecificNpcID;
extern s16 gLevelSpecificNpcID2;
extern void *gLevelSpecificNpcName;
extern void *gLevelSpecificNpc2Name;
extern u8 gLevelAlerted;
extern void *gLevelAlertedMsg;
extern void *gPhaganMsg;
extern void *gMeiXingMsg;
extern void *gObjectivesIncompleteMsg;
extern void *gRemainingMsg;
extern void *gCheckpointMsg;
extern void *gElectronicallyLockedMsg;
extern void *gLockCodeRequiredMsg;
extern s32 gLevelKeycards;
extern s32 gLevelKeycardsTaken;
extern u32 gWeaponsAvailable[];
void npcSetLevelAlert(void);
void WeaponSetWeaponFiredCallback(void (*cb)());
void LevelMissionFailed(s16 reason, s32 xa, u8 isObjective);
void StringMissionFailedMsg();
void LevelObjectivesIncomplete(void *msg);
void DamageDestroyImmediately(s32 by, s32 id);
void ObjectDoMovieEx(char *name, s32 arg1, s16 arg2, s16 arg3);
s32 LevelMissionCtrMsg(char *msg, s32 extraTicks);
void ObjectTeleportPlayer(s16 id, s32 arg1);
void GameCameraRequestCutToBehind(void);
void InterfaceSetAddLevelSpecificNPCCallback(void (*cb)());
void *NPCSetCopDeactivateCallback(void (*cb)()); /* returns the previous callback */
void ObjectSetMovieDoneCallback(void (*cb)());
void CASRequestAction(s32 id, s32 action);
void StringObjectiveObjectsRemaining2(void *buf, void *fmt, void *remaining, void *arg3, s32 done, s32 total);
void StringInteractObjectsRemaining(void *fmt, s32 left);
void ObjectRefMultiSYSPOSTMSG0(s16 id, s32 msg, s32 arg2);
s32 SaveCreateContinue(void);
void *PickupSetKeyCallback(void (*cb)()); /* returns the previous callback */

extern s32 gPlayerOffset; /* object id of the player */
extern u8 gDeviceDetonated;

extern u8 gAddingObjectiveViaQuip;
extern void *gLevelStartHeap;
extern s32 gPermHogFile;
extern u8 gStartedEOLFade;
extern u8 mGameOverMsgFlag;
extern s32 mLastTickAddedObjectives;
extern u8 mMissionFailedMsgFlag;
void LevelAddingObjectiveInstruction(void);
void LevelDoRestart(void);
void LevelGameOver(s32 arg0);
u8 LevelGetDirectionPointerFlag(void);
void LevelPlaySOLMovie(void);
void LevelRemoveContactMeiXingMsgForAddingObjectiveMsg(void);
void LevelRemoveContactMeiXingMsgForRadio(void);
void LevelSetLevelSpecificNpcID(s16 id);
void LevelSetLevelSpecificNpcID2(s16 id);
void LevelSetPointer(s32 id);
void LevelSetupLights(void);

#endif /* LEVEL_H */
