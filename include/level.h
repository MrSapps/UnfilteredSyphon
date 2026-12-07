#ifndef LEVEL_H
#define LEVEL_H

#include "common.h"
#include "gameobj.h"

/* Hooks level overlays install from their init function. */
s32 (*LevelSetEOLCallback(s32 (*cb)()))(); /* cb returns nonzero to allow the end of level */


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
    /* 0x00 */ u8 pad00[0xC]; /* 0xFF in the files */
    /* 0x0C */ s32 count;
    /* 0x10 */ s32 gabeSector; /* the player's sector (start, then saved by continue points) */
    /* 0x14 */ u8 links[LEVEL_MAX_SECTORS][LEVEL_SECTOR_LINKS]; /* per sector: its neighbours,
                                                                   near ones, 0xFE, far ones, 0xFF = end */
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
    /* 0x5C */ u8 pad5C[0x10]; /* 0 in the files */
    /* 0x6C */ LevelSectors sectors;
} LevelData; /* size 0x800 */

/* Header of \<LEVEL>\DLF.RFF (the level's data file); the offsets are from its start. */
typedef struct LevelLoadHeader {
    /* 0x00 */ s32 permHog;     /* permanent hog; everything from here on is freed on restart */
    /* 0x04 */ s32 hanHog;      /* level animations hog ... */
    /* 0x08 */ s32 cacheOffset; /* ... up to the terrain cache (equal: no animations) */
    /* 0x0C */ s32 worldOffset; /* <LEVEL>.BIN */
    /* 0x10 */ s32 levData;     /* <LEVEL>.DAT */
    /* 0x14 */ s32 unused14;    /* 0x14-0x2B never read; 0xB8: the header size, */
    /* 0x18 */ s32 unused18;    /* the size of the block up to levData, */
    /* 0x1C */ s32 unused1C[4]; /* small counts and a constant-like word */
    /* 0x2C */ s32 headerCopy;  /* where the header is kept once loaded */
    /* 0x30 */ u8 *base;        /* set when loaded: address of the file */
    /* 0x34 */ u32 preloadCount;
    /* 0x38 */ u8 preload[0x30]; /* sector of each preloaded terrain cache block */
    /* 0x68 */ s32 menuHogOffset;
    /* 0x6C */ u8 pad6C[0x4C]; /* 0xCD (the build tool's fill) */
} LevelLoadHeader; /* size 0xB8 */

extern LevelObjectives *gObjectives;
extern u8 gMissionFailed;
void LevelObjectiveComplete(s16 objective);
void LevelObjectiveAdd(s32 objective, s32 arg1);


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
void LevelMissionFailed(s16 reason, s32 xa, u8 isObjective);
void LevelObjectivesIncomplete(void *msg);
s32 LevelMissionCtrMsg(char *msg, s32 extraTicks);

extern s32 gPlayerOffset; /* object id of the player */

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

/* Defined in level.c */
u8 LevelGameObjectHasModel(s32 id);
u8 LevelGameObjectIsInvisibleClass(s16 id);
s32 LevelGetGameObjectMatrix(s32 id, MATRIX *out);
s32 LevelGetGameObjectStartPosition(s32 id, s32 *pos);
/* Path of object id: *start = GameObjectInfo.pathStart, *(void **)path = its path data (PathData for
 * movers and cameras, NPCPathPoint[] for NPCs). 0 if id is out of range. */
u8 LevelGetPathInfo(s32 id, s32 *start, void *path);
void LevelGetHMDModel(s32 name, void **out);
u8 *LevelGetMenuHogHeader(void);
void LevelGetModel(s32 name, void **out);
void LevelLoadHMD(s32 *names, void **out, s32 fromLevelHog);
void LevelSetDirectionPointerFlag(u8 flag);
void *LevelSetObjectiveInstructionsCallback(void *(*cb)(void));
extern s32 gHanHogFile;
extern s32 gHanLvlHogFile;
extern void *gLevelRestartHeap;
extern LevelData *gLevData; /* the level data (init.c loads it) */
extern u32 mNextTickAllowMsgIncompleteObjectives;
extern u32 mNextTickAllowMsgMissionFailed;
extern LevelLoadHeader *levelLoadHeader;
extern char *gLevelNames[20];

/* Defined in player.c (bss); the type is egsdisp.h's */
extern struct EGSFlashlight gPlayerFlashlight; /* node: non-NULL while on */

void LevelDoEOLMovie(s32 unused);
u8 LevelZoom(s32 n); /* cuts to gLevData->zoomPoints[n]; 0 if it is unset */
s32 LevelDoEOL(u8 force); /* ends the level (unless the overlay's EOL callback refuses and !force); 1 if started */

#endif /* LEVEL_H */
