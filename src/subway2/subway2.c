#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "level.h"
#include "gobj.h"
#include "strings.h"

/*
 * SUBWAY2: the collapsed terminal. Take the C4 from the explosives cache and plant it on the
 * blocked passage (5 second countdown); once the rubble is blown the CBDC agent linked to the
 * viral bomb comes in (NPCHazmatStart) and the player tags the bomb.
 */

/* Object types specific to this level */
#define SUBWAY2_TYPE_GAS_VALVE 0x24    /* gas mains valve switch */
#define SUBWAY2_TYPE_GAS_VALVE2 0x7B   /* gas mains valve switch, second model */
#define SUBWAY2_TYPE_C4_CACHE 0x57     /* explosives cache: gives the C4 */
#define SUBWAY2_TYPE_PASSAGE 0x58      /* blocked passage: plant the C4 here */
#define SUBWAY2_TYPE_QUIP_TRIGGER 0x5D /* invisible trigger that plays an XA line once */
#define SUBWAY2_TYPE_RUBBLE 0x76       /* rubble the C4 blast destroys */

#define WEAPON_C4 0x18
#define USE_MSG_C4 26 /* gUseMsgs[]: "C4 Explosives" */

/* GameObjectRuntime.flags0 */
#define GOBJ_FLAG_NO_USE 0x10 /* can't be used yet */
#define GOBJ_FLAG_USED 0x20   /* switch thrown / armed */
/* GameObjectRuntime.flags1 of a bomb */
#define BOMB_FLAG_DEFUSED 0x80
/* GameObjectRuntime.flags23 */
#define GOBJ_F23_DISABLED 0x02
/* GameObjectInfo.flags24 */
#define GOBJ_INFO_ACTIVATED 0x20

/* XA lines */
#define XA_BOMB_TAGGED 0x5A
#define XA_SUBWAY2_PASSAGE_BLOWN 0x8F
#define XA_SUBWAY2_GAS_MAINS_CLOSED 0x92
#define XA_SUBWAY2_LEFT_EARLY 0x97 /* left before the bomb was tagged: the bombs go off */
#define XA_SUBWAY2_C4_TAKEN 0x99
#define XA_SUBWAY2_DONE 0x126
#define XA_BOMB_DETONATED 0x82
#define SONG_TRAIN 0x18

/* Objectives */
#define OBJ_FIND_EXPLOSIVES 0
#define OBJ_BLOW_PASSAGE 1
#define OBJ_ELIMINATE_RHOEMER 2

#define LEVEL_INIT_RESTART 3 /* init mode: restarting the level, no intro movie */

/* Mission briefing shown while the level loads (init.ovl reads it through gBriefings). */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **objectives;
} Briefing;


static char *mBriefingText[2] = {
    "INCOMING FROM BENTON:\n\nYou're lucky to be alive. Ten square blocks of downtown D.C. "
    "just sank 20 feet into the ground.  It looks like Rhoemer had the entire subway wired to "
    "explode as part of his escape plan.  \n",
    "It's likely you've cut his time table short, and that he's still down there with you.  "
    "Aramov and Girduex also remain unaccounted for.  Don't let Rhoemer escape that terminal, "
    "and be aware that you're now completely cut off from all reinforcements.",
};
Briefing subway2Briefings = {
    {"Washington DC", "Georgia Street Subway", "08:23 23:45\n"}, 2, mBriefingText,
};
static char *mPrimaryObjectives[3] = {
    "Locate explosives cache",
    "Blow open passage to street and protect CBDC agent",
    ".", /* replaced by gEliminateRhoemerMsg at init */
};
static char *mSecondaryObjectives[2] = {"Do not kill any CBDC agent", "Do not damage any bomb"};
static char *mC4TakenMsg = "C4 taken";
static char *mNeedExplosivesMsg = "Need Explosives";
static char *mBlockedPassageMsg = "Blocked Passage";
static char *mGasMainsMsg = "Gas Mains";
static char *mGasMainsClosedMsg = "Gas Mains Closed";
/* the original .rdata ends in 3 stray bytes (garbage section padding) */
static const char rdataPad0 = 'r', rdataPad1 = 'a', rdataPad2 = 'm';
static LevelObjectives mObjectives = {3, mPrimaryObjectives, 2, mSecondaryObjectives};

static GameObjectRuntime *mBombAgent; /* CBDC agent linked to the viral bomb */
static s16 mPassageId;                /* blocked passage object id */
static s16 mRubbleId;                 /* rubble object id */
static u8 mCountdownRunning;          /* C4 countdown running */
static u8 mHazmatActive;              /* passage blown, the agent is on his way to the bomb */
extern u8 gEliminateRhoemerMsg[];

static void Subway2BlowPassage();
static void Subway2DamagedCallback(s16 id, s16 by);
static void Subway2DestroyedCallback(s16 id, s16 by);
static s32 Subway2EOLCallback();
static void Subway2BombCallback(void);
static void Subway2LevSpecObjCallback(s16 id);
static s32 Subway2SwitchCallback(s16 id);
static s32 Subway2QuipObjectCallback(s16 id);
static void Subway2SpecialObjectCallback(s16 id);
static char *Subway2LockedStringCallback(void);
static char *Subway2UseStringCallback(s16 id, s16 kind);
static void Subway2StartAmbience(void);

/* C4 countdown expired: the blast destroys the rubble, the CBDC agent heads for the bomb. */
static void Subway2BlowPassage(void) {
    VECTOR32 pos;
    s16 passage;
    GameObjectRuntime *passageRt;

    passage = mPassageId;
    passageRt = gameObjectsInfo[passage].runtime;
    {
        GameObjectHealth *h = gameObjectsInfo[mRubbleId].runtime->healthInfo;
        h->armor = 1;
        h->health = 1;
    }
    ObjectBigExplosionFX(passage, &pos, 0x1800, 5, 10);
    DamageRadius(passage, &pos, 0x1C2, 0x1E0, 0x60, 0x11, 0);
    {
        GameObjectHealth *h = passageRt->healthInfo;
        h->armor = -1;
        h->health = -1;
    }
    passageRt->flags23 |= GOBJ_F23_DISABLED;
    NPCHazmatStart(mBombAgent->id);
    SysPlayXA(XA_SUBWAY2_PASSAGE_BLOWN, 0, 1);
    InterfaceCountdownAbort();
    mCountdownRunning = 0;
    mHazmatActive = 1;
}

static void Subway2DamagedCallback(s16 id, s16 by) {
    if (by == gPlayerOffset) {
        NPCCopDamagedCallback(id, by);
        ObjectBombDamagedCallback(id, by);
    }
}

/* The original calls ObjectBombDeath with only three arguments (level.h has a fourth). */
static void Subway2DestroyedCallback(s16 id, s16 by) {
    GameObjectRuntime *rt;
    s16 type;

    rt = gameObjectsInfo[id].runtime;
    type = GOBJ_TYPE(id);
    if (type == GOBJ_TYPE_COP) {
        if (!gDeviceDetonated) {
            NPCCopKilledWashington(id, by, (s16)gameObjectsInfo[id].refId, 0, 1);
        }
    } else if (type == GOBJ_TYPE_BOMB) {
        if (!(rt->flags1 & BOMB_FLAG_DEFUSED)) {
            ((void (*)(s32, s32, s32))ObjectBombDeath)(1, XA_BOMB_DETONATED, 0);
        }
    } else if (type == SUBWAY2_TYPE_PASSAGE) {
        if (rt->flags0 & GOBJ_FLAG_USED) {
            Subway2BlowPassage();
        }
    }
}

/* End of level: only with the bomb tagged, otherwise the bombs go off. */
static s32 Subway2EOLCallback(void) {
    s32 ret;

    if (!gMissionFailed && gObjectives != NULL && (gObjectives->completed & (1 << OBJ_BLOW_PASSAGE))) {
        ret = 1;
        SysPlayXA(XA_SUBWAY2_DONE, 0, 1);
    } else {
        ((void (*)(s32, s32, s32))ObjectBombDeath)(1, XA_SUBWAY2_LEFT_EARLY, 1);
        ret = 0;
    }
    return ret;
}

static void Subway2BombCallback(void) {
    mHazmatActive = 0;
    SysPlayXA(XA_BOMB_TAGGED, 0, 1);
    LevelObjectiveComplete(OBJ_BLOW_PASSAGE);
}

/* Take the C4 from the cache, or plant it on the passage. */
static void Subway2LevSpecObjCallback(s16 id) {
    GameObjectRuntime *rt;
    int type;

    type = GOBJ_TYPE(id);
    if (type == SUBWAY2_TYPE_C4_CACHE) {
        rt = gameObjectsInfo[mPassageId].runtime;
        rt->flags0 &= ~GOBJ_FLAG_NO_USE;
        WeaponAdd(WEAPON_C4, 1);
        TextStatusMessage(mC4TakenMsg, 0);
        SysPlayXA(XA_SUBWAY2_C4_TAKEN, 0, 1);
        LevelObjectiveComplete(OBJ_FIND_EXPLOSIVES);
    } else if (type == SUBWAY2_TYPE_PASSAGE) {
        if (gObjectives != NULL && (gObjectives->completed & (1 << OBJ_FIND_EXPLOSIVES))) {
            WeaponRemove(WEAPON_C4);
            mCountdownRunning = 1;
            InterfaceStartCountdown(5, 0, Subway2BlowPassage);
        }
    }
}

/* Gas mains valves. */
static s32 Subway2SwitchCallback(s16 id) {
    int type;
    s32 ref;
    int trigger;
    GameObjectInfo *info;

    if (id != GOBJ_ID_666) {
        type = gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type;
        if (type == SUBWAY2_TYPE_GAS_VALVE || type == SUBWAY2_TYPE_GAS_VALVE2) {
            ref = gameObjectsInfo[id].refId;
            if (ref != -1) {
                trigger = ObjectInvisibleMatchToRefID(ref, SUBWAY2_TYPE_QUIP_TRIGGER);
                if (trigger != ref) {
                    info = &gameObjectsInfo[(s16)trigger];
                    if (info->flags24 & GOBJ_INFO_ACTIVATED) {
                        SysPlayXA(XA_SUBWAY2_GAS_MAINS_CLOSED, 0, 1);
                    }
                }
            }
            TextStatusMessage(mGasMainsClosedMsg, 0);
            return 1;
        }
    }
    return 3;
}

/* Whether a quip trigger may play its line now (0: not now). */
static s32 Subway2QuipObjectCallback(s16 id) {
    s32 ref;
    s32 ret;
    GameObjectInfo *info;
    int type;
    int trigger;

    ref = gameObjectsInfo[id].refId;
    ret = 1;
    if (ref != -1) {
        type = GOBJ_TYPE(ref);
        if (type == SUBWAY2_TYPE_QUIP_TRIGGER) {
            info = &gameObjectsInfo[(s16)ref];
            if (info->flags24 & GOBJ_INFO_ACTIVATED) {
                ret = 0;
            } else if (!gPlayerFlashlight) {
                ret = 0;
            }
        } else if (type == GOBJ_TYPE_BOMB) {
            if (gameObjectsInfo[ref].runtime->flags1 & BOMB_FLAG_DEFUSED) {
                ret = 0;
            }
        } else if (mCountdownRunning || mHazmatActive || gameObjectsInfo[ref].runtime->healthInfo->health == -1) {
            ret = 0;
        } else {
            trigger = ObjectInvisibleMatchToRefID(ref, SUBWAY2_TYPE_QUIP_TRIGGER);
            if (trigger != ref) {
                info = &gameObjectsInfo[(s16)trigger];
                if (info->flags24 & GOBJ_INFO_ACTIVATED) {
                    ret = 0;
                }
            }
        }
    }
    return ret;
}

/* Reaching the explosives cache adds the first two objectives. */
static void Subway2SpecialObjectCallback(s16 id) {
    int i;
    s32 count;

    if ((s16)gameObjectsInfo[id].refId != -1) {
        LevelObjectiveAdd(OBJ_FIND_EXPLOSIVES, id);
        LevelObjectiveAdd(OBJ_BLOW_PASSAGE, -1);
        if (gObjectives != NULL) {
            count = gObjectives->count;
            for (i = 0; i < count; i++) {
                if (gObjectives != NULL) {
                    gObjectives->unk24 |= 1 << i;
                }
            }
        }
    }
}

static char *Subway2LockedStringCallback(void) {
    return mNeedExplosivesMsg;
}

static char *Subway2UseStringCallback(s16 id, s16 kind) {
    if (kind == 3) {
        if (id != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == SUBWAY2_TYPE_C4_CACHE) {
            return gUseMsgs[USE_MSG_C4];
        }
        return mBlockedPassageMsg;
    }
    if (kind == 4) {
        return mGasMainsMsg;
    }
    return NULL;
}

static void Subway2StartAmbience(void) {
    SysPlaySong(0, 7, 0, 0);
    SysPlaySong(0, 13, 0, 0);
}

void iSubway2Init(s32 mode) {
    int i;
    GameObjectRuntime *rt;
    s16 type;
    s16 agentType;
    GameObjectHealth *health;

    mBombAgent = NULL;
    mPassageId = -1;
    mRubbleId = -1;
    mCountdownRunning = 0;
    mHazmatActive = 0;
    InterfaceViralRadarInit();
    SaveObjectivesNTimersReinit(&mObjectives, 0);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_ELIMINATE_RHOEMER, -1);
    }
    if (mode == LEVEL_INIT_RESTART) {
        Subway2StartAmbience();
    } else {
        gSysMovieDoneCallback = Subway2StartAmbience;
    }
    gUsingSndBigFire = 1;
    mObjectives.primaryTexts[OBJ_ELIMINATE_RHOEMER] = (char *)gEliminateRhoemerMsg;
    SysStopSong(0, SONG_TRAIN);

    DamageSetDamagedCallback(Subway2DamagedCallback);
    DamageSetDestroyedCallback(Subway2DestroyedCallback);
    LevelSetEOLCallback(Subway2EOLCallback);
    UseSetBombCallback(Subway2BombCallback);
    UseSetLevSpecObjCallback(Subway2LevSpecObjCallback);
    UseSetSwitchCallback(Subway2SwitchCallback);
    ObjectSetQuipObjectCallback(Subway2QuipObjectCallback);
    ObjectSetSpecialObjectCallback(Subway2SpecialObjectCallback);
    SetLockedStringCallback(Subway2LockedStringCallback);
    SetUseStringCallback(Subway2UseStringCallback);

    for (i = 0; i < gLevelGameObjCount; i++) {
        rt = gameObjectsInfo[i].runtime;
        type = GOBJ_TYPE(i);
        if (type == SUBWAY2_TYPE_PASSAGE) {
            mPassageId = i;
            if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_FIND_EXPLOSIVES))) {
                rt->flags0 |= GOBJ_FLAG_NO_USE;
            }
        } else if (type == SUBWAY2_TYPE_RUBBLE) {
            mRubbleId = i;
            if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_BLOW_PASSAGE))) {
                health = rt->healthInfo;
                health->armor = 0x7FFF;
                health->health = 0x7FFF;
            }
        } else if (type == GOBJ_TYPE_BOMB) {
            mBombAgent = ObjectMatchToRefID(i, GOBJ_TYPE_COP);
            agentType = GOBJ_TYPE(mBombAgent->id);
            rt->flags0 |= GOBJ_FLAG_USED;
            if (mBombAgent->id == i || agentType != GOBJ_TYPE_COP) {
                mBombAgent = NULL;
            } else {
                mBombAgent->flags23 |= GOBJ_F23_DISABLED;
            }
            /* reads through mBombAgent even when it was just cleared */
            if (mBombAgent->healthInfo->health <= 0) {
                gLevelInnocentsKilled++;
            }
        }
    }
    gDefaultLevelDmgFX = 11;
}
