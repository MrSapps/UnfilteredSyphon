#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "weapon.h"
#include "level.h"
#include "system.h"
#include "gameobj.h"
#include "gobj.h"
#include "joystick.h"
#include "npc.h"
#include "strings.h"

/*
 * museum.ovl holds the level code for MUSEUM and MUSEUM2 (iMuseumInit, iMuseum2Init),
 * plus the falling plane and breakable window dispatchers.
 */

/* Object types (gameObjectsModelInfo[].type) of these levels */
#define MUSEUM_TYPE_KEYPAD 0x1C
#define MUSEUM_TYPE_PATH_SWITCH 0x22      /* MUSEUM: meeting trigger; MUSEUM2: Aramov movie trigger */
#define MUSEUM_TYPE_ELEVATOR_SWITCH 0x41
#define MUSEUM_TYPE_PLANE_ANCHOR 0x44     /* the two cables the plane hangs from */
#define MUSEUM_TYPE_PHAGAN 0x4C
#define MUSEUM_TYPE_BIG_EXHIBIT 0x56      /* drawn from far away */
#define MUSEUM_TYPE_KEYCARD 0x63
#define MUSEUM_TYPE_CAMERA 0x77

/* Objectives (museumObjectiveTexts) and parameters */
#define OBJ_SHADOW_PHAGAN 0
#define OBJ_FIND_CARDKEYS 1
#define OBJ_CAPTURE_PHAGAN 2
#define OBJ_CAPTURE_BOTH 3
#define PARAM_NOT_SPOTTED 0   /* MUSEUM */
#define PARAM_PHAGAN_ALIVE 0  /* MUSEUM2 */
#define PARAM_ARAMOV_ALIVE 1

/* Object message ids (SysMsg.id), shared by every dispatcher */
#define MSG_INIT 2
#define MSG_DEACTIVATE 5
#define MSG_ACTIVATE 6
#define MSG_UPDATE 10      /* per-tick update, reposted by the object itself */
#define MSG_KILLED 13
#define MSG_TOGGLE 20
#define MSG_CALL 35        /* elevator */
#define MSG_SAVE_STATE 41  /* data[0]: where to store it */
#define MSG_RESTORE_STATE 42

/* GameObjectRuntime.flags0 bits */
#define GOBJ_ON 0x02
#define GOBJ_MOVING 0x08
#define GOBJ_USED 0x20
#define GOBJ_ACTIVE 0x40
#define GOBJ_DEAD 0x80
/* GameObjectRuntime.flags23 bits */
#define GOBJ_ALWAYS_ACTIVE 0x01
#define GOBJ_DESTROYED 0x02  /* also keeps it hidden */
/* GameObjectRuntime.npcState */
#define GOBJ_KIND_PLANE 3
#define GOBJ_KIND_9 9
#define GOBJ_KIND_WINDOW 10

/* MuseumAnim.lightAttr */
#define ANIM_LIGHT_FIXED 0x10 /* low 4 bits: brightness */
#define ANIM_LIGHT_TERRAIN 0x40
/* MuseumAnim.flags2 */
#define ANIM_FAR_VISIBLE 0x20
/* PathState.collFlags */
#define COLL_ON_STEEP 0x100000

/* falling plane states (MOVER_STATE) */
#define PLANE_HANGING 0
#define PLANE_RELEASED 1
#define PLANE_FALLING 2
#define PLANE_DOWN 4

/* XA tracks */
#define XA_BENTON_DOWN 0x35
#define XA_LOCK_HINT 0x36
#define XA_CARDKEY_HINT 0x37
#define XA_ARAMOV_DIED 0x41
#define XA_PHAGAN_DIED 0x42
#define XA_MUSEUM2_DONE 0x43
#define XA_ARAMOV_SURRENDERS 0x45
#define XA_SPOTTED 0x47
#define XA_MEETING_OVER 0x49

#define SND_AMBIENT 0x0C /* SysPlaySong */
#define SND_RUMBLE 0x18
#define DAMAGE_EXPLOSION 0x11
#define CAS_ACTION_FLEE 0x25
#define CAS_ACTION_WATCH 0x5B
#define CAS_ACTION_SURRENDER 0x60
#define NPC_FLAG_SURRENDERED 0x1000000 /* NPCInfo.flags */
#define PLANE_CRUSH_RADIUS 0x180
#define ARAMOV_SHOOTS_DELAY 0x17C /* ticks after the movie before Aramov shoots Phagan */

#define TEX_ANIM_COUNT 6
#define TEX_ANIM_FRAMES 9
#define ARAMOV_TAUNT_COUNT 10


/* Mission briefing shown while the level loads (init.ovl reads it through gBriefings). */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **objectives;
} Briefing;


static char *museumBriefingText[2] = {
    "AGENCY DIRECTIVE:\n\nYour mission is to shadow industrialist Jonathan Phagan, the founder and "
    "president of Pharcom Industries.  We know that he's meeting tonight with Rhoemer, and that he "
    "was involved with the incident in DC.\n",
    "You must follow him unnoticed and record the meeting.  If any guard spots you, the mission "
    "will be over.  Kill if you have to, but kill silently.  After observing the meeting, capture "
    "Phagan alive for further questioning.",
};
Briefing museumBriefings = {
    {"New York City", "PHARCOM Exposition Center", "08:25 19:00\n"}, 2, museumBriefingText,
};
static char *museumObjectiveTexts[4] = {
    "Shadow Phagan to secret meeting",
    "Find security cardkeys",
    "Capture Phagan alive",
    "Capture Aramov and Phagan alive",
};
static char *museumParameterTexts[1] = {
    "Do not allow yourself to be spotted until you reach the meeting.  Do not shoot Phagan.",
};
static char *museum2BriefingText[2] = {
    "INCOMING FROM LIAN:\n\nGabe, Aramov has Phagan in the dinosaur exhibit.  She's going to kill "
    "him after she gets the information she's looking for.  She wants to know about something "
    "called Syphon Filter.  \n",
    "Our orders are to capture Phagan alive, so you've got to stop her.  Plus, Markinson just "
    "radioed - you're not to kill Aramov either.  You've got to bring them both in alive.  Good luck.",
};
Briefing museum2Briefings = {
    {"New York City", "PHARCOM Exposition Center", "08:25 19:15\n"}, 2, museum2BriefingText,
};
static char *museum2ParameterTexts[2] = {"Do not allow Phagan to die", "Do not kill Aramov"};
static char *bentonName = "Benton";
static char *gateControlPanelText = "Gate Control Panel";
/* MUSEUM2 animated textures: VRAM x, y of each target and of its 9 frames */
static s16 texAnimTargets[TEX_ANIM_COUNT][2] = {
    {0x1C0, 0x20}, {0x1C0, 0x40}, {0x1C0, 0x60}, {0x1C0, 0x80}, {0x1C0, 0xA0}, {0x1C0, 0xC0},
};
static s16 texAnimFrames[TEX_ANIM_COUNT][TEX_ANIM_FRAMES * 2] = {
    {0x1D0, 0x00, 0x1D0, 0x20, 0x1D0, 0x40, 0x1D0, 0x60, 0x1D0, 0x80, 0x1D0, 0xA0, 0x1D0, 0xC0, 0x1D0, 0xE0, 0x1E0, 0x00},
    {0x1D0, 0x00, 0x1D0, 0x20, 0x1D0, 0x40, 0x1D0, 0x60, 0x1D0, 0x80, 0x1D0, 0xA0, 0x1D0, 0xC0, 0x1D0, 0xE0, 0x1E0, 0x00},
    {0x1D0, 0x00, 0x1D0, 0x20, 0x1D0, 0x40, 0x1D0, 0x60, 0x1D0, 0x80, 0x1D0, 0xA0, 0x1D0, 0xC0, 0x1D0, 0xE0, 0x1E0, 0x00},
    {0x1D0, 0x00, 0x1D0, 0x20, 0x1D0, 0x40, 0x1D0, 0x60, 0x1D0, 0x80, 0x1D0, 0xA0, 0x1D0, 0xC0, 0x1D0, 0xE0, 0x1E0, 0x00},
    {0x1D0, 0x00, 0x1D0, 0x20, 0x1D0, 0x40, 0x1D0, 0x60, 0x1D0, 0x80, 0x1D0, 0xA0, 0x1D0, 0xC0, 0x1D0, 0xE0, 0x1E0, 0x00},
    {0x1D0, 0x00, 0x1D0, 0x20, 0x1D0, 0x40, 0x1D0, 0x60, 0x1D0, 0x80, 0x1D0, 0xA0, 0x1D0, 0xC0, 0x1D0, 0xE0, 0x1E0, 0x00},
};
static LevelObjectives museumObjectives = {4, museumObjectiveTexts, 1, museumParameterTexts};
static LevelObjectives museum2Objectives = {4, museumObjectiveTexts, 2, museum2ParameterTexts};
/* XA tracks of the Aramov taunts */
static s32 aramovTauntXA[ARAMOV_TAUNT_COUNT] = {0x122, 0x187, 0x123, 0x186, 0x188, 0x125, 0x18E, 0x18B, 0x120, 0x189};

static u32 tauntIndex;         /* next of aramovTauntXA */
static TargetInfo targetInfo;  /* shared by the falling plane and the windows */
static s16 stealthMoverId;     /* path object that is moved aside once Phagan's meeting is over */
static u8 lockHintPlayed;      /* XA_LOCK_HINT played */
static u8 phaganShot;

extern void *gHitNPCCallback;

typedef struct TexAnim {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ u8 w; /* VRAM rect copied each frame */
    /* 0x09 */ u8 h;
} TexAnim;

/* Path/physics state hanging off GameObjectRuntime+0x0C */
typedef struct PathState {
    /* 0x000 */ VECTOR cur; /* cur.vy is the progress along the path */
    /* 0x010 */ u8 unk010[0x10];
    /* 0x020 */ s32 velX;
    /* 0x024 */ s32 velY;
    /* 0x028 */ s32 velZ;
    /* 0x02C */ u8 unk02C[0xC4];
    /* 0x0F0 */ VECTOR push; /* angular, applied by the movement update */
    /* 0x100 */ u8 frozen;
    /* 0x101 */ u8 gravity;
    /* 0x102 */ u8 unk102[6];
    /* 0x108 */ u8 moved;
    /* 0x109 */ u8 unk109[0x23];
    /* 0x12C */ s32 endProgress;
    /* 0x130 */ u8 unk130[0x44];
    /* 0x174 */ s32 point;
    /* 0x178 */ u8 unk178[4];
    /* 0x17C */ s32 active;
    /* 0x180 */ u8 unk180[0x24];
    /* 0x1A4 */ u32 collFlags;
} PathState;

typedef struct MuseumAnim {
    /* 0x00 */ u8 unk00[9];
    /* 0x09 */ u8 lightAttr;
    /* 0x0A */ u8 flags2;
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ EGSFrame *frame;
    /* 0x10 */ GameObjectModel *model;
    /* 0x14 */ u8 unk14[4];
    /* 0x18 */ s32 cachedLight; /* recomputed when 0 */
} MuseumAnim;

/* GameObjectRuntime as seen by the moving objects of this level */
typedef struct MuseumMover {
    /* 0x00 */ u8 flags0;
    /* 0x01 */ u8 flags1; /* low 3 bits: state */
    /* 0x02 */ s16 id;
    /* 0x04 */ s32 sector;
    /* 0x08 */ MuseumAnim *anim;
    /* 0x0C */ PathState *path;
    /* 0x10 */ void *cas;
    /* 0x14 */ u8 unk14[4];
    /* 0x18 */ GameObjectHealth *healthInfo;
    /* 0x1C */ struct NPCInfo *npc;
    /* 0x20 */ u8 flags20;
    /* 0x21 */ u8 drawRange;
    /* 0x22 */ u8 kind;
    /* 0x23 */ u8 flags23;
} MuseumMover;

/* Objects per display sector */
typedef struct ActivationList {
    /* 0x00 */ s32 count;
    /* 0x04 */ GameObjectInfo **infos;
} ActivationList;

#define MOVER_STATE(m) ((m)->flags1 & 7)
#define MOVER_SET_STATE(m, s) ((m)->flags1 = ((m)->flags1 & 0xF8) | (s))
#define IN_RANGE(x) ((u32)((x) + 0x2000) <= 0x4000)

static inline u8 PathIsStopped(PathState *path) {
    if (((path->moved && (path->collFlags & COLL_ON_STEEP)) || !path->gravity) && IN_RANGE(path->velX) &&
        IN_RANGE(path->velY) && IN_RANGE(path->velZ)) {
        return 1;
    }
    return 0;
}

extern ActivationList *objActivationList;
extern VECTOR gExploDir;


s32 PathGetNumPoints(MuseumMover *m);
void PathSetPositionToPoint(MuseumMover *m, s32 point);
void ObjectSetAmbientSndIdxCallback(s32 (*cb)());
TexAnim *EGSDisplayInitTextureAnimation(void *a, void *b, s32 c, s32 d, s32 e);
void NPCCombatModeCallback(void (*cb)());
void NPCSetAwarenessLevel(GameObjectRuntime *rt, s32 level, s32 arg2, s32 arg3);
void SysSoundQueueXA(s32 arg0, s32 track);
void NPCShootHostage(s16 id);
void NPCDropGun(s16 id);
void SndSysCheckXADoneCallback(s32 arg);
void MovementAddGobj(MuseumMover *m);
s32 EGSDisplayGetAnimSector(MuseumAnim *anim);
void CobjAddBulletCollisionBoxGobj(MuseumMover *m, s32 a, s32 b, s32 c);
void CobjAddCollisionBoxGobj(MuseumMover *m, s32 a, s32 b, s32 c, s32 d);
void CobjRemoveBulletCollisionBoxGobj(MuseumMover *m);
void CobjRemoveCollisionBoxGobj(MuseumMover *m);
void PathGetPoint(MuseumMover *m, s32 arg1, VECTOR *out);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR *a, VECTOR *b, s32 *dist);
void DamageGOBJ(s32 arg0, s16 from, s16 to, s32 amount, s32 type);
void ParticleSmoke(s32 arg0, VECTOR *pos, VECTOR *dir, s32 arg3, s32 arg4);
void MovementRemoveGobj(MuseumMover *m);
void MovementGobjInit(MuseumMover *m, s32 a, s32 b, s32 c, s32 d);
void PhysicsGobjBasicInit(MuseumMover *m, s32 a, s32 b);
void CollisionGobjBasicInit(MuseumMover *m, s32 a, s32 b, s32 c, s32 d, s32 e);
void TargetInitGobj(MuseumMover *m, void *info, s32 a, s32 b);
void LevelCreateGOBJ(s16 id, s32 hmd); /* init.ovl */
/* museum passes no movement vector ($a3 is left unset) */
void EGSFrameSetPosition(EGSFrame *frame, s32 arg1, VECTOR *pos);
void PlaneFallSetup(MuseumMover *m, s16 id);
void PathHandleEx(MuseumMover *m, VECTOR *scale, s32 a, s32 b, s32 c, s32 d, s32 *out);
void CobjAddWindowGobj(MuseumMover *m, s32 a, s32 b, s32 c);
void CobjRemoveWindowGobj(MuseumMover *m);
void ObjectMakeMinimumBox(MuseumMover *m, s32 w, s32 h, s32 d); /* init.ovl */
extern VECTOR gObjPathScaleVector;
void WeaponDrop(GameObjectRuntime *rt, s32 arg1);
void WeaponSetTaserHitNpcCallback(void (*cb)());
void SysExeTickQueueTimer(void (*cb)(s32), s32 ticks, s32 arg);

#define START_TEX_ANIM(n) \
    (EGSDisplayInitTextureAnimation(texAnimTargets[n], texAnimFrames[n], TEX_ANIM_FRAMES, 0x3C, n)->h = 0x20)

static void MuseumEndStealth(void);
static void Museum2AramovShootsPhagan(s32 arg0);
static void Museum2QueueTaunt(void);
static void MuseumPlayerSpotted(s16 reason);

static void MuseumStartTexAnim0(void) {
    START_TEX_ANIM(0);
}

static void MuseumStartTexAnim5(void) {
    START_TEX_ANIM(5);
}

static void MuseumStartTexAnim1(void) {
    START_TEX_ANIM(1);
}

static void MuseumStartTexAnim3(void) {
    START_TEX_ANIM(3);
}

static void MuseumStartTexAnim2(void) {
    START_TEX_ANIM(2);
}

/* The level goes on alert: stop watching for the player being spotted. */
static void MuseumEndStealth(void) {
    s32 ref;

    ref = gameObjectsInfo[stealthMoverId].refId;
    if (ref != -1) {
        SysPostMessage(MSG_TOGGLE, 1, stealthMoverId, ref, 0, 0, 0, 0);
    }
    DamageSetDamagedCallback(NULL);
    NPCCombatModeCallback(NULL);
    WeaponSetWeaponFiredCallback(NULL);
    npcSetLevelAlert();
}

/* Player was spotted: Phagan flees and the mission fails. */
static void MuseumPlayerSpotted(s16 reason) {
    GameObjectRuntime *phagan;

    MuseumEndStealth();
    if (!gMissionFailed && (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_SHADOW_PHAGAN)))) {
        phagan = gameObjectsInfo[gLevelSpecificNpcID].runtime;
        if (phagan->healthInfo->health > 0) {
            *(u8 *)&gameObjectsInfo[phagan->id].flags24 = 4; /* low byte only: gameobj.h has flags24 as a u16 */
            CASRequestAction(phagan->id, CAS_ACTION_FLEE);
            phagan->npc->nameMsgId = 0x50;
            NPCSetAwarenessLevel(phagan, 2, 1, 0);
        }
        if (gObjectives != NULL) {
            gObjectives->unk14 |= 1 << OBJ_SHADOW_PHAGAN;
        }
        LevelMissionFailed(reason, XA_SPOTTED, 0);
    }
}

static void MuseumDamagedCallback(s16 id, s16 by) {
    if (by == gPlayerOffset && !gMissionFailed && id == gLevelSpecificNpcID) {
        MuseumPlayerSpotted(0);
    }
}

static void MuseumDestroyedCallback(s16 id, s16 by) {
    if (!gMissionFailed && id == gLevelSpecificNpcID) {
        MuseumPlayerSpotted(0);
    } else if (id == gLevelSpecificNpcID2) {
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        }
        SysSoundQueueXA(-1, XA_BENTON_DOWN);
        GameSysSetLetterBoxMode(1);
        JoystickDeactivate();
        CASRequestAction(gPlayerOffset, CAS_ACTION_WATCH);
    }
}

static s32 MuseumEOLCallback(void) {
    if (gMissionFailed) {
        LevelObjectivesIncomplete(gObjectivesIncompleteMsg);
        return 0;
    }
    return 1;
}

static void MuseumCombatModeCallback(s16 id) {
    if (!gMissionFailed && id == gLevelSpecificNpcID) {
        SysExeTickQueueTimer((void (*)(s32))MuseumPlayerSpotted, 2, 0);
    }
}

static s32 MuseumSwitchCallback(s16 id) {
    s32 ref;

    if (id != GOBJ_ID_666 &&
        gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == MUSEUM_TYPE_ELEVATOR_SWITCH) {
        ref = gameObjectsInfo[gameObjectsInfo[id].runtime->id].refId;
        if (ref != -1 && !(gameObjectsInfo[ref].runtime->flags0 & GOBJ_MOVING)) {
            SysPostMessage(MSG_CALL, 3, id, ref, 0, 0, 0, 0);
        }
        return 2;
    }
    return 3;
}

static s32 MuseumQuipObjectCallback(s16 id) {
    s32 ref;
    u8 ret;

    ref = gameObjectsInfo[id].refId;
    ret = 1;
    if (ref != -1) {
        ret = (*(s32 *)gameObjectsInfo[ref].runtime & (GOBJ_USED | GOBJ_ON)) != GOBJ_USED; /* word load of flags0 */
    }
    return ret;
}

static void MuseumSpecialObjectCallback(s16 id) {
    if (!gMissionFailed) {
        gameObjectsInfo[gLevelSpecificNpcID].runtime->flags23 |= GOBJ_DESTROYED;
        ObjectDoMovieEx("MUSEUM", 0x2D, id, id);
    }
}

/* Meeting movie finished: back to the player, Benton is now in play. */
static void MuseumMovieDoneCallback(s16 id) {
    gameObjectsInfo[gLevelSpecificNpcID2].runtime->flags23 &= ~GOBJ_DESTROYED;
    ObjectTeleportPlayer(id, 0xC);
    GameCameraRequestCutToBehind();
    MuseumEndStealth();
    SysPlayXA(XA_MEETING_OVER, 0, 1);
    LevelObjectiveAdd(OBJ_CAPTURE_PHAGAN, -1);
    LevelObjectiveComplete(OBJ_SHADOW_PHAGAN);
}

static s32 MuseumAmbientSoundIndex(void) {
    return SND_AMBIENT;
}

static void *MuseumLockedString(s16 id) {
    if (id == gameObjectsInfo[gLevelSpecificNpcID2].refId && !lockHintPlayed) {
        lockHintPlayed = 1;
        SysPlayXA(XA_LOCK_HINT, 0, 1);
    }
    return gLockCodeRequiredMsg;
}

static void *MuseumUseString(s16 id, s16 kind) {
    if (kind != 4) {
        return NULL;
    }
    if (id != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == MUSEUM_TYPE_KEYPAD) {
        return gateControlPanelText;
    }
    return gElevatorCallSwitchMsg;
}

static void MuseumKeyCallback(s16 id) {
    if (gameObjectsInfo[id].refId == gameObjectsInfo[gLevelSpecificNpcID2].refId) {
        SysPlayXA(XA_CARDKEY_HINT, 0, 1);
        lockHintPlayed = 1;
        LevelObjectiveAdd(OBJ_FIND_CARDKEYS, -1);
    }
    if (gLevelKeycards != gLevelKeycardsTaken) {
        if (!gMissionFailed) {
            LevelMissionCtrMsg(gCheckpointMsg, 0);
            SaveCreateContinue();
        }
    } else {
        LevelObjectiveComplete(1);
    }
}

/* Firing a loud weapon alerts Phagan. */
static void MuseumWeaponFiredCallback(s32 arg0, s16 weapon) {
    if (!gMissionFailed && !((gWeaponInfo[weapon].flags >> 14) & 1)) {
        MuseumPlayerSpotted(0);
    }
}

void iMuseumInit(void) {
    int i;
    s16 type;
    s16 ref;
    s32 bit;
    s32 count;
    s32 point;
    MuseumMover *mover;

    stealthMoverId = -1;
    lockHintPlayed = 0;
    SaveObjectivesNTimersReinit(&museumObjectives, 0);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_SHADOW_PHAGAN, -1);
        if (gObjectives != NULL) {
            count = gObjectives->count;
            for (bit = 0; bit < count; bit++) {
                if (gObjectives != NULL) {
                    gObjectives->unk24 |= 1 << bit;
                }
            }
        }
    }
    SysStopSong(0, SND_AMBIENT);
    DamageSetDestroyedCallback(MuseumDestroyedCallback);
    if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_SHADOW_PHAGAN))) {
        DamageSetDamagedCallback(MuseumDamagedCallback);
        NPCCombatModeCallback(MuseumCombatModeCallback);
        WeaponSetWeaponFiredCallback(MuseumWeaponFiredCallback);
    } else {
        npcSetLevelAlert();
    }
    LevelSetEOLCallback(MuseumEOLCallback);
    UseSetSwitchCallback(MuseumSwitchCallback);
    ObjectSetQuipObjectCallback(MuseumQuipObjectCallback);
    ObjectSetSpecialObjectCallback(MuseumSpecialObjectCallback);
    ObjectSetMovieDoneCallback(MuseumMovieDoneCallback);
    ObjectSetAmbientSndIdxCallback(MuseumAmbientSoundIndex);
    SetLockedStringCallback(MuseumLockedString);
    SetUseStringCallback(MuseumUseString);
    PickupSetKeyCallback(MuseumKeyCallback);
    for (i = 0; i < gLevelGameObjCount; i++) {
        type = GOBJ_TYPE(i);
        if (type == MUSEUM_TYPE_PATH_SWITCH) {
            ref = gameObjectsInfo[i].refId;
            if (ref != -1 && GOBJ_TYPE(ref) != MUSEUM_TYPE_CAMERA && (mover = (MuseumMover *)gameObjectsInfo[ref].runtime) != NULL &&
                mover->kind == GOBJ_KIND_9) {
                if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_SHADOW_PHAGAN))) {
                    mover->flags0 |= 5;
                    point = PathGetNumPoints(mover) - 1;
                    if (mover->path != NULL) {
                        mover->path->active = 1;
                        mover->path->point = point;
                    }
                    PathSetPositionToPoint(mover, point);
                } else {
                    mover->flags0 &= ~5;
                    if (mover->path != NULL) {
                        mover->path->active = 0;
                        mover->path->point = 0;
                    }
                    PathSetPositionToPoint(mover, 0);
                }
                stealthMoverId = i;
            }
        } else if (type == MUSEUM_TYPE_KEYCARD && !lockHintPlayed && (gameObjectsInfo[i].runtime->flags0 & GOBJ_USED)) {
            lockHintPlayed = 1;
        }
    }
    if (gLevelSpecificNpcID != -1) {
        gLevelSpecificNpcName = gPhaganMsg;
        gameObjectsInfo[gLevelSpecificNpcID].runtime->npc->nameMsgId = 9;
        if (gObjectives != NULL && (gObjectives->completed & (1 << OBJ_SHADOW_PHAGAN))) {
            gameObjectsInfo[gLevelSpecificNpcID].runtime->flags23 |= GOBJ_DESTROYED;
        }
    }
    if (gLevelSpecificNpcID2 != -1) {
        gLevelSpecificNpc2Name = bentonName;
        gameObjectsInfo[gLevelSpecificNpcID2].runtime->npc->nameMsgId = 0x32;
        if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_SHADOW_PHAGAN))) {
            gameObjectsInfo[gLevelSpecificNpcID2].runtime->flags23 |= GOBJ_DESTROYED;
        }
    }
    gDefaultLevelDmgFX = 11;
}

static void Museum2PlayXA(s32 track) {
    if (SysSoundIsXAPlaying()) {
        SysStopXA();
    }
    SysPlayXA(track, 0, 1);
}

static void Museum2DestroyedCallback(s16 id, s16 by) {
    if (!gMissionFailed) {
        if (id == gLevelSpecificNpcID) {
            Museum2PlayXA(XA_PHAGAN_DIED);
            if (gObjectives != NULL) {
                gObjectives->unk14 |= 1 << OBJ_CAPTURE_BOTH;
            }
            LevelMissionFailed(PARAM_PHAGAN_ALIVE, -1, 0);
        }
        if (!gMissionFailed && id == gLevelSpecificNpcID2) {
            Museum2PlayXA(XA_ARAMOV_DIED);
            if (gObjectives != NULL) {
                gObjectives->unk14 |= 1 << OBJ_CAPTURE_BOTH;
            }
            LevelMissionFailed(PARAM_ARAMOV_ALIVE, -1, 0);
        }
    }
}

/* Aramov shoots Phagan. */
static void Museum2AramovShootsPhagan(s32 arg0) {
    GameObjectRuntime *aramov;

    if (!phaganShot && (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_CAPTURE_BOTH)))) {
        aramov = gameObjectsInfo[gLevelSpecificNpcID2].runtime;
        phaganShot = 1;
        NPCSetAwarenessLevel(aramov, 2, 1, 0);
        NPCShootHostage(aramov->id);
        gHitNPCCallback = NULL;
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        }
        SysExeTickQueueTimer(Museum2AramovShootsPhagan, 0, 0);
    }
}

static void Museum2AramovTakesHostage(void) {
    NPCInitHostageTaker(gLevelSpecificNpcID2);
    gameObjectsInfo[gLevelSpecificNpcID].runtime->npc->nameMsgId = 9;
    SysExeTickQueueTimer(Museum2AramovShootsPhagan, 0, 0);
    gHitNPCCallback = NULL;
}

/* Aramov gives up. */
static void Museum2AramovSurrenders(void) {
    NPCDropGun(gLevelSpecificNpcID2);
    if (!phaganShot && (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_CAPTURE_BOTH)))) {
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        }
        SysPlayXA(XA_ARAMOV_SURRENDERS, 0, 1);
        gameObjectsInfo[gLevelSpecificNpcID2].runtime->npc->flags |= NPC_FLAG_SURRENDERED;
        CASRequestAction(gLevelSpecificNpcID2, CAS_ACTION_SURRENDER);
        LevelObjectiveComplete(OBJ_CAPTURE_BOTH);
    }
}

/* Aramov tasered. */
static void Museum2TaserCallback(s16 id) {
    if (id == gLevelSpecificNpcID2 && gameObjectsInfo[gLevelSpecificNpcID].runtime->healthInfo->health > 0 &&
        (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_CAPTURE_BOTH)))) {
        Museum2AramovSurrenders();
        Museum2AramovTakesHostage();
    }
}

static s32 Museum2EOLCallback(void) {
    if (!gMissionFailed && gObjectives != NULL && (gObjectives->completed & (1 << OBJ_CAPTURE_BOTH))) {
        SysPlayXA(XA_MUSEUM2_DONE, 0, 1);
        return 1;
    }
    if (gMissionFailed) {
        StringMissionFailedMsg();
    } else {
        LevelObjectivesIncomplete(gObjectivesIncompleteMsg);
    }
    return 0;
}

static void Museum2CombatModeCallback(s16 id) {
    if (id == gLevelSpecificNpcID2) {
        Museum2AramovShootsPhagan(0);
    }
}

/* Play the next Aramov taunt. */
static void Museum2PlayTaunt(void) {
    SysPlayXA(aramovTauntXA[tauntIndex], 0, 1);
    tauntIndex++;
    if (tauntIndex < ARAMOV_TAUNT_COUNT) {
        SysExeTickQueueTimer(SndSysCheckXADoneCallback, 0x14, (s32)Museum2QueueTaunt);
    }
}

static void Museum2QueueTaunt(void) {
    if (!gMissionFailed && (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_CAPTURE_BOTH)))) {
        SysExeTickQueueTimer((void (*)(s32))Museum2PlayTaunt, 1, 0);
    }
}

static void Museum2SpecialObjectCallback(s16 id) {
    if (id != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == MUSEUM_TYPE_PATH_SWITCH) {
        ObjectDoMovieEx("MUSEUM2", 0x2D, id, id);
        return;
    }
    if (SysSoundIsXAPlaying()) {
        SysStopXA();
    }
    tauntIndex = 0;
    Museum2QueueTaunt();
    SysExeTickQueueTimer(Museum2AramovShootsPhagan, ARAMOV_SHOOTS_DELAY, 0);
}

static void Museum2MovieDoneCallback(s16 id) {
    s32 ref;
    GameObjectRuntime *rt;

    ObjectTeleportPlayer(id, 6);
    ref = gameObjectsInfo[id].refId;
    if (ref != -1) {
        rt = gameObjectsInfo[ref].runtime;
        rt->healthInfo->health = -1;
        rt->flags23 |= GOBJ_DESTROYED;
    }
    GameCameraRequestCutToBehind();
}

static void *Museum2LockedString(void) {
    return gLockCodeRequiredMsg;
}

static void *Museum2UseString(s16 id, s16 kind) {
    void *msg;

    msg = NULL;
    if (kind == 4 && id != GOBJ_ID_666 &&
        gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == MUSEUM_TYPE_KEYPAD) {
        msg = gateControlPanelText;
    }
    return msg;
}

static void Museum2KeyCallback(void) {
    if (gLevelKeycards != gLevelKeycardsTaken) {
        if (!gMissionFailed) {
            LevelMissionCtrMsg(gCheckpointMsg, 0);
            SaveCreateContinue();
        }
    } else {
        LevelObjectiveComplete(1);
    }
}

/* Hit callback for Aramov. */
static void Museum2HitNPCCallback(s16 id, s32 flags) {
    if (id == gLevelSpecificNpcID2) {
        if (flags & 0x8100) {
            if (gameObjectsInfo[gLevelSpecificNpcID].runtime->healthInfo->health > 0 &&
                (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_CAPTURE_BOTH)))) {
                Museum2AramovSurrenders();
                Museum2AramovTakesHostage();
            }
        } else if (flags & 1) {
            if (gameObjectsInfo[gLevelSpecificNpcID].runtime->healthInfo->health > 0) {
                Museum2AramovTakesHostage();
            }
        } else {
            Museum2AramovShootsPhagan(0);
        }
    }
}

void iMuseum2Init(void) {
    int i;
    s16 type;
    s32 bit;
    s32 count;
    GameObjectRuntime *phagan;
    GameObjectRuntime *aramov;
    s16 id;

    START_TEX_ANIM(4);
    EGSDisplayQueueInterrupt(MuseumStartTexAnim0, 10, 0);
    EGSDisplayQueueInterrupt(MuseumStartTexAnim5, 20, 0);
    EGSDisplayQueueInterrupt(MuseumStartTexAnim1, 30, 0);
    EGSDisplayQueueInterrupt(MuseumStartTexAnim3, 40, 0);
    EGSDisplayQueueInterrupt(MuseumStartTexAnim2, 50, 0);
    phaganShot = 0;
    SaveObjectivesNTimersReinit(&museum2Objectives, 0);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_FIND_CARDKEYS, -1);
        LevelObjectiveAdd(OBJ_CAPTURE_BOTH, -1);
        if (gObjectives != NULL) {
            count = gObjectives->count;
            for (bit = 0; bit < count; bit++) {
                if (gObjectives != NULL) {
                    gObjectives->unk24 |= 1 << bit;
                }
            }
        }
    }
    if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_CAPTURE_BOTH))) {
        WeaponSetTaserHitNpcCallback(Museum2TaserCallback);
        NPCCombatModeCallback(Museum2CombatModeCallback);
        gHitNPCCallback = Museum2HitNPCCallback;
    }
    DamageSetDestroyedCallback(Museum2DestroyedCallback);
    LevelSetEOLCallback(Museum2EOLCallback);
    ObjectSetSpecialObjectCallback(Museum2SpecialObjectCallback);
    ObjectSetMovieDoneCallback(Museum2MovieDoneCallback);
    SetLockedStringCallback(Museum2LockedString);
    SetUseStringCallback(Museum2UseString);
    PickupSetKeyCallback(Museum2KeyCallback);
    for (i = 0; i < gLevelGameObjCount; i++) {
        type = GOBJ_TYPE(i);
        if (type == MUSEUM_TYPE_PHAGAN) {
            if (gLevelSpecificNpcID == -1) {
                gLevelSpecificNpcID = i;
            }
        } else if (type == MUSEUM_TYPE_BIG_EXHIBIT) {
            ((MuseumAnim *)gameObjectsInfo[i].runtime->anim)->flags2 |= ANIM_FAR_VISIBLE;
            gameObjectsInfo[i].runtime->anim->model->flags |= 0x8000;
        }
    }
    if (gLevelSpecificNpcID != -1) {
        gLevelSpecificNpcName = gPhaganMsg;
        phagan = gameObjectsInfo[gLevelSpecificNpcID].runtime;
        phagan->flags23 |= GOBJ_ALWAYS_ACTIVE;
        aramov = ObjectMatchToRefID(phagan->id, 1);
        id = aramov->id;
        if (id != phagan->id) {
            gLevelSpecificNpcID2 = id;
            gLevelSpecificNpc2Name = gAramovMsg;
            aramov->flags23 |= GOBJ_ALWAYS_ACTIVE;
            if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_CAPTURE_BOTH))) {
                NPCInitHostageTaker(gLevelSpecificNpcID2);
            } else if (aramov->healthInfo->health > 0) {
                CASRequestAction(gLevelSpecificNpcID2, CAS_ACTION_SURRENDER);
                aramov->npc->flags |= NPC_FLAG_SURRENDERED;
                WeaponDrop(aramov, 0);
                *(u8 *)&gameObjectsInfo[aramov->id].flags24 = 0;
            }
        }
    }
    gDefaultLevelDmgFX = 11;
}


#define HALF(x) ((x) >= 0 ? (x) >> 1 : -(-(x) >> 1))

/* Start the plane falling: it drops at the midpoint of the two anchor objects on either side. */
void PlaneFallSetup(MuseumMover *m, s16 id) {
    VECTOR vel;
    VECTOR pos;
    s16 ends[2] = {-1, -1};
    int i;
    s16 tmp;
    GameObjectInfo *a;
    GameObjectInfo *b;
    s32 *ta;
    s32 *tb;

    if (m->id != id) {
        for (i = 0; i < gLevelGameObjCount; i++) {
            if (i != id && i != GOBJ_ID_666 &&
                gameObjectsModelInfo[gameObjectsInfo[i].modelIndex].type == MUSEUM_TYPE_PLANE_ANCHOR) {
                if (ends[0] == -1) {
                    ends[0] = i;
                } else if (ends[1] == -1) {
                    ends[1] = i;
                }
            }
        }
        if (ends[0] < id && id < ends[1]) {
            tmp = ends[0];
            ends[0] = ends[1];
            ends[1] = tmp;
        }
        a = &gameObjectsInfo[ends[0]];
        b = &gameObjectsInfo[ends[1]];
        ta = a->matrix.t;
        tb = b->matrix.t;
        pos.vx = a->matrix.t[0] + b->matrix.t[0];
        pos.vy = a->matrix.t[1] + b->matrix.t[1];
        pos.vz = a->matrix.t[2] + b->matrix.t[2];
        pos.vx = HALF(pos.vx);
        pos.vy = HALF(pos.vy);
        pos.vz = HALF(pos.vz);
        vel.vx = ta[0] - tb[0];
        vel.vy = ta[1] - tb[1];
        vel.vz = ta[2] - tb[2];
        vel.vx *= 1000;
        vel.vy *= 1000;
        vel.vz *= 1000;
    } else {
        vel.vx = (u16)vel.vx;
        vel.vy = (u16)vel.vy;
        vel.vz = (u16)vel.vz;
        pos.vx = (u16)pos.vx;
        pos.vy = (u16)pos.vy;
        pos.vz = (u16)pos.vz;
    }
    SysPlaySong(0, SND_RUMBLE, 0, (s32)&pos);
    MovementAddGobj(m);
    m->path->push.vx += vel.vx;
    m->path->push.vy += vel.vy;
    m->path->push.vz += vel.vz;
    m->sector = EGSDisplayGetAnimSector(m->anim);
}

/* Message handler of the falling plane. */
void TGTMUSEUMObjDispatch(SysMsg *msg) {
    MuseumMover *m;
    MuseumMover *other;
    PathState *path;
    ActivationList *list;
    VECTOR v;
    VECTOR cur;
    VECTOR t;
    s32 dist[2];
    VECTOR p;
    s32 i;
    u8 done;

    m = (MuseumMover *)gameObjectsInfo[msg->to].runtime;
    switch (msg->id) {
    case MSG_ACTIVATE:
        CobjAddBulletCollisionBoxGobj(m, 1, 0, 0);
        CobjAddCollisionBoxGobj(m, 1, 0, 1, 0);
        break;
    case MSG_DEACTIVATE:
        CobjRemoveBulletCollisionBoxGobj(m);
        CobjRemoveCollisionBoxGobj(m);
        break;
    case MSG_UPDATE:
        path = m->path;
        if (path == NULL) {
            break;
        }
        done = 0;
        if (MOVER_STATE(m) == PLANE_RELEASED) {
            MOVER_SET_STATE(m, PLANE_FALLING);
            PathGetPoint(m, 1, &v);
            m->path->endProgress = v.vy;
            PlaneFallSetup(m, msg->from);
        } else if (MOVER_STATE(m) == PLANE_FALLING) {
            cur = path->cur;
            list = &objActivationList[m->sector];
            for (i = 0; i < list->count; i++) {
                other = (MuseumMover *)list->infos[i]->runtime;
                if (((GameObjectRuntime *)other)->healthInfo->health > 0) {
                    t.vx = other->anim->frame->matrix.t[0];
                    t.vy = other->anim->frame->matrix.t[1];
                    t.vz = other->anim->frame->matrix.t[2];
                    t.vy = -t.vy;
                    EGSGeometry_GetFuzzyDistancePoint2Point(&cur, &t, dist);
                    if (dist[0] < PLANE_CRUSH_RADIUS) {
                        DamageGOBJ(-1, m->id, other->id, 100, DAMAGE_EXPLOSION);
                    }
                }
            }
        } else if (PathIsStopped(m->path)) {
            p.vx = m->anim->frame->matrix.t[0];
            p.vy = m->anim->frame->matrix.t[1];
            p.vz = m->anim->frame->matrix.t[2];
            p.vy = -p.vy;
            ParticleSmoke(-1, &p, &gExploDir, 0x1000, 1);
            done = 1;
            MOVER_SET_STATE(m, PLANE_DOWN);
            MovementRemoveGobj(m);
        }
        if (!done) {
            SysPostMessage(MSG_UPDATE, 4, m->id, m->id, 0, 0, 0, 0);
        }
        break;
    case MSG_RESTORE_STATE:
        p.vx = m->anim->frame->matrix.t[0];
        p.vy = m->anim->frame->matrix.t[1];
        p.vz = m->anim->frame->matrix.t[2];
        p.vy = -p.vy;
        p.vy = *(s32 *)msg->data[0];
        EGSFrameSetPosition(m->anim->frame, 0, &p);
        break;
    case MSG_SAVE_STATE:
        v.vx = m->anim->frame->matrix.t[0];
        v.vy = m->anim->frame->matrix.t[1];
        v.vz = m->anim->frame->matrix.t[2];
        v.vy = -v.vy;
        *(s32 *)msg->data[0] = v.vy;
        break;
    case MSG_INIT:
        LevelCreateGOBJ(m->id, 0);
        m->kind = GOBJ_KIND_PLANE;
        TargetInitGobj(m, &targetInfo, 0, 0);
        m->flags0 &= ~(GOBJ_DEAD | GOBJ_MOVING);
        m->cas = NULL;
        m->anim->lightAttr = ANIM_LIGHT_TERRAIN;
        m->flags1 &= 0xF8;
        MovementGobjInit(m, 0, 0, 0, 0);
        PhysicsGobjBasicInit(m, 0x10000, 1);
        CollisionGobjBasicInit(m, m->path->cur.vy, 0x666, 0x1000, 0x800, 0xC00);
        break;
    }
}

/* Message handler of the breakable windows. */
void TGTMUSEUM2ObjDispatch(SysMsg *msg) {
    MuseumMover *m;
    s32 out;

    m = (MuseumMover *)gameObjectsInfo[msg->to].runtime;
    switch (msg->id) {
    case MSG_UPDATE:
        if (m->path != NULL && (m->flags0 & GOBJ_ACTIVE)) {
            PathHandleEx(m, &gObjPathScaleVector, 1, 1, -1, -1, &out);
            SysPostMessage(MSG_UPDATE, 4, m->id, m->id, 0, 0, 0, 0);
        }
        break;
    case MSG_ACTIVATE:
        m->flags0 |= GOBJ_ACTIVE;
        CobjAddWindowGobj(m, 1, 0, 0);
        if (m->path != NULL) {
            SysPostMessage(MSG_UPDATE, 4, m->id, m->id, 0, 0, 0, 0);
        }
        break;
    case MSG_DEACTIVATE:
        m->flags0 &= ~GOBJ_ACTIVE;
        CobjRemoveWindowGobj(m);
        break;
    case MSG_RESTORE_STATE:
        if (m->healthInfo->health > 0) {
            break;
        }
        m->flags1 |= 0x80;
    case MSG_KILLED:
        if (m->healthInfo->health <= 0 && !(m->flags0 & GOBJ_DEAD)) {
            m->flags0 |= GOBJ_DEAD;
            m->flags23 |= GOBJ_DESTROYED;
        }
        break;
    case MSG_INIT:
        LevelCreateGOBJ(m->id, 0);
        m->kind = GOBJ_KIND_WINDOW;
        TargetInitGobj(m, &targetInfo, 0, 0);
        m->flags0 &= ~(GOBJ_DEAD | GOBJ_ACTIVE | GOBJ_ON);
        m->cas = NULL;
        m->flags1 &= 0x7F;
        m->anim->cachedLight = 0;
        m->anim->lightAttr = ANIM_LIGHT_FIXED | 7;
        m->flags20 |= 0x20;
        ObjectMakeMinimumBox(m, 0x20, 0x10, 0x20);
        break;
    }
}
