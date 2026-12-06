#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "weapon.h"
#include "level.h"
#include "system.h"
#include "gobj.h"
#include "particle.h"
#include "sniper.h"
#include "sound.h"
#include "strings.h"

/*
 * subway.ovl holds the level code for SUBWAY (iSubwayInit) and SUBWAY3 (iSubway3Init),
 * plus the subway train dispatcher (TRAINObjDispatch). A train is a chain of cars: the
 * head car (type 0x1E/0x1F) and the cars linked to it via refId (npcState 7).
 */

/* Object types used by this overlay (index into gDispatchFunctions) */
#define SUBWAY_TYPE_NPC 0x01           /* NPC (Kravitch is the level-specific one) */
#define SUBWAY_TYPE_BOSS 0x02          /* NPC: Aramov (SUBWAY3) */
#define SUBWAY_TYPE_COMM_ARRAY 0x05    /* COMPUTER: Rhoemer's comm array (objective 0) */
#define SUBWAY_TYPE_ELEVATOR 0x0B      /* ELEVATOR */
#define SUBWAY_TYPE_POWER_SWITCH 0x1D  /* SWITCH: terminal power */
#define SUBWAY_TYPE_TRAIN 0x1E         /* TRAIN: train head, SUBWAY */
#define SUBWAY_TYPE_TRAIN3 0x1F        /* TRAIN: train head, SUBWAY3 */
#define SUBWAY_TYPE_TARGET_2C 0x2C     /* TGT: the first one's model is moved up 0x20 */
#define SUBWAY_TYPE_CAR 0x38           /* TGT: parked car (ObjectSetupCar) */
#define SUBWAY_TYPE_GLASS 0x4D         /* GLASS: shatters its neighbours when blown up */
#define SUBWAY_TYPE_LOCKED_DOOR 0x54   /* DOOR: terminal security door */
#define SUBWAY_TYPE_VIRUS 0x58         /* INTERACT: the viral device, blows up the level */
#define SUBWAY_TYPE_QUIP_TRIGGER 0x5D  /* SPECIAL: plays an XA line once */
#define SUBWAY_TYPE_OBJ_TRIGGER 0x5F   /* SPECIAL: adds an objective */
#define SUBWAY_TYPE_FOG 0x73           /* SPECIAL: tunnel fog ambient object */
#define SUBWAY_TYPE_POWER_SWITCH2 0x7C /* SWITCH: terminal power, second model */

/* Object messages (SysMsg.id) */
#define MSG_INIT 2
#define MSG_DEACTIVATE 5 /* left the active range */
#define MSG_ACTIVATE 6   /* entered the active range */
#define MSG_UPDATE 10    /* per-frame tick, the object re-posts it to itself */
#define MSG_TRIGGER 18
#define MSG_TOUCH 26     /* the player touched the object */
#define MSG_SAVE 41
#define MSG_RESTORE 42

/* GameObjectRuntime.flags0 */
#define GOBJ_FLAG_RUNNING 0x08 /* trains: running on their path */
#define GOBJ_FLAG_USED 0x20    /* switch thrown / comm array marked */
#define GOBJ_FLAG_ACTIVE 0x40  /* inside the active range (MSG_ACTIVATE) */
#define GOBJ_FLAG_DEAD 0x80
/* SubwayAnim.flags8 */
#define ANIM_FLAG_HIDDEN 0x08
/* GameObjectRuntime.flags1 of a bomb */
#define BOMB_FLAG_DEFUSED 0x80
/* GameObjectRuntime.flags23 */
#define GOBJ_F23_KEEP_ACTIVE 0x01 /* never deactivated by distance */
#define GOBJ_F23_DISABLED 0x02    /* not drawn or updated */
/* GameObjectInfo.flags24 */
#define GOBJ_INFO_ACTIVATED 0x20
/* LevelObjectives.unk1C */
#define OBJECTIVES_QUIET 0x10 /* don't announce added objectives */
/* GameObjectRuntime.npcState */
#define NPC_STATE_NPC 2
#define NPC_STATE_TRAIN_CAR 7

/* Objectives */
#define OBJ_KRAVITCH_COMM_ARRAY 0
#define OBJ_UPPER_BOMB 1
#define OBJ_POWER 2
#define OBJ_TERMINAL_BOMB 3
#define OBJ_ELIMINATE_RHOEMER 4
#define OBJ_ELIMINATE_ARAMOV 0 /* SUBWAY3 */

#define LEVEL_INIT_RESTART 3 /* init mode: restarting the level, no intro movie */

/* XA lines */
#define XA_BOMB_TAGGED 0x5A
#define XA_SUBWAY_FAILED_EOL 0x64
#define XA_SUBWAY_COMM_ARRAY_DONE 0x78 /* also the line of the comm array's quip trigger */
#define XA_SUBWAY_POWER_OFF 0x7D
#define XA_BOMB_DETONATED 0x82
#define XA_TERMINAL_BOMB_TAGGED 0x87
#define XA_SUBWAY_OBJECTIVES_QUIP 0x8B /* line of the quip trigger that keeps new objectives quiet */
#define XA_ARAMOV_INTRO 0x120
#define XA_SUBWAY_DONE 0x172
#define SONG_TRAIN 0x18

/* NPC name text ids (SubwayNPC.nameMsgId) */
#define NAME_MSG_ARAMOV 9
#define NAME_MSG_KRAVITCH 0x5A

#define WEAPON_SHOTGUN 6 /* BERELLI; 7 is the ITHICA37 */
#define WEAPON_M79 0x10
#define WEAPON_GRENADE 0x13
#define WEAPON_GAS_GRENADE 0x14
#define WEAPON_KIND_EXPLOSIVE 1 /* GameWeaponInfo.flags bits 8-10 */
/* GameObjectInfo.flags24 of an NPC: low byte its weapon, plus what it throws */
#define NPC_INFO_GRENADE_MASK 0x3000
#define NPC_INFO_GRENADES 0x1000
#define NPC_INFO_GAS_GRENADES 0x2000

/* DamageGOBJ / DamageKillAllPeople damage types */
#define DAMAGE_TYPE_GENERIC 0xF
#define DAMAGE_TYPE_EXPLOSION 0x11
#define DAMAGE_TYPE_RUN_OVER 0x5F

/* SetUseStringCallback kinds */
#define USE_KIND_COMPUTER 1
#define USE_KIND_SWITCH 4

/* SubwayDisplayObj.idFlags */
#define DISPLAY_OBJ_ID 0x3FF
#define DISPLAY_OBJ_GOBJ 0x2000

#define UPPER_LEVEL_Y 0x4BA    /* bombs at or above this height are the upper level's */
#define FOG_OUTSIDE 1          /* fog object pathStart: leaving the tunnel */
#define TUNNEL_FOG_DIST 0x384

#define TRAIN_MAX 2
#define TRAIN_MAX_CARS 5
#define TRAIN_SPEED_SLOW 0x1388
#define TRAIN_SPEED_FAST 0x1D4C
#define TRAIN_MAX_DY 0x460 /* vertical distance from the player where trains count */

/* Train system state (mTrains) */
typedef struct TrainState {
    u8 count : 2;        /* trains built */
    u8 current : 2;      /* train currently running on the line (SUBWAY3) */
    u8 running : 1;      /* trains enabled */
    u8 switchTrain : 1;  /* SUBWAY3: run fast, and the other train next */
    u8 near : 1;         /* the player is next to a moving train */
    u8 shaking : 1;      /* camera shake running */
    u8 soundPlaying : 1; /* train sound playing */
} TrainState;

/* SUBWAY state (mSubwayFlags) */
typedef struct SubwayFlags {
    u8 kravitchDead : 1;
    u8 commArrayDead : 1;
    u8 powerOff : 1;    /* power switch thrown */
    u8 inTunnel : 1;    /* tunnel fog on */
    u8 agentMarked : 1; /* CBDC agent marker shown */
} SubwayFlags;

/* SUBWAY3 Aramov chase state (mChase) */
typedef struct ChaseFlags {
    s8 side : 2;        /* which side of the platform line Aramov is on */
    u8 waits : 2;       /* checks spent waiting before he pauses */
    u8 paused : 1;      /* he paused already on this stretch */
    u8 pausing : 1;     /* pause timer running (mChaseStopTick) */
    u8 trainBlock : 1;  /* held back by a train in the way */
    u8 done : 1;        /* reached the end of the chase area (or dead) */
} ChaseFlags;

/* EGSDisplay texture animation (EGSTexAnim in egsdisp.c) */
typedef struct SubwayTexAnim {
    /* 0x00 */ EGSListNode *node;
    /* 0x04 */ u8 count;
    /* 0x05 */ u8 delay;
    /* 0x06 */ u16 frame;
    /* 0x08 */ u8 w;
    /* 0x09 */ u8 h;
} SubwayTexAnim;

/* EGSDisplay flashlight (EGSFlashlight in egsdisp.c) */
typedef struct SubwayFlashlight {
    /* 0x00 */ EGSListNode *node;
    /* 0x04 */ s32 headFlag;
    /* 0x08 */ struct SubwayFrame *frame;
    /* 0x0C */ s32 range;
    /* 0x10 */ s32 width;
    /* 0x14 */ s32 shift;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 color;
    /* 0x20 */ GOBJ_MATRIX ws;
} SubwayFlashlight; /* size 0x40 */

/* Camera shake (GameCamShake in gamecam.c) */
typedef struct SubwayCamShake {
    /* 0x00 */ u8 active;
    /* 0x04 */ s32 magnitude;
    /* 0x08 */ s32 rate;
    /* 0x0C */ VECTOR32 axis;
    /* 0x1C */ EGSFrame *frame;
    /* 0x20 */ EGSFrame ownFrame;
} SubwayCamShake; /* size 0x44 */

typedef struct SubwayMove {
    /* 0x000 */ VECTOR32 pos;
    /* 0x010 */ u8 unk10[0x180];
    /* 0x190 */ s32 speed; /* path speed */
} SubwayMove;

typedef struct SubwayNPC {
    /* 0x00 */ u8 unk00[0x20];
    /* 0x20 */ s32 flags;
    /* 0x24 */ u8 unk24[4];
    /* 0x28 */ s16 distance; /* to the player */
    /* 0x2A */ u8 unk2A[8];
    /* 0x32 */ s16 unk32;
    /* 0x34 */ u8 unk34[0x13];
    /* 0x47 */ u8 nameMsgId;
} SubwayNPC;

typedef struct SubwayFrame {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ s16 rot[8]; /* rotation matrix rows (rot[0], rot[3], rot[6]: facing) */
    /* 0x14 */ VECTOR32 pos; /* y grows downwards */
} SubwayFrame;

typedef struct SubwayLevData {
    /* 0x00 */ u8 unk00;
    /* 0x01 */ u8 fogArg;
    /* 0x02 */ s16 fogDist;
} SubwayLevData;

typedef struct SubwayModel {
    /* 0x00 */ u8 unk00[0x14];
    /* 0x14 */ s32 unk14;
    /* 0x18 */ u8 unk18[0x10];
    /* 0x28 */ u32 flags;
} SubwayModel;

typedef struct SubwayAnim {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ u8 flags8; /* ANIM_FLAG_HIDDEN */
    /* 0x09 */ u8 unk09;
    /* 0x0A */ u8 flagsA;
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ SubwayFrame *frame;
    /* 0x10 */ SubwayModel *model;
} SubwayAnim;

/* GameObjectRuntime as used by this overlay */
typedef struct SubwayRuntime {
    /* 0x00 */ u8 flags0;
    /* 0x01 */ u8 flags1; /* train cars: train index */
    /* 0x02 */ s16 id;
    /* 0x04 */ s32 pathSpeed; /* train cars: path speed at start */
    /* 0x08 */ SubwayAnim *anim;
    /* 0x0C */ SubwayMove *move;
    /* 0x10 */ u8 unk10[8];
    /* 0x18 */ GameObjectHealth *healthInfo;
    /* 0x1C */ SubwayNPC *npc;
    /* 0x20 */ u8 unk20;
    /* 0x21 */ u8 unk21;
    /* 0x22 */ u8 npcState;
    /* 0x23 */ u8 flags23;
} SubwayRuntime;

/* flat indexing: mCarStartPos[t][n] gives a different address computation */
#define CARPOS(t, n) (*(mCarStartPos[0] + (t) * TRAIN_MAX_CARS + (n)))
#define RT(id) ((SubwayRuntime *)gameObjectsInfo[id].runtime)

typedef struct SubwayDisplayObj {
    /* 0x00 */ u8 unk00[0xC];
    /* 0x0C */ EGSFrame *frame;
    /* 0x10 */ u8 unk10[4];
    /* 0x14 */ u16 idFlags; /* low 10 bits object id, 0x2000 game object */
} SubwayDisplayObj;

typedef struct SubwayDisplay {
    /* 0x00 */ u8 unk00[0x8C];
    /* 0x8C */ EGSListNode *objects;
} SubwayDisplay;

/* Mission briefing shown while the level loads (init.ovl reads it through gBriefings). */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **objectives;
} Briefing;


static char *mSubwayBriefingText[2] = {
    "AGENCY DIRECTIVE:\n\nOur FBI informant has pinpointed the terrorist viral attack in the DC "
    "subway system.  Our contacts within US Defense and Interpol confirm the identities of the "
    "terrorists.  We will drop you in after CBDC (US Army Chemical and Biological Defense Command) "
    "operations begin.\n",
    "Your targets are Rhoemer, Kravitch, Aramov and Girdeux.  SATCOM has intercepted coded "
    "microwave traffic.  Rhoemer must have an uplink station in the area.  Assist CBDC if needed.  "
    "Avoid collateral casualties if possible.  Check your objectives onsite for more information.",
};
Briefing subwayBriefings = {
    {"Washington DC", "Georgia Street Subway", "08:23 22:45\n"}, 2, mSubwayBriefingText,
};
static char *mSubway3BriefingText[2] = {
    "INCOMING FROM LIAN:\n\nGabe, Rhoemer's long gone.  D.C.P.D. reports he's taken out a dozen "
    "officers fifteen blocks east of you and fled the scene.  The entire Garfield Street attack was "
    "just a diversionary tactic.  Washington Park is the key to his plans.\n",
    "You still have a chance to eliminate Aramov.  Don't let her get away.  But remember you can't "
    "use grenades in that tunnel.  Any explosion could damage the tracks and cause a derailment.  "
    "Enough innocent people have already died tonight.  ",
};
Briefing subway3Briefings = {
    {"Washington DC", "Georgia Street Subway", "08:24 00:30\n"}, 2, mSubway3BriefingText,
};
static char *mSubwayPrimaryObjectives[5] = {
    "Eliminate Kravitch and destroy comm. array",
    "Protect CBDC bomb squad",
    "Turn off power to terminal security doors",
    "Tag bomb in terminal",
    ".", /* replaced by gEliminateRhoemerMsg at init */
};
static char *mSubwaySecondaryObjectives[2] = {
    "Do not eliminate any CBDC agent",
    "Avoid damaging viral delivery systems or explosive bombs",
};
static char *mSubway3PrimaryObjectives[1] = {"Eliminate Aramov"};
static char *mSubway3SecondaryObjectives[1] = {"Do not use grenades or train lines may be damaged"};
static char *mKravitchName = "Kravitch";
/* texture animations: VRAM destination and source frames (x, y) */
static s16 mTexAnim0Dest[2] = {0x280, 0x00};
static s16 mTexAnim0Frames[8] = {0x290, 0x00, 0x2A0, 0x00, 0x2B0, 0x00, 0x280, 0x20};
static s16 mTexAnim1Dest[2] = {0x280, 0x60};
static s16 mTexAnim1Frames[8] = {0x2A0, 0x20, 0x290, 0x60, 0x280, 0x40, 0x290, 0x40};
static LevelObjectives mSubwayObjectives = {5, mSubwayPrimaryObjectives, 2, mSubwaySecondaryObjectives};
static LevelObjectives mSubway3Objectives = {1, mSubway3PrimaryObjectives, 1, mSubway3SecondaryObjectives};
static VECTOR32 mChaseBox[2] = { /* SUBWAY3: Aramov is through once he is in here */
    {-0x4E76, 0x75, -0x461F}, {-0x4D8D, 0x75, -0x455C},
};
static VECTOR32 mPlatformLine[5] = { /* SUBWAY3 platform line points */
    {-0x2C40, 0x70, -0x1183}, {-0x2D55, 0x70, -0x1385}, {-0x2B63, 0x70, -0x14B4},
    {-0x2D9D, 0x70, -0x12EB}, {-0x2FCA, 0x70, -0x1240},
};
static VECTOR32 mTrainShakeAxis = {0, 2, 0, 0};
static s32 mAramovTaunts[3] = {0x121, 0x127, 0x12A}; /* XA lines */

static SubwayTexAnim *mTexAnim0;
static SubwayTexAnim *mTexAnim1;
static u8 mTexAnim0On;
static u8 mTexAnim1On;
static SubwayFlashlight mHeadlight; /* train headlight */
static VECTOR32 mPlatformNormal;    /* SUBWAY3 platform line normal */
static SubwayCamShake mTrainShake;
static VECTOR32 mCarStartPos[TRAIN_MAX][TRAIN_MAX_CARS];
static SubwayFrame *mHeadlightFrame;
static SubwayRuntime *mAramov;
static s32 mTauntsLeft;
static u32 mChaseStopTick; /* tick Aramov's pause ends */
static s32 mTrainNearDist;
static s32 mTrainFarDist;
static u16 mCarIds[TRAIN_MAX][TRAIN_MAX_CARS];
static u16 mHeadIds[TRAIN_MAX];
static u8 mCarCounts[TRAIN_MAX];
static VECTOR32 mCommArrayPos;
static SubwayRuntime *mCommArray;
static SubwayFlags mSubwayFlags;
static ChaseFlags mChase;
static TrainState mTrains;

/* main.exe */
/* gExeTick is used unsigned here (system.h declares it s32) */
#define gExeTickU ((u32)gExeTick)
extern u8 gEliminateRhoemerMsg[];
extern SubwayLevData *gLevData;
extern u8 gObjPathScaleVector[];

void EGSDisplayStartTextureAnimation(SubwayTexAnim *anim);
void EGSDisplayStopTextureAnimation(SubwayTexAnim *anim);
SubwayTexAnim *EGSDisplayInitTextureAnimation(void *dest, void *frames, s32 count, s32 delay, s32 frame);
void EGSDisplayFlashlightInit(SubwayFlashlight *light);
void EGSDisplayFlashlightParams(SubwayFlashlight *light, s32 range, s32 width, s32 shift);
void EGSDisplayFlashlightFrame(SubwayFlashlight *light, SubwayFrame *frame, s32 headFlag);
void EGSDisplayFlashlightOn(SubwayFlashlight *light);
void EGSDisplayFlashlightOff(SubwayFlashlight *light);
void EGSDisplaySetTerrainFog(s32 dist, s32 arg1);
void EGSFrameSetPosition(SubwayFrame *frame, s32 arg1, VECTOR32 *pos);
s32 GameSysFuzzyMathXZDistance(VECTOR32 *a, VECTOR32 *b);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR32 *a, VECTOR32 *b, s32 *dist);
void EGSGeometry_GetFuzzyXZDistancePoint2Point(VECTOR32 *a, VECTOR32 *b, s32 *dist);
void EGSGeometry_IsIntersectXZPoint2UnrotBox(VECTOR32 *pt, VECTOR32 *box, s32 arg2, u8 *out);
void GameCameraShakeStart(SubwayCamShake *shake, s32 magnitude, s32 rate, VECTOR32 *axis, EGSFrame *frame, VECTOR32 *pos);
void GameCameraShakeStop(SubwayCamShake *shake);
void GameCameraSetScrimOnFlag(s32 on);
void GameCameraSetScrimScrollRate(s32 rate);
void CameraGetDisplay(void *camera, SubwayDisplay **display);
u16 TextAddMarker(u16 id, void *msg, s32 ticks, s32 arg3);
void DamageGOBJ(s32 arg0, s16 by, s16 id, s16 amount, s32 kind);
void DamageKillAllPeople(s32 by, s32 kind);
void SysExeTickQueueTimer(void (*cb)(), s32 ticks, s32 arg);
void GameCamCheckScriptCamDoneCallback(s32 arg);
void LevelSetObjectiveInstructionsCallback(void *(*cb)(void));
void NPCCopDeactivateWashingtonCallback();
void ObjectSetSpecialAmbientCallback(void (*cb)());
void ObjectUpdateAmbientObjectSetting(s32 id, s32 type);
void ObjectDoQuip(s16 id, s32 type);
void NPCSetChaseStopFlag(s16 id, s32 stop);
void NPCSetAwarenessLevel(SubwayRuntime *rt, s32 a, s32 b, s32 c);
void SysSoundSetChaseExciteLevel(s32 level);
void GTEMath_VectorNormal(VECTOR32 *in, VECTOR32 *out);
s32 LevelDoEOL(u8 force);
int rand(void);
void CobjAddBulletCollisionBoxGobj(SubwayRuntime *rt, s32 a, s32 b, s32 c);
void CobjAddCollisionBoxGobj(SubwayRuntime *rt, s32 a, s32 b, s32 c, s32 d);
void CobjRemoveBulletCollisionBoxGobj(SubwayRuntime *rt);
void CobjRemoveCollisionBoxGobj(SubwayRuntime *rt);
void PathHandleEx(SubwayRuntime *rt, void *scale, s32 a, s32 b, s32 c, s32 d, u8 *done);
void PathSetupEX(SubwayRuntime *rt, s32 arg1);
void LevelCreateGOBJ(s16 id, s32 hmd); /* init.ovl */
void ObjectSetupCar(s16 id);           /* init.ovl */

static void SubwayStartTexAnims(void);
static void SubwayStopTexAnims(void);
static void TrainSystemInit(s32 near, s32 far, s32 range, s32 width, s32 shift);
static void TrainBuild(SubwayRuntime *rt);
static void TrainRestart(s32 train);
static void TrainsEnable(void);
static void TrainsDisable(void);
static SubwayRuntime *TrainNearestCar(s32 train, SubwayRuntime *obj);
static s32 TrainAtPlayerLevel(void);
static s16 SubwayBombObjective(s32 id);
static void SubwayDamagedCallback(s16 id, s16 by);
static void SubwayShatterNearbyGlass(SubwayRuntime *rt, s16 by);
static void SubwayDestroyedCallback(s16 id, s16 by, s32 arg2, s32 arg3);
static s32 SubwayEOLCallback(void);
static void *SubwayObjectiveInstructionsCallback(void);
static void SubwayBombCallback(s16 id);
static s32 SubwaySwitchCallback(s16 id);
static void SubwayCommArrayPoll(SubwayRuntime *rt);
static s32 SubwayQuipObjectCallback(s16 id);
static void SubwaySpecialObjectCallback(s16 id);
static void SubwaySpecialAmbientCallback(s16 id, s32 type);
static void *SubwayLockedStringCallback(s16 id, s16 type);
static void SubwayCommArrayCheckFacing(SubwayRuntime *rt, VECTOR32 *pos);
static void *SubwayUseStringCallback(s16 id, s16 kind);
static void TrainRealign(s32 train);
static void TrainSetSpeed(s32 train, u8 fast);
static void TrainLaunch(s32 train, u8 notify);
static void TrainPark(s32 train);
static u8 TrainIsInactive(s32 train);
static u8 TrainBlocksAramov(s32 train, VECTOR32 *pt);
static void ChaseResetWait(void);
static void ChaseWait(void);
static void Subway3DestroyedCallback(s16 id, s16 by);
static void Subway3WeaponFiredCallback(s16 by, s16 weapon);
static void Subway3AramovIntroXA(void);
static void Subway3MovieDoneCallback(void);
/* Start both texture animations. */
static void SubwayStartTexAnims(void) {
    if (!mTexAnim0On) {
        EGSDisplayStartTextureAnimation(mTexAnim0);
        mTexAnim0On = 1;
    }
    if (!mTexAnim1On) {
        EGSDisplayStartTextureAnimation(mTexAnim1);
        mTexAnim1On = 1;
    }
}

/* Stop both texture animations. */
static void SubwayStopTexAnims(void) {
    if (mTexAnim0On) {
        EGSDisplayStopTextureAnimation(mTexAnim0);
        mTexAnim0On = 0;
    }
    if (mTexAnim1On) {
        EGSDisplayStopTextureAnimation(mTexAnim1);
        mTexAnim1On = 0;
    }
}

/* Reset the train system and its headlight. */
static void TrainSystemInit(s32 near, s32 far, s32 range, s32 width, s32 shift) {
    EGSDisplayFlashlightInit(&mHeadlight);
    EGSDisplayFlashlightParams(&mHeadlight, range, width, shift);
    mHeadlight.unk18 = 0x28;
    mTrainNearDist = near;
    mTrainFarDist = far;
    mTrains.count = 0;
    mTrains.running = 0;
}

/* Build a train from its head car, following the cars linked to it. */
static void TrainBuild(SubwayRuntime *rt) {
    SubwayRuntime *other;
    GameObjectInfo *info;
    int n;
    int i;
    s16 ref;
    u8 found;
    n = 0;
    mTrains.current = 0;
    mHeadIds[mTrains.count] = rt->id;
    rt->flags1 = mTrains.count;
    do {
        mCarIds[mTrains.count][n] = rt->id;
        CARPOS(mTrains.count, n).vx = rt->anim->frame->pos.vx;
        found = 0;
        CARPOS(mTrains.count, n).vy = rt->anim->frame->pos.vy;
        CARPOS(mTrains.count, n).vz = rt->anim->frame->pos.vz;
        CARPOS(mTrains.count, n).vy = -CARPOS(mTrains.count, n).vy;
        info = gameObjectsInfo;
        for (i = 0; i < gLevelGameObjCount; i++, info++) {
            other = (SubwayRuntime *)info->runtime;
            if (other != NULL && other->npcState == NPC_STATE_TRAIN_CAR) {
                ref = gameObjectsInfo[other->id].refId;
                if (ref != -1 && RT(ref) == rt) {
                    rt = other;
                    found = 1;
                    rt->flags1 = mTrains.count;
                    break;
                }
            }
        }
        n++;
    } while (found);
    mCarCounts[mTrains.count] = n;
    mTrains.count++;
}

/* Put a train's cars back at their start positions. */
static void TrainRestart(s32 train) {
    SubwayRuntime *rt;
    int i;
    u16 id;

    for (i = 0; i < mCarCounts[train]; i++) {
        id = mCarIds[train][i];
        rt = RT(id);
        rt->flags0 |= GOBJ_FLAG_RUNNING;
        EGSFrameSetPosition(rt->anim->frame, 0, &mCarStartPos[train][i]);
        SysPostMessage(MSG_UPDATE, 4, id, id, 0, 0, 0, 0);
    }
}

/* Entering the tunnel: run every train from its start. */
static void TrainsEnable(void) {
    int i;

    if (!mTrains.running) {
        mTrains.near = 0;
        mTrains.shaking = 0;
        mTrains.soundPlaying = 0;
        mTrains.running = 1;
        for (i = 0; i < mTrains.count; i++) {
            TrainRestart(i);
        }
    }
}

/* Leaving the tunnel: stop the trains. */
static void TrainsDisable(void) {
    if (mTrains.running) {
        if (mTrains.near) {
            mTrains.near = 0;
        }
        if (mTrains.shaking) {
            mTrains.shaking = 0;
            GameCameraShakeStop(&mTrainShake);
        }
        mTrains.running = 0;
    }
}

/* Closest active car of a train to an object. */
static SubwayRuntime *TrainNearestCar(s32 train, SubwayRuntime *obj) {
    VECTOR32 pos;
    VECTOR32 carPos;
    SubwayRuntime *car;
    SubwayRuntime *best;
    s32 bestDist;
    s32 dist;
    int i;
    u8 count;

    bestDist = 0x7FFFFFFF;
    best = NULL;
    count = mCarCounts[train];
    pos = obj->move->pos;
    for (i = 0; i < count; i++) {
        car = RT(mCarIds[train][i]);
        if (car->flags0 & GOBJ_FLAG_ACTIVE) {
            carPos.vx = car->anim->frame->pos.vx;
            carPos.vy = car->anim->frame->pos.vy;
            carPos.vz = car->anim->frame->pos.vz;
            carPos.vy = -carPos.vy;
            dist = GameSysFuzzyMathXZDistance(&pos, &carPos);
            if (dist < bestDist) {
                bestDist = dist;
                best = car;
            }
        }
    }
    return best;
}

/* Train whose head car is level with the player. */
static s32 TrainAtPlayerLevel(void) {
    VECTOR32 pos;
    VECTOR32 heads[TRAIN_MAX];
    SubwayRuntime *head;
    SubwayRuntime *best;
    s32 bestDist;
    s32 dist;
    int i;

    bestDist = 0x7FFFFFFF;
    i = 0;
    best = NULL;
    pos = ((SubwayRuntime *)gObjPlayer)->move->pos;
    for (; i < mTrains.count; i++) {
        head = RT(mHeadIds[i]);
        (heads + i)->vx = head->anim->frame->pos.vx;
        (heads + i)->vy = head->anim->frame->pos.vy;
        (heads + i)->vz = head->anim->frame->pos.vz;
        (heads + i)->vy = -(heads + i)->vy;
        dist = pos.vy - heads[i].vy;
        if (dist < 0) {
            dist = -dist;
        }
        if (dist < bestDist) {
            bestDist = dist;
            best = head;
        }
    }
    return best->flags1;
}

/* Objective of a bomb: OBJ_UPPER_BOMB on the upper level, OBJ_TERMINAL_BOMB below. */
static s16 SubwayBombObjective(s32 id) {
    VECTOR32 pos;
    s32 ret;

    if (id == -1) {
        return 0;
    }
    pos.vx = RT(id)->anim->frame->pos.vx;
    pos.vy = RT(id)->anim->frame->pos.vy;
    pos.vz = RT(id)->anim->frame->pos.vz;
    ret = OBJ_TERMINAL_BOMB;
    pos.vy = -pos.vy;
    if (pos.vy >= UPPER_LEVEL_Y) {
        ret = OBJ_UPPER_BOMB;
    }
    return ret;
}

static void SubwayDamagedCallback(s16 id, s16 by) {
    if (by == gPlayerOffset) {
        if (!mSubwayFlags.agentMarked && gSysInfo.level == 0 && GOBJ_TYPE(id) == GOBJ_TYPE_COP) {
            mSubwayFlags.agentMarked = 1;
            TextAddMarker(id, gCBCDAgentMsg, 0x28, 0);
        }
        NPCCopDamagedCallback(id, by);
        ObjectBombDamagedCallback(id, by);
    }
}

/* A pane blown up by an explosive or a shotgun shatters the intact panes right next to it. */
static void SubwayShatterNearbyGlass(SubwayRuntime *rt, s16 by) {
    VECTOR32 pos;
    VECTOR32 other;
    SubwayDisplay *display;
    s32 dist;
    EGSListNode *node;
    SubwayDisplayObj *obj;
    EGSFrame *frame;
    SubwayRuntime *pane;
    s32 id;
    u16 flags;

    if (!(rt->flags0 & GOBJ_FLAG_DEAD)) {
        pos.vx = rt->anim->frame->pos.vx;
        pos.vy = rt->anim->frame->pos.vy;
        pos.vz = rt->anim->frame->pos.vz;
        pos.vy = -pos.vy;
        CameraGetDisplay(gCamera, &display);
        for (node = display->objects; node != NULL; node = node->next) {
            obj = node->data;
            flags = obj->idFlags;
            frame = obj->frame;
            if ((flags & DISPLAY_OBJ_GOBJ) && rt->id != (id = flags & DISPLAY_OBJ_ID) && id != GOBJ_ID_666 &&
                gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == SUBWAY_TYPE_GLASS) {
                pane = RT(id);
                if (pane->healthInfo->health > 0) {
                    other.vx = frame->pos.vx;
                    other.vy = frame->pos.vy;
                    other.vz = frame->pos.vz;
                    other.vy = -other.vy;
                    EGSGeometry_GetFuzzyDistancePoint2Point(&other, &pos, &dist);
                    if (dist < 0x20 && !(pane->flags0 & GOBJ_FLAG_DEAD)) {
                        pane->flags0 |= GOBJ_FLAG_DEAD;
                        DamageGOBJ(-1, by, id, pane->healthInfo->health, DAMAGE_TYPE_GENERIC);
                        pane->flags23 |= GOBJ_F23_DISABLED;
                    }
                }
            }
        }
    }
}

/* GameObjectInfo.flags24 read as a word */
#define INFO_FLAGS(info) (*(u32 *)&(info)->flags24)

static void SubwayDestroyedCallback(s16 id, s16 by, s32 arg2, s32 arg3) {
    VECTOR32 pos;
    SubwayRuntime *rt;
    SubwayRuntime *attacker;
    s32 type;
    s16 ref;
    u16 weapon;
    s32 bits;

    rt = RT(id);
    {
        s16 t = GOBJ_TYPE(id);
        type = t;
    }
    if (type == SUBWAY_TYPE_NPC) {
        if (id == gLevelSpecificNpcID && !gDeviceDetonated) {
            mSubwayFlags.kravitchDead = 1;
            if (mSubwayFlags.commArrayDead) {
                SysPlayXA(XA_SUBWAY_COMM_ARRAY_DONE, 0, 1);
                LevelObjectiveComplete(OBJ_KRAVITCH_COMM_ARRAY);
            }
        }
    } else if (type == GOBJ_TYPE_COP) {
        if (!gDeviceDetonated) {
            ref = gameObjectsInfo[id].refId;
            NPCCopKilledWashington(id, by, ref, 0, SubwayBombObjective(ref));
        }
    } else if (type == SUBWAY_TYPE_GLASS) {
        if (by != -1) {
            if (by != gPlayerOffset) {
                attacker = RT(by);
                if (rt->npcState == NPC_STATE_NPC) {
                    type = attacker->id;
                    weapon = *(u8 *)&gameObjectsInfo[type].flags24;
                    if (*(u8 *)&gameObjectsInfo[type].flags24 == 0) {
                        bits = INFO_FLAGS(&gameObjectsInfo[type]) & NPC_INFO_GRENADE_MASK;
                        if (bits != NPC_INFO_GRENADES) {
                            weapon = bits == NPC_INFO_GAS_GRENADES ? WEAPON_GAS_GRENADE : 0;
                        } else {
                            weapon = WEAPON_GRENADE;
                        }
                    }
                } else {
                    weapon = 0;
                }
            } else {
                weapon = gCurrentWeapon;
            }
            if (((gWeaponInfo[(s16)weapon].flags >> 8) & 7) == WEAPON_KIND_EXPLOSIVE || (u16)(weapon - WEAPON_SHOTGUN) < 2) {
                SubwayShatterNearbyGlass(rt, by);
            }
        }
    } else if (type == GOBJ_TYPE_BOMB) {
        if (!(rt->flags1 & BOMB_FLAG_DEFUSED)) {
            ObjectBombDeath(1, XA_BOMB_DETONATED, 0, arg3);
        }
    } else if (type == SUBWAY_TYPE_VIRUS) {
        gMissionFailed = 1;
        gDeviceDetonated = 1;
        ObjectBigExplosionFX(id, &pos, 0x1000, 5, 10);
        ParticleFireWaveDeath();
        DamageKillAllPeople(gPlayerOffset, DAMAGE_TYPE_EXPLOSION);
    } else if (type == SUBWAY_TYPE_COMM_ARRAY) {
        mSubwayFlags.commArrayDead = 1;
        if (mSubwayFlags.kravitchDead) {
            SysPlayXA(XA_SUBWAY_COMM_ARRAY_DONE, 0, 1);
            LevelObjectiveComplete(OBJ_KRAVITCH_COMM_ARRAY);
        }
    }
}

static s32 SubwayEOLCallback(void) {
    u32 done;

    if (!gMissionFailed && gObjectives != NULL) {
        done = gObjectives->completed;
        if (done & (1 << OBJ_UPPER_BOMB)) {
            if (done & (1 << OBJ_KRAVITCH_COMM_ARRAY)) {
                if (done & (1 << OBJ_TERMINAL_BOMB)) {
                    SysPlayXA(XA_SUBWAY_DONE, 0, 1);
                    return 1;
                }
            }
        }
    }
    if (gMissionFailed) {
        StringMissionFailedMsg();
    } else {
        SysPlayXA(XA_SUBWAY_FAILED_EOL, 0, 1);
        LevelObjectivesIncomplete(gObjectivesIncompleteMsg);
    }
    return 0;
}

static void *SubwayObjectiveInstructionsCallback(void) {
    LevelSetObjectiveInstructionsCallback(NULL);
    return gObjectiveInstructionsMsg;
}

static void SubwayBombCallback(s16 id) {
    s16 objective;

    objective = SubwayBombObjective(id);
    SysPlayXA(objective == OBJ_UPPER_BOMB ? XA_BOMB_TAGGED : XA_TERMINAL_BOMB_TAGGED, 0, 1);
    LevelObjectiveComplete(objective);
}

static s32 SubwaySwitchCallback(s16 id) {
    s32 ref;

    ref = gameObjectsInfo[id].refId;
    if (GOBJ_TYPE(ref) != SUBWAY_TYPE_ELEVATOR) {
        SysPlayXA(XA_SUBWAY_POWER_OFF, 0, 1);
        mSubwayFlags.powerOff = 1;
        LevelObjectiveComplete(OBJ_POWER);
        return 1;
    }
    return 3;
}

/* Polls whether the player walks past the comm array. */
static void SubwayCommArrayPoll(SubwayRuntime *rt) {
    VECTOR32 pos;
    s32 dist;

    if (!(rt->flags0 & GOBJ_FLAG_USED) && rt->healthInfo->health > 0) {
        if (rt->flags0 & GOBJ_FLAG_ACTIVE) {
            pos = ((SubwayRuntime *)gObjPlayer)->move->pos;
            EGSGeometry_GetFuzzyXZDistancePoint2Point(&pos, &mCommArrayPos, &dist);
            if (dist < 0xA0) {
                SubwayCommArrayCheckFacing(rt, &pos);
            }
        }
        if (!(rt->flags0 & GOBJ_FLAG_USED)) {
            SysExeTickQueueTimer(SubwayCommArrayPoll, 5, (s32)rt);
        }
    }
}

static s32 SubwayQuipObjectCallback(s16 id) {
    GameObjectInfo *info;
    s32 ret;
    s32 n;

    info = (GameObjectInfo *)(id * sizeof(GameObjectInfo) + (u32)gameObjectsInfo);
    ret = 1;
    if (info->refId == -1) {
        n = info->pathStart;
        if (n >= 100) {
            n -= 100;
        }
        do {
        } while (0);
        if (XA_SUBWAY_COMM_ARRAY_DONE - xaLevelStartIndex[gSysInfo.level] == n) {
            SysExeTickQueueTimer(SubwayCommArrayPoll, 5, (s32)mCommArray);
            ret = 1;
        } else if (XA_SUBWAY_OBJECTIVES_QUIP - xaLevelStartIndex[gSysInfo.level] == n && gObjectives != NULL) {
            gObjectives->unk1C |= OBJECTIVES_QUIET;
        }
    }
    return ret;
}

static void SubwaySpecialObjectCallback(s16 id) {
    s32 ref;
    int type;
    int objective;

    ref = gameObjectsInfo[id].refId;
    if (ref != -1) {
        type = GOBJ_TYPE(ref);
        if (type == GOBJ_TYPE_BOMB) {
            objective = SubwayBombObjective(ref);
            if (gObjectives != NULL && (gObjectives->unk18 & (1 << objective))) {
                return;
            }
        } else if (mSubwayFlags.powerOff) {
            if (type == SUBWAY_TYPE_LOCKED_DOOR) {
                return;
            }
            goto quip;
        } else {
            mSubwayFlags.powerOff = 1;
            objective = OBJ_POWER;
        }
        LevelObjectiveAdd(objective, id);
        return;
    quip:
        ObjectDoQuip(id, type);
    }
}

/* Tunnel fog ambient object: in or out of the tunnel. */
static void SubwaySpecialAmbientCallback(s16 id, s32 type) {
    if (gameObjectsInfo[id].pathStart == FOG_OUTSIDE) {
        mSubwayFlags.inTunnel = 0;
        EGSDisplaySetTerrainFog(gLevData->fogDist, gLevData->fogArg);
        GameCameraSetScrimOnFlag(1);
        GameCameraSetScrimScrollRate(0);
        SubwayStartTexAnims();
        TrainsDisable();
    } else {
        mSubwayFlags.inTunnel = 1;
        EGSDisplaySetTerrainFog(TUNNEL_FOG_DIST, gLevData->fogArg);
        GameCameraSetScrimOnFlag(0);
        GameCameraSetScrimScrollRate(1);
        SubwayStopTexAnims();
        TrainsEnable();
    }
}

static void *SubwayLockedStringCallback(s16 id, s16 type) {
    void *msg;

    msg = NULL;
    if (type == SUBWAY_TYPE_LOCKED_DOOR) {
        msg = gLockedMsg;
    }
    return msg;
}

/* Mark the comm array once the player faces it. */
static void SubwayCommArrayCheckFacing(SubwayRuntime *rt, VECTOR32 *pos) {
    VECTOR32 dir;
    s32 dot;

    if (!(rt->flags0 & GOBJ_FLAG_USED)) {
        dir.vx = ((SubwayRuntime *)gObjPlayer)->anim->frame->rot[0];
        dir.vy = ((SubwayRuntime *)gObjPlayer)->anim->frame->rot[3];
        dir.vz = ((SubwayRuntime *)gObjPlayer)->anim->frame->rot[6];
        dir.vy = -dir.vy;
        dot = (mCommArrayPos.vx - pos->vx) * dir.vx + (mCommArrayPos.vz - pos->vz) * dir.vz;
        if (dot >= 0) {
            rt->flags0 |= GOBJ_FLAG_USED;
            TextAddMarker(rt->id, gCommArrayMsg, 60, 0);
        }
    }
}


static void *SubwayUseStringCallback(s16 id, s16 kind) {
    VECTOR32 pos;
    s32 ref;

    if (kind == USE_KIND_SWITCH) {
        ref = gameObjectsInfo[id].refId;
        if (GOBJ_TYPE(ref) == SUBWAY_TYPE_ELEVATOR) {
            return gElevatorCallSwitchMsg;
        }
        return gPowerSwitchMsg;
    }
    if (kind == USE_KIND_COMPUTER) {
        pos = ((SubwayRuntime *)gObjPlayer)->move->pos;
        SubwayCommArrayCheckFacing(mCommArray, &pos);
        return (void *)mEmptyString;
    }
    return NULL;
}

/* SUBWAY level init. The kravitchDead `|= 1` (bitfield RMW that combine folds back to lbu/ori/sb)
 * makes the object loop 4 RTL insns longer, so loop.c (threshold 29 * savings 3 * life 3 < 262)
 * keeps the three `== 1` constants in the loop like the original. `info = &gameObjectsInfo[..]`
 * gives the base+offset addu order of the flags24 reads. */
void iSubwayInit(void) {
    SubwayRuntime *rt;
    GameObjectInfo *info;
    int i;
    int type;
    s32 count;
    int fogOut;
    int fogIn;
    int fog;
    int bumped;
    s32 ref;
    u32 flags;

    bumped = 0;
    mTexAnim0 = EGSDisplayInitTextureAnimation(mTexAnim0Dest, mTexAnim0Frames, 4, 2, 0);
    mTexAnim0->h = 0x20;
    mTexAnim0On = 1;
    mTexAnim1 = EGSDisplayInitTextureAnimation(mTexAnim1Dest, mTexAnim1Frames, 4, 2, 0);
    mTexAnim1->h = 0x20;
    fogIn = -1;
    mTexAnim1On = 1;
    mCommArray = NULL;
    mSubwayFlags.kravitchDead = 0;
    mSubwayFlags.commArrayDead = 0;
    mSubwayFlags.powerOff = 0;
    mSubwayFlags.agentMarked = 0;
    npcSetLevelAlert();
    fogOut = -1;
    InterfaceViralRadarInit();
    TrainSystemInit(0x1680, 0x1680, 0x78, 0xD, 6);
    SaveObjectivesNTimersReinit(&mSubwayObjectives, 0);
    i = 0;
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_KRAVITCH_COMM_ARRAY, -1);
        LevelObjectiveAdd(OBJ_ELIMINATE_RHOEMER, -1);
        if (gObjectives != NULL) {
            s32 j;
            count = gObjectives->count;
            for (j = i; j < count; j++) {
                if (gObjectives != NULL) {
                    gObjectives->unk24 |= 1 << j;
                }
            }
            if (gObjectives != NULL) {
                gObjectives->unk1C &= ~OBJECTIVES_QUIET;
            }
        }
        SysExeTickQueueTimer(GameCamCheckScriptCamDoneCallback, 0x14, (s32)LevelAddingObjectiveInstruction);
    }
    mSubwayObjectives.primaryTexts[OBJ_ELIMINATE_RHOEMER] = (char *)gEliminateRhoemerMsg;
    SysStopSong(0, SONG_TRAIN);
    DamageSetDamagedCallback(SubwayDamagedCallback);
    DamageSetDestroyedCallback((void (*)(s16, s16))SubwayDestroyedCallback);
    LevelSetEOLCallback(SubwayEOLCallback);
    /* (the flags copy keeps cc1 from merging the two bit tests) */
    LevelSetObjectiveInstructionsCallback(
        gObjectives == NULL || (!((flags = gObjectives->unk18) & 2) && !(gObjectives->unk18 & 8)) ? SubwayObjectiveInstructionsCallback
                                                                                                    : NULL);
    NPCSetCopDeactivateCallback(NPCCopDeactivateWashingtonCallback);
    UseSetBombCallback(SubwayBombCallback);
    UseSetSwitchCallback(SubwaySwitchCallback);
    ObjectSetQuipObjectCallback(SubwayQuipObjectCallback);
    ObjectSetSpecialObjectCallback(SubwaySpecialObjectCallback);
    ObjectSetSpecialAmbientCallback(SubwaySpecialAmbientCallback);
    SetLockedStringCallback(SubwayLockedStringCallback);
    SetUseStringCallback(SubwayUseStringCallback);

    for (i = 0; i < gLevelGameObjCount; i++) {
        rt = RT(i);
        type = GOBJ_TYPE(i);
        if (type == SUBWAY_TYPE_NPC) {
            if (rt->id == gLevelSpecificNpcID && rt->healthInfo->health <= 0) {
                mSubwayFlags.kravitchDead |= 1;
            }
        } else if (type == SUBWAY_TYPE_CAR) {
            ObjectSetupCar(i);
        } else if (type == SUBWAY_TYPE_TARGET_2C && !bumped) {
            bumped = 1;
            rt->anim->model->unk14 += 0x20;
        } else if (rt->npcState == NPC_STATE_TRAIN_CAR && gameObjectsInfo[i].refId == -1) {
            TrainBuild(rt);
        } else if (type == SUBWAY_TYPE_POWER_SWITCH || type == SUBWAY_TYPE_POWER_SWITCH2) {
            if (rt->flags0 & GOBJ_FLAG_USED) {
                mSubwayFlags.powerOff = 1;
            }
        } else if (type == SUBWAY_TYPE_QUIP_TRIGGER) {
            if (XA_SUBWAY_COMM_ARRAY_DONE - xaLevelStartIndex[gSysInfo.level] == i && ((info = &gameObjectsInfo[(s16)i])->flags24 & GOBJ_INFO_ACTIVATED) &&
                (gObjectives == NULL || !(gObjectives->completed & 1))) {
                SysExeTickQueueTimer(SubwayCommArrayPoll, 5, (s32)mCommArray);
            }
        } else if (type == SUBWAY_TYPE_OBJ_TRIGGER) {
            ref = gameObjectsInfo[i].refId;
            if (ref != -1 && GOBJ_TYPE(ref) != GOBJ_TYPE_BOMB && ((info = &gameObjectsInfo[(s16)i])->flags24 & GOBJ_INFO_ACTIVATED)) {
                mSubwayFlags.powerOff = 1;
            }
        } else if (type == SUBWAY_TYPE_VIRUS) {
            rt->anim->flags8 &= ~ANIM_FLAG_HIDDEN;
            rt->flags0 |= GOBJ_FLAG_USED;
        } else if (type == SUBWAY_TYPE_COMM_ARRAY) {
            mCommArray = rt;
            rt->flags0 |= GOBJ_FLAG_RUNNING;
            mCommArrayPos.vx = mCommArray->anim->frame->pos.vx;
            mCommArrayPos.vy = mCommArray->anim->frame->pos.vy;
            mCommArrayPos.vz = mCommArray->anim->frame->pos.vz;
            mCommArrayPos.vy = -mCommArrayPos.vy;
            if (mCommArray->healthInfo->health <= 0) {
                mSubwayFlags.commArrayDead = 1;
            }
        } else if (type == GOBJ_TYPE_BOMB) {
            if (SubwayBombObjective(i) == 1 && ObjectMatchToRefID(i, GOBJ_TYPE_COP)->healthInfo->health <= 0) {
                gLevelInnocentsKilled++;
            }
        } else if (type == SUBWAY_TYPE_FOG) {
            if (gameObjectsInfo[i].pathStart == FOG_OUTSIDE) {
                fogIn = i;
            } else {
                fogOut = i;
            }
        }
    }
    rt = RT(mCarIds[0][0]);
    if (rt != NULL && (rt->flags0 & GOBJ_FLAG_RUNNING)) {
        TrainsEnable();
    }
    if (fogIn != -1 && fogOut != -1) {
        if (!((info = &gameObjectsInfo[(s16)fogOut])->flags24 & GOBJ_INFO_ACTIVATED)) {
            fog = fogIn;
        } else {
            fog = fogOut;
        }
        ObjectUpdateAmbientObjectSetting(fog, SUBWAY_TYPE_FOG);
        SubwaySpecialAmbientCallback(fog, SUBWAY_TYPE_FOG);
    }
    if (gLevelSpecificNpcID != -1) {
        if (RT(gLevelSpecificNpcID)->npcState == NPC_STATE_NPC) {
            gLevelSpecificNpcName = mKravitchName;
            RT(gLevelSpecificNpcID)->npc->nameMsgId = NAME_MSG_KRAVITCH;
        }
    }
    gDefaultLevelDmgFX = 11;
}

/* Line the cars of a train up behind its head car again. */
static void TrainRealign(s32 train) {
    VECTOR32 head;
    VECTOR32 pos;
    SubwayRuntime *car;
    int i;

    for (i = 0; i < mCarCounts[train]; i++) {
        car = RT(mCarIds[train][i]);
        car->move->speed = car->pathSpeed;
        if (i != 0) {
            pos.vx = head.vx - mCarStartPos[train][0].vx + mCarStartPos[train][i].vx;
            pos.vy = head.vy;
            pos.vz = head.vz - mCarStartPos[train][0].vz + mCarStartPos[train][i].vz;
            EGSFrameSetPosition(car->anim->frame, 0, &pos);
        } else {
            head.vx = car->anim->frame->pos.vx;
            head.vy = car->anim->frame->pos.vy;
            head.vz = car->anim->frame->pos.vz;
            head.vy = -head.vy;
        }
    }
}

/* Set a train slow or fast. */
static void TrainSetSpeed(s32 train, u8 fast) {
    SubwayMove *move;
    int i;

    for (i = 0; i < mCarCounts[train]; i++) {
        move = RT(mCarIds[train][i])->move;
        if (!fast) {
            move->speed = TRAIN_SPEED_SLOW;
        } else {
            move->speed = TRAIN_SPEED_FAST;
        }
    }
}

/* Start a train from its start position (SUBWAY3). */
static void TrainLaunch(s32 train, u8 notify) {
    VECTOR32 pos;
    SubwayRuntime *rt;
    int i;
    u16 id;

    mTrains.current = train;
    for (i = 0; i < mCarCounts[train]; i++) {
        id = mCarIds[train][i];
        rt = RT(id);
        rt->flags0 |= GOBJ_FLAG_RUNNING;
        EGSFrameSetPosition(rt->anim->frame, 0, &mCarStartPos[train][i]);
        rt->flags23 &= ~GOBJ_F23_DISABLED;
        if (notify) {
            SysPostMessage(MSG_UPDATE, 4, id, id, 0, 0, 0, 0);
        }
    }
    pos = ((SubwayRuntime *)gObjPlayer)->move->pos;
    if (mTrainNearDist < GameSysFuzzyMathXZDistance(&pos, &mCarStartPos[train][0])) {
        TrainSetSpeed(train, 0);
    }
}

/* Stop a train and park it at its start position. */
static void TrainPark(s32 train) {
    SubwayRuntime *rt;
    int i;

    if (mTrains.near) {
        mTrains.near = 0;
        TrainSetSpeed(train, mTrains.switchTrain);
    }
    if (mTrains.shaking) {
        mTrains.shaking = 0;
        GameCameraShakeStop(&mTrainShake);
    }
    if (mTrains.soundPlaying) {
        mTrains.soundPlaying = 0;
        SysStopSong(0, SONG_TRAIN);
    }
    for (i = 0; i < mCarCounts[train]; i++) {
        rt = RT(mCarIds[train][i]);
        rt->flags0 &= ~GOBJ_FLAG_RUNNING;
        EGSFrameSetPosition(rt->anim->frame, 0, &mCarStartPos[train][i]);
        rt->flags23 |= GOBJ_F23_DISABLED;
    }
}

/* No car of the train is active. */
static u8 TrainIsInactive(s32 train) {
    int i;
    u8 count;

    count = mCarCounts[train];
    for (i = 0; i < count; i++) {
        if (RT(mCarIds[train][i])->flags0 & GOBJ_FLAG_ACTIVE) {
            return 0;
        }
    }
    return 1;
}

/* Aramov is not at the last car of the train, or the last car is close to a point. */
static u8 TrainBlocksAramov(s32 train, VECTOR32 *pt) {
    VECTOR32 pos;
    s32 dist;
    SubwayRuntime *last;
    u8 ret;

    last = RT(mCarIds[train][mCarCounts[train] - 1]);
    ret = last != TrainNearestCar(train, mAramov);
    if (!ret) {
        pos.vx = last->anim->frame->pos.vx;
        pos.vy = last->anim->frame->pos.vy;
        pos.vz = last->anim->frame->pos.vz;
        pos.vy = -pos.vy;
        EGSGeometry_GetFuzzyXZDistancePoint2Point(&pos, pt, &dist);
        ret = dist < 0x140;
    }
    return ret;
}

static void ChaseResetWait(void) {
    mChase.waits = 0;
    mChase.paused = 0;
}

/* Aramov waits a little, then stops chasing for a while. */
static void ChaseWait(void) {
    if (!mChase.paused) {
        if (mChase.waits < 2) {
            mChase.waits++;
            return;
        }
        mChase.pausing = 1;
        mChaseStopTick = gExeTickU + 50.0;
        NPCSetChaseStopFlag(mAramov->id, 1);
    }
}

/* Side of platform line point n that p is on (sign of the dot product with the line normal). */
#define LINE_SIDE(p, n) \
    (((p).vx - mPlatformLine[n].vx) * mPlatformNormal.vx + ((p).vz - mPlatformLine[n].vz) * mPlatformNormal.vz)

/* SUBWAY3: Aramov's taunts and his chase along the platforms, switching trains. */
static void Subway3ChaseUpdate(void) {
    VECTOR32 pos;
    VECTOR32 player;
    u8 through; /* Aramov is in mChaseBox */
    int n;
    int i;
    u8 oldSide;
    u8 wasPausing;
    int train;
    int other;
    u8 stop;

    if (mAramov->healthInfo->health > 0 && mTauntsLeft != 0 && !SysSoundIsXAPlaying() && !(rand() & 0x1FF)) {
        n = rand() % mTauntsLeft;
        SysPlayXA(mAramovTaunts[n], (s32)mAramov, 0);
        i = n;
        mTauntsLeft--;
        for (; i < mTauntsLeft; i++) {
            mAramovTaunts[i] = mAramovTaunts[i + 1];
        }
    }
    if (mChase.done) {
        return;
    }
    if (mAramov->healthInfo->health > 0) {
        if (mAramov->move != NULL) {
            pos = mAramov->move->pos;
            EGSGeometry_IsIntersectXZPoint2UnrotBox(&pos, mChaseBox, 0, &through);
        } else {
            through = 0;
        }
    } else {
        through = 1;
    }
    mChase.done = through;
    mTrains.switchTrain = through;
    if (mChase.done) {
        return;
    }
    player = ((SubwayRuntime *)gObjPlayer)->move->pos;
    mAramov->npc->unk32 = 0x7FFF;
    oldSide = mChase.side;
    wasPausing = mChase.pausing;
    mChase.side = LINE_SIDE(pos, 0) < 0;
    if (mChase.side) {
        if (LINE_SIDE(pos, 1) > 0) {
            mTrains.switchTrain = 1;
            ChaseResetWait();
        } else if (LINE_SIDE(pos, 2) <= 0) {
            mTrains.switchTrain = 1;
            ChaseWait();
        } else {
            mTrains.switchTrain = 0;
            ChaseResetWait();
        }
    } else {
        if (LINE_SIDE(pos, 3) < 0) {
            mTrains.switchTrain = 1;
            ChaseResetWait();
        } else if (LINE_SIDE(pos, 4) >= 0) {
            mTrains.switchTrain = 1;
            ChaseWait();
        } else {
            mTrains.switchTrain = 0;
            ChaseResetWait();
        }
    }
    if (mChase.pausing && gExeTickU > mChaseStopTick) {
        mChase.pausing = 0;
        mChase.paused = 1;
        mTrains.switchTrain = 0;
        NPCSetChaseStopFlag(mAramov->id, 0);
    }
    if (oldSide != mChase.side || wasPausing != mChase.pausing ||
        (mChase.trainBlock && !mChase.pausing) || (mChase.waits == 2 && !mChase.pausing)) {
        if (mChase.side) {
            train = 1;
            other = 0;
        } else {
            train = 0;
            other = 1;
        }
        if (TrainIsInactive(train)) {
            TrainPark(train);
            if (!(RT(mCarIds[other][0])->flags0 & GOBJ_FLAG_RUNNING)) {
                TrainLaunch(other, 1);
            }
            if (mChase.trainBlock) {
                mChase.trainBlock = 0;
                NPCSetChaseStopFlag(mAramov->id, 0);
            }
        } else {
            stop = TrainBlocksAramov(train, &pos);
            mChase.side = oldSide;
            mChase.pausing = wasPausing;
            mChase.trainBlock = stop;
            NPCSetChaseStopFlag(mAramov->id, stop);
        }
    } else if (!mChase.trainBlock &&
               (mTrains.switchTrain || (mAramov->npc->flags & 0x1000000))) {
        train = mChase.side == 0;
        if (TrainIsInactive(train) || !TrainBlocksAramov(train, &pos)) {
            if (mChase.waits == 0) {
                stop = 0;
                if (!gSniperMode) {
                    stop = mAramov->npc->distance >= 0x781;
                }
            } else {
                stop = 0;
                if (!gSniperMode) {
                    stop = mAramov->npc->distance >= 0x781;
                }
                if (!stop) {
                    mChaseStopTick = gExeTick;
                }
            }
            if (!stop) {
                mTrains.switchTrain = 0;
            }
            NPCSetChaseStopFlag(mAramov->id, stop);
        }
    }
}

static void Subway3DestroyedCallback(s16 id, s16 by) {
    if (!gMissionFailed && gLevelSpecificNpcID == id) {
        if (gObjectives != NULL) {
            if (!(gObjectives->unk18 & (1 << OBJ_ELIMINATE_ARAMOV))) {
                LevelObjectiveAdd(OBJ_ELIMINATE_ARAMOV, -1);
            }
            gObjectives->completed |= 1 << OBJ_ELIMINATE_ARAMOV;
        }
        LevelDoEOL(0);
    }
}

static void Subway3WeaponFiredCallback(s16 by, s16 weapon) {
    if (!gMissionFailed && (weapon == WEAPON_GRENADE || weapon == WEAPON_M79)) {
        LevelMissionFailed(0, -2, 0);
    }
}

static void Subway3AramovIntroXA(void) {
    SysPlayXA(XA_ARAMOV_INTRO, (s32)mAramov, 0);
}

static void Subway3MovieDoneCallback(void) {
    SysExeTickQueueTimer(Subway3AramovIntroXA, 20, 0);
}

/* SUBWAY3 level init. */
void iSubway3Init(s32 mode) {
    SubwayRuntime *rt;
    int i;
    s16 type;

    mAramov = NULL;
    mChaseStopTick = gExeTick;
    mChase.side = -2;
    mChase.waits = 0;
    mChase.pausing = 1;
    mChase.trainBlock = 0;
    mChase.done = 0;
    TrainSystemInit(0x3200, 0x1900, 0x5A, 0x11, 8);
    mTrains.running = 1;
    mTrains.switchTrain = 0;
    SysStopSong(0, SONG_TRAIN);
    mPlatformNormal.vx = -0xD651;
    mPlatformNormal.vy = 0;
    mPlatformNormal.vz = 0x7C8C;
    GTEMath_VectorNormal(&mPlatformNormal, &mPlatformNormal);
    SaveObjectivesNTimersReinit(&mSubway3Objectives, 0);
    LevelObjectiveAdd(OBJ_ELIMINATE_ARAMOV, -1);
    if (gObjectives != NULL) {
        gObjectives->unk24 |= 1 << OBJ_ELIMINATE_ARAMOV;
    }
    if (mode == LEVEL_INIT_RESTART) {
        Subway3MovieDoneCallback();
    } else {
        gSysMovieDoneCallback = Subway3MovieDoneCallback;
    }
    SysSoundSetChaseExciteLevel(1);
    DamageSetDestroyedCallback(Subway3DestroyedCallback);
    WeaponSetWeaponFiredCallback(Subway3WeaponFiredCallback);
    for (i = 0; i < gLevelGameObjCount; i++) {
        rt = RT(i);
        type = GOBJ_TYPE(i);
        if (rt != NULL && rt->npcState == NPC_STATE_TRAIN_CAR && gameObjectsInfo[rt->id].refId == -1) {
            TrainBuild(rt);
        } else if (type == SUBWAY_TYPE_BOSS) {
            mAramov = rt;
        }
    }
    TrainLaunch(0, 1);
    if (mAramov != NULL) {
        gLevelSpecificNpcID = mAramov->id;
        gLevelSpecificNpcName = gAramovMsg;
        mAramov->npc->nameMsgId = NAME_MSG_ARAMOV;
        NPCSetAwarenessLevel(mAramov, 2, 1, 0);
        mAramov->flags23 |= GOBJ_F23_KEEP_ACTIVE;
        mTauntsLeft = 3;
    }
    gDefaultLevelDmgFX = 11;
}

#define GET_POS(v, frame)          \
    ((v).vx = (frame)->pos.vx, \
     (v).vy = (frame)->pos.vy, \
     (v).vz = (frame)->pos.vz, \
     (v).vy = -(v).vy)

void TRAINObjDispatch(SysMsg *msg) {
    VECTOR32 player;
    VECTOR32 car;
    VECTOR32 end;
    u8 done;
    SubwayRuntime *rt;
    SubwayRuntime *last;
    SubwayFrame *frame;
    GameObjectHealth *health;
    s32 dy;
    s32 dist;
    s16 hp;
    SubwayFlashlight *light;
    s16 type;

    rt = RT(msg->to);
    type = GOBJ_TYPE(rt->id);
    switch (msg->id) {
    case MSG_UPDATE:
        if (rt->move == NULL || !(rt->flags0 & GOBJ_FLAG_RUNNING)) {
            break;
        }
        if ((type == SUBWAY_TYPE_TRAIN3 && rt->flags1 == mTrains.current) || rt->flags1 == TrainAtPlayerLevel()) {
            if (gameObjectsInfo[rt->id].refId == -1) {
                /* head car: the train reaches the player */
                GET_POS(player, ((SubwayRuntime *)gObjPlayer)->anim->frame);
                if (!mTrains.near) {
                    frame = rt->anim->frame;
                    last = RT(mCarIds[rt->flags1][mCarCounts[rt->flags1] - 1]);
                    GET_POS(car, frame);
                    GET_POS(end, last->anim->frame);
                    light = &mHeadlight;
                    if (type == SUBWAY_TYPE_TRAIN3) {
                        dy = 0;
                    } else {
                        dy = player.vy - car.vy;
                        if (dy < 0) {
                            dy = -dy;
                        }
                    }
                    if (dy < TRAIN_MAX_DY) {
                        dist = GameSysFuzzyMathXZDistance(&player, &car);
                        if (dist < mTrainNearDist) {
                            if (type == SUBWAY_TYPE_TRAIN3) {
                                TrainRealign(rt->flags1);
                            }
                            if (dist < GameSysFuzzyMathXZDistance(&player, &end)) {
                                mTrains.near = 1;
                                if (!mTrains.shaking && (mSubwayFlags.inTunnel || type == SUBWAY_TYPE_TRAIN3)) {
                                    mTrains.shaking = 1;
                                    GameCameraShakeStart(&mTrainShake, -1, 1, &mTrainShakeAxis, NULL, NULL);
                                }
                                mTrains.soundPlaying = 1;
                                SysPlaySong(0, SONG_TRAIN, 0, 0);
                                mHeadlightFrame = frame;
                                EGSDisplayFlashlightFrame(light, frame, 0);
                                EGSDisplayFlashlightOn(&mHeadlight);
                            }
                        } else if (mTrains.switchTrain && rt->move->speed > TRAIN_SPEED_SLOW && dist < 0x4600) {
                            TrainSetSpeed(rt->flags1, mTrains.switchTrain);
                        }
                    }
                }
            } else if (mTrains.near) {
                /* last car: the train has passed the player */
                if (rt == RT(mCarIds[rt->flags1][mCarCounts[rt->flags1] - 1])) {
                    last = RT(mCarIds[rt->flags1][0]);
                    frame = last->anim->frame;
                    GET_POS(end, frame);
                    GET_POS(car, rt->anim->frame);
                    GET_POS(player, ((SubwayRuntime *)gObjPlayer)->anim->frame);
                    if (type == SUBWAY_TYPE_TRAIN3) {
                        dy = 0;
                    } else {
                        dy = player.vy - car.vy;
                        if (dy < 0) {
                            dy = -dy;
                        }
                    }
                    if (dy < TRAIN_MAX_DY) {
                        dist = GameSysFuzzyMathXZDistance(&player, &car);
                    } else {
                        dist = mTrainNearDist + 1;
                    }
                    if (dy >= TRAIN_MAX_DY || (dist >= mTrainFarDist && dist < GameSysFuzzyMathXZDistance(&player, &end))) {
                        mTrains.near = 0;
                        if (mTrains.shaking) {
                            mTrains.shaking = 0;
                            GameCameraShakeStop(&mTrainShake);
                        }
                        mTrains.soundPlaying = 0;
                        SysStopSong(0, SONG_TRAIN);
                        EGSDisplayFlashlightOff(&mHeadlight);
                        if (type == SUBWAY_TYPE_TRAIN3) {
                            TrainPark(rt->flags1);
                            if (mTrains.switchTrain) {
                                TrainLaunch(rt->flags1 ^ 1, 1);
                            } else {
                                TrainLaunch(rt->flags1, 0);
                            }
                        }
                    }
                }
            }
        }
        PathHandleEx(rt, gObjPathScaleVector, 2, 0, -1, -1, &done);
        if (gameObjectsInfo[rt->id].refId == -1) {
            if (type == SUBWAY_TYPE_TRAIN) {
                if (done) {
                    TrainRestart(rt->flags1);
                }
            } else if (rt->flags1 == mTrains.current) {
                Subway3ChaseUpdate();
                if (done) {
                    TrainPark(rt->flags1);
                    if (mTrains.switchTrain) {
                        TrainLaunch(rt->flags1 ^ 1, 1);
                    } else {
                        TrainLaunch(rt->flags1, 0);
                    }
                }
            }
        }
        if (rt->flags0 & GOBJ_FLAG_RUNNING) {
            SysPostMessage(MSG_UPDATE, 4, rt->id, rt->id, 0, 0, 0, 0);
        }
        break;
    case MSG_ACTIVATE:
        CobjAddBulletCollisionBoxGobj(rt, 1, 0, 0);
        CobjAddCollisionBoxGobj(rt, 1, 0, 1, gameObjectsInfo[rt->id].refId != -1);
        rt->flags0 |= GOBJ_FLAG_ACTIVE;
        break;
    case MSG_DEACTIVATE:
        CobjRemoveBulletCollisionBoxGobj(rt);
        CobjRemoveCollisionBoxGobj(rt);
        rt->flags0 &= ~GOBJ_FLAG_ACTIVE;
        break;
    case MSG_TOUCH:
        health = ((SubwayRuntime *)gObjPlayer)->healthInfo;
        hp = health->health;
        if (hp > 0) {
            DamageGOBJ(-1, rt->id, gPlayerOffset, health->armor + hp, DAMAGE_TYPE_RUN_OVER);
        }
        break;
    case MSG_TRIGGER:
        if (!(rt->flags0 & GOBJ_FLAG_RUNNING) && type == SUBWAY_TYPE_TRAIN) {
            TrainsEnable();
        }
        break;
    case MSG_SAVE:
        *(u16 *)msg->data[1] = rt->flags0;
        break;
    case MSG_RESTORE:
        rt->flags0 = *(u16 *)msg->data[1];
        break;
    case MSG_INIT:
        rt->npcState = NPC_STATE_TRAIN_CAR;
        LevelCreateGOBJ(rt->id, 0);
        PathSetupEX(rt, 1);
        rt->anim->flagsA |= 0x20;
        rt->anim->model->flags |= 0x8000;
        rt->flags0 &= ~(GOBJ_FLAG_ACTIVE | GOBJ_FLAG_RUNNING);
        rt->anim->unk09 = 0x80;
        if (type == SUBWAY_TYPE_TRAIN) {
            rt->unk21 = 0x96;
        } else {
            rt->unk21 = 0xA0;
            rt->pathSpeed = rt->move->speed;
        }
        break;
    }
}
