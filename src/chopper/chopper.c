#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "level.h"
#include "system.h"
#include "weapon.h"
#include "interface.h"
#include "npc.h"
#include "particle.h"

/*
 * CHOPPER: Lian's escape is blocked until the radar tracking computer is disabled; after
 * that the Ki-33 attack helicopter hunts the player. It circles at a distance, makes runs
 * on the base's spotlights (hovering there while troops are dropped) and strafes the
 * player, its gun and searchlight on turrets tracking him.
 */

/* Object types used by this level (index into gDispatchFunctions) */
#define CHOPPER_TYPE_CHOPPER 3        /* CHOPPERObjDispatch */
#define CHOPPER_TYPE_RADAR 4          /* COMPUTER: radar tracking panel */
#define CHOPPER_TYPE_SPOTLIGHT 0x22   /* SPECIAL */
#define CHOPPER_TYPE_LIGHT_TARGET 0x5F /* SPECIAL: what a spotlight shines on */

/* Object messages (SysMsg.id) */
#define MSG_INIT 2
#define MSG_UPDATE 10 /* per-frame tick, the object re-posts it to itself */
#define MSG_DAMAGED 13
#define MSG_SAVE 41
#define MSG_RESTORE 42

/* GameObjectRuntime.flags0 */
#define GOBJ_FLAG_USED 0x20
#define GOBJ_FLAG_DEAD 0x80
/* GameObjectRuntime.flags23 */
#define GOBJ_F23_KEEP_ACTIVE 0x01 /* never deactivated by distance */
#define GOBJ_F23_DISABLED 0x02    /* not drawn or updated */
/* ChopperAnim.flags8 */
#define ANIM_FLAG_HIDDEN 0x08
/* ChopperGobj.flags1: strafing pass ticks left (low 7 bits) */
#define STRAFE_TICKS_MASK 0x7F
#define STRAFE_TICKS 0x5A

/* Objectives */
#define OBJ_DISABLE_RADAR 0
#define OBJ_SHOOT_DOWN_CHOPPER 1

#define XA_RADAR_DISABLED 0x2E
#define SONG_CHOPPER_FAR 0x12
#define SONG_CHOPPER_NEAR 0x13
#define SND_M16_SHOT 9

#define WEAPON_M16 9
#define WEAPON_CHAIN_GUN 0x16
#define DAMAGE_TYPE_GENERIC 0xF

/* Attack patterns (mAttackMode) */
#define ATTACK_CIRCLE 0    /* circle the player at a distance */
#define ATTACK_SPOTLIGHT 1 /* run on a spotlight and hover there, diving at the player */
#define ATTACK_STRAFE 2    /* strafing pass around the player */

/* Threat level reported to the NPC code (ChopperTargeting) */
#define THREAT_NONE 1
#define THREAT_LOW 0x547
#define THREAT_MEDIUM 0xAB8
#define THREAT_FULL 0x1000

/* Damage levels (ChopperGobj.state) */
#define CHOPPER_HEAVY_DAMAGE 3 /* on fire, searchlight out */
#define CHOPPER_DESTROYED 4
#define NPC_STATE_NPC 2
#define NPC_STATE_CHOPPER 8

#define SPOTLIGHT_MAX 4

/* Per-object movement block (GameObjectRuntime.move) as used here */
typedef struct ChopperMove {
    /* 0x000 */ VECTOR32 curPos;
    /* 0x010 */ u8 unk10[0x30];
    /* 0x040 */ VECTOR32 pos;
    /* 0x050 */ s32 vel[3]; /* 20.12 */
    /* 0x05C */ u8 unk5C[0x64];
    /* 0x0C0 */ s32 rot[3];
    /* 0x0CC */ u8 unkCC[4];
    /* 0x0D0 */ s32 rotVel[3]; /* 20.12 */
    /* 0x0DC */ u8 unkDC[4];
    /* 0x0E0 */ VECTOR32 rotDelta;
    /* 0x0F0 */ u8 unkF0[0x1C];
    /* 0x10C */ VECTOR32 eyePos;
    /* 0x11C */ u8 unk11C[0x74];
    /* 0x190 */ s32 pathSpeed;
} ChopperMove;

typedef struct ChopperModel {
    /* 0x00 */ u8 unk00[0x28];
    /* 0x28 */ u32 flags;
} ChopperModel;

/* The chopper model's frames (EGSAnim+0x18) */
typedef struct ChopperFrames {
    EGSFrame *body;
    EGSFrame *gunTurret;
    EGSFrame *lightTurret;
    EGSFrame *light;
    EGSFrame *gun;
} ChopperFrames;

typedef struct ChopperAnim {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ u8 flags8;
    /* 0x09 */ u8 unk09;
    /* 0x0A */ u8 flagsA;
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ EGSFrame *frame;
    /* 0x10 */ ChopperModel *model;
    /* 0x14 */ u8 unk14[4];
    /* 0x18 */ ChopperFrames *frames;
} ChopperAnim;

/* TargetInfo as used here */
typedef struct ChopperTarget {
    /* 0x00 */ s16 id;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ u32 flags; /* bit 1: line of sight clear */
    /* 0x08 */ u8 unk08[0x50];
    /* 0x58 */ s16 unk58;
    /* 0x5A */ s16 hitId;
    /* 0x5C */ u8 unk5C[4];
    /* 0x60 */ s16 material;
    /* 0x62 */ s16 unk62;
    /* 0x64 */ VECTOR32 hitPos;
    /* 0x74 */ u8 unk74[0x10];
    /* 0x84 */ VECTOR32 normal;
} ChopperTarget;

/* NPC block (NPC in npc.c, 0x54 bytes); the chopper has its own static one */
typedef struct ChopperNPC {
    /* 0x00 */ VECTOR32 dir;
    /* 0x10 */ VECTOR32 lastSeenPos;
    /* 0x20 */ s32 flags;
    /* 0x24 */ void *script;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ s16 lastShotTick;
    /* 0x32 */ s16 unk32;
    /* 0x34 */ s16 unk34;
    /* 0x36 */ s16 roundsLeft;
    /* 0x38 */ s16 unk38;
    /* 0x3A */ u8 unk3A[2];
    /* 0x3C */ s32 casAction;
    /* 0x40 */ u8 unk40[7];
    /* 0x47 */ u8 nameMsgId;
    /* 0x48 */ u8 awareness; /* 0: idle, 1: chasing, 2: shooting */
    /* 0x49 */ u8 unk49[3];
    /* 0x4C */ s8 slot;
    /* 0x4D */ u8 unk4D[7];
} ChopperNPC; /* size 0x54 */

/* GameObjectRuntime as used by this overlay */
typedef struct ChopperGobj {
    /* 0x00 */ u8 flags0;
    /* 0x01 */ u8 flags1;
    /* 0x02 */ s16 id;
    /* 0x04 */ u32 state; /* damage level 0..3, 4 = destroyed */
    /* 0x08 */ ChopperAnim *anim;
    /* 0x0C */ ChopperMove *move;
    /* 0x10 */ s32 cas;
    /* 0x14 */ ChopperTarget *target;
    /* 0x18 */ GameObjectHealth *healthInfo;
    /* 0x1C */ ChopperNPC *npc;
    /* 0x20 */ u8 unk20;
    /* 0x21 */ u8 unk21;
    /* 0x22 */ u8 npcState;
    /* 0x23 */ u8 flags23;
} ChopperGobj;

/* gameObjectsInfo[id], with the scaled index added first */
#define OBJ_INFO_AT(id) ((GameObjectInfo *)((id) * sizeof(GameObjectInfo) + (u32)gameObjectsInfo))
/* GameObjectInfo.flags24's low byte: the weapon of an NPC */
#define OBJ_INFO_WEAPON(info) (*(u8 *)&(info)->flags24)

/* Line of sight request for _LOSPoint2Point (LOSRequest in los.c) */
typedef struct LOSQuery {
    /* 0x00 */ VECTOR32 *from;
    /* 0x04 */ VECTOR32 *to;
    /* 0x08 */ ChopperGobj *fromObj;
    /* 0x0C */ ChopperGobj *toObj;
    /* 0x10 */ VECTOR32 *dir;
    /* 0x14 */ void *angles;
    /* 0x18 */ s32 distance;
    /* 0x1C */ u8 *noHit;
    /* 0x20 */ VECTOR32 *hitPos;
    /* 0x24 */ VECTOR32 *hitNormal;
    /* 0x28 */ void *hitInfo;
    /* 0x2C */ u8 *windowHit;
    /* 0x30 */ void *windowInfo;
} LOSQuery;

/* What the last line of sight test hit (LOSHit in cobj.c) */
typedef struct LOSBlockerObj {
    /* 0x00 */ u8 unk00[0x14];
    /* 0x14 */ u16 id; /* gameObjectsInfo index in the low 10 bits */
} LOSBlockerObj;
typedef struct LOSBlockerFace {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 material;
} LOSBlockerFace;
typedef struct LOSBlocker {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ s32 type; /* 0: terrain, 1: game object, 2: window */
    /* 0x0C */ u8 unk0C[0x3C];
    /* 0x48 */ LOSBlockerObj *owner;
    /* 0x4C */ LOSBlockerFace *face;
} LOSBlocker;

/* EGSDisplay flashlight (EGSFlashlight in egsdisp.c) */
typedef struct ChopperFlashlight {
    /* 0x00 */ EGSListNode *node;
    /* 0x04 */ s32 headFlag;
    /* 0x08 */ EGSFrame *frame;
    /* 0x0C */ s32 range;
    /* 0x10 */ s32 width;
    /* 0x14 */ s32 shift;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 color;
    /* 0x20 */ GOBJ_MATRIX ws;
} ChopperFlashlight; /* size 0x40 */

typedef struct SVec3 {
    s16 vx, vy, vz;
} SVec3;

/* Mission briefing shown while the level loads (init.ovl reads it through gBriefings). */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **objectives;
} Briefing;


static char *mPreSwitchBriefingText[2] = {
    "INCOMING FROM LIAN:\n\nGabe, they've found me, and I'm under heavy fire.  These woods are "
    "swarming with troops.  But I can't take off until you disable the base's radar tracking "
    "system, or I'll be shot out of the sky.\n",
    "Hurry and disable that radar - there's a panel on the assembly itself.  Destroy it if you "
    "have to.  As soon as you do, I'll be able to dust off and get you out of there.  Hurry, I "
    "can't hold them off much longer...",
};
Briefing chopperPreSwitchBriefings = {
    {"Rozovka, Kazakhstan", "Rhoemer's Base", "09:01 21:30\n"}, 2, mPreSwitchBriefingText,
};
static char *mPostSwitchBriefingText[2] = {
    "INCOMING FROM MARKINSON:\n\nStay focused on the mission, Logan.  Yes, Lian is dead, but "
    "you've got more pressing concerns.  You've got to get out of there on foot now and still arm "
    "those explosives, or her death will have meant nothing.  The time for revenge is later.  \n",
    "The attack chopper they've sent after you is an old Russian prototype Ki-33, built primarily "
    "for troop transport.  It was never put into production because of it's weak armor plating, "
    "necessary for high speeds and heavy payloads.  You should be able to take it out if you're "
    "careful... and fast.  ",
};
/* briefings once the radar is down */
static Briefing mPostSwitchBriefings = {
    {"Rozovka, Kazakhstan", "Rhoemer's Base", "09:01 21:31\n"}, 2, mPostSwitchBriefingText,
};
static char *mObjectiveTexts[2] = {"Disable radar tracking", "Shoot down attack helicopter"};
static char *mRadarOverrideMsg = "Radar Tracking Override.";
/* texture animation: VRAM destination and source frames (x, y) */
static s16 mTexAnimDest[2] = {0x240, 0x100};
static s16 mTexAnimFrames[4][2] = {{0x250, 0x100}, {0x260, 0x100}, {0x270, 0x100}, {0x240, 0x140}};
static LevelObjectives mObjectives = {2, mObjectiveTexts};
static EGSFrame *mBodyFrame = NULL;
static EGSFrame *mLightFrame = NULL;
static EGSFrame *mGunFrame = NULL;
static EGSFrame *mGunTurretFrame = NULL;
static EGSFrame *mLightTurretFrame = NULL;
static u8 mGunFiring = 0;
static u8 mAirborne = 0;       /* up in the air (above mAltHidden) */
static u8 mLightOn = 0;        /* searchlight low enough to reach the ground */
static u8 mStrafeDone = 0;     /* an ATTACK_STRAFE was flown */
static u8 mSpotRunDone = 0;    /* an ATTACK_SPOTLIGHT was flown */
static u8 mTroopsDropped = 0;  /* a spotlight run found troops to drop */
static u8 mFacingPlayer = 0;
static u8 mStrafeStarted = 0;
static u8 mSpotRun = 0;        /* heading for mSpotPos */
static u8 mSpotArrived = 0;    /* lined up over the spotlight */
static u8 mSpotHover = 0;      /* hovering over it */
static u8 mSpotLeaving = 0;
static u8 mDiving = 0;         /* diving at the player, gun on him */
static u8 mGunOnTarget = 0;
static u8 mActivationPending = 0; /* activation timer queued */
/* the original .data ends in stray padding bytes ("...lisio") */
static u8 dataPad0 = 'l', dataPad1 = 'i', dataPad2 = 's', dataPad3 = 'i', dataPad4 = 'o';

static ChopperNPC mNpc;
static VECTOR32 mInnerBox[2]; /* attack area */
static VECTOR32 mOuterBox[2]; /* approach area */
static s32 mSpotlightIds[SPOTLIGHT_MAX];
static ChopperGobj *mChopper;
static ChopperFlashlight mSearchlight;
static VECTOR32 mSavedPos;    /* saved / restored chopper position */
static VECTOR32 mPlayerPos;
static VECTOR32 mHeading;
static VECTOR32 mLightTarget; /* where the searchlight points */
static VECTOR32 mGunPos;
static VECTOR32 mGunAim;      /* where the gun points */
static VECTOR32 mGunDir;
static VECTOR32 mAttitude;    /* pitch/yaw/roll angles */
static VECTOR32 mGunTurretRot;
static VECTOR32 mSpotPos;     /* spotlight the chopper is heading for */
static VECTOR32 mSpotDir;     /* its facing */
static VECTOR32 mLightTurretRot;
static s32 mThreat;
static s32 mPrevThreat;
static s32 mStrafeRadius;
/* altitudes, relative to the start height mAltBase */
static s32 mAltBase;
static s32 mAltLight;  /* the searchlight works above this */
static s32 mAltMax;
static s32 mAltHidden; /* parked out of sight */
static s32 mAltLow;
static s32 mAltMid;
static s32 mAltHigh;
static s32 mFarDist;
static s32 mMaxSpeed;  /* from the path info */
static s32 mDiveEndSpeed;
static s32 mDiveSpeed;
static s32 mSlowSpeed;
static s32 mSpeed;
static s32 mClimbRate;
static s32 mFullHealth;
static s32 mDamageThresholds[4]; /* health below which each damage level starts */
static s32 mEngaged;             /* picked an attack at least once */
static s32 mRadarSlot;
static s32 mSpotlightCount;
static s32 mSpotTargetId;        /* light target of the spotlight being run on */
static s32 mHoverTicks;
static s32 mSong;                /* current song, -1 if none */
static s32 mAttackMode;
static u8 mStrafeLeft;
static u8 mRestored;             /* position set by MSG_RESTORE */
static s32 mUnused;              /* never referenced, but the original .bss has it */
/*
 * TODO: mSpotPos.vx / .vy under second names (chopper.manual.txt). Through mSpotPos itself
 * cse reuses a register holding &mSpotPos (ChopperFly) and the code changes; the original
 * shape of those two accesses is not found yet.
 */
extern s32 mSpotPosX, mSpotPosY;
VECTOR32 chopperPos; /* common: psylink lays it out after the .bss */

/* main.exe */
extern s32 gExeTick;
extern VECTOR32 gExploDir;
extern void *gBriefings;
extern LOSBlocker *losBlocker;

int rand(void);
void MovementGobjLookAtPoint(ChopperGobj *gobj, VECTOR32 *point, s32 arg2);
void GTEMath_VectorNormal(VECTOR32 *in, VECTOR32 *out);
void EGSDisplayFlashlightInit(ChopperFlashlight *light);
void EGSDisplayFlashlightParams(ChopperFlashlight *light, s32 range, s32 width, s32 shift);
void EGSDisplayFlashlightFrame(ChopperFlashlight *light, EGSFrame *frame, s32 headFlag);
void EGSDisplayFlashlightOn(ChopperFlashlight *light);
void EGSDisplayFlashlightOff(ChopperFlashlight *light);
void EGSDisplayInitTextureAnimation(void *dest, void *frames, s32 count, s32 delay, s32 frame);
void CobjAddBulletCollisionBoxGobj(ChopperGobj *gobj, s32 arg1, s32 arg2, s32 arg3);
void CobjRemoveBulletCollisionBoxGobj(ChopperGobj *gobj);
void SysExeTickQueueTimer(void (*callback)(s32), s32 ticks, s32 arg);
void NPCEnableGenerator(s32 id);
void LevelCreateGOBJ(s32 id, s32 hmd); /* init.ovl */
void LevelGetPathInfo(s32 id, void *info, s32 *arg2);
void TargetInitGobj(ChopperGobj *gobj, ChopperTarget *target, s32 arg2, s32 arg3);
void MovementGobjInit(ChopperGobj *gobj, s32 arg1, VECTOR32 *pos, VECTOR32 *dir, s32 arg4);
void MovementAddGobj(ChopperGobj *gobj);
void EGSAnimSetBox(ChopperAnim *anim, s32 arg1, VECTOR32 *box);
void ParticleSmoke(s32 id, VECTOR32 *pos, VECTOR32 *dir, s32 scale, s32 arg4);
void ParticleExplosion(s32 id, VECTOR32 *pos, VECTOR32 *dir, s32 scale, s32 arg4);
void DamageGOBJ(s16 from, s16 by, s16 id, s16 amount, s16 type);
void EGSGeometryINT_GetDistancePointToPoint(VECTOR32 *a, VECTOR32 *b, s32 *dist);
void EGSGeometryFIX_VectorGetAngleFromXZPlane(VECTOR32 *dir, s32 *angles);
s32 ratan2(s32 y, s32 x);
s32 EGSMathFIXMul(s32 a, s32 b);
void WeaponReplace(ChopperGobj *gobj);
void EGSFrameUpdateHierarchy(EGSFrame *frame);
void SysSetSongVolPan(s32 arg0, s32 song, ChopperGobj *gobj, s32 vol, s32 pan);
void LevelDoEOL(s32 arg0);
void *memset(void *, int, unsigned int);
void EGSGeometry_IsIntersectXZPoint2UnrotBox(VECTOR32 *p, VECTOR32 *box, s32 arg2, u8 *inside);
void EGSGeometryINT_GetXZDistancePoint2Point(VECTOR32 *a, VECTOR32 *b, s32 *dist);
void EGSGeometry_VectorRotateYXZ(VECTOR32 *in, VECTOR32 *angles, VECTOR32 *out);
void EGSGeometry_AngleToVectorYX(VECTOR32 *angles, VECTOR32 *out);
void _LOSPoint2Point(LOSQuery *q);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR32 *a, VECTOR32 *b, s32 *dist);
void EGSGeometry_GetFuzzyXZDistancePoint2Point(VECTOR32 *a, VECTOR32 *b, s32 *dist);
void ParticleGunFlash(s32 id, VECTOR32 *pos);
void EGSAnimGunFlash(ChopperAnim *anim, s32 arg1);
s32 WeaponGetDeathAction(s32 weapon);
s32 BulletTextureGet(s32 weapon);
void EGSDisplayRegisterDamage(VECTOR32 *pos, VECTOR32 *normal, VECTOR32 *dir, s32 tex, s32 arg4);
void DamageTerrain(s32 id, VECTOR32 *pos, VECTOR32 *normal, VECTOR32 *dir, s32 weapon);
void WeaponSubRound(ChopperGobj *gobj);
void EGSFrameSetRotationParentYXZ(EGSFrame *frame, VECTOR32 *rot);
void EGSMath_VectorScaleDownByPowerOf2(VECTOR32 *in, s32 shift, VECTOR32 *out);
void EGSFrameLookAtPoint(EGSFrame *frame, s32 arg1, VECTOR32 *point, s32 arg3);

/* gPlayerOffset read as a halfword */
#define PLAYER_ID (*(s16 *)&gPlayerOffset)
#define PLAYER ((ChopperGobj *)gObjPlayer)

/* 20.12 fixed point shift that rounds toward zero */
#define SHR_TRUNC(x, n) ((x) >= 0 ? (x) >> (n) : -((-(x)) >> (n)))
#define WRAP_ANGLE(a)          \
    if ((a) > 0x800) {         \
        (a) -= 0x1000;         \
    } else if ((a) < -0x800) { \
        (a) += 0x1000;         \
    }

static void ChopperFacePoint(VECTOR32 *target);
static void ChopperPlaySong(s32 song);
static void ChopperAppear(void);
static void ChopperStartUpdates(void);
static void ChopperActivate(void);
static void ChopperActivateAfterRadio(void);
static void ChopperFly(u8 *facing);
static void ChopperAimGunAndLight(u8 visible);
static void ChopperPickAttack(void);
static void ChopperSmoke(void);

/* Turn the chopper to face a point. */
static void ChopperFacePoint(VECTOR32 *target) {
    MovementGobjLookAtPoint(mChopper, target, 0);
    mHeading.vx = target->vx - chopperPos.vx;
    mHeading.vy = target->vy - chopperPos.vy;
    mHeading.vz = target->vz - chopperPos.vz;
    GTEMath_VectorNormal(&mHeading, &mHeading);
}

static void ChopperPlaySong(s32 song) {
    if (mSong != song) {
        if (mSong != -1) {
            SysStopSong(0, mSong);
        }
        mSong = song;
        SysPlaySong(0, song, 0, 0);
    }
}

static void ChopperAppear(void) {
    VECTOR32 pos;

    EGSDisplayFlashlightOn(&mSearchlight);
    mChopper->anim->flags8 &= ~ANIM_FLAG_HIDDEN;
    chopperPos = mSavedPos;
    mAirborne = 1;
    mChopper->move->pos = chopperPos;
    mPlayerPos = PLAYER->move->curPos;
    pos.vx = mPlayerPos.vx;
    pos.vy = chopperPos.vy;
    pos.vz = mPlayerPos.vz;
    ChopperFacePoint(&pos);
    mAttackMode = ATTACK_STRAFE;
    mStrafeStarted = 1;
}

static void ChopperStartUpdates(void) {
    SysPostMessage(MSG_UPDATE, 4, mChopper->id, mChopper->id, 0, 0, 0, 0);
}

static void ChopperActivate(void) {
    if (gObjectives != NULL && (gObjectives->completed & (1 << OBJ_DISABLE_RADAR))) {
        ChopperAppear();
        ChopperPlaySong(SONG_CHOPPER_NEAR);
    } else {
        EGSDisplayFlashlightOff(&mSearchlight);
    }
    mChopper->flags23 &= ~GOBJ_F23_DISABLED;
    mChopper->flags23 |= GOBJ_F23_KEEP_ACTIVE;
    CobjAddBulletCollisionBoxGobj(mChopper, 1, 0, 0);
    SysExeTickQueueTimer((void (*)(s32))ChopperStartUpdates, 1, 0);
}

static void ChopperActivateAfterRadio(void) {
    if (gPlayerRadioFlag) {
        SysExeTickQueueTimer((void (*)(s32))ChopperActivateAfterRadio, 1, 0);
    } else {
        mActivationPending = 0;
        ChopperActivate();
    }
}

static void ChopperDeactivate(void) {
    mChopper->flags23 |= GOBJ_F23_DISABLED;
    mChopper->flags23 &= ~GOBJ_F23_KEEP_ACTIVE;
    CobjRemoveBulletCollisionBoxGobj(mChopper);
}

static u8 ChopperSpotHasTroops(s32 id) {
    s32 refId;
    s32 ret;

    refId = gameObjectsInfo[id].refId;
    NPCEnableGenerator(refId);
    ret = NPCCheckGenerators();
    NPCDisableGenerator(refId);
    return ret;
}


/* Chopper object init (message 2). */
static void ChopperObjInit(s32 id) {
    VECTOR32 box[2];
    s32 pathInfo = 0;

    mChopper = (ChopperGobj *)gameObjectsInfo[id].runtime;
    mChopper->npcState = NPC_STATE_CHOPPER;
    LevelCreateGOBJ(mChopper->id, 0);
    mChopper->cas = 0;
    mChopper = (ChopperGobj *)gameObjectsInfo[id].runtime;
    mChopper->flags1 &= 0x80;
    mChopper->flags1 |= 0;
    mChopper->anim->flagsA |= 0x20;
    mChopper->anim->model->flags |= 0x8000;
    mChopper->unk21 = 0xFF;
    mChopper->anim->flagsA |= 0x40;
    pathInfo = 0;
    LevelGetPathInfo(mChopper->id, &mMaxSpeed, &pathInfo);
    mRadarSlot = NPCAddGobjToRadar(mChopper->id);
    TargetInitGobj(mChopper, mChopper->target, 3, 2);
    mChopper->target->unk02 = 1;
    MovementGobjInit(mChopper, 0, &chopperPos, &mHeading, 0);
    MovementAddGobj(mChopper);
    mBodyFrame = mChopper->anim->frames->body;
    mGunTurretFrame = mChopper->anim->frames->gunTurret;
    mLightTurretFrame = mChopper->anim->frames->lightTurret;
    mLightFrame = mChopper->anim->frames->light;
    mGunFrame = mChopper->anim->frames->gun;
    mLightTurretRot.vy = 0x1E9;
    mGunTurretRot.vx = 0;
    mGunTurretRot.vy = 0;
    mGunTurretRot.vz = 0;
    mLightTurretRot.vx = 0;
    mLightTurretRot.vz = 0;
    mChopper->npc = &mNpc;
    mNpc.lastShotTick = gSystemTick;
    mNpc.roundsLeft = gWeaponInfo[WEAPON_CHAIN_GUN].clipSize * ((gWeaponInfo[WEAPON_CHAIN_GUN].flags & 7) + 1);
    box[0].vx = -0xE0;
    box[0].vy = -0x1A0;
    box[0].vz = -0x6E0;
    box[1].vx = 0xE0;
    box[1].vy = 0x60;
    box[1].vz = 0x300;
    EGSAnimSetBox(mChopper->anim, 0, box);
}

/* Level start: place the chopper and set up its flight envelope. */
static void ChopperLevelStart(void) {
    VECTOR32 ofs;
    VECTOR32 pos;
    s32 dist;
    GameObjectHealth *health;
    s32 i;
    s32 r;

    mPlayerPos.vx = PLAYER->anim->frame->pos.vx;
    mPlayerPos.vy = PLAYER->anim->frame->pos.vy;
    mPlayerPos.vz = PLAYER->anim->frame->pos.vz;
    mPlayerPos.vy = -mPlayerPos.vy;
    {
        GameObjectInfo *info = OBJ_INFO_AT(mChopper->id);

        pos.vx = info->matrix.t[0];
        pos.vy = info->matrix.t[1];
        pos.vz = info->matrix.t[2];
    }
    if (!mRestored) {
        GameObjectInfo *info;

        chopperPos = pos;
        info = OBJ_INFO_AT(mChopper->id);
        mHeading.vx = info->matrix.m[0][2];
        mHeading.vy = info->matrix.m[1][2];
        mHeading.vz = info->matrix.m[2][2];
    }
    mChopper->state = 0;
    health = mChopper->healthInfo;
    health->armor = 0xFA0;
    health->health = 0xFA0;
    mFullHealth = health->armor;
    mDamageThresholds[0] = mFullHealth;
    for (i = 3; i > 0; i--) {
        mDamageThresholds[i] = mFullHealth * (4 - i) / 4;
    }
    mFarDist = 0x1D40;
    mAltHidden = pos.vy - 0xB40;
    mAltHigh = pos.vy - 0x2D0;
    mAltLow = pos.vy - 0x5A0;
    mAltMid = pos.vy - 0x870;
    mAltBase = pos.vy;
    mAltLight = pos.vy - 0x680;
    mAltMax = pos.vy + 0x3C;
    r = mMaxSpeed;
    mSlowSpeed = r >> 4;
    mDiveSpeed = r >> 1;
    mDiveEndSpeed = (r >> 1) - (r >> 3);
    mChopper->move->pathSpeed = r;
    InterfaceSetRadarWorldRadius(0x14F);
    if (!mRestored) {
        if (mAttackMode == ATTACK_STRAFE) {
            chopperPos.vy = mAltHidden;
            mChopper->anim->flags8 |= ANIM_FLAG_HIDDEN;
        } else {
            EGSGeometryINT_GetDistancePointToPoint(&chopperPos, &mPlayerPos, &dist);
            chopperPos.vy = mAltBase + dist / 5;
        }
        mChopper->move->pos = chopperPos;
    }
    EGSGeometryFIX_VectorGetAngleFromXZPlane(&mHeading, mChopper->move->rot);
    mChopper->move->rot[1] = ratan2(mHeading.vx, mHeading.vz);
    mChopper->move->rot[2] = 0;
    mLightTarget = chopperPos;
    mLightTarget.vy = mPlayerPos.vy;
    ofs.vx = EGSMathFIXMul(mGunDir.vx, 0x1900);
    ofs.vy = EGSMathFIXMul(mGunDir.vy, 0x1900);
    ofs.vz = EGSMathFIXMul(mGunDir.vz, 0x1900);
    mGunAim.vx = mGunPos.vx + ofs.vx;
    mGunAim.vy = mGunPos.vy + ofs.vy;
    mGunAim.vz = mGunPos.vz + ofs.vz;
    OBJ_INFO_WEAPON(&gameObjectsInfo[mChopper->id]) = WEAPON_CHAIN_GUN;
    WeaponReplace(mChopper);
    EGSFrameUpdateHierarchy(mChopper->anim->frame);
    EGSDisplayFlashlightInit(&mSearchlight);
    EGSDisplayFlashlightParams(&mSearchlight, 0x96, 0xC, 6);
    mSearchlight.unk18 = 0x28;
    EGSDisplayFlashlightFrame(&mSearchlight, mLightFrame, 0);
    if (gObjectives != NULL && (gObjectives->completed & (1 << OBJ_DISABLE_RADAR))) {
        SysExeTickQueueTimer((void (*)(s32))ChopperActivateAfterRadio, 0x78, 0);
        mActivationPending = 1;
    } else {
        ChopperActivate();
    }
}

static const s32 strafeTurnStep = 0xB; /* strafing pass: yaw step around the player */


/* The zero-initialised VECTOR32 locals live in .rodata (after strafeTurnStep). The
 * mSpotPosX/mSpotPosY aliases, sched barriers and register pins reproduce the original's
 * address sharing and schedule (TODO: find the original shape). */
/* Per-frame flight logic: patrol, spotlight runs and strafing passes. */
static void ChopperFly(u8 *facingOut) {
    VECTOR32 savedPos;
    VECTOR32 move;
    VECTOR32 savedDir;
    VECTOR32 ang = { 0, 0, 0, 0 };
    VECTOR32 rotDelta = { 0, 0, 0, 0 };
    VECTOR32 tmp;
    VECTOR32 pt;
    VECTOR32 v;
    s32 d[2]; /* distance, d[1] */
    u8 inBoxA;
    u8 inBoxB;
    s32 dist2;
    u8 facing;
    u8 far;
    u8 approach;
    u8 diving;
    u8 prevLight;
    u8 light;
    u8 wasUp;
    register s32 mode __asm__("$4");
    s32 speed;
    s32 bank;
    s32 best;
    s32 best2;
    s32 spot;
    s32 i;
    s32 lim;
    s32 id;
    s32 turn;
    s32 x;
    register GameObjectInfo *info __asm__("$2");

    mNpc.awareness = 0;
    mThreat = THREAT_NONE;
    mPlayerPos = PLAYER->move->curPos;
    chopperPos = mChopper->move->curPos;
    mHeading.vx = mChopper->anim->frame->m[0][2];
    mHeading.vy = mChopper->anim->frame->m[1][2];
    mHeading.vz = mChopper->anim->frame->m[2][2];
    mHeading.vy = -mHeading.vy;
    v.vx = SHR_TRUNC(mChopper->move->rotVel[0], 12);
    v.vy = SHR_TRUNC(mChopper->move->rotVel[1], 12);
    v.vz = SHR_TRUNC(mChopper->move->rotVel[2], 12);
    ang.vx = mChopper->move->rot[0] + v.vx;
    WRAP_ANGLE(ang.vx);
    ang.vy = mChopper->move->rot[1] + v.vy;
    WRAP_ANGLE(ang.vy);
    ang.vz = mChopper->move->rot[2] + v.vz;
    WRAP_ANGLE(ang.vz);
    mGunPos.vx = mGunFrame->pos.vx;
    mGunPos.vy = mGunFrame->pos.vy;
    mGunPos.vz = mGunFrame->pos.vz;
    mGunPos.vy = -mGunPos.vy;
    EGSGeometry_GetFuzzyXZDistancePoint2Point(&chopperPos, &mPlayerPos, &d[0]);
    far = d[0] > mFarDist;
    facing = (mPlayerPos.vx - chopperPos.vx) * mHeading.vx + (mPlayerPos.vz - chopperPos.vz) * mHeading.vz >= 0;

    if (mFacingPlayer != facing) {
        if (facing) {
            if (!mSpotRun && mAttackMode == ATTACK_SPOTLIGHT) {
                /* pick the nearest spotlight to make a run on */
                best2 = 0x7FFFFFFF;
                best = 0x7FFFFFFF;
                spot = mSpotlightIds[0];
                mSpotRun = 1;
                mSpotArrived = 0;
                mSpotHover = 0;
                mSpotLeaving = 0;
                mHoverTicks = 0;
                for (i = 0; i < mSpotlightCount; i++) {
                    id = mSpotlightIds[i];
                    info = OBJ_INFO_AT((s16)id);
                    pt.vx = info->matrix.t[0];
                    pt.vy = info->matrix.t[1];
                    pt.vz = info->matrix.t[2];
                    EGSGeometry_GetFuzzyXZDistancePoint2Point(&pt, &chopperPos, &d[0]);
                    if (d[0] < best) {
                        spot = id;
                        best2 = best;
                        best = d[0];
                    } else if (d[0] < best2) {
                        best2 = d[0];
                    }
                }
                id = spot;
                info = OBJ_INFO_AT((s16)id);
                mSpotPos.vx = info->matrix.t[0];
                mSpotPos.vy = info->matrix.t[1];
                mSpotPos.vz = info->matrix.t[2];
                mSpotDir.vx = info->matrix.m[0][2];
                mSpotDir.vy = info->matrix.m[1][2];
                {
                    s32 *p = &mSpotPosY;
                    s32 w = info->matrix.m[2][2];
                    *p = mAltHidden;
                    mSpotDir.vz = w;
                    ChopperFacePoint((VECTOR32 *)(p - 1));
                }
                mSpotTargetId = gameObjectsInfo[id].refId;
            } else if (!mStrafeStarted && mAttackMode == ATTACK_STRAFE) {
                mChopper->flags1 &= 0x80;
                mChopper->flags1 |= STRAFE_TICKS;
                mStrafeStarted = 1;
                mStrafeLeft = rand() & 1;
                mStrafeRadius = d[0];
                mDiving = mEngaged != 0;
            }
        }
        mFacingPlayer = facing;
    }
    approach = mSpotRun && !mSpotArrived;
    diving = mDiving && mAttackMode == ATTACK_SPOTLIGHT;

    if (!(mChopper->flags1 & STRAFE_TICKS_MASK)) {
        rotDelta.vy = 0;
        if ((facing || far) && !approach) {
            mNpc.awareness = 1;
            if (facing) {
                if (far) {
                    mThreat = THREAT_LOW;
                } else {
                    mThreat = THREAT_MEDIUM;
                }
            } else {
                mThreat = THREAT_LOW;
            }
            if (!mSpotRun) {
                if (mSong == 0x13) {
                    if (mThreat == THREAT_LOW) {
                        ChopperPlaySong(SONG_CHOPPER_FAR);
                    }
                } else if (mAirborne && mThreat == THREAT_MEDIUM) {
                    ChopperPlaySong(SONG_CHOPPER_NEAR);
                }
                tmp.vx = mPlayerPos.vx - chopperPos.vx;
                tmp.vz = mPlayerPos.vz - chopperPos.vz;
                tmp.vy = mPlayerPos.vy - chopperPos.vy;
                d[1] = ratan2(tmp.vx, tmp.vz);
                d[1] -= ang.vy;
                WRAP_ANGLE(d[1]);
                x = d[1] << 12;
                turn = SHR_TRUNC(x, 3);
                rotDelta.vy = turn;
                if (turn > 0x38E38) {
                    rotDelta.vy = 0x38E38;
                } else if (turn < -0x38E38) {
                    rotDelta.vy = -0x38E38;
                }
            }
        }
        rotDelta.vz = SHR_TRUNC(-rotDelta.vy * 8 - (ang.vz << 12), 3);
    }

    savedPos = chopperPos;
    savedDir = mHeading;
    if (mHeading.vy != 0) {
        mHeading.vy = 0;
        GTEMath_VectorNormal(&mHeading, &mHeading);
    }

    if (mAttackMode == ATTACK_CIRCLE) {
        move.vx = EGSMathFIXMul(mHeading.vx, mMaxSpeed);
        move.vy = EGSMathFIXMul(mHeading.vy, mMaxSpeed);
        move.vz = EGSMathFIXMul(mHeading.vz, mMaxSpeed);
    } else {
        if (far) {
            speed = mMaxSpeed;
            inBoxB = 0;
            inBoxA = 0;
            mSpeed = mSlowSpeed;
        } else if (!approach) {
            EGSGeometry_IsIntersectXZPoint2UnrotBox(&chopperPos, mInnerBox, 0, &inBoxA);
            if (facing) {
                if (inBoxA) {
                    inBoxB = 0;
                    if (diving) {
                        if (mSpotHover && !mHoverTicks) {
                            if (mSpeed > 2) {
                                mSpeed -= 2;
                                if (mSpeed < 2) {
                                    mSpeed = 2;
                                }
                            }
                        } else if (mSpotLeaving) {
                            mSpeed += 10;
                            if (mSpeed >= mDiveEndSpeed) {
                                mDiving = 0;
                            }
                            if (mSpeed >= mMaxSpeed) {
                                mSpeed = mMaxSpeed;
                            }
                        }
                        speed = mSpeed;
                    } else {
                        speed = mSpeed = mMaxSpeed;
                    }
                } else {
                    if (!diving) {
                        EGSGeometry_IsIntersectXZPoint2UnrotBox(&chopperPos, mOuterBox, 0, &inBoxB);
                    } else {
                        inBoxB = 1;
                    }
                    if (!inBoxB) {
                        speed = mMaxSpeed;
                        mSpeed = 0;
                    } else {
                        if (chopperPos.vy > mAltHigh) {
                            if (!diving) {
                                lim = mMaxSpeed;
                            } else {
                                lim = mDiveSpeed;
                            }
                            mSpeed += 2;
                            if (lim < mSpeed) {
                                mSpeed = lim;
                            }
                        }
                        speed = mSpeed;
                    }
                }
            } else {
                inBoxB = 0;
                speed = mSpeed = mMaxSpeed;
            }
        } else {
            speed = mSpeed = mMaxSpeed;
        }

        if (!(mChopper->flags1 & STRAFE_TICKS_MASK)) {
            if (!approach && (!mSpotHover || !inBoxA)) {
                move.vx = EGSMathFIXMul(mHeading.vx, speed);
                move.vy = EGSMathFIXMul(mHeading.vy, speed);
                move.vz = EGSMathFIXMul(mHeading.vz, speed);
            } else {
                if (speed != 0) {
                    ChopperFacePoint(&mSpotPos);
                    EGSGeometry_GetFuzzyXZDistancePoint2Point(&mSpotPos, &chopperPos, &d[0]);
                } else {
                    d[0] = 0;
                }
                if (speed < d[0]) {
                    move.vx = EGSMathFIXMul(mHeading.vx, speed);
                    move.vy = EGSMathFIXMul(mHeading.vy, speed);
                    move.vz = EGSMathFIXMul(mHeading.vz, speed);
                } else if (approach) {
                    /* arrived over the spotlight: line up with it */
                    mHeading = mSpotDir;
                    mSpeed = 0;
                    mSpotLeaving = 0;
                    mHoverTicks = 0;
                    move.vx = mSpotPos.vx - chopperPos.vx;
                    move.vy = mSpotPos.vy - chopperPos.vy;
                    move.vz = mSpotPos.vz - chopperPos.vz;
                    mSpotArrived = 1;
                    mSpotHover = 1;
                    mDiving = 1;
                    EGSGeometryFIX_VectorGetAngleFromXZPlane(&mHeading, mChopper->move->rot);
                    mChopper->move->rot[1] = ratan2(mHeading.vx, mHeading.vz);
                    mChopper->move->rot[2] = 0;
                    {
                        s32 k = (s16)mSpotTargetId;
                        __asm__ volatile("");
                        info = OBJ_INFO_AT(k);
                    }
                    mSpotPosX = info->matrix.t[0];
                    __asm__ volatile("");
                    mSpotPos.vy = info->matrix.t[1];
                    mSpotPos.vz = info->matrix.t[2];
                    mSpotPos.vy = mAltMax;
                    ChopperFacePoint(&mSpotPos);
                } else if (mSpotHover) {
                    if (mSpeed != 0) {
                        mSpeed = 0;
                        if (ChopperSpotHasTroops(mSpotTargetId)) {
                            mHoverTicks = (rand() % 2 + 1) * 40;
                            mTroopsDropped = 1;
                        } else {
                            mHoverTicks = 1;
                        }
                        move.vx = mSpotPos.vx - chopperPos.vx;
                        move.vy = mSpotPos.vy - chopperPos.vy;
                        move.vz = mSpotPos.vz - chopperPos.vz;
                    } else {
                        move.vx = 0;
                        move.vy = 0;
                        move.vz = 0;
                        if (--mHoverTicks != 0) {
                            if (mHoverTicks % 40 == 0 && !ChopperSpotHasTroops(mSpotTargetId)) {
                                mHoverTicks = 1;
                            }
                        } else {
                            mSpotHover = 0;
                            mSpotLeaving = 1;
                        }
                    }
                }
                if (approach) {
                    rotDelta.vy = 0;
                } else if (mSpotHover || mSpotLeaving) {
                    mHeading = mSpotDir;
                    EGSGeometryFIX_VectorGetAngleFromXZPlane(&savedDir, mChopper->move->rot);
                    mChopper->move->rot[1] = ratan2(savedDir.vx, savedDir.vz);
                    mChopper->move->rot[2] = 0;
                }
            }
        } else {
            /* strafing pass: circle around the player */
            VECTOR32 rot = { 0, mStrafeLeft ? -strafeTurnStep : strafeTurnStep, 0 };

            mThreat = THREAT_LOW;
            {
                s32 lo = (mChopper->flags1 & STRAFE_TICKS_MASK) - 1;
                s32 hi = mChopper->flags1 & 0x80;
                mChopper->flags1 = hi | (lo & 0x7F);
            }
            pt.vx = mPlayerPos.vx;
            pt.vy = mAltHidden;
            pt.vz = mPlayerPos.vz;
            tmp.vx = chopperPos.vx - mPlayerPos.vx;
            tmp.vy = chopperPos.vy - mAltHidden;
            tmp.vz = chopperPos.vz - mPlayerPos.vz;
            tmp.vy = 0;
            GTEMath_VectorNormal(&tmp, &tmp);
            EGSGeometry_VectorRotateYXZ(&tmp, &rot, &tmp);
            v.vx = EGSMathFIXMul(tmp.vx, mStrafeRadius);
            v.vy = EGSMathFIXMul(tmp.vy, mStrafeRadius);
            v.vz = EGSMathFIXMul(tmp.vz, mStrafeRadius);
            rotDelta.vy = 0;
            v.vx = pt.vx + v.vx;
            v.vy = pt.vy + v.vy;
            v.vz = pt.vz + v.vz;
            move.vx = v.vx - chopperPos.vx;
            move.vy = v.vy - chopperPos.vy;
            move.vz = v.vz - chopperPos.vz;
            MovementGobjLookAtPoint(mChopper, &pt, 0);
        }
    }

    chopperPos.vx += move.vx;
    chopperPos.vy += move.vy;
    chopperPos.vz += move.vz;
    EGSGeometryINT_GetXZDistancePoint2Point(&chopperPos, &mPlayerPos, &dist2);

    mode = mAttackMode;
    if (mode == ATTACK_CIRCLE) {
        chopperPos.vy = mAltBase + dist2 / 5;
        rotDelta.vx = SHR_TRUNC((facing ? 0x1C71C7 : -0x71C71) - ang.vx * 0x1000, 4);
    } else {
        bank = 0;
        if (inBoxA) {
            if (facing) {
                if (chopperPos.vy > mAltHidden && !mAirborne) {
                    mAirborne = 1;
                    mChopper->anim->flags8 &= ~ANIM_FLAG_HIDDEN;
                }
                if (chopperPos.vy >= mAltMax || (chopperPos.vy += mClimbRate, mAltMax < chopperPos.vy)) {
                    chopperPos.vy = mAltMax;
                    mClimbRate = 0;
                }
                if (diving && mSpeed != 0) {
                    bank = 0x38E38;
                    if (!mSpotHover) {
                        bank = 0x1C71C7;
                    }
                }
            } else {
                mClimbRate = 0;
                chopperPos.vy -= 10;
            }
        } else {
            prevLight = mLightOn;
            wasUp = mAirborne;
            if (far || (!facing && !mEngaged)) {
                mClimbRate = 0;
                chopperPos.vy = mAltHidden;
            } else if (facing && inBoxB) {
                if (chopperPos.vy > mAltLow) {
                    if (chopperPos.vy > mAltHigh) {
                        bank = 0x71C71;
                        if (mode != ATTACK_SPOTLIGHT) {
                            bank = 0x1C71C7;
                        }
                    }
                    mClimbRate -= 2;
                    if (mClimbRate < 2) {
                        mClimbRate = 2;
                    }
                    {
                        s32 *p = &chopperPos.vy;
                        s32 st = mClimbRate;
                        if (st > 0x14) {
                            st = 0x14;
                        }
                        *p += st;
                        if (mAltMax < *p) {
                            *p = mAltMax;
                        }
                    }
                } else {
                    mClimbRate += 2;
                    {
                        s32 st = mClimbRate;
                        if (st > 0x14) {
                            st = 0x14;
                        }
                        chopperPos.vy += st;
                    }
                }
            } else {
                chopperPos.vy -= 0x1E;
                bank = 0xE38E3;
                if (chopperPos.vy < mAltHidden) {
                    chopperPos.vy = mAltHidden;
                }
            }
            mAirborne = chopperPos.vy > mAltHidden;
            if (wasUp != mAirborne) {
                if (mEngaged) {
                    if (mAirborne) {
                        mChopper->anim->flags8 &= ~ANIM_FLAG_HIDDEN;
                        ChopperPlaySong(SONG_CHOPPER_NEAR);
                    } else {
                        mChopper->anim->flags8 |= ANIM_FLAG_HIDDEN;
                    }
                } else if (mActivationPending || gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_DISABLE_RADAR))) {
                    mAirborne = 0;
                    ChopperDeactivate();
                    return;
                } else if (chopperPos.vy == mAltHidden) {
                    chopperPos.vy++;
                    mAirborne = 1;
                    mChopper->move->pos = chopperPos;
                }
            }
            if (!mAirborne && chopperPos.vy > mAltHidden) {
                mAirborne = 1;
                mChopper->anim->flags8 &= ~ANIM_FLAG_HIDDEN;
            }
            v.vx = mLightFrame->pos.vx;
            v.vy = mLightFrame->pos.vy;
            v.vz = mLightFrame->pos.vz;
            v.vy = -v.vy;
            light = 0;
            if (mChopper->state < CHOPPER_HEAVY_DAMAGE) {
                light = v.vy >= mAltLight;
            }
            mLightOn = light;
            if (prevLight != light) {
                if (mAirborne) {
                    EGSDisplayFlashlightOn(&mSearchlight);
                } else {
                    EGSDisplayFlashlightOff(&mSearchlight);
                }
            }
        }
        rotDelta.vx = SHR_TRUNC(bank - (ang.vx << 12), 4);
    }

    move.vx = chopperPos.vx - savedPos.vx;
    move.vy = chopperPos.vy - savedPos.vy;
    move.vz = chopperPos.vz - savedPos.vz;
    move.vx <<= 12;
    move.vy <<= 12;
    move.vz <<= 12;
    mChopper->move->vel[0] += move.vx;
    mChopper->move->vel[1] += move.vy;
    mChopper->move->vel[2] += move.vz;
    mChopper->move->rotDelta = rotDelta;
    mGunDir = savedDir;
    mAttitude = ang;
    *facingOut = facing;
}

/* Gun aim point straight ahead along mGunDir. (As an inline, cse never reuses the
 * aim/look block copy's address pseudo for these stores.) */
static inline void iAimAhead(VECTOR32 *ofs) {
    ofs->vx = EGSMathFIXMul(mGunDir.vx, 0x1900);
    ofs->vy = EGSMathFIXMul(mGunDir.vy, 0x1900);
    ofs->vz = EGSMathFIXMul(mGunDir.vz, 0x1900);
    mGunAim.vx = mGunPos.vx + ofs->vx;
    mGunAim.vy = mGunPos.vy + ofs->vy;
    mGunAim.vz = mGunPos.vz + ofs->vz;
}

/* Searchlight point ahead along the heading mHeading, at target height. */
static inline void iLookAhead(VECTOR32 *ofs) {
    ofs->vx = EGSMathFIXMul(mHeading.vx, 0xC80);
    ofs->vy = EGSMathFIXMul(mHeading.vy, 0xC80);
    ofs->vz = EGSMathFIXMul(mHeading.vz, 0xC80);
    mLightTarget.vx = chopperPos.vx + ofs->vx;
    mLightTarget.vy = chopperPos.vy + ofs->vy;
    mLightTarget.vz = chopperPos.vz + ofs->vz;
    mLightTarget.vy = mPlayerPos.vy;
}
/* Swing the gun and searchlight toward their targets. */
static void ChopperAimGunAndLight(u8 visible) {
    VECTOR32 dir;
    VECTOR32 ofs;
    VECTOR32 aim;
    VECTOR32 look;
    s32 dist;
    u8 track;
    u8 fire;

    mGunOnTarget = 0;
    track = 1;
    aim = mGunAim;
    if (mAirborne) {
        mGunTurretRot.vy += 0x11C;
        if (mGunTurretRot.vy > 0x800) {
            mGunTurretRot.vy -= 0x1000;
        } else if (mGunTurretRot.vy < -0x800) {
            mGunTurretRot.vy += 0x1000;
        }
        mLightTurretRot.vy -= 0x11C;
        if (mLightTurretRot.vy > 0x800) {
            mLightTurretRot.vy -= 0x1000;
        } else if (mLightTurretRot.vy < -0x800) {
            mLightTurretRot.vy += 0x1000;
        }
        EGSFrameSetRotationParentYXZ(mGunTurretFrame, &mGunTurretRot);
        EGSFrameSetRotationParentYXZ(mLightTurretFrame, &mLightTurretRot);
        EGSGeometry_GetFuzzyXZDistancePoint2Point(&aim, &mPlayerPos, &dist);
        if (!mDiving || !visible) {
            iAimAhead(&ofs);
        } else {
            dir.vx = mPlayerPos.vx - aim.vx;
            dir.vy = mPlayerPos.vy - aim.vy;
            dir.vz = mPlayerPos.vz - aim.vz;
            if (dist > 0xE0) {
                EGSMath_VectorScaleDownByPowerOf2(&dir, 5, &ofs);
            } else {
                GTEMath_VectorNormal(&dir, &dir);
                ofs.vx = EGSMathFIXMul(dir.vx, dist >= 0x17 ? 0x17 : dist);
                ofs.vy = EGSMathFIXMul(dir.vy, dist >= 0x17 ? 0x17 : dist);
                ofs.vz = EGSMathFIXMul(dir.vz, dist >= 0x17 ? 0x17 : dist);
                mGunOnTarget = dist < 0x20;
            }
            mGunAim.vx = aim.vx + ofs.vx;
            mGunAim.vy = aim.vy + ofs.vy;
            mGunAim.vz = aim.vz + ofs.vz;
            mGunDir.vx = mGunAim.vx - mGunPos.vx;
            mGunDir.vy = mGunAim.vy - mGunPos.vy;
            mGunDir.vz = mGunAim.vz - mGunPos.vz;
            GTEMath_VectorNormal(&mGunDir, &mGunDir);
        }
        fire = 0;
        if (visible && mChopper->healthInfo->health > 0 && mGunPos.vy >= mAltLight &&
            (dist <= 0x1900 || mAttackMode != ATTACK_CIRCLE)) {
            fire = 1;
        }
        mGunFiring = fire;
        if (fire) {
            mNpc.awareness = 2;
            mThreat = THREAT_FULL;
        }
    } else {
        mGunFiring = 0;
        iAimAhead(&ofs);
    }
    EGSFrameLookAtPoint(mGunFrame, 0, &mGunAim, 0);
    if (mLightOn && visible) {
        look = mLightTarget;
        EGSGeometry_GetFuzzyXZDistancePoint2Point(&look, &mPlayerPos, &dist);
        if (dist <= 0x640 || mAttackMode != ATTACK_CIRCLE) {
            dir.vx = mPlayerPos.vx - look.vx;
            dir.vy = mPlayerPos.vy - look.vy;
            dir.vz = mPlayerPos.vz - look.vz;
            if (dist > 0xA0) {
                EGSMath_VectorScaleDownByPowerOf2(&dir, 2, &ofs);
            } else {
                GTEMath_VectorNormal(&dir, &dir);
                ofs.vx = EGSMathFIXMul(dir.vx, dist >= 0x40 ? 0x40 : dist);
                ofs.vy = EGSMathFIXMul(dir.vy, dist >= 0x40 ? 0x40 : dist);
                ofs.vz = EGSMathFIXMul(dir.vz, dist >= 0x40 ? 0x40 : dist);
            }
            mLightTarget.vx = look.vx + ofs.vx;
            mLightTarget.vy = look.vy + ofs.vy;
            mLightTarget.vz = look.vz + ofs.vz;
        } else {
            iLookAhead(&ofs);
        }
        track = 0;
    }
    if (track) {
        mLightTarget = chopperPos;
        mLightTarget.vy = mPlayerPos.vy;
    }
    EGSFrameLookAtPoint(mLightFrame, 0, &mLightTarget, 0);
}

/* `full` gets a3 through global.c expand_preferences: dmg = full >> k shares dmg's a3 preference
 * (from the DamageGOBJ arg). The terrain path's id must be its own variable, or dmg also
 * prefers a0 (DamageTerrain arg copy) and full takes a0 first in allocation order. */
/* Aim the chopper's gun at the player and fire a burst. */
void ChopperTargeting(s32 *mode, u8 *active) {
    VECTOR32 ofs;
    VECTOR32 aim;
    VECTOR32 hitPos;
    VECTOR32 playerPos;
    LOSQuery los;
    u8 clear;
    s32 distPlayer;
    s32 distTarget;
    s32 hitId;
    s32 dmg;
    ChopperTarget *tgt;
    u8 fire;
    ChopperGobj *hit;
    s32 action;


    *active = mAirborne;
    *mode = mThreat;
    mChopper->target->id = gPlayerOffset;
    if (mGunFiring) {
        hitId = -1;
        dmg = 0;
        tgt = mChopper->target;
        fire = 1;
        tgt->unk58 = 100;
        mNpc.lastShotTick = gSystemTick;
        if (!mDiving) {
            mAttitude.vx += 0x38;
            EGSGeometry_AngleToVectorYX(&mAttitude, &mGunDir);
            GTEMath_VectorNormal(&mGunDir, &mGunDir);
            ofs.vx = EGSMathFIXMul(mGunDir.vx, 0x1900);
            ofs.vy = EGSMathFIXMul(mGunDir.vy, 0x1900);
            ofs.vz = EGSMathFIXMul(mGunDir.vz, 0x1900);
        } else {
            ofs.vx = EGSMathFIXMul(mGunDir.vx, 0x1900);
            ofs.vy = EGSMathFIXMul(mGunDir.vy, 0x1900);
            ofs.vz = EGSMathFIXMul(mGunDir.vz, 0x1900);
        }
        if (!mGunOnTarget) {
            aim.vx = mGunPos.vx + ofs.vx;
            aim.vy = mGunPos.vy + ofs.vy;
            aim.vz = mGunPos.vz + ofs.vz;
        } else {
            aim = mPlayerPos;
        }
        los.from = &mGunPos;
        los.to = &aim;
        los.fromObj = mChopper;
        los.toObj = 0;
        los.noHit = &clear;
        los.hitPos = &hitPos;
        los.hitNormal = &tgt->normal;
        los.hitInfo = 0;
        los.windowHit = 0;
        los.windowInfo = 0;
        _LOSPoint2Point(&los);
        {
            LOSBlocker *blk = losBlocker;

            tgt->flags = (tgt->flags & ~2) | ((clear & 1) << 1);
            tgt->hitPos = hitPos;
            if (blk != NULL) {
                if (blk->type == 1) {
                    hitId = blk->owner->id & 0x3FF;
                } else {
                    hitId = -1;
                }
                {
                    s32 m = losBlocker->face->material;
                    tgt->material = m & 0x3F;
                }
            }
        }
        if (hitId >= 0) {
            hit = (ChopperGobj *)gameObjectsInfo[hitId].runtime;
            if (hit->npcState != NPC_STATE_NPC || hit->healthInfo->health <= 0) {
                dmg = gWeaponInfo[WEAPON_CHAIN_GUN].damageNear;
            } else {
                fire = 0;
            }
        } else {
            playerPos = PLAYER->move->eyePos;
            EGSGeometry_GetFuzzyDistancePoint2Point(&hitPos, &playerPos, &distPlayer);
            EGSGeometry_GetFuzzyDistancePoint2Point(&hitPos, &mPlayerPos, &distTarget);
            if (!mDiving && (distPlayer < 0x8C || distTarget < 0x8C)) {
                s32 full = gWeaponInfo[WEAPON_CHAIN_GUN].damageNear;

                hit = (ChopperGobj *)gObjPlayer;
                dmg = (distPlayer >= 0x46 && distTarget >= 0x46) ? full >> 2 : full >> 1;
            } else {
                fire = 0;
                if (distPlayer < 0x514 || distTarget < 0x514) {
                    fire = 1;
                }
                hit = NULL;
            }
        }
        if (fire) {
            ParticleGunFlash(mChopper->id, &hitPos);
            EGSAnimGunFlash(mChopper->anim, 3);
            if (hit != NULL) {
                mChopper->target->hitId = hit->id;
                action = WeaponGetDeathAction(WEAPON_CHAIN_GUN);
                DamageGOBJ(mChopper->id, mChopper->id, hit->id, dmg, action);
            } else {
                s32 tex;
                VECTOR32 *normal;
                s32 weapon;
                s32 id;

                id = mChopper->id;
                tex = BulletTextureGet(9);
                normal = &tgt->normal;
                weapon = 9;
                if (tex) {
                    EGSDisplayRegisterDamage(&hitPos, normal, &mHeading, tex, 0);
                }
                DamageTerrain(id, &hitPos, normal, &mHeading, weapon);
            }
            SysPlaySong(1, SND_M16_SHOT, 0, 0);
            WeaponSubRound(mChopper);
        }
    } else {
        mChopper->target->unk58 = 0;
    }
}

/* Pick the chopper's next attack pattern. */
static void ChopperPickAttack(void) {
    s32 mask;
    u8 flag;

    if (mEngaged == 0) {
        mEngaged = 1;
    }
    if (mChopper->state != 0) {
        mask = 1;
        if (mChopper->state < CHOPPER_HEAVY_DAMAGE) {
            flag = mSpotRunDone && mTroopsDropped;
        } else {
            mask = 3;
            flag = mStrafeDone;
        }
        if (!flag || (rand() & mask) == mask) {
            if (mChopper->state < CHOPPER_HEAVY_DAMAGE) {
                mAttackMode = ATTACK_SPOTLIGHT;
                mSpotRunDone = 1;
            } else {
                mAttackMode = ATTACK_STRAFE;
                mStrafeDone = 1;
            }
            goto end;
        }
    }
    mAttackMode = ATTACK_CIRCLE;
end:
    if (mSpotHover) {
        mSpotHover = 0;
    }
    mStrafeStarted = 0;
    mSpotRun = 0;
    mSpotArrived = 0;
    mSpotHover = 0;
    mSpotLeaving = 0;
    mDiving = 0;
    mHoverTicks = 0;
}

/* Damage smoke / fire trailing from the chopper. */
static void ChopperSmoke(void) {
    if (mAirborne && (gExeTick & 4) && mChopper->state != 0) {
        if (mChopper->state < CHOPPER_HEAVY_DAMAGE) {
            ParticleSmoke(-1, &chopperPos, &gExploDir, 0x1000, 1);
        } else {
            ParticleExplosion(-1, &chopperPos, &gExploDir, 0x1000, 0);
        }
    }
}

/* Destroyed callback */
static void ChopperDestroyedCallback(s16 id) {
    GameObjectRuntime *rt;

    if (GOBJ_TYPE(id) == CHOPPER_TYPE_RADAR) {
        rt = gameObjectsInfo[id].runtime;
        if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_DISABLE_RADAR))) {
            rt->flags0 |= GOBJ_FLAG_USED;
            SysPlayXA(XA_RADAR_DISABLED, 0, 1);
            SysExeTickQueueTimer((void (*)(s32))ChopperActivateAfterRadio, 0x1CC, 0);
            mActivationPending = 1;
            if (gObjectives != NULL) {
                if (!(gObjectives->unk18 & (1 << OBJ_DISABLE_RADAR))) {
                    LevelObjectiveAdd(OBJ_DISABLE_RADAR, -1);
                }
                gObjectives->completed |= 1 << OBJ_DISABLE_RADAR;
            }
            gBriefings = &mPostSwitchBriefings;
            LevelObjectiveAdd(OBJ_SHOOT_DOWN_CHOPPER, -1);
            LevelObjectiveComplete(OBJ_DISABLE_RADAR);
        }
    }
}

/* Computer use callback */
static s32 ChopperComputerCallback(s16 id) {
    s32 hp;

    hp = gameObjectsInfo[id].runtime->healthInfo->health;
    if (hp > 0) {
        DamageGOBJ(-1, PLAYER_ID, id, hp, DAMAGE_TYPE_GENERIC);
    }
    return 0;
}

static void *ChopperUseStringCallback(void) {
    return mRadarOverrideMsg;
}

void iChopperLevelInit(void) {
    s32 i;
    s32 chopperId;
    s32 type;
    s32 ref;

    EGSDisplayInitTextureAnimation(&mTexAnimDest, mTexAnimFrames, 4, 4, 0);
    mInnerBox[0].vx = 0x541;
    mOuterBox[0].vx = -0x37;
    mInnerBox[0].vy = 0x320;
    mOuterBox[0].vy = 0x320;
    mInnerBox[0].vz = -0x1708;
    mOuterBox[0].vz = -0x1C80;
    mInnerBox[1].vx = 0x1549;
    mOuterBox[1].vx = 0x1AC1;
    mInnerBox[1].vy = 0x320;
    mOuterBox[1].vy = 0x320;
    mInnerBox[1].vz = -0xC7F;
    mOuterBox[1].vz = -0x707;
    mThreat = THREAT_NONE;
    mPrevThreat = 1;
    mSong = -1;
    mStrafeRadius = 0;
    mAltHigh = 0;
    mAltMid = 0;
    mAltLow = 0;
    mAltHidden = 0;
    mAltBase = 0;
    mFarDist = 0;
    mClimbRate = 0;
    mSpeed = 0;
    mSlowSpeed = 0;
    mFullHealth = 0;
    mEngaged = 0;
    mRadarSlot = 0;
    mSpotlightCount = 0;
    mHoverTicks = 0;
    mAttackMode = ATTACK_STRAFE;
    mGunFiring = 0;
    mAirborne = 0;
    mLightOn = 0;
    mStrafeDone = 0;
    mSpotRunDone = 0;
    mTroopsDropped = 0;
    mFacingPlayer = 0;
    mStrafeLeft = 0;
    mSpotRun = 0;
    mSpotArrived = 0;
    mSpotHover = 0;
    mSpotLeaving = 0;
    mDiving = 0;
    mGunOnTarget = 0;
    mActivationPending = 0;
    chopperId = -1;
    ParticleInitBreath();
    gBriefings = &chopperPreSwitchBriefings;
    SaveObjectivesNTimersReinit(&mObjectives, 0);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_DISABLE_RADAR, -1);
    }
    if (gObjectives != NULL && (gObjectives->completed & (1 << OBJ_DISABLE_RADAR))) {
        gBriefings = &mPostSwitchBriefings;
    }
    DamageSetDestroyedCallback((void (*)(s16, s16))ChopperDestroyedCallback);
    UseSetComputerCallback(ChopperComputerCallback);
    SetUseStringCallback((void (*)())ChopperUseStringCallback);
    for (i = 0; i < gLevelGameObjCount; i++) {
        type = GOBJ_TYPE(i);
        if (type == CHOPPER_TYPE_SPOTLIGHT) {
            ref = gameObjectsInfo[i].refId;
            if (GOBJ_TYPE(ref) == CHOPPER_TYPE_LIGHT_TARGET && mSpotlightCount < SPOTLIGHT_MAX) {
                mSpotlightIds[mSpotlightCount] = i;
                mSpotlightCount++;
            }
        } else if (type == CHOPPER_TYPE_CHOPPER) {
            chopperId = i;
        }
    }
    mSpotTargetId = chopperId;
    if (chopperId != -1) {
        ChopperLevelStart();
    }
    gDefaultLevelDmgFX = 3;
}

/* Message handler for the chopper object. */
void CHOPPERObjDispatch(SysMsg *msg) {
    switch (msg->id) {
    case MSG_UPDATE: {
        u8 visible;

        ChopperFly(&visible);
        if (mChopper->flags23 & GOBJ_F23_DISABLED) {
            break;
        }
        ChopperAimGunAndLight(visible);
        if (mPrevThreat != mThreat) {
            if (mThreat == THREAT_NONE && (mPrevThreat == THREAT_MEDIUM || mPrevThreat == THREAT_FULL)) {
                ChopperPickAttack();
            }
            mPrevThreat = mThreat;
        }
        ChopperSmoke();
        if (mChopper->state < CHOPPER_HEAVY_DAMAGE) {
            NPCRemoveDead();
        }
        if (mSong != -1) {
            SysSetSongVolPan(0, mSong, mChopper, 0x7F, -1);
        }
        SysPostMessage(MSG_UPDATE, 4, mChopper->id, mChopper->id, 0, 0, 0, 0);
        break;
    }
    case MSG_DAMAGED: {
        s32 hp;
        u32 level;
        s32 i;
        s32 *t;

        if (mChopper->healthInfo->health > 0) {
            level = 0;
            hp = mChopper->healthInfo->health;
            for (i = 3, t = &mDamageThresholds[3]; i > 0; i--, t--) {
                if (hp < *t) {
                    level = i;
                    break;
                }
            }
            if (mChopper->state < level) {
                VECTOR32 v;
                VECTOR32 p;

                mChopper->state = level;
                if (level >= CHOPPER_HEAVY_DAMAGE) {
                    EGSDisplayFlashlightOff(&mSearchlight);
                }
                ParticleSmoke(-1, &chopperPos, &gExploDir, 0x1000, 1);
                v.vx = EGSMathFIXMul(mHeading.vx, 0xC0);
                v.vy = EGSMathFIXMul(mHeading.vy, 0xC0);
                v.vz = EGSMathFIXMul(mHeading.vz, 0xC0);
                p.vx = chopperPos.vx - v.vx;
                p.vy = chopperPos.vy - v.vy;
                p.vz = chopperPos.vz - v.vz;
                ParticleSmoke(-1, &p, &gExploDir, 0x1000, 1);
            }
        } else if (!(mChopper->flags0 & GOBJ_FLAG_DEAD)) {
            mChopper->flags0 |= GOBJ_FLAG_DEAD;
            mChopper->state = CHOPPER_DESTROYED;
            if (gObjectives != NULL) {
                if (!(gObjectives->unk18 & (1 << OBJ_SHOOT_DOWN_CHOPPER))) {
                    LevelObjectiveAdd(OBJ_SHOOT_DOWN_CHOPPER, -1);
                }
                gObjectives->completed |= 1 << OBJ_SHOOT_DOWN_CHOPPER;
            }
            LevelDoEOL(0);
        }
        break;
    }
    case MSG_SAVE: {
        SVec3 sv;

        sv.vx = chopperPos.vx;
        sv.vy = chopperPos.vy;
        mSavedPos = chopperPos;
        sv.vz = chopperPos.vz;
        *(s32 *)msg->data[0] = (u16)sv.vx | ((u16)sv.vy << 16);
        *(s16 *)msg->data[1] = sv.vz;
        break;
    }
    case MSG_RESTORE: {
        VECTOR32 p;
        SVec3 sv;

        sv.vx = ((s16 *)msg->data[0])[0];
        sv.vy = ((s16 *)msg->data[0])[1];
        sv.vz = *(s16 *)msg->data[1];
        chopperPos.vx = sv.vx;
        chopperPos.vy = sv.vy;
        chopperPos.vz = sv.vz;
        mSavedPos = chopperPos;
        mChopper->move->pos = chopperPos;
        mPlayerPos.vx = PLAYER->anim->frame->pos.vx;
        mPlayerPos.vy = PLAYER->anim->frame->pos.vy;
        mPlayerPos.vz = PLAYER->anim->frame->pos.vz;
        mPlayerPos.vy = -mPlayerPos.vy;
        p.vx = mPlayerPos.vx;
        p.vy = chopperPos.vy;
        p.vz = mPlayerPos.vz;
        ChopperFacePoint(&p);
        mAttackMode = ATTACK_STRAFE;
        mStrafeStarted = 1;
        mRestored = 1;
        break;
    }
    case MSG_INIT:
        mStrafeStarted = 0;
        mRestored = 0;
        ChopperObjInit(msg->to);
        break;
    }
}
