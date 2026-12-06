/* Warehouse district and the burning Warehouse 76 (Almaty): the level hooks of whouse.ovl. */
#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "level.h"
#include "system.h"
#include "egsdisp.h"
#include "egshmd.h"
#include "joystick.h"
#include "object.h"
#include "particle.h"
#include "strings.h"

/* Object types */
#define TYPE_VIRAL_CACHE 0x59  /* crate of viral carriers: tag it (UseSetLevSpecObjCallback) */
#define TYPE_FENCE_SWITCH 0x24 /* electric fence power switch */
#define TYPE_FENCE_SWITCH2 0x7B
#define TYPE_FENCE 0x60        /* electric fence segment */

/* Objectives (mObjectiveTexts, shared by both levels) */
enum {
    OBJ_INTERROGATE_ERIKSON,
    OBJ_FENCES_OFF,
    OBJ_TAG_CACHES,
    OBJ_FIND_WAREHOUSE,
    OBJ_FIND_ELEVATOR /* inwhouse */
};
#define OBJ_BIT(n) (1 << (n))

/* Mission parameters */
#define WHOUSE_PARAM_ERIKSON 0   /* do not kill Erikson */
#define INWHOUSE_PARAM_ESCAPE 0  /* out before the building collapses */

/* LevelMissionFailed(): what failed */
#define FAILED_PARAM 0

/* XA speech */
#define XA_ERIKSON_HIT 0xA1
#define XA_ERIKSON_KILLED 0xA2
#define XA_FIRST_CACHE_TAGGED 0x9F
#define XA_ALL_CACHES_TAGGED 0xA4
#define XA_WHOUSE_DONE 0xA5
#define XA_WAREHOUSE_COLLAPSE 0xA8

/* Game object flags */
#define GOBJ_FLAG0_USED 0x20        /* flags0: used (cache tagged, switch thrown, Erikson questioned) */
#define GOBJ_FLAG23_DISABLE_OFFSCREEN 8 /* flags23: becomes inactive once off screen */
#define GOBJ_NPC_STATE_NPC 2        /* GameObjectRuntime.unk20[2] of a live NPC */

/* Message ids (SysPostMessage / ObjDispatch) */
#define MSG_INIT 2
#define MSG_OFFSCREEN 5
#define MSG_ONSCREEN 6
#define MSG_UPDATE 10
#define MSG_TOUCH 26
#define MSG_UNLOCK 0x1B /* also switches a fence off */
#define MSG_MOVIE_DONE 0x2D

#define LEVEL_MODE_RESTART 3 /* iXxxInit(mode): restarted, no intro movie */
#define USE_KIND_INTERACT 3  /* SetUseStringCallback kinds */
#define USE_KIND_SWITCH 4
#define CAS_ACTION_RADIO 0x5B /* player listens to a radio message */
#define CAS_ACTION_COWER 0x55
#define SONG_INWHOUSE 7
#define DMGFX_DEFAULT 11
#define DMGFX_FIRE 20
#define DAMAGE_KIND_FIRE 0x11
#define INWHOUSE_SECONDS 900

/* Mission briefing shown while the level loads (init.ovl reads it through gBriefings). */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **text;
} Briefing;

/* VRAM position of a texture animation frame */
typedef struct VramXY {
    s16 x, y;
} VramXY;

/* First .rdata word of every level overlay; being 0 it doubles as "". */

static char *mWhouseBriefingText[2] = {
    "INCOMING FROM LIAN:\n\nGabe, we don't have much time.  Rhoemer's gone to war, and there's no "
    "telling how long Phagan's guards can hold his men back before he finds the backup sequencing "
    "computers in the missile silo.  The entrance to the silo is in Warehouse 76.  \n",
    "You're also going to have to find Phagan's head of European operations.  He's got the codes "
    "you'll need when you reach the DNA computers in the silo.  And there are several viral carriers "
    "in crates down there.  Find and tag them for later pickup and disposal by CBDC.",
};
Briefing whouseBriefings = {
    {"Almaty, Kazakhstan", "Warehouse District", "09:07 19:00\n"}, 2, mWhouseBriefingText,
};
static char *mInwhouseBriefingText[1] = {
    "INCOMING FROM LIAN:\n\nYou've got to hurry, Gabe.  Warehouse 76 is burning to the ground.  The "
    "whole place could collapse at any minute.  Aramov says you should be able to find a freight "
    "elevator that feeds directly into the mining tunnels surrounding the silo.  Be careful.",
};
Briefing inwhouseBriefings = {
    {"Almaty, Kazakhstan", "Warehouse 76", "09:07 19:45\n"}, 1, mInwhouseBriefingText,
};
static char *mObjectiveTexts[5] = {
    "Find and interrogate Erikson",
    "Turn off power to electric fences",
    (char *)mEmptyString, /* replaced by mCachesObjectiveText */
    "Find warehouse 76",
    "Find freight elevator",
};
static char *mWhouseParamTexts[1] = {"Do not kill Erikson before you've gotten the computer codes"};
static char *mInwhouseParamTexts[1] = {"Get out before the building collapses in 15 minutes"};
static char *mCachesObjectiveFmt = "Locate and tag %d%s viral cache%s";
static char *mCachesLeftFmt = "Viral carrier tagged. %d remaining";
static char *mEriksonStr = "Erikson";
/* inwhouse fire texture animations: destination and the 8 source frames */
static VramXY mFireTexAnim1Dst[1] = {{0x2C0, 0x100}};
static VramXY mFireTexAnim1Frames[8] = {
    {0x2D0, 0x100}, {0x2E0, 0x100}, {0x2F0, 0x100}, {0x2C0, 0x140},
    {0x2D0, 0x140}, {0x2E0, 0x140}, {0x2F0, 0x140}, {0x2C0, 0x180},
};
static VramXY mFireTexAnim2Dst[1] = {{0x2C0, 0x000}};
static VramXY mFireTexAnim2Frames[8] = {
    {0x2D0, 0x000}, {0x2E0, 0x000}, {0x2F0, 0x000}, {0x2D0, 0x040},
    {0x2E0, 0x040}, {0x2F0, 0x040}, {0x2D0, 0x080}, {0x2E0, 0x080},
};
static LevelObjectives mInwhouseObjectives = {5, mObjectiveTexts, 1, mInwhouseParamTexts};
static LevelObjectives mWhouseObjectives = {5, mObjectiveTexts, 1, mWhouseParamTexts};

static char mCachesObjectiveText[0x40];
static s32 mUnused; /* only ever cleared */
static s16 mMeetingTeleportId; /* where the player is put after the meeting movie */
static s16 mCacheCount;
static s16 mCachesTagged;
static u8 mEriksonHitReported;

/* main.exe */
extern u8 gElectricFenceFlag;
void EGSDisplayInitTextureAnimation(VramXY *dst, VramXY *frames, s32 count, s32 ticks, s32 start);
void InterfaceStartCountdownAfterGameCam(s32 seconds, s32 arg1, void (*done)());
void GameCameraShakeStart(s32 a, s32 b, s32 c, void *vec, s32 e, s32 f);
void DamageKillAllPeople(s32 by, s32 kind);
void SysSoundQueueXA(s32 level, s32 track);

void InwhouseTimerEndCallback(void);
static void InwhouseStartMusic(void);
static void WhouseUpdateCachesText(void);
static void WhouseDamagedCallback(s16 id, s16 by);
static void WhouseDestroyedCallback(s16 id, s16 by);
static s32 WhouseEOLCallback(void);
static void WhouseTagCacheCallback(s16 id);
static s32 WhouseSwitchCallback(s16 id);
static void WhouseSpecialObjectCallback(s16 id);
static void WhouseMovieDoneCallback(void);
static char *WhouseLockedStringCallback(void);
static void *WhouseUseStringCallback(s16 id, s16 kind);

/* Inwhouse countdown expired: the warehouse burns down. */
void InwhouseTimerEndCallback(void) {
    if (gObjPlayer->healthInfo->health > 0) {
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        }
        SysPlayXA(XA_WAREHOUSE_COLLAPSE, 0, 1);
    }
    GameCameraShakeStart(0, 5, 1, gExploShakeVector, 0, 0);
    EGSDisplaySetFlashTime(10);
    ParticleFireWaveDeath();
    DamageKillAllPeople(gPlayerOffset, DAMAGE_KIND_FIRE);
    if (!gMissionFailed) {
        LevelMissionFailed(INWHOUSE_PARAM_ESCAPE, -1, FAILED_PARAM);
    }
}

static void InwhouseStartMusic(void) {
    SysPlaySong(0, SONG_INWHOUSE, 0, 0);
}

void iInwhouseInit(s32 mode) {
    int i;
    s32 count;

    EGSDisplayInitTextureAnimation(mFireTexAnim1Dst, mFireTexAnim1Frames, 8, 3, 0);
    EGSDisplayInitTextureAnimation(mFireTexAnim2Dst, mFireTexAnim2Frames, 8, 3, 0);
    InterfaceStartCountdownAfterGameCam(INWHOUSE_SECONDS, 0, InwhouseTimerEndCallback);
    gLevelAlerted = 1;
    npcSetLevelAlert();
    SaveObjectivesNTimersReinit(&mInwhouseObjectives, 0);
    LevelObjectiveAdd(OBJ_FIND_ELEVATOR, -1);
    if (gObjectives != NULL) {
        count = gObjectives->count;
        for (i = 0; i < count; i++) {
            if (gObjectives != NULL) {
                gObjectives->unk24 |= 1 << i;
            }
        }
    }
    if (mode == LEVEL_MODE_RESTART) {
        InwhouseStartMusic();
    } else {
        gSysMovieDoneCallback = InwhouseStartMusic;
    }
    gUsingSndBigFire = 1;
    gDefaultLevelDmgFX = DMGFX_FIRE;
}

static void WhouseUpdateCachesText(void) {
    StringObjectiveObjectsRemaining2(mCachesObjectiveText, mCachesObjectiveFmt, gRemainingMsg, (char *)mEmptyString,
                                     mCachesTagged, mCacheCount);
}

/* The player shot Erikson: warn him once. */
static void WhouseDamagedCallback(s16 id, s16 by) {
    if (by == gPlayerOffset && !mEriksonHitReported && id == gLevelSpecificNpcID) {
        mEriksonHitReported = 1;
        SysPlayXA(XA_ERIKSON_HIT, 0, 1);
    }
}

/* Erikson killed before he gave up the codes. */
static void WhouseDestroyedCallback(s16 id, s16 by) {
    if (id == gLevelSpecificNpcID && !(gameObjectsInfo[id].runtime->flags0 & GOBJ_FLAG0_USED)) {
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        }
        if (gObjectives != NULL) {
            gObjectives->unk14 |= OBJ_BIT(OBJ_INTERROGATE_ERIKSON);
        }
        LevelMissionFailed(WHOUSE_PARAM_ERIKSON, XA_ERIKSON_KILLED, FAILED_PARAM);
    }
}

static s32 WhouseEOLCallback(void) {
    if (!gMissionFailed && gObjectives != NULL && (gObjectives->completed & OBJ_BIT(OBJ_TAG_CACHES))) {
        if (gObjectives->completed & OBJ_BIT(OBJ_INTERROGATE_ERIKSON)) {
            SysPlayXA(XA_WHOUSE_DONE, 0, 1);
            return 1;
        }
    }
    if (gMissionFailed) {
        StringMissionFailedMsg();
    } else {
        LevelObjectivesIncomplete(gObjectivesIncompleteMsg);
    }
    return 0;
}

/* A viral cache was tagged. */
static void WhouseTagCacheCallback(s16 id) {
    int type;

    type = GOBJ_TYPE(id);
    if (type == TYPE_VIRAL_CACHE) {
        mCachesTagged++;
        if (mCachesTagged < mCacheCount) {
            StringInteractObjectsRemaining(mCachesLeftFmt, mCacheCount - mCachesTagged);
            WhouseUpdateCachesText();
            if (mCachesTagged == 1) {
                SysSoundQueueXA(-1, XA_FIRST_CACHE_TAGGED);
                GameSysSetLetterBoxMode(1);
                JoystickDeactivate();
                CASRequestAction(gPlayerOffset, CAS_ACTION_RADIO);
            }
            if (!gMissionFailed) {
                LevelMissionCtrMsg(gCheckpointMsg, 0);
                SaveCreateContinue();
            }
        } else {
            WhouseUpdateCachesText();
            SysSoundQueueXA(-1, XA_ALL_CACHES_TAGGED);
            GameSysSetLetterBoxMode(1);
            JoystickDeactivate();
            CASRequestAction(gPlayerOffset, CAS_ACTION_RADIO);
            LevelObjectiveComplete(OBJ_TAG_CACHES);
        }
    }
}

/* Power switch: turns off every electric fence segment. */
static s32 WhouseSwitchCallback(s16 id) {
    int type;
    int i;

    type = GOBJ_TYPE(id);
    if (type == TYPE_FENCE_SWITCH || type == TYPE_FENCE_SWITCH2) {
        gElectricFenceFlag = 0;
        for (i = 0; i < gLevelGameObjCount; i++) {
            if (GOBJ_TYPE(i) == TYPE_FENCE) {
                SysPostMessage(MSG_UNLOCK, 4, id, i, 0, 0, 0, 0);
            }
        }
        LevelObjectiveComplete(OBJ_FENCES_OFF);
        return 0;
    }
    return 3;
}

/* Erikson's trigger: the meeting movie. */
static void WhouseSpecialObjectCallback(s16 id) {
    s32 ref;

    ref = gameObjectsInfo[id].refId;
    if (!gMissionFailed && ref == gLevelSpecificNpcID) {
        ObjectDoMovieEx("TEMP", MSG_MOVIE_DONE, id, id);
        LevelMissionCtrMsg("MOVIE OF MEETING", 0);
    }
}

static void WhouseMovieDoneCallback(void) {
    GameObjectRuntime *erikson;

    ObjectTeleportPlayer(mMeetingTeleportId, 0x51);
    GameCameraRequestCutToBehind();
    CASRequestAction(gLevelSpecificNpcID, CAS_ACTION_COWER);
    erikson = gameObjectsInfo[gLevelSpecificNpcID].runtime;
    erikson->flags0 |= GOBJ_FLAG0_USED;
    erikson->flags23 |= GOBJ_FLAG23_DISABLE_OFFSCREEN;
    LevelObjectiveComplete(OBJ_INTERROGATE_ERIKSON);
}

static char *WhouseLockedStringCallback(void) {
    return " ";
}

static void *WhouseUseStringCallback(s16 id, s16 kind) {
    if (kind == USE_KIND_INTERACT) {
        if (GOBJ_TYPE(id) != TYPE_VIRAL_CACHE) {
            return mEriksonStr;
        }
        return " ";
    }
    if (kind == USE_KIND_SWITCH) {
        return gPowerSwitchMsg;
    }
    return NULL;
}

void iWhouseInit(void) {
    int i;
    int bit;
    int type;
    GameObjectRuntime *rt;
    s32 count;

    mMeetingTeleportId = -1;
    mUnused = 0;
    mCacheCount = 0;
    mCachesTagged = 0;
    mEriksonHitReported = 0;
    gLevelAlerted = 1;
    npcSetLevelAlert();
    mWhouseObjectives.primaryTexts[OBJ_TAG_CACHES] = mCachesObjectiveText;
    SaveObjectivesNTimersReinit(&mWhouseObjectives, 0);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_INTERROGATE_ERIKSON, -1);
        LevelObjectiveAdd(OBJ_FENCES_OFF, -1);
        LevelObjectiveAdd(OBJ_TAG_CACHES, -1);
        LevelObjectiveAdd(OBJ_FIND_WAREHOUSE, -1);
        if (gObjectives != NULL) {
            count = gObjectives->count;
            for (bit = 0; bit < count; bit++) {
                if (gObjectives != NULL) {
                    gObjectives->unk24 |= 1 << bit;
                }
            }
        }
    }
    DamageSetDamagedCallback(WhouseDamagedCallback);
    DamageSetDestroyedCallback(WhouseDestroyedCallback);
    LevelSetEOLCallback(WhouseEOLCallback);
    UseSetLevSpecObjCallback(WhouseTagCacheCallback);
    UseSetSwitchCallback(WhouseSwitchCallback);
    ObjectSetSpecialObjectCallback(WhouseSpecialObjectCallback);
    ObjectSetMovieDoneCallback(WhouseMovieDoneCallback);
    SetLockedStringCallback(WhouseLockedStringCallback);
    SetUseStringCallback(WhouseUseStringCallback);
    for (i = 0; i < gLevelGameObjCount; i++) {
        rt = gameObjectsInfo[i].runtime;
        type = GOBJ_TYPE(i);
        if (type == TYPE_VIRAL_CACHE) {
            mCacheCount++;
            if (mCacheCount == 1) {
                EGSDisplayRegisterSnifferAnim(rt->anim);
            }
            if (rt->flags0 & GOBJ_FLAG0_USED) {
                mCachesTagged++;
            }
        } else if (type == TYPE_FENCE_SWITCH || type == TYPE_FENCE_SWITCH2) {
            if (rt->flags0 & GOBJ_FLAG0_USED) {
                gElectricFenceFlag = 0;
            }
        }
    }
    WhouseUpdateCachesText();
    if (gLevelSpecificNpcID != -1) {
        if (gameObjectsInfo[gLevelSpecificNpcID].runtime->unk20[2] == GOBJ_NPC_STATE_NPC) {
            gLevelSpecificNpcName = mEriksonStr;
            mMeetingTeleportId = gameObjectsInfo[gLevelSpecificNpcID].refId;
        }
    }
    gDefaultLevelDmgFX = DMGFX_DEFAULT;
}

/*
 * Movement state of an object (GameObjectRuntime.move, 0x1B8 bytes): the fields used here of
 * movement.c's MovementInfo.
 */
typedef struct MovementState {
    /* 0x00 */ VECTOR pos;
    /* 0x10 */ VECTOR delta;
    /* 0x20 */ VECTOR vel;
    /* 0x30 */ VECTOR accel;
} MovementState;

typedef struct MovementBasicInfo {
    /* 0x00 */ MovementState cur;
    /* 0x40 */ MovementState next;
} MovementBasicInfo;

typedef struct MovementInfo {
    /* 0x000 */ MovementBasicInfo translation;
    /* 0x080 */ MovementBasicInfo rotation;
    /* 0x100 */ u8 frozen;
    /* 0x101 */ u8 gravity;
    /* 0x102 */ u8 unk102[6];
    /* 0x108 */ u8 moved;
    /* 0x109 */ u8 unk109[0x23];
    /* 0x12C */ s32 unk12C; /* height */
    /* 0x130 */ u8 unk130[0x74];
    /* 0x1A4 */ u32 edgeFlags;
} MovementInfo;

#define MOVE(gobj) ((MovementInfo *)(gobj)->move)

s32 PathGetVelocity(GameObjectRuntime *gobj);
void PathGetPoint(GameObjectRuntime *gobj, s32 index, VECTOR *out);
s32 PathSetupEX(GameObjectRuntime *gobj, u8 force);
void MatrixNormal_0(EGSFrame *in, EGSFrame *out);
s32 MovementRemoveGobj(GameObjectRuntime *gobj);
s32 MovementAddGobj(GameObjectRuntime *gobj);
void MovementGobjInit(GameObjectRuntime *gobj, s32 a, s32 b, s32 c, s32 d);
void CobjAddCollisionBoxGobj(GameObjectRuntime *gobj, s32 a, s32 b, s32 c, s32 d);
void CobjRemoveCollisionBoxGobj(GameObjectRuntime *gobj);
void LevelCreateGOBJ(s16 id, s32 *hmdBlocks); /* init.ovl */
void PhysicsGobjBasicInit(GameObjectRuntime *gobj, s32 a, s32 b);
void CollisionGobjBasicInit(GameObjectRuntime *gobj, s32 a, s32 b, s32 c, s32 d, s32 e);

/* Platform state: GameObjectRuntime.flags1 bits 0-2, flags0 counts the shake ticks. */
enum {
    PLATFORM_IDLE,
    PLATFORM_SHAKING, /* touched: rocks for a while */
    PLATFORM_TIPPING, /* tips over */
    PLATFORM_FALLING,
    PLATFORM_DONE     /* came to rest, out of the movement list */
};
#define PLATFORM_HAS_PATH 0x80 /* flags1 */
#define PLATFORM_STATE(m) ((m)->flags1 & 7)
#define PLATFORM_SET_STATE(m, s) ((m)->flags1 = ((m)->flags1 & 0xF8) | (s))

/* Nearly zero, for the "has it stopped" check. */
#define IN_RANGE(x) ((u32)((x) + 0x2000) <= 0x4000)

static inline u8 PlatformIsStopped(MovementInfo *move) {
    if (((move->moved && (move->edgeFlags & 0x100000)) || !move->gravity) && IN_RANGE(move->translation.cur.vel.vx) &&
        IN_RANGE(move->translation.cur.vel.vy) && IN_RANGE(move->translation.cur.vel.vz)) {
        return 1;
    }
    return 0;
}

/* Collapsing platform: shakes when stepped on, then tips over and falls. */
void PLATFORMObjDispatch(SysMsg *msg) {
    GameObjectRuntime *m;
    MovementInfo *move;
    VECTOR v;
    VECTOR w;
    VECTOR d;
    s32 limit;
    s32 z;
    u8 done;
    EGSFrame *frame;

    m = gameObjectsInfo[msg->to].runtime;
    switch (msg->id) {
    case MSG_UPDATE:
        move = MOVE(m);
        if (move == NULL) {
            break;
        }
        done = 0;
        if (PLATFORM_STATE(m) == PLATFORM_SHAKING) {
            m->flags0++;
            if (m->flags1 & PLATFORM_HAS_PATH) {
                limit = (double)PathGetVelocity(m); /* (sic) the original converts through double */
            } else {
                limit = 13;
            }
            if (m->flags0 >= limit) {
                PLATFORM_SET_STATE(m, PLATFORM_TIPPING);
                v.vx = v.vy = 0;
                v.vz = 0x16C16;
                MOVE(m)->rotation.next.accel.vx += v.vx;
                MOVE(m)->rotation.next.accel.vy += v.vy;
                MOVE(m)->rotation.next.accel.vz += v.vz;
                PathGetPoint(m, 1, &v);
                MOVE(m)->unk12C = m->unk04 = v.vy;
            } else if (m->flags0 & 1) {
                z = 0x4FA4F;
                if (m->flags0 & 2) {
                    z = -0x4FA4F;
                }
                w.vz = z;
                w.vx = w.vy = 0;
                MOVE(m)->rotation.next.accel.vx += w.vx;
                MOVE(m)->rotation.next.accel.vy += w.vy;
                MOVE(m)->rotation.next.accel.vz += w.vz;
            }
        } else if (PLATFORM_STATE(m) == PLATFORM_TIPPING && move->translation.cur.pos.vy < move->unk12C + 75) {
            v = move->translation.cur.accel;
            w = MOVE(m)->rotation.cur.accel;
            if ((u32)v.vy <= 10000 && w.vz == 0) {
                PLATFORM_SET_STATE(m, PLATFORM_FALLING);
                d.vx = d.vy = 0;
                d.vz = -0xE38E3;
                MOVE(m)->rotation.next.accel.vx += d.vx;
                MOVE(m)->rotation.next.accel.vy += d.vy;
                MOVE(m)->rotation.next.accel.vz += d.vz;
            }
        } else if (PLATFORM_STATE(m) == PLATFORM_FALLING) {
            if (PlatformIsStopped(MOVE(m))) {
                frame = m->anim->frame;
                done = 1;
                frame->matrix.m[0][1] = 0;
                frame->matrix.m[2][1] = 0;
                frame->matrix.m[1][0] = 0;
                frame->matrix.m[1][2] = 0;
                MatrixNormal_0(frame, frame);
                PLATFORM_SET_STATE(m, PLATFORM_DONE);
                MovementRemoveGobj(m);
            }
        }
        if (!done) {
            SysPostMessage(MSG_UPDATE, 4, m->id, m->id, 0, 0, 0, 0);
        }
        break;
    case MSG_TOUCH:
        if (PLATFORM_STATE(m) == PLATFORM_IDLE) {
            m->flags0 = 0;
            PLATFORM_SET_STATE(m, PLATFORM_SHAKING);
            MovementAddGobj(m);
            SysPostMessage(MSG_UPDATE, 4, m->id, m->id, 0, 0, 0, 0);
        }
        break;
    case MSG_ONSCREEN:
        if (PLATFORM_STATE(m) < PLATFORM_TIPPING) {
            m->flags0 = 0;
            m->unk04 = gExeTick;
        }
        CobjAddCollisionBoxGobj(m, 1, 0, 1, 1);
        break;
    case MSG_OFFSCREEN:
        CobjRemoveCollisionBoxGobj(m);
        break;
    case MSG_INIT:
        m->npcState = 0;
        LevelCreateGOBJ(m->id, NULL);
        PathSetupEX(m, 1);
        if (m->move != NULL) {
            m->flags1 |= PLATFORM_HAS_PATH;
        } else {
            m->flags1 &= (u8)~PLATFORM_HAS_PATH;
        }
        m->flags0 = 0;
        m->flags1 &= 0xF8;
        m->anim->unk00[9] = 0x40;
        MovementGobjInit(m, 0, 0, 0, 0);
        PhysicsGobjBasicInit(m, 0x2000, 1);
        CollisionGobjBasicInit(m, MOVE(m)->translation.cur.pos.vy, 0x666, 0x800, 1, 0xC00);
        break;
    }
}
