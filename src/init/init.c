#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "game.h"
#include "system.h"
#include "level.h"
#include "scratch.h"
#include "gobj.h"
#include "egsmath.h"
#include "animate.h"
#include "damage.h"
#include "egsdisp.h"
#include "egsmem.h"
#include "gamecam.h"
#include "interface.h"
#include "npc.h"
#include "object.h"
#include "particle.h"
#include "pickup.h"
#include "playcas.h"
#include "sound.h"
#include "stream.h"
#include "strings.h"
#include "target.h"
#include "terrain.h"
#include "text.h"

/*
 * init.ovl: level loading (overlay, data and hog files), game object creation and
 * the per-type object init functions (objinit.c is #included into this file).
 */

/* Model of an animation (GameObjectModel / egsdisp.c's EGSModel): the bounding box first. */
typedef struct InitModel {
    /* 0x00 */ s32 min[4]; /* x, y, z */
    /* 0x10 */ s32 max[4];
    /* 0x20 */ void *display;
    /* 0x24 */ s32 xrayModel; /* drawn with the infrared/x-ray goggles */
    /* 0x28 */ u32 flags;
    /* 0x2C */ u8 unk2C[0xE];
    /* 0x3A */ s16 unk3A; /* set up by InitBxv */
} InitModel;

/* GameObjectRuntime.anim as seen by the object init functions. */
typedef struct InitAnim {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ u8 flags08;
    /* 0x09 */ u8 unk09;
    /* 0x0A */ u8 flags0A;
    /* 0x0B */ u8 flags0B;
    /* 0x0C */ MATRIX *frame;
    /* 0x10 */ InitModel *model;
    /* 0x14 */ s16 owner; /* ANIM_OWNER_GOBJ | gameObjectsInfo index */
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ s32 unk18;
} InitAnim;

#define ANIM_OWNER_GOBJ 0x2000 /* InitAnim.owner: the anim belongs to a placed object */
#define ANIM_HAS_XRAY 8        /* InitAnim.flags0A: model->xrayModel is set */

/* GameObjectRuntime as seen by the object init functions. */
typedef struct InitRuntime {
    /* 0x00 */ u8 flags0;
    /* 0x01 */ u8 flags1;
    /* 0x02 */ s16 id;
    /* 0x04 */ s32 typeData; /* per type: linked camera id, a tick, a velocity... */
    /* 0x08 */ InitAnim *anim;
    /* 0x0C */ MoveInfo *move;
    /* 0x10 */ void *cas;
    /* 0x14 */ void *target;
    /* 0x18 */ GameObjectHealth *healthInfo;
    /* 0x1C */ void *npc;
    /* 0x20 */ u8 flags20; /* RT_* */
    /* 0x21 */ u8 activationRange; /* in 32 unit steps, 0: gActivationDistance */
    /* 0x22 */ u8 objClass; /* OBJ_CLASS_* */
    /* 0x23 */ u8 flags23;
} InitRuntime;

/* gameObjectsModelInfo[].type values used here by name */
#define OBJ_TYPE_CAMERA_VIEW 0x22 /* view the camera cuts to when a use object/door is used */
#define OBJ_TYPE_CAR 0x2C
#define OBJ_TYPE_CAMERA 0x77      /* CAMERAObjDispatch */

/* InitRuntime.objClass (GameObjectRuntime.npcState): which kind of object it is */
#define OBJ_CLASS_GENERIC 0
#define OBJ_CLASS_NPC 2
#define OBJ_CLASS_TARGET 3
#define OBJ_CLASS_LIGHT 4
#define OBJ_CLASS_LASER 5
#define OBJ_CLASS_DOOR 9
#define OBJ_CLASS_GLASS 0xA
#define OBJ_CLASS_PICKUP 0xB
#define OBJ_CLASS_ELEVATOR 0xD

#define HEALTH_INVULNERABLE 0x7FFF

/* level ids (gSysInfo.level) used here */
#define LEVEL_PARK 3

/* ENTEROverlay modes (SysInit's mode, also passed to the level init hooks) */
#define ENTER_FRONT_END 1 /* boot: common data only, then the title screen */
#define ENTER_LEVEL 2     /* load the level */
#define ENTER_RESTART 3   /* restart the loaded level */

/* SysPostMessage ids */
#define MSG_INIT 1        /* the level has been loaded */
#define MSG_OBJECT_INIT 2 /* to each placed object: run its XXXObjInit */

/* InitRuntime.flags20 */
#define RT_NOTIFY_ACTIVATE 2      /* message 6 to the object when it gets displayed */
#define RT_NOTIFY_DEACTIVATE 4    /* message 5 when it stops being displayed */
#define RT_ALIGN_TO_SURFACE 8     /* matrix follows the terrain face it stands on */
#define RT_IGNORE_OBJECT_DAMAGE 0x10
#define RT_KEEP_UPRIGHT 0x20
#define RT_BULLET_HOLES 0x80      /* shots leave bullet holes on it */

/* CAS action (cas.c's CASAction): flags applied when an animation sequence runs it. */
typedef struct CASAction {
    /* 0x00 */ u8 hasEvents;
    /* 0x04 */ u32 setFlags;
    /* 0x08 */ u32 clearFlags;
    /* 0x0C */ u32 setFlags2;
    /* 0x10 */ u32 clearFlags2;
    /* 0x14 */ u8 doneCall; /* run the anim set's onDone */
    /* 0x15 */ u8 donePost; /* post the anim set's doneMsg */
    /* 0x18 */ u32 doneEvent; /* animation event that finishes the action */
    /* 0x1C */ void (*events)(); /* event list (playcas.c iCallback* tables) */
} CASAction; /* size 0x20 */

/* Level data loaded from \<LEVEL>\<LEVEL>.DAT */
typedef struct LevelData {
    /* 0x00 */ u8 unk00;
    /* 0x01 */ u8 fogColor;
    /* 0x02 */ s16 fogDist;
    /* 0x04 */ u8 unk04[7];
    /* 0x0B */ u8 terrain;
    /* 0x0C */ u8 unk0C[0x42];
    /* 0x4E */ s16 collideX;
    /* 0x50 */ s16 collideZ;
    /* 0x52 */ u8 unk52[0x2A];
    /* 0x7C */ s32 gabeSector;
} LevelData;

void InterfaceAnimate(void);
void EGSDisplaySort(s32 arg0, s32 arg1);
void TextSetStringIntensity(u16 str, s32 r, s32 g, s32 b);

/* main.exe */
extern u8 initOvlSize[]; /* linker constant: size of init.ovl */
/* Mission briefing shown while the level loads. */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **objectives;
} Briefing;

typedef struct EGSSprite {
    u8 unk00[0x2C];
} EGSSprite;

extern Briefing *gBriefings;
extern EGSSprite *gInitHeap;
u8 LevelGameObjectIsInvisibleClass(s16 id);
void InterfaceSetMode(s32 mode);
u8 TextAddWindow(s32 x, s32 y, s32 w, s32 h);
void TextSetWindowColor(u8 window, s32 r, s32 g, s32 b);
u16 TextAddString(u8 window, char *str, s32 ticks, EGSSprite *sprites);
s32 TextStringLength(u16 id, s32 arg1);
void TextSpriteInitialize(void *buf, s32 count);
int strlen(const char *);
int strcmp(const char *, const char *);
extern u8 gINTRFACEHog[];
extern u8 gSPFXHog[];
extern u8 gMultiTextures[];
typedef struct EGSHog {
    /* 0x00 */ void *data;
    /* 0x04 */ u8 unk04[0xC];
} EGSHog;

typedef struct EGSTex {
    /* 0x00 */ u8 unk00[0x30];
} EGSTex;

s32 EGSHogGetBlockCount(EGSHog *hog);
s32 EGSHogGetBlock(EGSHog *hog, s32 index, EGSTex *tex);
void EGSTextureCreate(EGSTex *tex);
void EGSTextureLoad(EGSTex *tex);
void SpriteSetupInterface(EGSHog *hog);
void SetupMultiTextures(EGSHog *hog, s32 count, void *textures);
void SpriteCreateFootFx(EGSHog *hog);
extern LevelData *gLevData;
extern LevelData levdata;
extern u8 target[];
extern u8 gElectricFenceFlag;
extern void *gGameCamScriptEndCallback;
extern void *gHitNPCCallback;
extern s32 mNextTickAllowMsgIncompleteObjectives;
extern s32 mNextTickAllowMsgMissionFailed;
s32 EGSHogOpen(char *path, s32 arg1, s32 arg2);
void SysLoadData(char *path, void *addr, s32 size);
void LevelCreateGOBJ(s16 id, s32 arg1);
void TargetInitGobj(void *rt, void *profile, s32 arg2, s32 arg3);
void SysExeTickQueueTimer(void (*cb)(), s32 ticks, void *arg);
void UseBeaconUpdate();
void PathSetupEX(void *rt, s32 arg1);
void MovementGobjInit(void *rt, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void PhysicsGobjBasicInit(void *rt, s32 arg1, s32 arg2);
void CollisionGobjBasicInit(void *rt, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void LevelSetObjectiveInstructionsCallback(void (*cb)());
void LevelSetDirectionPointerFlag(u8 flag);
void WeaponSetTaserHitNpcCallback(void (*cb)());

void PathSetPositionToPoint(void *rt, s32 point);
u8 IsWideDoor(void *rt);
s32 PathGetVelocity(void *rt);
s32 PathGetNumPoints(void *rt);
void InitBxv(InitModel *model);
u8 PickupGetData(void);
u8 LevelGameObjectHasModel(s16 id);

void LevelGetModel(char *name, s32 *model);
char *strcat(char *, const char *);
s32 EGSHogGetBlockByName(s32 hog, char *name, s32 *block);
void EGSAnimHMDCreate(s32 model, s32 hmd, s32 arg2, s32 arg3, InitAnim **anim, s32 arg5);
void FixupEMDGameObject(s32 model, InitAnim *anim);
void EGSAnimSimpleCreate(s32 model, GOBJ_MATRIX *mat, s32 flags, InitAnim **anim);
void LevelGetGameObjectStartPosition(s16 id, VECTOR32 *pos);
void LevelGetGameObjectMatrix(s16 id, GOBJ_MATRIX *mat);
void EGSFrameSetPosition(void *frame, s32 arg1, VECTOR32 *pos);
void EGSFrameSetRotationMatrix(void *frame, s32 arg1, GOBJ_MATRIX *mat);
void EGSFrameUpdateHierarchy(void *frame);

void UseObjectTeleportCameraSetup(InitRuntime *rt);
void ObjectMakeMinimumBox(InitRuntime *rt, s32 w, s32 h, s32 d);
void ObjectRaiseTopOfBoxIfTooShort(InitRuntime *rt, s32 h);
static void ObjectCreateKeycardModel(s16 id);



/* overlay name per level */
static char *mLevelOverlayNames[SYS_LEVEL_COUNT] = {
    "SUBWAY", "SUBWAY2", "SUBWAY",  "PARK",    "PARK2",   "MUSEUM",  "MUSEUM",
    "BASEEXT", "BASEEXT", "CHOPPER", "BASEEXT", "LEVSPEC", "LEVSPEC", "LEVSPEC",
    "WHOUSE", "WHOUSE", "CAVE",    "CAVE",    "CAVE",    "SUBWAY",
};

/* Level briefings, defined by the level overlays */
extern Briefing subwayBriefings, subway2Briefings, subway3Briefings, parkBriefings, park2Briefings;
extern Briefing museumBriefings, museum2Briefings, baseextBriefings, bunkerBriefings, baseext2Briefings;
extern Briefing chopperPreSwitchBriefings, churchBriefings, church2Briefings, catacombsBriefings;
extern Briefing whouseBriefings, inwhouseBriefings, caveBriefings, cave2Briefings, siloBriefings;

/* briefing per level */
static Briefing *mLevelBriefings[SYS_LEVEL_COUNT] = {
    &subwayBriefings,   &subway2Briefings,   &subway3Briefings,  &parkBriefings,
    &park2Briefings,    &museumBriefings,    &museum2Briefings,  &baseextBriefings,
    &bunkerBriefings,   &chopperPreSwitchBriefings, &baseext2Briefings, &churchBriefings,
    &church2Briefings,  &catacombsBriefings, &whouseBriefings,   &inwhouseBriefings,
    &caveBriefings,     &cave2Briefings,     &siloBriefings,     &subwayBriefings,
};

u16 gLoadingString = 0xFFFF;
static s32 mInLoadCallback = 0; /* in LevelLoadCallback */

/* Level init hooks (LevelSpecificInit), defined by the level overlays */
void iSubwayInit(s32 mode), iSubway2Init(s32 mode), iSubway3Init(s32 mode), iParkInit(s32 mode);
void iPark2Init(s32 mode), iMuseumInit(s32 mode), iMuseum2Init(s32 mode), iBaseextInit(s32 mode);
void iBunkerInit(s32 mode), iChopperLevelInit(s32 mode), iBaseext2Init(s32 mode), iChurchInit(s32 mode);
void iCatacombsInit(s32 mode), iWhouseInit(s32 mode), iInwhouseInit(s32 mode), iCaveInit(s32 mode);
void iCave2Init(s32 mode), iSiloInit(s32 mode);

/* level init hook per level */
static void (*const mLevelInitFuncs[SYS_LEVEL_COUNT])(s32 mode) = {
    iSubwayInit,  iSubway2Init, iSubway3Init,      iParkInit,     iPark2Init,
    iMuseumInit,  iMuseum2Init, iBaseextInit,      iBunkerInit,   iChopperLevelInit,
    iBaseext2Init, iChurchInit, iChurchInit,       iCatacombsInit, iWhouseInit,
    iInwhouseInit, iCaveInit,   iCave2Init,        iSiloInit,     iSubwayInit,
};

/* Opens \<dir>\<name>.HOG;1; returns nonzero on success. */
static s32 LevelOpenHog(char *dir, char *name, s32 arg2, s32 arg3) {
    char path[32];

    sprintf(path, "\\%s\\%s.HOG;1", dir, name);
    return EGSHogOpen(path, arg3, arg2) == 0;
}

/* Header of \<LEVEL>\<LEVEL>.BIN; the table fields are offsets from the start of the file. */
typedef struct WorldBin {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 numSectors;
    /* 0x08 */ s32 objCount;
    /* 0x0C */ s32 uniqueObjCount;
    /* 0x10 */ s32 modelInfo;
    /* 0x14 */ s32 objInfo;
    /* 0x18 */ s32 objActivation;
    /* 0x1C */ s32 playerOffset;
    /* 0x20 */ s32 generatorCount;
    /* 0x24 */ s32 generators;
    /* 0x28 */ s32 generatorActivation;
} WorldBin;

/* Header of \<LEVEL>\DLF.RFF (the level's data file); the fields are offsets from its start. */
typedef struct LevelLoadHeader {
    /* 0x00 */ s32 permHog;     /* permanent hog; everything from here on is freed on restart */
    /* 0x04 */ s32 hanHog;      /* level animations hog ... */
    /* 0x08 */ s32 hanHogEnd;   /* ... and its end (equal: none) */
    /* 0x0C */ s32 worldOffset; /* <LEVEL>.BIN */
    /* 0x10 */ s32 levData;     /* <LEVEL>.DAT */
    /* 0x14 */ u8 unk14[0x18];
    /* 0x2C */ s32 headerCopy;  /* where the header is kept once loaded */
    /* 0x30 */ s32 base;        /* set when loaded: address of the file */
} LevelLoadHeader;

/* GameObjectModelInfo as relocated at load time. */
typedef struct InitModelRelocs {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 name;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
} InitModelRelocs; /* size 0x14 */

typedef struct NPCGenerator {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8 count;
    /* 0x05 */ u8 unk05[3];
    /* 0x08 */ s32 *list;
    /* 0x0C */ s32 unk0C;
} NPCGenerator; /* size 0x10 */

typedef struct InitActivationList {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 *ids;
} InitActivationList;

extern LevelLoadHeader *levelLoadHeader;
extern WorldBin *gWorldBin;
extern s32 gNumSectors;
extern s32 gLevelUniqueGameObjCount;
extern s32 gNPCGeneratorCount;
extern NPCGenerator *generatorInfo;
extern InitActivationList *objActivationList;
extern InitActivationList *generatorActivationList;

static const char mWorldBinPathFmt[16] = "\\%s\\%s.BIN;1";

/* Loads (or locates, when preloaded) the level's world file and relocates its tables. */
static void LevelLoadWorld(u8 preloaded) {
    char path[32];
    s32 base;
    s32 i;
    s32 j;
    s32 k;
    InitModelRelocs *mi;
    GameObjectInfo *info;
    NPCGenerator *gen;
    InitActivationList *obj;
    InitActivationList *genAct;
    char *name;

    if (preloaded) {
        gWorldBin = (WorldBin *)(levelLoadHeader->base + levelLoadHeader->worldOffset);
        base = (s32)gWorldBin;
    } else {
        name = gLevelNames[gSysInfo.level];
        sprintf(path, mWorldBinPathFmt, name, name);
        SysLoadData(path, &gWorldBin, 0);
        base = (s32)gWorldBin;
    }
    gNumSectors = gWorldBin->numSectors;
    gLevelGameObjCount = gWorldBin->objCount;
    gLevelUniqueGameObjCount = gWorldBin->uniqueObjCount;
    gPlayerOffset = gWorldBin->playerOffset;
    gameObjectsModelInfo = (GameObjectModelInfo *)(base + gWorldBin->modelInfo);
    for (i = 0; i < gLevelUniqueGameObjCount; i++) {
        mi = &((InitModelRelocs *)gameObjectsModelInfo)[i];
        mi->name = base + mi->name;
        mi->unk0C = base + mi->unk0C;
    }
    gameObjectsInfo = (GameObjectInfo *)(base + gWorldBin->objInfo);
    for (i = 0; i < gLevelGameObjCount; i++) {
        info = &gameObjectsInfo[i];
        if (info->path != 0) {
            info->path = base + info->path;
        }
    }
    objActivationList = (InitActivationList *)(base + gWorldBin->objActivation);
    generatorInfo = NULL;
    generatorActivationList = (InitActivationList *)(base + gWorldBin->generatorActivation);
    gNPCGeneratorCount = gWorldBin->generatorCount;
    if (gNPCGeneratorCount > 0) {
        generatorInfo = (NPCGenerator *)(base + gWorldBin->generators);
    }
    for (i = 0; i < gNPCGeneratorCount; i++) {
        gen = &generatorInfo[i];
        NPCInitTerrainGenerator(i);
        gen->list = (s32 *)(base + (s32)gen->list);
        gen->unk0C = base + gen->unk0C;
        for (j = 0; j < gen->count; j++) {
            gen->list[j] = base + gen->list[j];
        }
    }
    for (i = 0; i < gNumSectors; i++) {
        obj = &objActivationList[i];
        genAct = &generatorActivationList[i];
        obj->ids = (s32 *)(base + (s32)obj->ids);
        genAct->ids = (s32 *)(base + (s32)genAct->ids);
        for (k = 0; k < obj->count; k++) {
            obj->ids[k] = (s32)&gameObjectsInfo[obj->ids[k]];
        }
    }
}

/* Loads the level data and the level overlay. */
static void LevelLoadDataAndOverlay(void) {
    char path[32];
    char ovl[16];
    char *name;

    name = gLevelNames[gSysInfo.level];
    sprintf(path, "\\%s\\%s.DAT;1", name, name);
    gLevData = &levdata;
    SysLoadData(path, &gLevData, 0x800);
    sprintf(ovl, "%s.OVL", mLevelOverlayNames[gSysInfo.level]);
    SysLoadOverlay(ovl, D_80140FE0, 1);
    EGSDisplaySetCollideXZ(gLevData->collideX, gLevData->collideZ);
}

/* GameObjectModelInfo as seen by LevelCreateGOBJ. */
typedef struct InitModelInfo {
    /* 0x00 */ s16 type;
    /* 0x02 */ u8 unk02[2];
    /* 0x04 */ char *name;
    /* 0x08 */ s32 model;
    /* 0x0C */ char *xname;
    /* 0x10 */ s32 xmodel;
} InitModelInfo;

/* offset + base in that order: the original adds the scaled index first */
#define GOBJ_MODEL_AT(i) ((GameObjectModelInfo *)((i) * sizeof(GameObjectModelInfo) + (u32)gameObjectsModelInfo))

/* Creates the model ("gobj" anim) of a placed object; hmd is the HMD block for animated models, or 0. */
void LevelCreateGOBJ(s16 id, s32 hmd) {
    GOBJ_MATRIX mat;
    VECTOR32 pos;
    s32 han;
    InitAnim *anim;
    InitRuntime *rt;
    GameObjectInfo *info;
    GameObjectModelInfo *mi;
    s32 model;
    s32 xmodel;
    s32 idx;
    void *frame;
    char c;

    idx = gameObjectsInfo[id].modelIndex;
    mi = GOBJ_MODEL_AT(idx);
    rt = (InitRuntime *)gameObjectsInfo[id].runtime;
    if (mi->model[0] == 0) {
        rt->anim = NULL;
        return;
    }
    model = ((InitModelInfo *)mi)->model;
    xmodel = ((InitModelInfo *)mi)->xmodel;
    if (model != 0) {
        c = mi->model[strlen(mi->model) - 3];
        if (c == 'H') {
            if (hmd == 0) {
                GameObjectModelInfo *m = GOBJ_MODEL_AT(idx);

                m->model[strlen(m->model) - 4] = 0;
                strcat(gameObjectsModelInfo[idx].model, ".HAN");
                EGSHogGetBlockByName(gPermHogFile, gameObjectsModelInfo[idx].model, &han);
                EGSAnimHMDCreate(model, han, 0, 0, &anim, 0);
                anim->flags08 |= 0x20;
            } else {
                EGSAnimHMDCreate(model, hmd, 0, 1, &anim, 5);
            }
        } else if (c == 'E') {
            EGSAnimSimpleCreate(model, &gameObjectsInfo[id].matrix, 0x01100000, &anim);
            FixupEMDGameObject(model, anim);
            if (xmodel != 0) {
                FixupEMDGameObject(xmodel, anim);
            }
        } else {
            info = &gameObjectsInfo[id];
            *(s32 *)&info->flags24 = 0;
            EGSAnimSimpleCreate(model, &info->matrix, 0x04000000, &anim);
        }
        if (anim != NULL) {
            frame = anim->frame;
            anim->owner = id + ANIM_OWNER_GOBJ;
            LevelGetGameObjectStartPosition(id, &pos);
            EGSFrameSetPosition(frame, 0, &pos);
            LevelGetGameObjectMatrix(id, &mat);
            EGSFrameSetRotationMatrix(frame, 0, &mat);
            EGSFrameUpdateHierarchy(frame);
        }
    } else {
        anim = NULL;
    }
    rt->anim = anim;
    if (anim != NULL && xmodel != 0) {
        anim->model->xrayModel = xmodel;
        rt->anim->flags0A |= ANIM_HAS_XRAY;
    }
    rt->healthInfo = (GameObjectHealth *)gameObjectsInfo[rt->id].unk38;
}

void EGSDisplayRegisterInfraredModel(s32 model);

/* Finds each model in the permanent hog: tries <name>.GMD, then .HMD, then .EMD. */
#define FIND_MODEL(name, model)                                                              \
    mi = MODEL_AT(i);                                                                        \
    if (*mi->name != 0) {                                                                    \
        mi->name[strlen(mi->name) - 4] = 0;                                                  \
        strcat(MODELS[i].name, ".GMD");                                                      \
        if (EGSHogGetBlockByName(gPermHogFile, MODELS[i].name, &MODELS[i].model) != 0) {     \
            InitModelInfo *m = MODEL_AT(i);                                                  \
            m->name[strlen(m->name) - 4] = 0;                                                \
            strcat(MODELS[i].name, ".HMD");                                                  \
            if (EGSHogGetBlockByName(gPermHogFile, MODELS[i].name, &MODELS[i].model) != 0) { \
                InitModelInfo *m = MODEL_AT(i);                                              \
                m->name[strlen(m->name) - 4] = 0;                                            \
                strcat(MODELS[i].name, ".EMD");                                              \
                EGSHogGetBlockByName(gPermHogFile, MODELS[i].name, &MODELS[i].model);        \
            }                                                                                \
        }                                                                                    \
    }

/* Looks up the level's models and resets the level specific NPCs. */
static void LevelFindModels(void) {
    s32 ir;
    s32 err;
    InitModelInfo *mi;
    s16 i;

    gLevelSpecificNpcID = -1;
    gLevelSpecificNpcID2 = -1;
    gLevelSpecificNpcName = NULL;
    gLevelSpecificNpc2Name = NULL;
    if (gSysInfo.level == LEVEL_PARK) {
        err = EGSHogGetBlockByName(gPermHogFile, "TERROX.HMD", &ir);
    } else {
        err = EGSHogGetBlockByName(gPermHogFile, "IRMODEL.HMD", &ir);
    }
    if (err == 0) {
        EGSDisplayRegisterInfraredModel(ir);
    }
#define MODELS ((InitModelInfo *)gameObjectsModelInfo)
/* offset + base in that order: the original adds the scaled index first */
#define MODEL_AT(i) ((InitModelInfo *)((i) * sizeof(InitModelInfo) + (u32)gameObjectsModelInfo))
    for (i = 0; i < gLevelUniqueGameObjCount; i++) {
        FIND_MODEL(name, model);
        FIND_MODEL(xname, xmodel);
    }
#undef MODELS
    for (i = 0; i < gLevelGameObjCount; i++) {
        SysPostMessage(MSG_OBJECT_INIT, SYS_MSG_IMMEDIATE, SYS_MSG_LEVEL, i, 0, 0, 0, 0);
    }
}

static const char mInitSourceFile[] = "bin/init.c";
static const char mInterfaceHogName[] = "\\COMMON\\INTRFACE";
static const char mSpfxHogName[] = "\\COMMON\\SPFX";

/* Allocates the runtime ("gobj") of every visible placed object. */
static void LevelCreateRuntimes(void) {
    InitRuntime *rt;
    s32 i;
    GameObjectInfo *info;

    rt = EGSMemMalloc(gLevelGameObjCount * sizeof(InitRuntime));
    if (rt == NULL) {
        EGSDebugAssert(1, 0, mInitSourceFile, 0x2AF);
    }
    for (i = 0; i < gLevelGameObjCount; i++) {
        rt->cas = NULL;
        rt->target = NULL;
        rt->anim = NULL;
        rt->move = NULL;
        rt->healthInfo = (GameObjectHealth *)gameObjectsInfo[i].unk38;
        if (!LevelGameObjectIsInvisibleClass(i)) {
            rt->id = i;
            rt->flags0 = 0;
            rt->flags1 = 0;
            rt->flags23 = 0;
            rt->flags20 = RT_NOTIFY_ACTIVATE | RT_NOTIFY_DEACTIVATE;
            rt->activationRange = 0;
            rt->objClass = OBJ_CLASS_GENERIC;
            rt->typeData = 0;
            rt->npc = NULL;
            gameObjectsInfo[i].runtime = (GameObjectRuntime *)rt;
            rt++;
        } else {
            info = &gameObjectsInfo[(s16)i];
            *(u16 *)info->unk26 = 0;
            info->flags24 = 0;
            info->runtime = NULL;
        }
    }
}

/* Loads every texture of a common hog (\COMMON\INTRFACE or \COMMON\SPFX). */
static void LoadCommonHog(char *name) {
    char unused[32];
    EGSTex tex;
    EGSHog hog;
    EGSHog *h;
    s32 count;
    s32 i;

    if (name[8] == 'I') {
        hog.data = gINTRFACEHog;
    } else {
        hog.data = gSPFXHog;
    }
    h = &hog;
    count = EGSHogGetBlockCount(h);
    i = 0;
    if (count > 0) {
        do {
            if (EGSHogGetBlock(h, i, &tex) != 0) {
                EGSDebugAssert(1, 0, mInitSourceFile, 0x306);
            }
            EGSTextureCreate(&tex);
            EGSTextureLoad(&tex);
        } while (++i < count);
    }
    if (strcmp(name, mInterfaceHogName) == 0) {
        SpriteSetupInterface(h);
    } else if (strcmp(name, mSpfxHogName) == 0) {
        SetupMultiTextures(h, 5, gMultiTextures);
        SpriteCreateFootFx(h);
        ObjectTextureAnimationsHack();
    }
}

/* Per-tick callback while the level loads: animates the interface and the "loading" text. */
void LevelLoadCallback(void) {
    if (mInLoadCallback == 0) {
        mInLoadCallback = 1;
        gSystemTick++;
        TextUpdate();
        if (gInterfaceCurrentMode == 9) {
            SPAD_ENTER();
            InterfaceAnimate();
            SPAD_LEAVE();
        }
        SPAD_ENTER();
        EGSDisplaySort(1, 0x29A);
        SPAD_LEAVE();
        if ((gSystemTick & 0xF) == 0 && gLoadingString != 0xFFFF) {
            if (gSystemTick & 0x10) {
                TextSetStringIntensity(gLoadingString, 0x20, 0xFF, 0x90);
            } else {
                TextSetStringIntensity(gLoadingString, 0x50, 0x70, 0xFF);
            }
        }
        mInLoadCallback = 0;
    }
}

/* Shows the mission briefing while the level loads. */
static void LevelShowBriefing(void) {
    s32 i;
    s32 count;
    s32 len;
    EGSSprite *sprites;

    InterfaceSetMode(6);
    gSpareTextWindow = TextAddWindow(-150, -100, 300, 200);
    TextSetWindowColor(gSpareTextWindow, 0x50, 0x82, 0xF0);
    for (i = 0; i < 3; i++) {
        TextAddString(gSpareTextWindow, gBriefings->lines[i], -1, NULL);
    }
    if (gInitHeap != NULL) {
        count = gBriefings->count;
        len = 0;
        if (count >= 3) {
            count = 2;
        }
        for (i = 0; i < count; i++) {
            len += strlen(gBriefings->objectives[i]);
        }
        sprites = gInitHeap;
        TextSpriteInitialize(sprites, len);
        for (i = 0; i < count; i++) {
            sprites += TextStringLength(TextAddString(gSpareTextWindow, gBriefings->objectives[i], -1, sprites), 0);
        }
        gInitHeap = sprites;
    }
}

/* Zeroes the memory between the heap and the overlay, top down. */
void ClearHeapBelow(s32 *top) {
    s32 *p;
    s32 count;
    s32 i;

    p = top - 1;
    count = ((s32)EGSMemAvail() >> 2) - 2;
    count -= (u32)initOvlSize >> 2;
    count -= 0x1D4C0;
    for (i = 0; i < count; i++) {
        *p-- = 0;
    }
}


typedef struct InitRect {
    s16 x, y, w, h;
} InitRect;

extern u8 D_8012D934[];
extern u8 gPCHan[];
extern EGSHog gFakeHanHog;
extern EGSHog *gHanHogFile;
extern EGSHog hanLvlHogFile;
extern EGSHog *gHanLvlHogFile;
extern EGSHog permHogFile;
extern s16 gGabeSector;
void EGSDisplayCameraMalloc(void *buf, s32 size);
void LoadPlayerAnimations(s32 arg0, ...);
void SetupSound(s32 arg0);
void EGSFileOpenFog(char *path);
u16 TextAddPersistentString(char *str, EGSSprite *sprites, s32 x, s32 y);
u16 TextReplaceString(u16 id, char *str);
void EGSDeviceCounterSetPeriodicCallback(void (*cb)(void), s32 period, s32 *id);
void EGSDeviceCounterUnsetPeriodicCallback(s32 id);
void SysInitSound(char *path, s32 arg1, void *arg2, s32 arg3);
void LoadImage(InitRect *rect, void *data);
void EGSHogClose(void *hog);
void EGSDisplaySetTerrainFog(s32 dist, s32 color);
void CASAnimInit(void);
void SetupTerrain(s32 arg0, s32 arg1);
void CobjInit(s32 arg0);
void CollisionInit(void);
void GameCameraActivateAndDisplay(s32 arg0, GameObjectRuntime *rt);

/* MSG_INIT handler (SysInit posts it): loads (or reloads) the level and sets up every subsystem. */
void ENTEROverlay(SysMsg *msg) {
    char path[32];
    u8 sound[32];
    char str[80];
    s32 callback;
    EGSHog *hog;
    s32 mode;
    s32 i;
    u32 *data;
    u32 pages;
    s32 page;
    LevelLoadHeader *file;
    u8 reload;
    EGSSprite *sprites;

    callback = 0;
    mode = msg->data[0];
    gSystemTick += 10;
    GameCameraInit();
    TextInitialize(1);
    InterfaceSetup();
    EGSDisplayCameraMalloc(D_8012D934, 500);
    SysStatePush(1);
    EGSDisplayFadeOff();
    gSysMovieDoneCallback = NULL;
    gBriefings = mLevelBriefings[gSysInfo.level];
    if (mode == ENTER_FRONT_END) {
        LoadCommonHog(mInterfaceHogName);
        LoadCommonHog(mSpfxHogName);
        gFakeHanHog.data = gPCHan;
        gHanHogFile = &gFakeHanHog;
        LoadPlayerAnimations(1);
        SetupSound(1);
        SysInitMenuSoundBank();
        gLevelStartHeap = EGSMemGetHeap();
    } else if (mode == ENTER_RESTART) {
        if (gLevelRestartHeap == NULL) {
            EGSDebugAssert(1, 0, mInitSourceFile, 0x3E4);
        }
        LevelLoadDataAndOverlay();
        SysPlaySong(3, 0, 0, 0);
        EGSMemSetHeap(gLevelRestartHeap);
        InitStreamRequests();
        gLevelReady = 1;
    } else {
        sprintf(str, "\\FOG\\%s.FOG;1", gLevelNames[gSysInfo.level]);
        EGSFileOpenFog(str);
        sprintf(str, "%s.OVL", mLevelOverlayNames[gSysInfo.level]);
        SysLoadOverlay(str, D_80140FE0, 1);
        InitStreaming();
        sprites = gInitHeap;
        sprintf(str, gLoadedStringFmt, gLevelPrettyNames[gSysInfo.level]);
        TextSpriteInitialize(sprites, strlen(str));
        gLoadingString = TextAddPersistentString(str, sprites, -170, 90);
        sprites += TextStringLength(gLoadingString, 1);
        gInitHeap = sprites;
        TextSetStringIntensity(gLoadingString, 0x20, 0xFF, 0x90);
        sprintf(str, gLoadingStringFmt, gLevelPrettyNames[gSysInfo.level]);
        gLoadingString = TextReplaceString(gLoadingString, str);
        LevelShowBriefing();
        EGSDeviceCounterSetPeriodicCallback(LevelLoadCallback, 3, &callback);
        EGSMemSetHeap(gLevelStartHeap);
        ClearHeapBelow(gLevelStartHeap);
        sprintf(path, "\\%s\\SLF.RFF;1", gLevelNames[gSysInfo.level]);
        SysInitSound(path, 0, sound, 0);
        SysPlaySong(3, 0, 0, 0);
        sprintf(path, "\\%s\\VLF.RFF;1", gLevelNames[gSysInfo.level]);
        if (EGSHogOpen(path, 0, (s32)&hog) != 0) {
            EGSDebugAssert(1, 0, mInitSourceFile, 0x444);
        }
        pages = *(u32 *)hog->data; /* bit per texture page in the file */
        page = 0;
        data = (u32 *)hog->data;
        do {
            InitRect rect = { 0, 0, 64, 256 };

            if (pages & 1) {
                i = page;
                if ((page & 0xF) < 6) {
                    i = page + 6;
                }
                rect.x = (i & 0xF) << 6;
                if (i >= 0x10) {
                    rect.y = 256;
                } else {
                    rect.y = 0;
                }
                LoadImage(&rect, data);
                DrawSync(0);
                data += 0x2000;
                gTexturePageMap[page] = 1;
            }
            page++;
            pages >>= 1;
        } while (page < 32);
        {
            InitRect rect = { 0x300, 0x1E0, 0x100, 0x20 };

            LoadImage(&rect, data);
            DrawSync(0);
        }
        EGSHogClose(&hog);
        sprintf(path, "\\%s\\DLF.RFF;1", gLevelNames[gSysInfo.level]);
        if (EGSHogOpen(path, 0, (s32)&hog) != 0) {
            EGSDebugAssert(1, 0, mInitSourceFile, 0x470);
        }
        file = (LevelLoadHeader *)hog->data;
        levelLoadHeader = (LevelLoadHeader *)((u8 *)file + file->headerCopy);
        EGSMiscMemcpy(levelLoadHeader, file, 0x2E);
        levelLoadHeader->base = (s32)file;
        EGSMiscMemcpy(&levdata, (u8 *)file + file->levData, 0x200);
        gLevData = &levdata;
        EGSDisplaySetCollideXZ(levdata.collideX, levdata.collideZ);
        permHogFile.data = (u8 *)file + file->permHog;
        gPermHogFile = (s32)&permHogFile;
        if (file->hanHog != file->hanHogEnd) {
            hanLvlHogFile.data = (u8 *)file + file->hanHog;
            gHanLvlHogFile = &hanLvlHogFile;
            LoadPlayerAnimations(0);
        }
        gLevelRestartHeap = (void *)(levelLoadHeader->base + levelLoadHeader->permHog);
        EGSMemFree(gLevelRestartHeap);
    }
    EGSDisplaySetTerrainFog(gLevData->fogDist != 0 ? gLevData->fogDist : 0x7FF, gLevData->fogColor);
    if (mode != ENTER_FRONT_END) {
        if (mode == ENTER_RESTART) {
            ClearHeapBelow(gLevelRestartHeap);
        }
        reload = mode != ENTER_RESTART;
        LevelLoadWorld(reload);
        EGSMemFree(gWorldBin);
        ClearHeapBelow((s32 *)gWorldBin);
        ParticleInit();
        CASAnimInit();
        NPCInit();
        TargetInit();
        SetupTerrain(gLevData->terrain, reload);
        GameCameraScrimInit();
        DamageInit();
        NPCInitData();
        PickupInitData();
        if (mode == ENTER_RESTART) {
            FixupTerrain();
        }
        gGabeSector = gLevData->gabeSector;
        CobjInit(0);
        gExeTick = 0;
        SysExeTickQueueInit();
        LevelCreateRuntimes();
        LevelFindModels();
        LevelSetupLights();
        CollisionInit();
        gStartedEOLFade = 0;
        gInEOLState = 0;
        AnimateInit();
        StringInitMessages();
        GameCameraActivateAndDisplay(1, gameObjectsInfo[gPlayerOffset].runtime);
        GameCameraRequestCutToBehind();
        gLevelAlerted = 0;
        gMissionFailed = 0;
        SysPostMessage(MSG_INIT, SYS_MSG_IMMEDIATE, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
    }
    if (callback != 0) {
        EGSDeviceCounterUnsetPeriodicCallback(callback);
        callback = 0;
    }
    SysStatePop();
    if (mode != ENTER_FRONT_END) {
        LevelSpecificInit(mode);
        GameSysSetLetterBoxMode(3);
        if (mode != ENTER_RESTART) {
            EGSDisplayQueueInterrupt(LevelPlaySOLMovie, 2, 0);
        } else {
            EGSDisplayFadeFull();
            EGSDisplayFade(-1, 15, NULL);
        }
    }
    gSystemTick = 0;
    if (gLoadingString != 0xFFFF) {
        char done[80];

        sprintf(done, gLoadedStringFmt, gLevelPrettyNames[gSysInfo.level]);
        gLoadingString = TextReplaceString(gLoadingString, done);
        TextSetStringIntensity(gLoadingString, 200, 100, 100);
        SysStatePush(8);
    } else {
        EGSDisplayMalloc(EGSMemAvail());
    }
    if (mode == ENTER_RESTART) {
        InterfaceSetMode(1);
    } else {
        InterfaceSetMode(0);
    }
}

void LevelInitObjectives(void) {
    gBriefings = NULL;
    gObjectives = NULL;
}

void LevelSpecificInit(s32 arg0) {
    LevelSetEOLCallback(NULL);
    LevelSetObjectiveInstructionsCallback(NULL);
    LevelSetDirectionPointerFlag(0);
    ObjectInitData();
    WeaponSetWeaponFiredCallback(NULL);
    WeaponSetTaserHitNpcCallback(NULL);
    gAddingObjectiveViaQuip = 0;
    gHitNPCCallback = NULL;
    gGameCamScriptEndCallback = NULL;
    gLevelInnocentsKilled = 0;
    mMissionFailedMsgFlag = 0;
    mGameOverMsgFlag = 0;
    mNextTickAllowMsgMissionFailed = gExeTick;
    mNextTickAllowMsgIncompleteObjectives = gExeTick;
    mLastTickAddedObjectives = gExeTick;
    GameCameraSetDefaultPitchAngle(0x62);
    gDefaultLevelDmgFX = 2;
    gElectricFenceFlag = 1;
    mLevelInitFuncs[gSysInfo.level](arg0);
}

/* Grows the collision box to at least w x h x d. */
void ObjectMakeMinimumBox(InitRuntime *rt, s32 w, s32 h, s32 d) {
    if (rt->anim != NULL) {
        InitModel *box = rt->anim->model;
        s32 sx = box->max[0] - box->min[0];
        s32 sy, sz;
        if (sx < w) {
            sx = (w - sx) >> 1;
            box->min[0] -= sx;
            box->max[0] += sx;
        }
        sy = box->max[1] - box->min[1];
        if (sy < h) {
            sy = (h - sy) >> 1;
            box->min[1] -= sy;
            box->max[1] += sy;
        }
        sz = box->max[2] - box->min[2];
        if (sz < d) {
            sz = (d - sz) >> 1;
            box->min[2] -= sz;
            box->max[2] += sz;
        }
    }
}

/* Shrinks the collision box to at most w x h x d. */
void ObjectMakeMaximumBox(InitRuntime *rt, s32 w, s32 h, s32 d) {
    if (rt->anim != NULL) {
        InitModel *box = rt->anim->model;
        s32 sx = box->max[0] - box->min[0];
        s32 sy, sz;
        if (w < sx) {
            sx = (sx - w) >> 1;
            box->min[0] += sx;
            box->max[0] -= sx;
        }
        sy = box->max[1] - box->min[1];
        if (h < sy) {
            sy = (sy - h) >> 1;
            box->min[1] += sy;
            box->max[1] -= sy;
        }
        sz = box->max[2] - box->min[2];
        if (d < sz) {
            sz = (sz - d) >> 1;
            box->min[2] += sz;
            box->max[2] -= sz;
        }
    }
}

#define INIT_MAX(a, b) ((a) < (b) ? (b) : (a))

/* Makes the collision box at least h tall along whichever local axis points up. */
void ObjectRaiseTopOfBoxIfTooShort(InitRuntime *rt, s32 h) {
    MATRIX m;
    VECTOR axes[3];
    InitAnim *anim;
    InitModel *box;
    s32 ax;
    s32 ay;
    s32 az;
    s32 up;
    s32 grow;
    s32 len;

    anim = rt->anim;
    if (anim != NULL) {
        box = anim->model;
        m.m[0][0] = rt->anim->frame->m[0][0];
        m.m[0][1] = -rt->anim->frame->m[0][1];
        m.m[0][2] = rt->anim->frame->m[0][2];
        m.m[1][0] = -rt->anim->frame->m[1][0];
        m.m[1][1] = rt->anim->frame->m[1][1];
        m.m[1][2] = -rt->anim->frame->m[1][2];
        m.m[2][0] = rt->anim->frame->m[2][0];
        m.m[2][1] = -rt->anim->frame->m[2][1];
        m.m[2][2] = rt->anim->frame->m[2][2];
        axes[0].vx = m.m[0][0];
        axes[0].vy = m.m[1][0];
        axes[0].vz = m.m[2][0];
        axes[1].vx = m.m[0][1];
        axes[1].vy = m.m[1][1];
        axes[1].vz = m.m[2][1];
        axes[2].vx = m.m[0][2];
        axes[2].vy = m.m[1][2];
        axes[2].vz = m.m[2][2];
        ax = axes[0].vy >= 0 ? axes[0].vy : -axes[0].vy;
        ay = axes[1].vy >= 0 ? axes[1].vy : -axes[1].vy;
        az = axes[2].vy >= 0 ? axes[2].vy : -axes[2].vy;
        up = INIT_MAX(ax, INIT_MAX(ay, az));
        if (up == ax) {
            len = box->max[0] - box->min[0];
            grow = h - len;
            if (grow < 0) {
                grow = 0;
            }
            if (axes[0].vy >= 0) {
                box->max[0] += grow;
            } else {
                box->min[0] -= grow;
            }
        } else if (up == ay) {
            len = box->max[1] - box->min[1];
            grow = h - len;
            if (grow < 0) {
                grow = 0;
            }
            if (axes[1].vy >= 0) {
                box->min[1] -= grow;
            } else {
                box->max[1] += grow;
            }
        } else if (up == az) {
            len = box->max[2] - box->min[2];
            grow = h - len;
            if (grow < 0) {
                grow = 0;
            }
            if (axes[2].vy >= 0) {
                box->max[2] += grow;
            } else {
                box->min[2] -= grow;
            }
        }
    }
}

/* Remembers the view the camera cuts to when a use object is used: the OBJ_TYPE_CAMERA_VIEW
 * linked to the camera object the use object is linked to (typeData, -1 if none). */
void UseObjectTeleportCameraSetup(InitRuntime *rt) {
    s16 camera;
    s16 view;

    rt->typeData = -1;
    camera = ObjectInvisibleMatchToRefID(rt->id, OBJ_TYPE_CAMERA);
    if (rt->id != camera && rt->objClass != OBJ_CLASS_NPC) {
        view = ObjectInvisibleMatchToRefID(camera, OBJ_TYPE_CAMERA_VIEW);
        if (view != camera) {
            rt->typeData = view;
        }
    }
}

/* Creates the keycard model (and its X-ray variant) for a pickup object. */
static void ObjectCreateKeycardModel(s16 id) {
    GOBJ_MATRIX mat;
    VECTOR32 pos;
    s32 model;
    s32 xmodel;
    InitAnim *anim;
    InitRuntime *rt;
    void *frame;
    GameObjectInfo *info;

    rt = (InitRuntime *)gameObjectsInfo[id].runtime;
    frame = &model; /* reused register; matches the original allocation */
    LevelGetModel("KEYCARD.GMD", frame);
    LevelGetModel("XEYCARD.GMD", &xmodel);
    if (model == 0) {
        EGSDebugAssert(1, 0, "bin/..\\s\\objinit.c", 0xFA);
    }
    if (xmodel == 0) {
        EGSDebugAssert(1, 0, "bin/..\\s\\objinit.c", 0xFB);
    }
    if (model != 0) {
        info = &gameObjectsInfo[id];
        *(s32 *)&info->flags24 = 0;
        EGSAnimSimpleCreate(model, &info->matrix, 0x04010000, &anim);
        if (anim != NULL) {
            anim->unk18 = 0;
            anim->unk09 = 0x11;
            anim->owner = id + ANIM_OWNER_GOBJ;
            frame = anim->frame;
            LevelGetGameObjectStartPosition(id, &pos);
            EGSFrameSetPosition(frame, 0, &pos);
            LevelGetGameObjectMatrix(id, &mat);
            EGSFrameSetRotationMatrix(frame, 0, &mat);
            EGSFrameUpdateHierarchy(frame);
        }
    } else {
        anim = NULL;
    }
    rt->anim = anim;
    if (anim != NULL && xmodel != 0) {
        anim->model->xrayModel = xmodel;
        rt->anim->flags0A |= ANIM_HAS_XRAY;
    }
    rt->healthInfo = (GameObjectHealth *)gameObjectsInfo[rt->id].unk38;
}

void AUTOPICKUPObjInit(InitRuntime *rt) {
    GameObjectHealth *health;

    rt->objClass = OBJ_CLASS_GENERIC;
    ObjectCreateKeycardModel(rt->id);
    rt->flags1 = 0x40;
    rt->anim->flags08 |= 8;
    health = rt->healthInfo;
    rt->flags0 &= 0x9D;
    health->armor = HEALTH_INVULNERABLE;
    health->health = HEALTH_INVULNERABLE;
    gLevelKeycards++;
}

void BOMBObjInit(InitRuntime *rt) {
    rt->objClass = OBJ_CLASS_GENERIC;
    LevelCreateGOBJ(rt->id, 0);
    TargetInitGobj(rt, target, 0, 0);
    rt->anim->unk09 = 0x40;
    rt->flags0 &= ~0x20;
    rt->flags1 &= ~0x80;
    rt->flags20 |= RT_BULLET_HOLES;
    SysExeTickQueueTimer(UseBeaconUpdate, 1, rt);
    UseObjectTeleportCameraSetup(rt);
}

void COMPUTERObjInit(InitRuntime *rt, s32 type) {
    rt->objClass = OBJ_CLASS_GENERIC;
    LevelCreateGOBJ(rt->id, 0);
    rt->anim->unk09 = 0x40;
    rt->flags0 &= 0x16;
    if (type != 5) {
        rt->flags0 &= ~0x10;
    } else {
        rt->flags0 |= 0x10;
    }
    rt->flags20 |= RT_BULLET_HOLES;
    TargetInitGobj(rt, target, 0, 0);
    rt->cas = NULL;
    UseObjectTeleportCameraSetup(rt);
}

/* Finds the camera view a door is linked to, through at most two pass-through objects. */
static void DoorFindCameraView(InitRuntime *rt) {
    GameObjectInfo *info = gameObjectsInfo;
    GameObjectRuntime *runtime;
    s16 id;
    s32 type;
    s32 depth;

    rt->typeData = -1;
    id = info[rt->id].refId;
    depth = 1;
    while (id != -1) {
        runtime = info[id].runtime;
        type = id != GOBJ_ID_666 ? gameObjectsModelInfo[info[id].modelIndex].type : GOBJ_ID_666;
        if (type == OBJ_TYPE_CAMERA_VIEW) {
            rt->typeData = id;
            return;
        }
        if (runtime != NULL && type != 6 && type != 0x49 && type != 0x71 && type != 0x76 && type != 0x3E &&
            type != 0xA && type != 0x60 && type != 0x61 && type != 0x54 && type != 7 && type != 0x3B) {
            return;
        }
        if (++depth >= 3) {
            return;
        }
        info = gameObjectsInfo;
        id = info[id].refId;
    }
}

void DOORObjInit(InitRuntime *rt, s32 type) {
    s32 hi;

    rt->objClass = OBJ_CLASS_DOOR;
    LevelCreateGOBJ(rt->id, 0);
    rt->anim->unk09 = 0x40;
    PathSetupEX(rt, 1);
    if (rt->move != NULL) {
        PathSetPositionToPoint(rt, 0);
        rt->flags0 &= ~0x40;
    } else {
        rt->flags0 |= 0x40;
    }
    {
        u8 a = rt->flags1 & 0xF8;
        rt->flags0 &= 0xD0;
        rt->flags1 = a;
    }
    if (type != 0xA && type != 0x60 && type != 0x61 && type != 0x54) {
        rt->flags0 &= ~0x10;
    } else {
        rt->flags0 |= 0x10;
    }
    if (type != 0x49 && type != 0x60 && type != 0x3B && type != 0x76 && type != 0x54 && type != 0x3E) {
        rt->flags20 |= RT_BULLET_HOLES;
        rt->flags1 &= 0x7F;
    } else {
        rt->flags1 |= 0x80;
        if (type == 0x3E) {
            u8 f = rt->flags1;
            f &= 0xF8;
            rt->flags1 = f;
            MovementGobjInit(rt, 0, 0, 0, 0);
            PhysicsGobjBasicInit(rt, 0x2000, 1);
            CollisionGobjBasicInit(rt, rt->move->pos.vy, 0x666, 0x800, 1, 0xC00);
        }
    }
    if (type == 0x71 || type == 0x76) {
        TargetInitGobj(rt, target, 0, 0);
        rt->flags20 |= RT_IGNORE_OBJECT_DAMAGE;
    }
    ObjectMakeMinimumBox(rt, 0x20, 0x10, 0x20);
    rt->anim->flags0A |= 0x20;
    rt->anim->model->flags |= 0x8000;
    rt->flags1 &= 0x80;
    hi = rt->flags1;
    if (type != 0x3B && type != 7) {
        rt->flags1 = IsWideDoor(rt) ? hi | 0xF : hi | 6;
    } else {
        rt->flags1 = hi;
    }
    rt->typeData = -1;
    if (type != 0x3E) {
        DoorFindCameraView(rt);
    }
}

void EFFECTSObjInit(InitRuntime *rt, s32 type) {
    s32 n;

    rt->objClass = OBJ_CLASS_GENERIC;
    LevelCreateGOBJ(rt->id, 0);
    rt->anim->flags08 |= 8;
    if (type == 0x75) {
        if (gameObjectsInfo[rt->id].pathStart != 0) {
            n = gameObjectsInfo[rt->id].pathStart;
        } else {
            n = 1;
        }
        rt->flags1 = n;
    }
}

void EFFECTS2ObjInit(InitRuntime *rt) {
    rt->objClass = OBJ_CLASS_GENERIC;
    LevelCreateGOBJ(rt->id, 0);
    rt->flags0 &= ~0x40;
    rt->typeData = gExeTick;
}

/* The flag bit goes through an s32 temp (tested and stored) and an s16 copy that the arms
 * use: the narrower copy is a different mode, so cse neither swaps it nor folds hi | 1. */
void ELEVATORObjInit(InitRuntime *rt, s32 type) {
    s16 hi;
    s32 t;

    rt->objClass = OBJ_CLASS_ELEVATOR;
    LevelCreateGOBJ(rt->id, 0);
    rt->anim->unk09 = 0x40;
    PathSetupEX(rt, 1);
    if (rt->move != NULL) {
        rt->flags1 |= 0x80;
        if (type != 0x40) {
            PathSetPositionToPoint(rt, 0);
        } else {
            PathSetPositionToPoint(rt, PathGetNumPoints(rt) - 1);
            rt->move->unk174 = 0;
            rt->move->unk17C = 1;
        }
        t = rt->flags1 & 0x80;
        hi = t;
        rt->flags1 = t;
        if (t) {
            rt->flags1 = hi | (PathGetNumPoints(rt) & 0x7F);
        } else {
            rt->flags1 = hi | 1;
        }
    } else {
        rt->flags1 &= ~0x80;
    }
    rt->flags0 &= ~0x0A;
    rt->flags0 |= 1;
    rt->flags0 &= ~0x80;
    if (type != 0xC) {
        rt->flags0 &= ~0x10;
        if (type == 0xD) {
            rt->flags0 &= ~4;
        }
    } else {
        rt->flags0 |= 0x10;
    }
    rt->typeData = 0;
    rt->flags23 |= 4;
}

void FIREObjInit(InitRuntime *rt, s32 type) {
    rt->objClass = OBJ_CLASS_GENERIC;
    LevelCreateGOBJ(rt->id, 0);
    rt->flags0 &= ~0x80;
    switch (type) {
    case 0x25:
    case 0x27:
    case 0x30:
    case 0x5A:
        rt->anim->flags0B |= 0x10;
        rt->anim->flags08 |= 8;
        break;
    }
    rt->typeData = 0;
    rt->flags0 &= ~0x40;
}

void GENObjInit(InitRuntime *rt) {
    s32 type;

    type = GOBJ_TYPE(rt->id);
    rt->objClass = OBJ_CLASS_GENERIC;
    LevelCreateGOBJ(rt->id, 0);
    switch (type) {
    case 0x11:
        rt->anim->unk09 = 0x40;
        rt->flags20 |= RT_BULLET_HOLES;
        break;
    case 0x4E:
        rt->anim->unk09 = 0x40;
        rt->flags20 |= RT_KEEP_UPRIGHT;
        break;
    case 0x19:
        rt->anim->unk18 = 0;
        rt->anim->unk09 = 0x18;
        rt->flags20 |= RT_BULLET_HOLES;
        break;
    }
}

void GLASSObjInit(InitRuntime *rt, s32 type) {
    GameObjectHealth *health;

    LevelCreateGOBJ(rt->id, 0);
    rt->objClass = OBJ_CLASS_GLASS;
    rt->cas = NULL;
    rt->flags0 &= 0x7D;
    rt->flags1 &= 0x7F;
    if (type == 0x20) {
        InitBxv(rt->anim->model);
        rt->anim->model->unk3A = 0x180;
    }
    if (type != 0x4D && type != 0x70) {
        if (type != 0x51 && type != 0x52) {
            rt->flags0 &= ~1;
        } else {
            rt->flags0 |= 1;
        }
        rt->anim->unk18 = 0;
        rt->anim->unk09 = 0x14;
    } else {
        rt->flags0 |= 1;
        rt->anim->unk18 = 0;
        rt->anim->unk09 = 0x17;
        rt->flags20 |= RT_KEEP_UPRIGHT;
    }
    if (rt->anim->flags0A & ANIM_HAS_XRAY) {
        rt->flags20 |= RT_BULLET_HOLES;
    } else {
        rt->flags20 &= 0x7F;
    }
    if (type != 0x56) {
        TargetInitGobj(rt, target, 0, 0);
    } else {
        health = rt->healthInfo;
        health->armor = HEALTH_INVULNERABLE;
        health->health = HEALTH_INVULNERABLE;
    }
    ObjectMakeMinimumBox(rt, 0x20, 0x10, 0x20);
}

void INTERACTObjInit(InitRuntime *rt, s32 type) {
    GameObjectHealth *health;
    InitAnim *anim;

    rt->objClass = OBJ_CLASS_GENERIC;
    LevelCreateGOBJ(rt->id, 0);
    UseObjectTeleportCameraSetup(rt);
    PathSetupEX(rt, 1);
    rt->flags0 &= 0x97;
    switch (type) {
    case 0x57:
        ObjectRaiseTopOfBoxIfTooShort(rt, 0x30);
        rt->anim->unk18 = 0;
        rt->anim->unk09 = 0x10;
        health = rt->healthInfo;
        health->armor = HEALTH_INVULNERABLE;
        health->health = HEALTH_INVULNERABLE;
        break;
    default:
        anim = rt->anim;
        anim->unk09 = 0x40;
        health = rt->healthInfo;
        health->armor = HEALTH_INVULNERABLE;
        health->health = HEALTH_INVULNERABLE;
        break;
    case 0x58:
        rt->anim->flags08 |= 8;
        TargetInitGobj(rt, target, 0, 0);
        break;
    case 0x59:
        anim = rt->anim;
        anim->flags08 |= 8;
        health = rt->healthInfo;
        health->armor = HEALTH_INVULNERABLE;
        health->health = HEALTH_INVULNERABLE;
        SysExeTickQueueTimer(UseBeaconUpdate, 1, rt);
        break;
    case 0x64:
        TargetInitGobj(rt, target, 0, 0);
        if (rt->move != NULL) {
            rt->anim->unk18 = 0;
            rt->anim->unk09 = 0x16;
            rt->anim->flags0A |= 0x20;
            rt->anim->model->flags |= 0x8000;
            rt->flags0 |= 0x20;
        } else {
            rt->anim->flags08 |= 8;
        }
        break;
    case 0x6C:
        TargetInitGobj(rt, target, 0, 0);
        break;
    }
}

void LASERObjInit(InitRuntime *rt) {
    GameObjectHealth *health;

    rt->objClass = OBJ_CLASS_LASER;
    LevelCreateGOBJ(rt->id, 0);
    PathSetupEX(rt, 1);
    health = rt->healthInfo;
    rt->flags0 &= 0x3F;
    health->armor = HEALTH_INVULNERABLE;
    health->health = HEALTH_INVULNERABLE;
    rt->anim->unk18 = 0;
    rt->anim->unk09 = 0x17;
}

void LIGHTObjInit(InitRuntime *rt, s32 type) {
    GameObjectHealth *health;
    s32 v;

    LevelCreateGOBJ(rt->id, 0);
    rt->objClass = OBJ_CLASS_LIGHT;
    rt->activationRange = 0xA0;
    rt->cas = NULL;
    rt->anim->unk18 = 0;
    rt->anim->unk09 = 0x17;
    rt->flags0 = (rt->flags0 | 2) & 0x37;
    rt->flags1 &= 0x7F;
    PathSetupEX(rt, type == 0x6D);
    if (type == 0x34) {
        rt->flags20 |= RT_BULLET_HOLES;
    } else {
        rt->flags20 &= 0x7F;
    }
    ObjectMakeMinimumBox(rt, 0x20, 0x20, 0x20);
    if (type == 0x15 || type == 0x23 || type == 0x6B || type == 0x6F || type == 0x28) {
        rt->flags20 |= RT_ALIGN_TO_SURFACE;
        ObjectMakeMaximumBox(rt, 0x40, 0x40, 0x20);
        if (type == 0x6B || type == 0x6F) {
            v = PathGetVelocity(rt);
            rt->typeData = v;
            rt->flags1 = v;
            rt->flags0 |= 8;
            if (type == 0x6F) {
                health = rt->healthInfo;
                health->armor = HEALTH_INVULNERABLE;
                health->health = HEALTH_INVULNERABLE;
            }
        }
    } else if (type == 0x6D) {
        MovementGobjInit(rt, 0, 0, 0, 0);
        PhysicsGobjBasicInit(rt, 0x10000, 1);
        CollisionGobjBasicInit(rt, rt->move->pos.vy, 0, 0x1000, 0, 0x1000);
    } else if (type == 0x34) {
        rt->typeData = 0;
        rt->activationRange = 0xA0;
    }
    if (type != 0x6F) {
        TargetInitGobj(rt, target, 0, 0);
    }
}

void PICKUPObjInit(InitRuntime *rt) {
    GameObjectHealth *health;

    rt->objClass = OBJ_CLASS_PICKUP;
    if (*(s32 *)&gameObjectsInfo[rt->id].flags24 != 0) {
        rt->flags1 = PickupGetData();
        *(s32 *)&gameObjectsInfo[rt->id].flags24 = 0;
    }
    if (LevelGameObjectHasModel(rt->id)) {
        LevelCreateGOBJ(rt->id, 0);
        if (GOBJ_TYPE(rt->id) != 0x4F) {
            rt->anim->unk09 = 0x40;
        } else {
            rt->anim->unk18 = 0;
            rt->anim->unk09 = 0x10;
        }
        ObjectRaiseTopOfBoxIfTooShort(rt, 0x30);
    }
    health = rt->healthInfo;
    rt->flags0 &= ~0x20;
    health->armor = HEALTH_INVULNERABLE;
    health->health = HEALTH_INVULNERABLE;
    UseObjectTeleportCameraSetup(rt);
}

void ROTATINGObjInit(InitRuntime *rt) {
    rt->objClass = OBJ_CLASS_GENERIC;
    LevelCreateGOBJ(rt->id, 0);
    rt->anim->unk09 = 0x40;
    MovementGobjInit(rt, 0, 0, 0, 0);
    PhysicsGobjBasicInit(rt, 0x2000, 1);
    CollisionGobjBasicInit(rt, rt->move->pos.vy, 0x666, 0x1000, 0x800, 0);
}

void SWITCHObjInit(InitRuntime *rt, s32 type) {
    GameObjectHealth *health;

    rt->objClass = OBJ_CLASS_GENERIC;
    LevelCreateGOBJ(rt->id, 0);
    if (type != 0x79 && type != 0x7A && type != 0x7B && type != 0x7C) {
        rt->anim->unk09 = 0x40;
    } else {
        rt->anim->unk18 = 0;
        rt->anim->unk09 = 0x10;
    }
    rt->flags0 &= 0x9F;
    if (type != 0x1C && type != 0x7A) {
        rt->flags0 &= ~0x10;
    } else {
        rt->flags0 |= 0x10;
    }
    if (type != 0x3A) {
        health = rt->healthInfo;
        rt->flags20 |= RT_BULLET_HOLES;
        health->armor = HEALTH_INVULNERABLE;
        health->health = HEALTH_INVULNERABLE;
    }
    if (type == 0x3A || (type != 0x1C && type != 0x7A && type != 0x24 && type != 0x7B && type != 0x79 &&
                         type != 0x7C && type != 0x6A)) {
        TargetInitGobj(rt, target, 0, 0);
    }
    ObjectMakeMinimumBox(rt, 0x20, 0x20, 0x10);
    if (type != 0x41 && type != 0x6A && type != 0x3A) {
        UseObjectTeleportCameraSetup(rt);
    } else {
        rt->typeData = -1;
    }
}

void EGSFrameCreateWithNode(MATRIX **frame, MATRIX *parent);
void EGSFrameSetMatrix(void *frame, s32 arg1, MATRIX *m);

/* Re-creates rt's frame as a child of parent, keeping its matrix (y flipped). */
#define INIT_ATTACH_FRAME(rt, parent)                                              \
    if (&(rt)->anim->frame != NULL && (rt)->anim->frame != NULL) {                 \
        m.m[0][0] = (rt)->anim->frame->m[0][0];                        \
        m.m[0][1] = -(rt)->anim->frame->m[0][1];                       \
        m.m[0][2] = (rt)->anim->frame->m[0][2];                        \
        m.m[1][0] = -(rt)->anim->frame->m[1][0];                       \
        m.m[1][1] = (rt)->anim->frame->m[1][1];                        \
        m.m[1][2] = -(rt)->anim->frame->m[1][2];                       \
        m.m[2][0] = (rt)->anim->frame->m[2][0];                        \
        m.m[2][1] = -(rt)->anim->frame->m[2][1];                       \
        m.m[2][2] = (rt)->anim->frame->m[2][2];                        \
        m.t[0] = (rt)->anim->frame->t[0];                              \
        m.t[1] = -(rt)->anim->frame->t[1];                             \
        m.t[2] = (rt)->anim->frame->t[2];                              \
        EGSFrameCreateWithNode(&(rt)->anim->frame, parent);                        \
        EGSFrameSetMatrix((rt)->anim->frame, 0, &m);                               \
        EGSFrameUpdateHierarchy((rt)->anim->frame);                                \
    }

void ObjectSetupCar(s16 id) {
    VECTOR carPos;
    VECTOR pos;
    MATRIX m;
    InitRuntime *rt;
    InitRuntime *car;
    s16 type;
    s16 next;

    rt = (InitRuntime *)gameObjectsInfo[id].runtime;
    next = gameObjectsInfo[rt->id].refId;
    if (next == -1) {
        return;
    }
    type = GOBJ_TYPE(next);
    if (type == OBJ_TYPE_CAR) {
        car = (InitRuntime *)gameObjectsInfo[next].runtime;
        carPos.vx = car->anim->frame->t[0];
        carPos.vy = car->anim->frame->t[1];
        carPos.vz = car->anim->frame->t[2];
        carPos.vy = -carPos.vy;
        pos.vx = rt->anim->frame->t[0];
        pos.vy = rt->anim->frame->t[1];
        pos.vz = rt->anim->frame->t[2];
        pos.vy = -pos.vy;
        car->anim->model->min[1] = carPos.vy - pos.vy + rt->anim->model->max[1];
        INIT_ATTACH_FRAME(car, NULL);
        INIT_ATTACH_FRAME(rt, car->anim->frame);
        next = gameObjectsInfo[car->id].refId;
        if (next != -1) {
            rt = (InitRuntime *)gameObjectsInfo[next].runtime;
            INIT_ATTACH_FRAME(rt, car->anim->frame);
        }
    }
}

void TGTObjInit(InitRuntime *rt, s32 type) {
    if (type == OBJ_TYPE_CAR && *(s32 *)&gameObjectsInfo[rt->id].flags24 != 0) {
        rt->flags1 = PickupGetData();
        *(s32 *)&gameObjectsInfo[rt->id].flags24 = 0;
    }
    LevelCreateGOBJ(rt->id, 0);
    rt->objClass = OBJ_CLASS_TARGET;
    TargetInitGobj(rt, target, 0, 0);
    rt->cas = NULL;
    rt->flags0 &= 0x37;
    ObjectMakeMinimumBox(rt, 0x10, 0x10, 0x10);
    switch (type) {
    case 0x67:
        rt->anim->flags08 |= 8;
        break;
    case 0x3D:
    case 0x66:
        MovementGobjInit(rt, 0, 0, 0, 0);
        PhysicsGobjBasicInit(rt, 0x3000, 1);
        CollisionGobjBasicInit(rt, rt->move->pos.vy, 0x666, 0x1000, 0x800, 0);
        rt->anim->unk09 = 0x40;
        rt->flags20 |= RT_BULLET_HOLES;
        break;
    case OBJ_TYPE_CAR:
        rt->activationRange = 0x8C;
        rt->typeData = 0;
        rt->flags0 &= ~0x20;
        rt->flags1 = (rt->flags1 & 0x80) | 1;
        rt->anim->unk18 = 0;
        rt->anim->unk09 = 0x18;
        rt->anim->flags0A |= 0x20;
        rt->anim->model->flags |= 0x8000;
        MovementGobjInit(rt, 0, 0, 0, 0);
        PhysicsGobjBasicInit(rt, 0x10000, 1);
        CollisionGobjBasicInit(rt, rt->move->pos.vy, 0x666, 0x800, -1, 0xC00);
        rt->flags20 |= RT_BULLET_HOLES;
        break;
    case 0x38:
        rt->typeData = 0;
        rt->activationRange = 0x8C;
        rt->anim->flags08 |= 8;
        rt->flags20 |= RT_BULLET_HOLES;
        break;
    case 0x44:
        rt->anim->unk09 = 0x40;
        rt->flags20 |= RT_KEEP_UPRIGHT;
        break;
    case 0x42:
        rt->anim->unk09 = 0x40;
        break;
    case 0x21:
    default:
        rt->anim->unk09 = 0x40;
        rt->flags20 |= RT_BULLET_HOLES;
        break;
    }
}

/* Clears count CAS actions. */
void InitAnimStruct(CASAction *slots, s32 count) {
    s32 i;

    for (i = 0; i < count; i++) {
        slots[i].hasEvents = 0;
        slots[i].setFlags2 = 0;
        slots[i].clearFlags2 = 0;
        slots[i].setFlags = 0;
        slots[i].clearFlags = 0;
        slots[i].doneEvent = 0;
        slots[i].events = 0;
    }
}

extern CASAction gCASAnimInfo[];

/* r13AF..r17: gcc 2.7.2 quirks reproduced here (see git log for the trace):
 * - cse1 stops at LOOP_END, so after each empty do-while(0) a constant-address store (gCASAnimInfo[k].f)
 *   becomes s0-relative while a cas[k].f MEM is folded back to an absolute address by cse2; the
 *   do-whiles are also sched barriers (the insn after the notes is scheduled first).
 * - cas[83].hasEvents before the 2nd barrier (absolute), cas[84].hasEvents/cas[0].hasEvents after it (so the
 *   first constant-address store of that block is cas[0], sym+0, and the later .hasEvents run stays s0-relative).
 * - c1/c2/p4 are born before the barrier so sched2 places consts, la and sb83 in the original order; the
 *   empty asm uses of c1/c2 raise their local-alloc priority above const 2 (a1/a3 vs a2).
 * - cas[75].doneCall follows its own barrier (it is the barrier insn, so it schedules first).
 * - [138].setFlags2 = 8 before unk1C: li 8 gets the higher sched1 LUID, so sched2 emits it before la WK. */
/* Sets up the per-animation callbacks and timing of the CAS animation table. */
void CASAnimInit(void) {
    CASAction *cas = gCASAnimInfo;

    InitAnimStruct(gCASAnimInfo, 0xA3);
    gCASAnimInfo[149].hasEvents = 1;
    gCASAnimInfo[151].hasEvents = 1;
    gCASAnimInfo[99].hasEvents = 1;
    gCASAnimInfo[101].hasEvents = 1;
    gCASAnimInfo[43].hasEvents = 1;
    cas[149].events = iCallbackLAND;
    cas[151].events = iCallbackLAND;
    cas[99].events = iCallbackLAND;
    cas[101].events = iCallbackLAND;
    cas[43].events = iCallbackLAND;
    gCASAnimInfo[91].hasEvents = 1;
    cas[91].clearFlags = 0x20;
    cas[91].events = iCallbackAIM;
    gCASAnimInfo[94].hasEvents = 1;
    cas[94].clearFlags = 0x20;
    cas[94].events = iCallbackAIM;
    gCASAnimInfo[114].hasEvents = 1;
    cas[114].clearFlags = 0x20;
    cas[114].events = iCallbackAIM;
    gCASAnimInfo[115].hasEvents = 1;
    cas[115].clearFlags = 0x20;
    cas[115].events = iCallbackAIM;
    gCASAnimInfo[54].hasEvents = 1;
    cas[54].clearFlags = 0x20;
    cas[54].events = iCallbackAIM;
    gCASAnimInfo[55].hasEvents = 1;
    cas[55].clearFlags = 0x20;
    cas[55].events = iCallbackAIM;
    gCASAnimInfo[4].hasEvents = 1;
    cas[4].clearFlags = 0x20;
    cas[4].events = iCallbackAIM;
    gCASAnimInfo[6].hasEvents = 1;
    cas[6].clearFlags = 0x20;
    cas[6].events = iCallbackAIM;
    gCASAnimInfo[140].hasEvents = 1;
    cas[140].clearFlags = 0x20;
    cas[140].events = iCallbackAIM;
    gCASAnimInfo[143].hasEvents = 1;
    cas[143].clearFlags = 0x20;
    cas[143].events = iCallbackAIM;
    gCASAnimInfo[118].hasEvents = 1;
    cas[118].clearFlags = 0x1000000;
    cas[118].clearFlags2 = 2;
    cas[119] = gCASAnimInfo[118];
    cas[146] = gCASAnimInfo[118];
    cas[147] = gCASAnimInfo[118];
    cas[97] = gCASAnimInfo[118];
    cas[98] = gCASAnimInfo[118];
    cas[62] = gCASAnimInfo[118];
    cas[63] = gCASAnimInfo[118];
    cas[64] = gCASAnimInfo[118];
    cas[10] = gCASAnimInfo[118];
    cas[11] = gCASAnimInfo[118];
    cas[12] = gCASAnimInfo[118];
    do {
    } while (0);
    gCASAnimInfo[125].hasEvents = 1;
    cas[125].setFlags = 0x1000000;
    cas[125].setFlags2 = 2;
    cas[126] = gCASAnimInfo[125];
    cas[153] = gCASAnimInfo[125];
    cas[154] = gCASAnimInfo[125];
    cas[106] = gCASAnimInfo[125];
    cas[107] = gCASAnimInfo[125];
    cas[69] = gCASAnimInfo[125];
    cas[70] = gCASAnimInfo[125];
    cas[71] = gCASAnimInfo[125];
    cas[14] = gCASAnimInfo[125];
    cas[15] = gCASAnimInfo[125];
    cas[16] = gCASAnimInfo[125];
    gCASAnimInfo[53].hasEvents = 1;
    gCASAnimInfo[122].hasEvents = 1;
    cas[122].doneCall = 1;
    cas[122].doneEvent = 0x80000000;
    cas[122].setFlags = 0x80000;
    cas[122].clearFlags = 0x80000;
    cas[122].setFlags2 = 6;
    cas[122].clearFlags2 = 6;
    cas[123] = gCASAnimInfo[122];
    gCASAnimInfo[75].hasEvents = 1;
    do {
    } while (0);
    cas[75].doneCall = 1;
    cas[75].setFlags = 0x80000;
    cas[75].doneEvent = 0x80000000;
    cas[75].clearFlags = 0x180000;
    cas[75].setFlags2 = 6;
    cas[75].clearFlags2 = 6;
    cas[76] = gCASAnimInfo[75];
    gCASAnimInfo[59].hasEvents = 1;
    cas[59].setFlags2 = 6;
    cas[59].clearFlags2 = 6;
    gCASAnimInfo[17].hasEvents = 1;
    cas[17].setFlags2 = 6;
    cas[17].clearFlags2 = 6;
    gCASAnimInfo[128].hasEvents = 1;
    cas[128].setFlags = 0x8000008;
    cas[128].clearFlags = 0x8000000;
    cas[128].doneCall = 1;
    cas[128].doneEvent = 0x80000000;
    cas[129] = gCASAnimInfo[128];
    gCASAnimInfo[108].hasEvents = 1;
    cas[108].setFlags = 0x4000008;
    cas[108].clearFlags = 0x4000008;
    cas[108].setFlags2 = 2;
    cas[108].clearFlags2 = 2;
    cas[108].doneCall = 1;
    cas[108].doneEvent = 0x80000000;
    cas[109] = gCASAnimInfo[108];
    gCASAnimInfo[132].hasEvents = 1;
    cas[132].setFlags = 0x80;
    cas[132].clearFlags = 0x80;
    cas[77] = gCASAnimInfo[132];
    {
    s32 c1 = 0x82000, c2 = 0x882000;
    void (*p4)() = iCallbackPul4;
    cas[83].hasEvents = 1;
    do {
    } while (0);
    cas[83].events = p4;
    cas[84].events = iCallbackPul8;
    cas[83].setFlags = c1;
    cas[83].clearFlags = c2;
    cas[83].doneEvent = 0x80000000;
    cas[83].doneCall = 1;
    cas[84].hasEvents = 1;
    cas[84].setFlags = c1;
    cas[84].clearFlags = c2;
    __asm__("" : : "r"(c1), "r"(c2));
    }
    cas[84].doneEvent = 0x80000000;
    cas[84].doneCall = 1;
    cas[0].hasEvents = 1;
    cas[0].events = iCallbackClimbA;
    cas[0].setFlags2 = 2;
    cas[0].clearFlags2 = 2;
    gCASAnimInfo[113].hasEvents = 1;
    gCASAnimInfo[48].hasEvents = 1;
    gCASAnimInfo[46].hasEvents = 1;
    gCASAnimInfo[45].hasEvents = 1;
    gCASAnimInfo[49].hasEvents = 1;
    gCASAnimInfo[47].hasEvents = 1;
    gCASAnimInfo[124].hasEvents = 1;
    cas[124].setFlags = 0x800;
    cas[124].clearFlags = 0x800;
    cas[124].setFlags2 = 2;
    cas[124].clearFlags2 = 2;
    cas[124].events = iCallbackSTLOB;
    cas[152] = gCASAnimInfo[124];
    cas[152].events = iCallbackWKLOB;
    cas[102] = gCASAnimInfo[124];
    cas[102].events = iCallbackRNLOB;
    cas[65] = gCASAnimInfo[124];
    cas[65].events = iCallbackKNLOB;
    cas[13] = gCASAnimInfo[124];
    cas[13].events = iCallbackCWLOB;
    gCASAnimInfo[103].hasEvents = 1;
    cas[103].setFlags = 0x400;
    cas[103].clearFlags = 0x400;
    gCASAnimInfo[104].hasEvents = 1;
    cas[104].setFlags = 0x400;
    cas[104].clearFlags = 0x400;
    gCASAnimInfo[105].hasEvents = 1;
    cas[105].setFlags = 0x400;
    cas[105].clearFlags = 0x400;
    gCASAnimInfo[130].hasEvents = 1;
    cas[130].setFlags = 0x400;
    cas[130].clearFlags = 0x400;
    gCASAnimInfo[131].hasEvents = 1;
    cas[131].setFlags = 0x400;
    cas[131].clearFlags = 0x400;
    gCASAnimInfo[72].hasEvents = 1;
    cas[72].setFlags = 0x400;
    cas[72].clearFlags = 0x400;
    gCASAnimInfo[73].hasEvents = 1;
    cas[73].setFlags = 0x400;
    cas[73].clearFlags = 0x400;
    gCASAnimInfo[74].hasEvents = 1;
    cas[74].setFlags = 0x400;
    cas[74].clearFlags = 0x400;
    gCASAnimInfo[51].hasEvents = 1;
    cas[51].clearFlags = 0x1000;
    cas[51].events = iCallbackJP1;
    cas[51].setFlags = 0x801000;
    gCASAnimInfo[127].hasEvents = 1;
    cas[127].setFlags2 = 0x22;
    cas[127].clearFlags2 = 0x22;
    cas[127].setFlags = 0x1000000;
    cas[127].clearFlags = 0x1000000;
    cas[127].doneCall = 1;
    cas[127].doneEvent = 0x80000000;
    cas[127].events = iCallbackReloadSnd_STRLD1B;
    cas[141] = gCASAnimInfo[127];
    cas[141].events = iCallbackReloadSnd_WK1RLD_WK2RLD;
    cas[92] = gCASAnimInfo[127];
    cas[92].events = iCallbackReloadSnd_RN1RLD;
    cas[117] = gCASAnimInfo[127];
    cas[117].events = iCallbackReloadSnd_ST2RLD_RN2RLD_KN2RLD;
    cas[116] = gCASAnimInfo[127];
    cas[116].setFlags2 |= 0x10;
    cas[116].clearFlags2 |= 0x10;
    cas[144] = gCASAnimInfo[127];
    cas[144].setFlags2 |= 0x10;
    cas[144].clearFlags2 |= 0x10;
    cas[145] = gCASAnimInfo[127];
    cas[145].events = iCallbackReloadSnd_WK1RLD_WK2RLD;
    cas[96] = gCASAnimInfo[127];
    cas[96].events = iCallbackReloadSnd_ST2RLD_RN2RLD_KN2RLD;
    cas[95] = gCASAnimInfo[127];
    cas[95].setFlags2 = 0x12;
    cas[95].clearFlags2 = 0x12;
    cas[95].events = iCallbackReloadSnd_ST2RLD_RN2RLD_KN2RLD;
    cas[58] = gCASAnimInfo[127];
    cas[58].events = iCallbackReloadSnd_ST2RLD_RN2RLD_KN2RLD;
    cas[57] = gCASAnimInfo[127];
    cas[57].events = iCallbackReloadSnd_ST2RLD_RN2RLD_KN2RLD;
    cas[56] = gCASAnimInfo[127];
    cas[56].events = iCallbackReloadSnd_ST2RLD_RN2RLD_KN2RLD;
    cas[56].setFlags2 |= 0x10;
    cas[56].clearFlags2 |= 0x10;
    cas[7] = gCASAnimInfo[127];
    cas[7].events = iCallbackReloadSnd_ST2RLD_RN2RLD_KN2RLD;
    cas[7].setFlags2 |= 0x10;
    cas[7].clearFlags2 |= 0x10;
    cas[9] = gCASAnimInfo[127];
    cas[9].events = iCallbackReloadSnd_CW2RLD;
    cas[8] = gCASAnimInfo[127];
    cas[8].events = iCallbackReloadSnd_CW2RLD;
    cas[44].events = iCallbackIdle13;
    cas[44].hasEvents = 1;
    gCASAnimInfo[110].hasEvents = 1;
    cas[110].setFlags = 0x20000;
    cas[110].events = iCallbackShimL;
    cas[110].clearFlags = 0x20000;
    cas[110].doneEvent = 0x80000000;
    cas[110].doneCall = 1;
    gCASAnimInfo[111].hasEvents = 1;
    cas[111].setFlags = 0x20000;
    cas[111].clearFlags = 0x20000;
    cas[111].events = iCallbackShimR;
    cas[111].doneEvent = 0x80000000;
    cas[111].doneCall = 1;
    gCASAnimInfo[138].hasEvents = 1;
    cas[138].setFlags2 = 8;
    cas[138].events = iCallbackWK;
    cas[138].clearFlags2 = 8;
    gCASAnimInfo[89].hasEvents = 1;
    cas[89].events = iCallbackRN;
    cas[89].setFlags2 = 8;
    cas[89].clearFlags2 = 8;
    gCASAnimInfo[1].hasEvents = 1;
    cas[1].events = iCallbackCW;
    cas[1].setFlags2 = 8;
    cas[1].clearFlags2 = 8;
    gCASAnimInfo[26].hasEvents = 1;
    cas[26].doneEvent = 0x80000000;
    cas[26].doneCall = 1;
    cas[26].donePost = 1;
    cas[26].events = iCallbackDeathCamGunshot;
    cas[27] = gCASAnimInfo[26];
    cas[28] = gCASAnimInfo[26];
    cas[29] = gCASAnimInfo[26];
    cas[30] = gCASAnimInfo[26];
    cas[31] = gCASAnimInfo[26];
    cas[32] = gCASAnimInfo[26];
    cas[33] = gCASAnimInfo[26];
    cas[18] = gCASAnimInfo[26];
    cas[19] = gCASAnimInfo[26];
    cas[20] = gCASAnimInfo[26];
    cas[21] = gCASAnimInfo[26];
    cas[22] = gCASAnimInfo[26];
    cas[23] = gCASAnimInfo[26];
    cas[24] = gCASAnimInfo[26];
    cas[25] = gCASAnimInfo[26];
    cas[37] = gCASAnimInfo[26];
    cas[25] = gCASAnimInfo[26];
    cas[36] = gCASAnimInfo[26];
    cas[38] = gCASAnimInfo[26];
    cas[39] = gCASAnimInfo[26];
    cas[34] = gCASAnimInfo[26];
    gCASAnimInfo[134].hasEvents = 1;
    cas[134].doneCall = 1;
    cas[134].doneEvent = 0x80000000;
    cas[135] = gCASAnimInfo[134];
    gCASAnimInfo[52].hasEvents = 1;
    cas[52].doneCall = 1;
    cas[52].doneEvent = 0x80000000;
    cas[52].events = iCallbackKIKDR;
    gCASAnimInfo[87].hasEvents = 1;
    cas[87].donePost = 1;
    cas[87].doneEvent = 0x80000000;
    cas[88] = gCASAnimInfo[87];
    gCASAnimInfo[133].hasEvents = 1;
    cas[133].events = iCallbackSurrender;
}
