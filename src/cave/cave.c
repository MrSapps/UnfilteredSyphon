#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "level.h"
#include "system.h"
#include "gobj.h"
#include "joystick.h"
#include "particle.h"
#include "save.h"
#include "strings.h"
#include "egsdisp.h"
#include "camera.h"
#include "gamecam.h"

/*
 * cave.ovl holds the level code for CAVE, CAVE2 and SILO (iCaveInit, iCave2Init,
 * iSiloInit), plus the falling-object dispatcher used by those levels.
 */

/* Object types (gameObjectsModelInfo[].type) of these levels */
#define CAVE_TYPE_COMPUTER 0x04          /* power room safety computer; GOBJ_USED once used */
#define CAVE_TYPE_SILO_DOOR 0x06         /* opened at load until the missile has launched */
#define CAVE_TYPE_SILO_LIFT 0x0B         /* its top marks how high the launch exhaust reaches */
#define CAVE_TYPE_ELEVATOR_CALL 0x1B
#define CAVE_TYPE_ELEVATOR_PANEL 0x1C
#define CAVE_TYPE_POWER_SWITCH 0x1D
#define CAVE_TYPE_LAUNCH_FIRE 0x30       /* exhaust fire, shown at launch */
#define CAVE_TYPE_LAUNCH_SMOKE 0x36      /* fire (path start 1) or smoke, fades out at launch */
#define CAVE_TYPE_TRIGGER 0x5F           /* linked to the missile: launch trigger; else the silo marker */
#define CAVE_TYPE_MISSILE 0x6C           /* R-9 Devyatka */
#define CAVE_TYPE_ELEVATOR_CALL_B 0x79
#define CAVE_TYPE_ELEVATOR_PANEL_B 0x7A
#define CAVE_TYPE_POWER_SWITCH_B 0x7C

/* Objectives (caveObjectiveTexts) and parameters (siloParameterTexts) */
#define OBJ_DESTROY_POWER_ROOM 0
#define OBJ_FIND_SILO 1
#define OBJ_RETRIEVE_CODES 2
#define OBJ_ACCESS_COMPUTER 3
#define OBJ_ELIMINATE_RHOEMER 4
#define PARAM_DONT_SHOOT_MISSILE 0
#define PARAM_CODES_BEFORE_LAUNCH 1
#define PARAM_COMPUTER_IN_TIME 2

/* Object message ids (SysMsg.id), shared by every dispatcher */
#define MSG_INIT 2
#define MSG_DEACTIVATE 5
#define MSG_ACTIVATE 6
#define MSG_UPDATE 10      /* per-tick update, reposted by the object itself */
#define MSG_TRIGGER 18     /* player in reach / triggered */
#define MSG_TOGGLE 20
#define MSG_OPEN 24
#define MSG_TOUCHED 26     /* collided with the player */
#define MSG_UNLOCK 27
#define MSG_RESTORE_STATE 42

/* GameObjectRuntime.flags0 bits */
#define GOBJ_MOVING 0x08
#define GOBJ_USED 0x20
/* GameObjectRuntime.flags23 bits */
#define GOBJ_ALWAYS_ACTIVE 0x01
#define GOBJ_DESTROYED 0x02  /* also keeps it hidden */
#define GOBJ_FLAGS23_4 0x04
/* GameObjectInfo.flags24 */
#define GOBJINFO_ENABLED 0x20 /* special object armed */
/* GameObjectRuntime.npcState */
#define GOBJ_KIND_NPC 2
#define GOBJ_KIND_FALLING 6

/* CaveAnim.lightAttr */
#define ANIM_LIGHT_TERRAIN 0x40
/* CaveAnim.flags2 */
#define ANIM_FAR_VISIBLE 0x20
/* CaveMoveInfo.collFlags */
#define COLL_ON_STEEP 0x100000

/* XA tracks */
#define XA_NO_POWER_HINT 0x0C
#define XA_CAVE2_DONE 0x12
#define XA_DONT_SHOOT_MISSILE 0x30
#define XA_RHOEMER_TAUNT 0x71
#define XA_LAUNCHED_WITHOUT_CODES 0x72
#define XA_COMPUTER_TOO_LATE 0x73
#define XA_COMMAND_COMPUTER 0x74
#define XA_LAUNCH_WARNING 0x75

#define SND_RUMBLE 0x18 /* SysPlaySong: falling rocks, missile launch */
#define DAMAGE_EXPLOSION 0x11
#define DAMAGE_CRUSHED 0xF
#define CAS_ACTION_WATCH 0x5B

#define LAUNCH_DELAY_TICKS 0x4B0  /* from entering the silo to the launch warning */
#define COMPUTER_COUNTDOWN 180    /* seconds to reach the command computer after the launch */
#define FALLING_CHAIN_DELAY 10    /* ticks between falling objects without a path speed */

/* Camera shake (GameCameraShakeStart, gamecam.c), 0x44 bytes. */
typedef struct GameCamShake {
    /* 0x00 */ u8 active;
    /* 0x04 */ s32 magnitude; /* <0: until stopped */
    /* 0x08 */ s32 rate;
    /* 0x0C */ VECTOR axis;
    /* 0x1C */ EGSFrame *frame;
    /* 0x20 */ EGSFrame ownFrame;
} GameCamShake;

/* Path/movement state hanging off GameObjectRuntime+0x0C. */
typedef struct CaveMoveInfo {
    /* 0x000 */ VECTOR pos;
    /* 0x010 */ u8 unk10[0x10];
    /* 0x020 */ VECTOR vel;
    /* 0x030 */ u8 unk30[0x40];
    /* 0x070 */ VECTOR accel; /* next tick's */
    /* 0x080 */ u8 unk80[0x81];
    /* 0x101 */ u8 gravity;
    /* 0x102 */ u8 unk102[6];
    /* 0x108 */ u8 moved;
    /* 0x109 */ u8 unk109[0x23];
    /* 0x12C */ s32 floorY;
    /* 0x130 */ u8 unk130[0x74];
    /* 0x1A4 */ u32 collFlags;
} CaveMoveInfo;

typedef struct CaveAnim {
    /* 0x00 */ u8 unk00[9];
    /* 0x09 */ u8 lightAttr;
    /* 0x0A */ u8 flags2;
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ EGSFrame *frame;
    /* 0x10 */ GameObjectModel *model;
} CaveAnim;

typedef struct CaveNPCInfo {
    /* 0x00 */ u8 unk00[0x2C];
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ u8 unk2E[0xA];
    /* 0x38 */ s16 shotInterval; /* ticks between shots */
    /* 0x3A */ u8 unk3A[7];
    /* 0x41 */ u8 unk41;
} CaveNPCInfo;

/* GameObjectRuntime as seen by the falling objects, the silo missile and Rhoemer. */
typedef struct CaveRuntime {
    /* 0x00 */ u8 flags0;
    /* 0x01 */ u8 flags1; /* falling objects: low 3 bits state, 0x80 has a path */
    /* 0x02 */ s16 id;
    /* 0x04 */ s32 typeData; /* falling object: tick it starts to fall; missile: top of its path */
    /* 0x08 */ CaveAnim *anim;
    /* 0x0C */ CaveMoveInfo *move;
    /* 0x10 */ u8 unk10[8];
    /* 0x18 */ GameObjectHealth *healthInfo;
    /* 0x1C */ CaveNPCInfo *npc;
    /* 0x20 */ u8 unk20;
    /* 0x21 */ u8 drawRange; /* in 32-unit steps */
    /* 0x22 */ u8 kind;
    /* 0x23 */ u8 flags23;
} CaveRuntime;

/* flags1 of the falling objects */
#define FALLING_HAS_PATH 0x80
#define FALLING_IDLE 0
#define FALLING_DROPPING 2
#define FALLING_DOWN 4
#define FALLING_STATE(rt) ((rt)->flags1 & 7)
#define FALLING_SET_STATE(rt, s) ((rt)->flags1 = ((rt)->flags1 & 0xF8) | (s))


/* Mission briefing shown while the level loads (init.ovl reads it through gBriefings). */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **objectives;
} Briefing;


static char *caveBriefingText[2] = {
    "INCOMING FROM LIAN:\n\nGabe, you're almost there.  According to Aramov, there's a series of mining "
    "tunnels you'll have to find your way through to reach the silo.\n",
    "The whole site has become seismically unstable due to the explosions topside.  Watch out for "
    "cave-ins, and hostiles.  Rhoemer's men have found an alternate route into the tunnels.  The place "
    "should be crawling with them.",
};
Briefing caveBriefings = {
    {"Almaty, Kazakhstan", "Abandoned Mine", "09:07 20:00\n"}, 2, caveBriefingText,
};
static char *cave2BriefingText[2] = {
    "INCOMING FROM LIAN:\n\nYou've done it!  The entire power grid for the tunnels is off-line, so the "
    "laser fields should be gone.  The silo is now running on emergency back up cells, so you'll still "
    "be able to access the DNA computers when you get there.\n",
    "You should have a clear line to the silo from there, if you can find a way out of that power room.  "
    "And bear in mind, that explosion has likely made the entire site even more unstable.  Keep moving.",
};
Briefing cave2Briefings = {
    {"Almaty, Kazakhstan", "Abandoned Mine", "09:07 20:15\n"}, 2, cave2BriefingText,
};
static char *siloBriefingText[2] = {
    "INCOMING FROM LIAN:\n\nThis is bad, very bad.  That Devyatka is primed to launch, and I don't think "
    "we can reverse the countdown.  Our only hope is that you get the disarm codes directly off the hull "
    "of the missile and enter them at a command computer.\n",
    "If you make it, we can get the Syphon Filter DNA sequences, but if not, I think my being infected "
    "is the least of our worries.  Hurry, Gabe.",
};
Briefing siloBriefings = {
    {"Almaty, Kazakhstan", "Missile Silo", "09:07 20:30\n"}, 2, siloBriefingText,
};
static char *caveObjectiveTexts[5] = {
    "Destroy power room",
    "Find missile silo",
    "Retrieve missile destruct codes",
    "Access missile command computer",
    ".", /* replaced by gEliminateRhoemerMsg in the silo */
};
static char *siloParameterTexts[3] = {
    "Do not shoot at the missile",
    "Destruct codes must be retrieved before the missile launches",
    "Command computer must be accessed within 3 minutes after launch",
};
static char *noPowerText = "No Power";                   /* locked-door string (cave) */
static char *powerRelayText = "Power Relay";                /* use string (default switch) */
static char *powerReroutedText = "Power rerouted to elevator"; /* switch thrown status message */
static char *elevatorControlPanelText = "Elevator Control Panel";     /* use string (elevator panels) */
static char *controlPanelText = "Control Panel";              /* use string (kind 1) */
static char *safetyReleasedText = "Safety Released";            /* computer status message */
static char *needMissileCodesText = "Need missile codes";         /* locked-door string (silo) */
static char *missileName = "R-9 Devyatka Missile";       /* use string (silo, kind 3) */
static char *commandComputerText = "Command Computer";           /* use string (silo, kind 1) */
static LevelObjectives caveObjectives = {5, caveObjectiveTexts};                /* cave objectives/timers save info */
static LevelObjectives siloObjectives = {5, caveObjectiveTexts, 3, siloParameterTexts}; /* silo objectives/timers save info */
/* camera shake axes */
static VECTOR shakeAxisWeak = {0, 1, 0, 0};
static VECTOR shakeAxisMedium = {1, 4, 1, 0};
static VECTOR shakeAxisStrong = {2, 8, 2, 0};
static VECTOR shakeAxisLaunch = {9, 9, 9, 0};

static GameCamShake computerShake; /* power room rumble, grows with each computer used */
static GameCamShake fallingShake;  /* rumble while a falling chain comes down */
static s16 fallingTriggered; /* objects of the falling chain in motion */
static s16 fallingLanded;
static u8 computersTotal; /* power room computers */
static u8 computersUsed;
static u8 powerRerouted;    /* elevator power switch thrown */
static u8 lockedHintPlayed; /* XA_NO_POWER_HINT played */
static s32 exhaustKillHeight; /* the player below this height burns in the launch exhaust */
static s16 bossDeathCamId;    /* game-cam trigger played when Rhoemer dies */
static s16 siloMissileId;
static s16 commandDoorId;     /* unlocked by the destruct codes; the boss fight movie plays at it */
static s16 launchTriggerId;   /* special object (linked to the missile) that starts the launch movie */
static u8 missileHitWarned;   /* XA_DONT_SHOOT_MISSILE played */
static u8 missileLaunched;
static u8 launchMovieRunning;
static u8 rhoemerTauntPlayed; /* XA_RHOEMER_TAUNT played */

/* main.exe */
extern s32 gExeTick;
extern u8 gExploDir[];
extern u8 gEliminateRhoemerMsg[];
extern void (*gGameCamScriptEndCallback)(void);
void GameCameraShakeStart(void *state, s32 ticks, s32 arg2, void *vec, s32 arg4, s32 arg5);
void GameCameraShakeModifyMagnitude(void *state, void *vec);
void GameCameraShakeStop(void *state);
void GameCamCheckScriptCamDoneCallback(s32 arg);
s32 LevelDoEOL(u8 force);
s32 LevelGetPathInfo(s32 id, s32 *start, s32 *path);
void SysSoundQueueXA(s32 arg0, s32 track);
void SysSetSongVolPan(s32 arg0, s32 song, void *from, s32 vol, s32 pan);
void SysExeTickQueueTimer(void (*cb)(s32), s32 ticks, s32 arg);
void SndSysCheckXADoneCallback(s32 arg);
void StringContactMeiXingMsg(void);
void DamageGOBJ(s32 arg0, s16 id, s16 by, s16 amount, s32 kind);
void GSActivateGameObject(GameObjectRuntime *rt, void *camera, s32 arg2);
void ParticleExplosion(s16 id, VECTOR *pos, void *dir, s32 size, s32 arg4);
void ParticleSmoke(s32 id, VECTOR *pos, void *dir, s32 size, s32 arg4);
s32 ParticleFireFade(s16 id);
s32 PathGetVelocity(CaveRuntime *rt);
s32 PathGetNumPoints(CaveRuntime *rt);
void PathGetPoint(CaveRuntime *rt, s32 index, VECTOR *out);
void PathSetPositionToPoint(CaveRuntime *rt, s32 index);
void PathSetupEX(CaveRuntime *rt, s32 arg1);
void MovementAddGobj(CaveRuntime *rt);
void MovementRemoveGobj(CaveRuntime *rt);
void MovementGobjInit(CaveRuntime *rt, s32 a, s32 b, s32 c, s32 d);
void PhysicsGobjBasicInit(CaveRuntime *rt, s32 a, s32 b);
void CobjAddBulletCollisionBoxGobj(CaveRuntime *rt, s32 a, s32 b, s32 c);
void CobjAddCollisionBoxGobj(CaveRuntime *rt, s32 a, s32 b, s32 c, s32 d);
void CobjRemoveBulletCollisionBoxGobj(CaveRuntime *rt);
void CobjRemoveCollisionBoxGobj(CaveRuntime *rt);
void CollisionGobjBasicInit(CaveRuntime *rt, s32 a, s32 b, s32 c, s32 d, s32 e);
/* cave passes no movement vector ($a3 is left unset) */
void EGSFrameSetPosition(EGSFrame *frame, s32 arg1, VECTOR *pos);
void LevelCreateGOBJ(s16 id, s32 hmd); /* init.ovl */

/* Start a chain of falling objects, each one later than the previous. */
static void FallingStartChain(CaveRuntime *rt) {
    CaveRuntime *first;
    s32 next;
    s32 tick;
    s32 delay;

    tick = gExeTick;
    rt->typeData = tick;
    SysPlaySong(0, SND_RUMBLE, (s32)rt, 0);
    SysPostMessage(MSG_UPDATE, 4, rt->id, rt->id, 0, 0, 0, 0);
    first = rt;
    while ((next = gameObjectsInfo[rt->id].refId) != -1) {
        rt = (CaveRuntime *)gameObjectsInfo[next].runtime;
        if (rt->flags1 & FALLING_HAS_PATH) {
            delay = PathGetVelocity(rt);
        } else {
            delay = FALLING_CHAIN_DELAY;
        }
        tick += delay;
        rt->typeData = tick;
        fallingTriggered++;
        SysPostMessage(MSG_UPDATE, 4, first->id, next, 0, 0, 0, 0);
    }
    GameCameraShakeStart(0, tick - gExeTick + fallingTriggered, 1, &shakeAxisStrong, 0, 0);
}

static s32 CaveComputerCallback(void) {
    switch (++computersUsed) {
    case 1:
        TextStatusMessage(safetyReleasedText, 0);
        GameCameraShakeStart(&computerShake, -1, 1, &shakeAxisWeak, 0, 0);
        SysPlaySong(0, SND_RUMBLE, 0, 0);
        break;
    case 2:
        TextStatusMessage(safetyReleasedText, 0);
        GameCameraShakeModifyMagnitude(&computerShake, &shakeAxisMedium);
        break;
    case 3:
        LevelDoEOL(0);
        break;
    }
    return 0;
}

static s32 CaveSwitchCallback(s16 id) {
    GameObjectRuntime *rt;
    int type;
    s16 target;

    rt = gameObjectsInfo[id].runtime;
    if (id != GOBJ_ID_666) {
        type = gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type;
    } else {
        type = GOBJ_ID_666;
    }
    if (type == CAVE_TYPE_POWER_SWITCH || type == CAVE_TYPE_POWER_SWITCH_B) {
        target = rt->id;
        SysPostMessage(MSG_UNLOCK, 3, target, gameObjectsInfo[gameObjectsInfo[target].refId].runtime->id, 0, 0, 0, 0);
        powerRerouted = 1;
        TextStatusMessage(powerReroutedText, 0);
        return 0;
    }
    return 3;
}

static s32 CaveQuipObjectCallback(s16 id) {
    s32 ref;
    u8 alive;

    ref = gameObjectsInfo[id].refId;
    alive = 1;
    if (ref != -1) {
        alive = gameObjectsInfo[ref].runtime->healthInfo->health > 0;
    }
    return alive;
}

static void CaveSpecialObjectCallback(s16 id) {
    LevelObjectiveAdd(OBJ_DESTROY_POWER_ROOM, id);
}

static void *CaveLockedString(void) {
    if (!powerRerouted && !lockedHintPlayed) {
        lockedHintPlayed = 1;
        SysSoundQueueXA(-1, XA_NO_POWER_HINT);
        StringContactMeiXingMsg();
    }
    return noPowerText;
}

static void *CaveUseString(s16 id, s16 kind) {
    int type;

    if (kind == 1) {
        return controlPanelText;
    }
    if (kind == 4) {
        type = GOBJ_TYPE(id);
        if (type == CAVE_TYPE_ELEVATOR_CALL || type == CAVE_TYPE_ELEVATOR_CALL_B) {
            return gElevatorCallSwitchMsg;
        }
        if (type == CAVE_TYPE_ELEVATOR_PANEL || type == CAVE_TYPE_ELEVATOR_PANEL_B) {
            return elevatorControlPanelText;
        }
        return powerRelayText;
    }
    return NULL;
}

void iCaveInit(void) {
    int i;
    int type;

    computersTotal = 0;
    computersUsed = 0;
    fallingTriggered = 1;
    fallingLanded = 0;
    powerRerouted = 0;
    lockedHintPlayed = 0;
    SaveObjectivesNTimersReinit(&caveObjectives, 0);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_FIND_SILO, -1);
    }
    UseSetComputerCallback(CaveComputerCallback);
    UseSetSwitchCallback(CaveSwitchCallback);
    ObjectSetQuipObjectCallback(CaveQuipObjectCallback);
    ObjectSetSpecialObjectCallback(CaveSpecialObjectCallback);
    SetLockedStringCallback(CaveLockedString);
    SetUseStringCallback(CaveUseString);
    for (i = 0; i < gLevelGameObjCount; i++) {
        type = GOBJ_TYPE(i);
        if (type == CAVE_TYPE_COMPUTER) {
            computersTotal++;
            if (gameObjectsInfo[i].runtime->flags0 & GOBJ_USED) {
                computersUsed++;
            }
        }
    }
    gDefaultLevelDmgFX = 11;
}

static s32 Cave2EOLCallback(void) {
    SysPlayXA(XA_CAVE2_DONE, 0, 1);
    return 1;
}

static void *Cave2UseString(s16 id, s16 kind) {
    void *msg;

    msg = NULL;
    if (kind == 4) {
        msg = gElevatorCallSwitchMsg;
    }
    return msg;
}

void iCave2Init(void) {
    fallingTriggered = 1;
    fallingLanded = 0;
    SaveObjectivesNTimersReinit(&caveObjectives, 0);
    LevelObjectiveAdd(OBJ_FIND_SILO, -1);
    LevelSetEOLCallback(Cave2EOLCallback);
    SetUseStringCallback(Cave2UseString);
    gDefaultLevelDmgFX = 11;
}

static void SiloCountdownExpired(void) {
    if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_ACCESS_COMPUTER))) {
        LevelMissionFailed(PARAM_COMPUTER_IN_TIME, XA_COMPUTER_TOO_LATE, 0);
    }
}


static void SiloLaunchEffects(void) {
    int i;
    int type;

    for (i = 0; i < gLevelGameObjCount; i++) {
        type = GOBJ_TYPE(i);
        if (type == CAVE_TYPE_LAUNCH_FIRE) {
            gameObjectsInfo[i].runtime->flags23 &= ~GOBJ_DESTROYED;
            gameObjectsInfo[i].runtime->flags23 |= GOBJ_ALWAYS_ACTIVE;
            GSActivateGameObject(gameObjectsInfo[i].runtime, gCamera->display, 0);
        }
        if (type == CAVE_TYPE_LAUNCH_SMOKE) {
            gameObjectsInfo[i].runtime->flags23 |= GOBJ_DESTROYED;
        }
    }
    GameCameraShakeStart(0, 0x140, 1, &shakeAxisLaunch, 0, 0);
}

static void SiloFadeEffects(s32 unused) {
    int i;
    int type;
    s32 start;
    s32 path;
    s32 burning;

    for (i = 0; i < gLevelGameObjCount; i++) {
        type = GOBJ_TYPE(i);
        if (type == CAVE_TYPE_LAUNCH_SMOKE) {
            LevelGetPathInfo(i, &start, &path);
            if (start == 1) {
                burning = ParticleFireFade(i);
            } else {
                burning = ParticleSmokeFade(i);
            }
            if (burning == 0) {
                gameObjectsInfo[i].runtime->flags23 |= GOBJ_DESTROYED;
            }
        }
    }
}

void SiloMissileStart(s16 id) {
    CaveRuntime *rt;
    VECTOR pos;

    rt = (CaveRuntime *)gameObjectsInfo[id].runtime;
    rt->flags0 |= GOBJ_MOVING;
    MovementAddGobj(rt);
    PathGetPoint(rt, PathGetNumPoints(rt) - 1, &pos);
    rt->typeData = pos.vy;
    SysPlaySong(0, SND_RUMBLE, (s32)rt, 0);
    SiloLaunchEffects();
    SysPostMessage(MSG_UPDATE, 4, id, id, 0, 0, 0, 0);
}


static const VECTOR missileClimbVel = { 0, 0x100, 0, 0 }; /* missile climb per tick */

void SiloMissileAction(CaveRuntime *rt) {
    VECTOR pos;

    pos.vx = rt->anim->frame->matrix.t[0];
    pos.vy = rt->anim->frame->matrix.t[1];
    pos.vz = rt->anim->frame->matrix.t[2];
    pos.vy = -pos.vy;
    if (!(gExeTick & 3)) {
        pos.vy -= 0x20;
        ParticleExplosion(rt->id, &pos, gExploDir, 0x1000, 0);
        pos.vy -= 0x120;
        ParticleExplosion(rt->id, &pos, gExploDir, 0x800, 0);
    }
    if (rt->typeData > pos.vy) {
        rt->move->accel.vx += missileClimbVel.vx;
        rt->move->accel.vy += missileClimbVel.vy;
        rt->move->accel.vz += missileClimbVel.vz;
        SysPostMessage(MSG_UPDATE, 4, rt->id, rt->id, 0, 0, 0, 0);
        SysSetSongVolPan(0, SND_RUMBLE, rt, -1, -1);
    } else {
        rt->flags23 = (rt->flags23 & ~GOBJ_FLAGS23_4) | GOBJ_DESTROYED;
        rt->flags0 &= ~GOBJ_MOVING;
        MovementRemoveGobj(rt);
        SysStopSong(0, SND_RUMBLE);
    }
}

/* Missile launch: anyone still under it burns, then the countdown starts. */
static void SiloMissileLaunch(void) {
    VECTOR pos;
    s32 burned;
    GameObjectHealth *health;

    if (!missileLaunched && !launchMovieRunning && gameObjectsInfo[siloMissileId].runtime->healthInfo->health > 0) {
        pos = ((CaveRuntime *)gObjPlayer)->move->pos;
        burned = pos.vy < exhaustKillHeight;
        if (burned) {
            health = ((CaveRuntime *)gObjPlayer)->healthInfo;
            DamageGOBJ(-1, gPlayerOffset, gPlayerOffset, health->armor + health->health, DAMAGE_EXPLOSION);
            ParticleFireWaveDeath();
        }
        missileLaunched = 1;
        if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_RETRIEVE_CODES))) {
            LevelMissionFailed(PARAM_CODES_BEFORE_LAUNCH, XA_LAUNCHED_WITHOUT_CODES, 0);
        } else if (!burned) {
            InterfaceStartCountdown(COMPUTER_COUNTDOWN, 0, SiloCountdownExpired);
        }
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        }
        SiloFadeEffects(0);
        SiloMissileStart(siloMissileId);
    }
}

static void SiloLaunchCountdown(s32 unused) {
    SiloFadeEffects(0);
    SysPlayXA(XA_LAUNCH_WARNING, 0, 1);
    SysExeTickQueueTimer(SndSysCheckXADoneCallback, 0x14, (s32)SiloMissileLaunch);
}

static void SiloStartLaunchTimer(void) {
    SysExeTickQueueTimer(SiloLaunchCountdown, LAUNCH_DELAY_TICKS, 0);
}


static void SiloRhoemerSpottedCallback(s16 id) {
    if (!rhoemerTauntPlayed && id == gLevelSpecificNpcID) {
        rhoemerTauntPlayed = 1;
        SysPlayXA(XA_RHOEMER_TAUNT, (s32)gameObjectsInfo[id].runtime, 0);
    }
}

static void SiloShowRhoemer(void) {
    gameObjectsInfo[gLevelSpecificNpcID].runtime->flags23 &= ~GOBJ_DESTROYED;
}

static void SiloDamagedCallback(s16 id, s16 by) {
    if (by == gPlayerOffset && !missileHitWarned && id != GOBJ_ID_666 &&
        gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == CAVE_TYPE_MISSILE) {
        missileHitWarned = 1;
        SysPlayXA(XA_DONT_SHOOT_MISSILE, 0, 1);
    }
}

static void SiloBossCamDone(void) {
    gGameCamScriptEndCallback = NULL;
    LevelDoEOL(0);
}

static void SiloDestroyedCallback(s16 id) {
    VECTOR pos; /* never filled in */
    GameObjectHealth *health;

    if (id == gLevelSpecificNpcID2 && !gDeviceDetonated) {
        gGameCamScriptEndCallback = SiloBossCamDone;
        SysPostMessage(MSG_TRIGGER, SYS_MSG_IMMEDIATE, gPlayerOffset, bossDeathCamId, 0, 0, 0, 0);
        return;
    }
    if (id != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == CAVE_TYPE_MISSILE) {
        gDeviceDetonated = 1;
        LevelMissionFailed(PARAM_DONT_SHOOT_MISSILE, -1, 0);
        ParticleFireWaveDeath();
        ObjectBigExplosionFX(id, &pos, 0x1000, 5, 10);
        health = ((CaveRuntime *)gObjPlayer)->healthInfo;
        DamageGOBJ(-1, gPlayerOffset, gPlayerOffset, health->armor + health->health, DAMAGE_EXPLOSION);
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        }
        SysExeTickQueueTimer(SiloLaunchCountdown, 0, 0);
        SysExeTickQueueTimer((void (*)(s32))SiloMissileLaunch, 0, 0);
    }
}

static void SiloBossMovie(void) {
    ObjectDoMovieEx("TEMP", 0x2D, commandDoorId, commandDoorId);
    LevelMissionCtrMsg("MOVIE FOR FINAL RHOEMER BOSS FIGHT", 0);
}

static void SiloQueueBossMovie(void) {
    SysExeTickQueueTimer((void (*)(s32))SiloBossMovie, 2, 0);
}

static s32 SiloCommandComputerCallback(void) {
    if (!gMissionFailed) {
        InterfaceCountdownAbort();
        SysSoundQueueXA(-1, XA_COMMAND_COMPUTER);
        GameSysSetLetterBoxMode(1);
        JoystickDeactivate();
        CASRequestAction(gPlayerOffset, CAS_ACTION_WATCH);
        SysExeTickQueueTimer(SndSysCheckXADoneCallback, 0x14, (s32)SiloQueueBossMovie);
    }
    return 0;
}

static void SiloCodesRetrievedCallback(s16 id) {
    GameObjectInfo *info;

    if (!gMissionFailed) {
        SysPostMessage(MSG_UNLOCK, SYS_MSG_IMMEDIATE, id, commandDoorId, 0, 0, 0, 0);
        info = &gameObjectsInfo[launchTriggerId];
        info->flags24 &= ~GOBJINFO_ENABLED;
        SaveInternalTimer(SysExeTickGetTimerTicks(SiloLaunchCountdown));
        LevelObjectiveComplete(OBJ_RETRIEVE_CODES);
    }
}

static s32 SiloQuipObjectCallback(s16 id) {
    s32 ok;

    ok = 1;
    if (gameObjectsInfo[id].refId != -1 && (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_RETRIEVE_CODES)))) {
        ok = 0;
    }
    return ok;
}

static void SiloLaunchMovie(void) {
    ObjectDoMovieEx("TEMP", 0x2D, launchTriggerId, launchTriggerId);
    LevelMissionCtrMsg("MOVIE OF RHOEMER FIRING MISSILE", 0);
}

static void SiloSpecialObjectCallback(s16 id) {
    if (id == launchTriggerId && !gMissionFailed && !missileLaunched) {
        launchMovieRunning = 1;
        SysExeTickQueueTimer(SiloLaunchCountdown, 0, 0);
        SysExeTickQueueTimer(SndSysCheckXADoneCallback, 0, 0);
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        }
        SysExeTickQueueTimer((void (*)(s32))SiloLaunchMovie, 2, 0);
    }
}

static void SiloMovieDoneCallback(s16 id) {
    int type;

    type = GOBJ_TYPE(id);
    if (type == CAVE_TYPE_TRIGGER) {
        launchMovieRunning = 0;
        SysExeTickQueueTimer((void (*)(s32))SiloMissileLaunch, 1, 0);
        SysExeTickQueueTimer((void (*)(s32))SiloShowRhoemer, 2, 0);
        return;
    }
    gameObjectsInfo[gLevelSpecificNpcID2].runtime->flags23 &= ~GOBJ_DESTROYED;
    SaveInternalTimer(0);
    LevelObjectiveAdd(OBJ_ELIMINATE_RHOEMER, -1);
    LevelObjectiveComplete(OBJ_ACCESS_COMPUTER);
}

/* The silo's use-string callback. */
static void *SiloUseString(s16 id, s16 kind) {
    void *msg;

    if (kind == 4) {
        return gElevatorCallSwitchMsg;
    }
    if (kind == 1) {
        return commandComputerText;
    }
    msg = NULL;
    if (kind == 3) {
        msg = missileName;
    }
    return msg;
}

static void *SiloLockedString(void) {
    return needMissileCodesText;
}

void iSiloInit(void) {
    s32 timer;
    GameObjectInfo *silo;
    GameObjectInfo *info;
    CaveRuntime *rt;
    CaveRuntime *npc;
    int i;
    int type;
    s32 ref;

    exhaustKillHeight = 0;
    launchTriggerId = -1;
    siloMissileId = -1;
    missileHitWarned = 0;
    commandDoorId = -1;
    bossDeathCamId = -1;
    SaveObjectivesNTimersReinit(&siloObjectives, (s32)&timer);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_RETRIEVE_CODES, -1);
        LevelObjectiveAdd(OBJ_ACCESS_COMPUTER, -1);
        if (gObjectives != NULL) {
            gObjectives->unk24 |= (1 << PARAM_DONT_SHOOT_MISSILE) | (1 << PARAM_CODES_BEFORE_LAUNCH) |
                                  (1 << PARAM_COMPUTER_IN_TIME);
        }
    }
    siloObjectives.primaryTexts[4] = (char *)gEliminateRhoemerMsg;
    silo = NULL;
    DamageSetDamagedCallback(SiloDamagedCallback);
    DamageSetDestroyedCallback(SiloDestroyedCallback);
    UseSetComputerCallback(SiloCommandComputerCallback);
    UseSetLevSpecObjCallback(SiloCodesRetrievedCallback);
    ObjectSetQuipObjectCallback(SiloQuipObjectCallback);
    ObjectSetSpecialObjectCallback(SiloSpecialObjectCallback);
    ObjectSetMovieDoneCallback(SiloMovieDoneCallback);
    SetLockedStringCallback(SiloLockedString);
    SetUseStringCallback(SiloUseString);
    missileLaunched = gObjectives != NULL ? gObjectives->completed & (1 << OBJ_ACCESS_COMPUTER) : 0;
    launchMovieRunning = 0;
    rhoemerTauntPlayed = gObjectives != NULL ? gObjectives->completed & (1 << OBJ_ACCESS_COMPUTER) : 0;
    InterfaceSetAddLevelSpecificNPCCallback(SiloRhoemerSpottedCallback);
    for (i = 0; i < gLevelGameObjCount; i++) {
        type = GOBJ_TYPE(i);
        if (type == CAVE_TYPE_SILO_DOOR) {
            if (!missileLaunched) {
                SysPostMessage(MSG_OPEN, 3, i, i, 0, 0, 0, 0);
            }
        } else if (type == CAVE_TYPE_TRIGGER) {
            ref = gameObjectsInfo[i].refId;
            if (ref != -1) {
                if (GOBJ_TYPE(ref) == CAVE_TYPE_MISSILE) {
                    launchTriggerId = i;
                    if (!missileLaunched && (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_RETRIEVE_CODES)))) {
                        info = &gameObjectsInfo[launchTriggerId];
                        info->flags24 |= GOBJINFO_ENABLED;
                    }
                    rt = (CaveRuntime *)gameObjectsInfo[ref].runtime;
                    siloMissileId = ref;
                    rt->anim->flags2 |= ANIM_FAR_VISIBLE;
                    rt->anim->model->flags |= 0x8000;
                    rt->drawRange = 0xFA;
                    rt->flags23 |= GOBJ_FLAGS23_4;
                    MovementGobjInit(rt, 0, 0, 0, 0);
                    PhysicsGobjBasicInit(rt, 0x1000, 0);
                    ref = gameObjectsInfo[ref].refId;
                    if (ref != -1) {
                        commandDoorId = ref;
                        ref = gameObjectsInfo[ref].refId;
                        if (ref != -1) {
                            bossDeathCamId = ref;
                        }
                    }
                }
            } else {
                silo = &gameObjectsInfo[(s16)i];
            }
        } else if (type == CAVE_TYPE_SILO_LIFT) {
            VECTOR pos;

            rt = (CaveRuntime *)gameObjectsInfo[i].runtime;
            PathGetPoint(rt, PathGetNumPoints(rt) - 1, &pos);
            exhaustKillHeight = pos.vy;
        } else if (type == CAVE_TYPE_LAUNCH_FIRE || (type == CAVE_TYPE_LAUNCH_SMOKE && missileLaunched)) {
            gameObjectsInfo[i].runtime->flags23 |= GOBJ_DESTROYED;
        }
    }
    if (gLevelSpecificNpcID != -1) {
        npc = (CaveRuntime *)gameObjectsInfo[gLevelSpecificNpcID].runtime;
        if (npc->kind == GOBJ_KIND_NPC) {
            gLevelSpecificNpcName = gRhoemerMsg;
            npc->healthInfo->health = 0x7FFF;
            npc->flags23 |= GOBJ_DESTROYED;
        }
    }
    if (gLevelSpecificNpcID2 != -1) {
        npc = (CaveRuntime *)gameObjectsInfo[gLevelSpecificNpcID2].runtime;
        if (npc->kind == GOBJ_KIND_NPC) {
            gLevelSpecificNpc2Name = gRhoemerMsg;
            if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_ACCESS_COMPUTER))) {
                npc->flags23 |= GOBJ_DESTROYED;
            }
            npc->npc->shotInterval = 100;
            npc->npc->unk2C = 100;
            npc->npc->unk41 = 0;
        }
    }
    if (silo != NULL && !missileLaunched) {
        if (timer == 0) {
            if (!(silo->flags24 & GOBJINFO_ENABLED)) {
                SysExeTickQueueTimer(GameCamCheckScriptCamDoneCallback, 20, (s32)SiloStartLaunchTimer);
            } else {
                SiloLaunchCountdown(0);
            }
        } else {
            SysExeTickQueueTimer(SiloLaunchCountdown, timer, 0);
        }
    }
    gDefaultLevelDmgFX = 15;
}

/* On the ground (or not on anything) and no longer moving. */
static inline u8 FallingLanded(CaveMoveInfo *move) {
    if ((move->moved && (move->collFlags & COLL_ON_STEEP)) || !move->gravity) {
        if (move->vel.vx >= -0x2000 && move->vel.vx <= 0x2000 &&
            move->vel.vy >= -0x2000 && move->vel.vy <= 0x2000 &&
            move->vel.vz >= -0x2000 && move->vel.vz <= 0x2000) {
            return 1;
        }
    }
    return 0;
}

void FALLINGObjDispatch(SysMsg *msg) {
    VECTOR pt;
    VECTOR pos;
    CaveRuntime *rt;
    CaveRuntime *other;
    CaveMoveInfo *move;
    GameObjectHealth *health;
    s32 ref;
    s16 hp;
    u8 done;
    u8 landed;

    rt = (CaveRuntime *)gameObjectsInfo[msg->to].runtime;
    switch (msg->id) {
    case MSG_UPDATE:
        move = rt->move;
        if (move == NULL) {
            break;
        }
        done = 0;
        if ((u32)gExeTick > (u32)rt->typeData) {
            if (FALLING_STATE(rt) == FALLING_IDLE) {
                FALLING_SET_STATE(rt, FALLING_DROPPING);
                PathGetPoint(rt, 1, &pt);
                MovementAddGobj(rt);
                rt->move->floorY = pt.vy;
            } else if (FALLING_STATE(rt) == FALLING_DROPPING) {
                landed = FallingLanded(move);
                if (!landed) {
                    SysSetSongVolPan(0, SND_RUMBLE, rt, -1, -1);
                } else {
                    FALLING_SET_STATE(rt, FALLING_DOWN);
                    MovementRemoveGobj(rt);
                    PathSetPositionToPoint(rt, 1);
                    done = 1;
                    if (++fallingLanded & 4) {
                        pos.vx = rt->anim->frame->matrix.t[0];
                        pos.vy = rt->anim->frame->matrix.t[1];
                        pos.vz = rt->anim->frame->matrix.t[2];
                        pos.vy = -pos.vy;
                        ParticleSmoke(-1, &pos, gExploDir, 0x1000, 1);
                    }
                    if (fallingTriggered == fallingLanded) {
                        pos.vx = rt->anim->frame->matrix.t[0];
                        pos.vy = rt->anim->frame->matrix.t[1];
                        fallingLanded = 0;
                        fallingTriggered = 1;
                        pos.vz = rt->anim->frame->matrix.t[2];
                        pos.vy = -pos.vy;
                        ParticleSmoke(-1, &pos, gExploDir, 0x1000, 1);
                        GameCameraShakeStop(&fallingShake);
                        SysStopSong(0, SND_RUMBLE);
                    }
                }
            }
        }
        if (!done) {
            SysPostMessage(MSG_UPDATE, 4, rt->id, rt->id, 0, 0, 0, 0);
        }
        break;
    case MSG_TRIGGER:
    case MSG_TOGGLE:
        health = rt->healthInfo;
        if (health->health > 0) {
            health->health = -1;
            ref = gameObjectsInfo[rt->id].refId;
            if (ref != -1) {
                do {
                    other = (CaveRuntime *)gameObjectsInfo[ref].runtime;
                    other->healthInfo->health = -1;
                    ref = gameObjectsInfo[other->id].refId;
                } while (ref != -1);
            }
            GameCameraShakeStart(&fallingShake, -1, 1, &shakeAxisMedium, 0, 0);
            SysExeTickQueueTimer((void (*)(s32))FallingStartChain, (rt->flags1 & FALLING_HAS_PATH) ? PathGetVelocity(rt) : FALLING_CHAIN_DELAY, (s32)rt);
        }
        break;
    case MSG_TOUCHED:
        if (FALLING_STATE(rt) == FALLING_DROPPING) {
            health = ((CaveRuntime *)gObjPlayer)->healthInfo;
            hp = health->health;
            if (hp > 0) {
                DamageGOBJ(-1, rt->id, gPlayerOffset, health->armor + hp, DAMAGE_CRUSHED);
            }
        }
        break;
    case MSG_ACTIVATE:
        CobjAddBulletCollisionBoxGobj(rt, 1, 0, 0);
        CobjAddCollisionBoxGobj(rt, 1, 0, 1, 1);
        break;
    case MSG_DEACTIVATE:
        CobjRemoveBulletCollisionBoxGobj(rt);
        CobjRemoveCollisionBoxGobj(rt);
        break;
    case MSG_INIT:
        rt->kind = 0;
        LevelCreateGOBJ(rt->id, 0);
        PathSetupEX(rt, 1);
        if (rt->move != NULL) {
            rt->flags1 |= FALLING_HAS_PATH;
        } else {
            rt->flags1 &= ~FALLING_HAS_PATH;
        }
        rt->kind = GOBJ_KIND_FALLING;
        rt->anim->lightAttr = ANIM_LIGHT_TERRAIN;
        rt->typeData = 0;
        rt->flags1 &= 0xF8;
        PathGetPoint(rt, 0, &pt);
        MovementGobjInit(rt, 0, (s32)&pt, 0, 0);
        PhysicsGobjBasicInit(rt, 0x2000, 1);
        CollisionGobjBasicInit(rt, rt->move->pos.vy, 0x333, 0x800, 0x800, 0x333);
        break;
    case MSG_RESTORE_STATE:
        if (rt->healthInfo->health <= 0) {
            PathGetPoint(rt, PathGetNumPoints(rt) - 1, &pos);
            EGSFrameSetPosition(rt->anim->frame, 0, &pos);
        }
        break;
    }
}
