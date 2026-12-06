/* Church, church 2 and catacombs (Uzhhorod): the level hooks of levspec.ovl. */
#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "weapon.h"
#include "level.h"
#include "system.h"

/* Object types */
#define TYPE_PHAGAN_CELL_TRIGGER 0x22 /* special object at Phagan's cell (movie trigger) */
#define TYPE_MOVIE_TRIGGER 0x5F       /* special object that plays a movie */
#define TYPE_SUBJECT 0x5C             /* test subject (church) */
#define TYPE_SCIENTIST 0x65
#define TYPE_ELECTRONIC_DOOR 0x0A     /* locked door: "electronically locked" */

/* Objectives (mObjectiveTexts, shared by the church and catacomb levels) */
enum {
    OBJ_KILL_SCIENTISTS,    /* church */
    OBJ_INOCULATE_SUBJECTS, /* church */
    OBJ_KEYCARDS,           /* church */
    OBJ_FIND_CATACOMBS,     /* church */
    OBJ_FIND_PHAGAN,        /* catacombs */
    OBJ_FOLLOW_PHAGAN,      /* catacombs */
    OBJ_ESCORT_MEI_XING     /* catacombs */
};
#define OBJ_BIT(n) (1 << (n))

/* Mission parameters (mChurchParamTexts / mCatacombsParamTexts) */
#define CHURCH_PARAM_SUBJECTS 0
#define CATACOMBS_PARAM_SCIENTIST 0
#define CATACOMBS_PARAM_PHAGAN 1
#define CATACOMBS_PARAM_MEI_XING 2

/* LevelMissionFailed(): what failed, and its xa argument */
#define FAILED_PARAM 0      /* a mission parameter was broken */
#define FAILED_OBJECTIVE 1  /* a primary objective can no longer be done */
#define XA_MISSION_FAILED -2 /* play the generic mission failed speech */

/* Game object flags */
#define GOBJ_FLAG0_USED 0x20     /* flags0: used/activated (door opened, subject inoculated) */
#define GOBJ_FLAG23_INACTIVE 2   /* flags23: not updated (NPC waits) */

/* Message ids (SysPostMessage) */
#define MSG_ACTIVATE 0x14
#define MSG_UNLOCK 0x1B
#define MSG_MOVIE_DONE 0x2D

#define LEVEL_MODE_RESTART 3      /* iXxxInit(mode): restarted, no intro movie */
#define WEAPON_SYRINGE 0x19       /* antigen syringe */
#define USE_KIND_INTERACT 3       /* SetUseStringCallback kind of the test subjects */
#define CAS_ACTION_INOCULATED 10
#define CAS_ACTION_SUBJECT_IDLE 0x57
#define CAS_ACTION_MEI_XING_IDLE 0x59
#define SONG_CATACOMBS 12
#define DMGFX_DEFAULT 11

#define GOBJ_IS_TYPE(id, t) ((id) != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == (t))
#define WEAPON_IS_SILENCED(w) ((gWeaponInfo[w].flags >> 14) & 1)

/* Mission briefing shown while the level loads (init.ovl reads it through gBriefings). */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **text;
} Briefing;

/* First .rdata word of every level overlay; being 0 it doubles as "". */

static char *mChurchBriefingText[2] = {
    "AGENCY DIRECTIVE:\n\nYour primary objective is to find Phagan for debriefing.  He is likely held "
    "in the catacombs located below the church. In addition to that, Rhoemer's scientists working on "
    "the virus are all onsite.  The knowledge they carry is too dangerous to allow them to live.\n",
    "Also, this is a humanitarian mission.  The vaccine we've synthesized should counteract the effects "
    "of Syphon Filter, so inoculate any test subjects you come into contact with.  Remember, these men "
    "are innocents, kidnapped by Kabanov for experimentation.  Do not allow any harm to come to them.",
};
Briefing churchBriefings = {
    {"Uzhhorod, Ukraine", "Rhoemer's Prison", "09:07 19:00\n"}, 2, mChurchBriefingText,
};
static char *mChurch2BriefingText[1] = {
    "INCOMING FROM MARKINSON:\n\nYour progress is excellent.  You've made it to the lower levels of the "
    "church.  Intel indicates you'll find the entrance to the catacombs in the rose chapel, which is in "
    "the west wing.  Your orders stand:  continue elimination and vaccination procedures and find Phagan.",
};
Briefing church2Briefings = {
    {"Uzhhorod, Ukraine", "Rhoemer's Prison", "09:07 19:30\n"}, 1, mChurch2BriefingText,
};
static char *mCatacombsBriefingText[2] = {
    "INCOMING FROM MARKINSON:\n\nLogan, you're close to Phagan now, but you have a new obstacle.  We've "
    "learned all the cells in these catacombs are palm print activated.  Also, Phagan is scheduled for "
    "execution - method:  infection with Syphon Filter.\n",
    "You'll have to follow the scientist unnoticed and allow him to open Phagan's cell.  Once you've "
    "retrieved Phagan, immediately evac to the rendezvous point for retrieval and debriefing.",
};
Briefing catacombsBriefings = {
    {"Uzhhorod, Ukraine", "Rhoemer's Prison", "09:07 20:00\n"}, 2, mCatacombsBriefingText,
};
static char *mObjectiveTexts[7] = {
    ".", /* church: replaced by mScientistsObjectiveText */
    ".", /* church: replaced by mSubjectsObjectiveText */
    "Collect security keycards",
    "Find entrance to catacombs",
    "Find Phagan",
    "Follow Phagan to Mei-Xing's cell",
    "Get Mei-Xing out of the catacombs",
};
static char *mChurchParamTexts[1] = {"Do not kill any human test subjects"};
static char *mCatacombsParamTexts[3] = {
    "Do not allow the scientist to die until after Phagan is freed",
    "Do not allow Phagan to die",
    "Do not allow Mei-Xing to die",
};
static char *mScientistsObjectiveFmt = "Eliminate Rhoemer's %d%s scientist%s";
static char *mSubjectsObjectiveFmt = "Administer antigen to %d%s test subject%s";
static char *mScientistsLeftFmt = "%d scientist%s left to kill";
static char *mSubjectsLeftFmt = "Antigen administered.\n%d subject%s remaining";
static char *mTestSubjectStr = "Test Subject";
static char *mDoorLockStr = "Door lock";
static char *mDoorUnlockedStr = "Door unlocked";
static LevelObjectives mCatacombsObjectives = {7, mObjectiveTexts, 3, mCatacombsParamTexts};
static LevelObjectives mChurchObjectives = {7, mObjectiveTexts, 1, mChurchParamTexts};

static char mScientistsObjectiveText[0x40];
static char mSubjectsObjectiveText[0x40];
static s32 mScientistCount;
static s32 mScientistsKilled;
static s32 mSubjectCount;
static s32 mSubjectsInoculated;

static void CatacombsAlert();
static void CatacombsMovieDoneCallback(s16 id);
static s32 CatacombsEOLCallback(s32 xa);
static void CatacombsAddNPCCallback(s16 id);
static void CatacombsNPCDeactivateCallback(s16 id);
static s32 CatacombsSwitchCallback(s16 id);
static void CatacombsWeaponFiredCallback(s32 by, s16 weapon);
static void CatacombsStartMusic(void);
static void ChurchUpdateScientistsText(void);
static void ChurchUpdateSubjectsText(void);

/* Cheat: skip to Phagan freed and following him (completes OBJ_FIND_PHAGAN/OBJ_FOLLOW_PHAGAN, opens his cell). */
void CatacombRescueCheatZoomPoint(void) {
    s32 ref;

    if (gObjectives != NULL) {
        if (!(gObjectives->unk18 & OBJ_BIT(OBJ_FIND_PHAGAN))) {
            LevelObjectiveAdd(OBJ_FIND_PHAGAN, -1);
        }
        gObjectives->completed |= OBJ_BIT(OBJ_FIND_PHAGAN);
    }
    if (gObjectives != NULL) {
        gObjectives->unk18 |= OBJ_BIT(OBJ_FOLLOW_PHAGAN);
        gObjectives->unk1C |= OBJ_BIT(OBJ_FOLLOW_PHAGAN);
        if (!(gObjectives->unk18 & OBJ_BIT(OBJ_FOLLOW_PHAGAN))) {
            LevelObjectiveAdd(OBJ_FOLLOW_PHAGAN, -1);
        }
        gObjectives->completed |= OBJ_BIT(OBJ_FOLLOW_PHAGAN);
        if (gObjectives != NULL) {
            gObjectives->unk18 |= OBJ_BIT(OBJ_ESCORT_MEI_XING);
            gObjectives->unk1C |= OBJ_BIT(OBJ_ESCORT_MEI_XING);
        }
    }
    if (gLevelSpecificNpcID != -1) {
        ref = gameObjectsInfo[gLevelSpecificNpcID].refId;
        if (ref != -1) {
            SysPostMessage(MSG_ACTIVATE, 4, gLevelSpecificNpcID, ref, 0, 0, 0, 0);
        }
    }
}

static void CatacombsAlert() {
    if (!gLevelAlerted) {
        gLevelAlerted = 1;
        TextStatusMessage(gLevelAlertedMsg, 0);
        npcSetLevelAlert();
        WeaponSetWeaponFiredCallback(NULL);
    }
}

static void CatacombsDestroyedCallback(s16 id, s16 by) {
    s32 cell;

    if (gMissionFailed) {
        return;
    }
    if (GOBJ_IS_TYPE(id, TYPE_SCIENTIST)) {
        cell = gameObjectsInfo[id].refId;
        if (cell != -1 && !(gameObjectsInfo[cell].runtime->flags0 & GOBJ_FLAG0_USED)) {
            LevelMissionFailed(CATACOMBS_PARAM_SCIENTIST, XA_MISSION_FAILED, FAILED_PARAM);
        }
    } else if (id == gLevelSpecificNpcID) {
        LevelMissionFailed(CATACOMBS_PARAM_PHAGAN, XA_MISSION_FAILED, FAILED_PARAM);
    } else if (id == gLevelSpecificNpcID2) {
        LevelMissionFailed(CATACOMBS_PARAM_MEI_XING, XA_MISSION_FAILED, FAILED_PARAM);
    }
}

/* Mei-Xing shows up on the HUD: she speaks. */
static void CatacombsAddNPCCallback(s16 id) {
    if (id == gLevelSpecificNpcID2) {
        SysPlayXA(5, (s32)gameObjectsInfo[id].runtime, 0);
        InterfaceSetAddLevelSpecificNPCCallback(NULL);
    }
}

/*
 * End of level allowed once Phagan and Mei-Xing are both out. The xa parameter
 * (unused by the caller) keeps 7 in $a0 for the StringMissionFailedMsg() call too.
 */
static s32 CatacombsEOLCallback(s32 xa) {
    u32 completed;
    s32 failed = gMissionFailed;

    if (!failed && gObjectives != NULL) {
        completed = gObjectives->completed;
        if (completed & OBJ_BIT(OBJ_FIND_PHAGAN)) {
            xa = 7;
            if (completed & OBJ_BIT(OBJ_FOLLOW_PHAGAN)) {
                SysPlayXA(xa, (s32)gameObjectsInfo[gLevelSpecificNpcID2].runtime, 0);
                return 1;
            }
        }
    }
    if (gMissionFailed) {
        StringMissionFailedMsg(xa);
    } else {
        LevelObjectivesIncomplete(gObjectivesIncompleteMsg);
    }
    return 0;
}

/* Mei-Xing left the active area while following: she is gone (escaped). */
static void CatacombsNPCDeactivateCallback(s16 id) {
    if (id == gLevelSpecificNpcID2) {
        DamageDestroyImmediately(-1, id);
    }
}

static s32 CatacombsSwitchCallback(s16 id) {
    if (id != ObjectInvisibleMatchToRefID(id, TYPE_MOVIE_TRIGGER)) {
        SysPlayXA(4, 0, 1);
    }
    return 1;
}

static void CatacombsSpecialObjectCallback(s16 id) {
    char *msg;

    if (GOBJ_IS_TYPE(id, TYPE_PHAGAN_CELL_TRIGGER)) {
        gameObjectsInfo[gLevelSpecificNpcID].runtime->flags23 &= ~GOBJ_FLAG23_INACTIVE;
        ObjectDoMovieEx("TEMP", MSG_MOVIE_DONE, id, id);
        msg = "MOVIE FOR FINDING PHAGAN";
    } else if (!gMissionFailed && gObjectives != NULL && (gObjectives->completed & OBJ_BIT(OBJ_FIND_PHAGAN))) {
        gameObjectsInfo[gLevelSpecificNpcID].runtime->flags23 |= GOBJ_FLAG23_INACTIVE;
        ObjectDoMovieEx("TEMP", MSG_MOVIE_DONE, id, id);
        msg = "MOVIE FOR FINDING MEI";
    } else {
        return;
    }
    LevelMissionCtrMsg(msg, 0);
}

static void CatacombsMovieDoneCallback(s16 id) {
    if (GOBJ_IS_TYPE(id, TYPE_PHAGAN_CELL_TRIGGER)) {
        if (!gLevelAlerted) {
            CatacombsAlert();
        }
        ObjectTeleportPlayer(id, 0x39);
        GameCameraRequestCutToBehind();
        LevelObjectiveAdd(OBJ_FOLLOW_PHAGAN, -1);
        LevelObjectiveAdd(OBJ_ESCORT_MEI_XING, -1);
        if (gObjectives != NULL) {
            gObjectives->unk24 |= OBJ_BIT(CATACOMBS_PARAM_MEI_XING);
        }
        LevelObjectiveComplete(OBJ_FIND_PHAGAN);
        return;
    }
    InterfaceSetAddLevelSpecificNPCCallback(CatacombsAddNPCCallback);
    gameObjectsInfo[gLevelSpecificNpcID2].runtime->flags23 &= ~GOBJ_FLAG23_INACTIVE;
    NPCSetCopDeactivateCallback(CatacombsNPCDeactivateCallback);
    LevelObjectiveComplete(OBJ_FOLLOW_PHAGAN);
}

/* Any unsilenced shot alerts the catacombs. */
static void CatacombsWeaponFiredCallback(s32 by, s16 weapon) {
    if (!WEAPON_IS_SILENCED(weapon)) {
        CatacombsAlert();
    }
}

static void CatacombsStartMusic(void) {
    SysPlaySong(0, SONG_CATACOMBS, 0, 0);
}

void iCatacombsInit(s32 mode) {
    GameObjectRuntime *phagan;
    GameObjectRuntime *mei;
    u32 completed;

    SaveObjectivesNTimersReinit(&mCatacombsObjectives, 0);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_FIND_PHAGAN, -1);
        if (gObjectives != NULL) {
            gObjectives->unk24 |= OBJ_BIT(CATACOMBS_PARAM_SCIENTIST) | OBJ_BIT(CATACOMBS_PARAM_PHAGAN);
        }
    }
    if (mode == LEVEL_MODE_RESTART) {
        CatacombsStartMusic();
    } else {
        gSysMovieDoneCallback = CatacombsStartMusic;
    }
    DamageSetDestroyedCallback(CatacombsDestroyedCallback);
    LevelSetEOLCallback(CatacombsEOLCallback);
    UseSetSwitchCallback(CatacombsSwitchCallback);
    ObjectSetSpecialObjectCallback(CatacombsSpecialObjectCallback);
    ObjectSetMovieDoneCallback(CatacombsMovieDoneCallback);
    if (gObjectives == NULL || !(gObjectives->completed & OBJ_BIT(OBJ_FIND_PHAGAN))) {
        WeaponSetWeaponFiredCallback(CatacombsWeaponFiredCallback);
    } else {
        npcSetLevelAlert();
    }

    if (gLevelSpecificNpcID != -1) {
        phagan = gameObjectsInfo[gLevelSpecificNpcID].runtime;
        gLevelSpecificNpcName = gPhaganMsg;
        phagan->npc->nameMsgId = 0x55;
        if (gObjectives == NULL || ((completed = gObjectives->completed) & OBJ_BIT(OBJ_FIND_PHAGAN)) == 0 ||
            (completed & OBJ_BIT(OBJ_FOLLOW_PHAGAN))) {
            phagan->flags23 |= GOBJ_FLAG23_INACTIVE;
        }
        phagan->npc->flags |= 1;
        phagan->npc->unk48 = 2;
    }
    if (gLevelSpecificNpcID2 != -1) {
        mei = gameObjectsInfo[gLevelSpecificNpcID2].runtime;
        gLevelSpecificNpc2Name = gMeiXingMsg;
        mei->npc->nameMsgId = 0x54;
        if (gObjectives == NULL || !(gObjectives->completed & OBJ_BIT(OBJ_FOLLOW_PHAGAN))) {
            mei->flags23 |= GOBJ_FLAG23_INACTIVE;
        } else {
            NPCSetCopDeactivateCallback(CatacombsNPCDeactivateCallback);
        }
        mei->npc->flags |= 1;
        mei->npc->unk48 = 2;
        CASRequestAction(mei->id, CAS_ACTION_MEI_XING_IDLE);
    }
    gDefaultLevelDmgFX = DMGFX_DEFAULT;
}

static void ChurchUpdateScientistsText(void) {
    StringObjectiveObjectsRemaining2(mScientistsObjectiveText, mScientistsObjectiveFmt, gRemainingMsg,
                                     (char *)mEmptyString, mScientistsKilled, mScientistCount);
}

static void ChurchUpdateSubjectsText(void) {
    StringObjectiveObjectsRemaining2(mSubjectsObjectiveText, mSubjectsObjectiveFmt, gRemainingMsg,
                                     (char *)mEmptyString, mSubjectsInoculated, mSubjectCount);
}

static void ChurchDestroyedCallback(s16 id, s16 by) {
    int type;

    type = GOBJ_TYPE(id);
    if (type == TYPE_SCIENTIST) {
        mScientistsKilled++;
        if (mScientistsKilled < mScientistCount) {
            StringInteractObjectsRemaining(mScientistsLeftFmt, mScientistCount - mScientistsKilled);
            ChurchUpdateScientistsText();
        } else {
            ChurchUpdateScientistsText();
            LevelObjectiveComplete(OBJ_KILL_SCIENTISTS);
        }
    } else if (type == TYPE_SUBJECT) {
        if (gMissionFailed) {
            return;
        }
        if (by == gPlayerOffset) {
            if (gObjectives == NULL || !(gObjectives->unk20 & OBJ_BIT(CHURCH_PARAM_SUBJECTS))) {
                LevelMissionFailed(CHURCH_PARAM_SUBJECTS, XA_MISSION_FAILED, FAILED_PARAM);
            }
            if (gObjectives != NULL) {
                gObjectives->unk14 |= OBJ_BIT(OBJ_INOCULATE_SUBJECTS);
            }
        } else if (gObjectives == NULL || !(gObjectives->unk14 & OBJ_BIT(OBJ_INOCULATE_SUBJECTS))) {
            LevelMissionFailed(OBJ_INOCULATE_SUBJECTS, XA_MISSION_FAILED, FAILED_OBJECTIVE);
        }
    }
}

static s32 ChurchEOLCallback(void) {
    if (!gMissionFailed && gObjectives != NULL && (gObjectives->completed & OBJ_BIT(OBJ_KILL_SCIENTISTS)) &&
        (gObjectives->completed & OBJ_BIT(OBJ_INOCULATE_SUBJECTS))) {
        return 1;
    }
    if (gMissionFailed) {
        StringMissionFailedMsg();
    } else {
        LevelObjectivesIncomplete(gObjectivesIncompleteMsg);
    }
    return 0;
}

/* A test subject was given the antigen. */
static void ChurchInoculateCallback(s16 id) {
    mSubjectsInoculated++;
    if (mSubjectsInoculated < mSubjectCount) {
        StringInteractObjectsRemaining(mSubjectsLeftFmt, mSubjectCount - mSubjectsInoculated);
        ChurchUpdateSubjectsText();
    } else {
        ChurchUpdateSubjectsText();
        LevelObjectiveComplete(OBJ_INOCULATE_SUBJECTS);
    }
    CASRequestAction(id, CAS_ACTION_INOCULATED);
}

/* Door lock switch: unlocks the doors it is linked to. */
static s32 ChurchSwitchCallback(s16 id) {
    TextStatusMessage(mDoorUnlockedStr, 0);
    ObjectRefMultiSYSPOSTMSG0(id, MSG_UNLOCK, 3);
    return 0;
}

static void *ChurchLockedStringCallback(s16 id, s16 type) {
    if (type != TYPE_ELECTRONIC_DOOR) {
        return gLockCodeRequiredMsg;
    }
    return gElectronicallyLockedMsg;
}

static void *ChurchUseStringCallback(s16 id, s16 kind) {
    if (kind != USE_KIND_INTERACT) {
        return mDoorLockStr;
    }
    return mTestSubjectStr;
}

/* Keycard picked up: a checkpoint, or the objective once all are taken. */
static void ChurchKeyCallback(void) {
    if (gLevelKeycards != gLevelKeycardsTaken) {
        if (!gMissionFailed) {
            LevelMissionCtrMsg(gCheckpointMsg, 0);
            SaveCreateContinue();
        }
    } else {
        LevelObjectiveComplete(OBJ_KEYCARDS);
    }
}

/* Bit n of a bit array that may start at any byte. */
static inline u32 ChurchBitTest(u32 *words, s32 n) {
    s32 bit = n;
    u32 misalign = (u32)words & 3;
    s32 word;
    u32 mask;

    if (misalign) {
        bit = misalign * 8 + n;
        words = (u32 *)((u32)words & ~3);
    }
    word = bit >> 5;
    mask = 1 << (bit & 0x1F);
    return words[word] & mask;
}

void iChurchInit(void) {
    int i;
    int bit;
    s32 count;
    GameObjectRuntime *rt;
    int type;

    mScientistCount = 0;
    mScientistsKilled = 0;
    mSubjectCount = 0;
    mSubjectsInoculated = 0;
    mChurchObjectives.primaryTexts[OBJ_KILL_SCIENTISTS] = mScientistsObjectiveText;
    mChurchObjectives.primaryTexts[OBJ_INOCULATE_SUBJECTS] = mSubjectsObjectiveText;
    SaveObjectivesNTimersReinit(&mChurchObjectives, 0);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_KILL_SCIENTISTS, -1);
        LevelObjectiveAdd(OBJ_INOCULATE_SUBJECTS, -1);
        LevelObjectiveAdd(OBJ_KEYCARDS, -1);
        LevelObjectiveAdd(OBJ_FIND_CATACOMBS, -1);
        if (gObjectives != NULL) {
            count = gObjectives->count;
            for (bit = 0; bit < count; bit++) {
                if (gObjectives != NULL) {
                    gObjectives->unk24 |= 1 << bit;
                }
            }
        }
    }
    DamageSetDestroyedCallback(ChurchDestroyedCallback);
    LevelSetEOLCallback(ChurchEOLCallback);
    UseSetLevSpecObjCallback(ChurchInoculateCallback);
    UseSetSwitchCallback(ChurchSwitchCallback);
    SetLockedStringCallback(ChurchLockedStringCallback);
    SetUseStringCallback(ChurchUseStringCallback);
    PickupSetKeyCallback(ChurchKeyCallback);

    for (i = 0; i < gLevelGameObjCount; i++) {
        rt = gameObjectsInfo[i].runtime;
        type = GOBJ_TYPE(i);
        if (type == TYPE_SCIENTIST) {
            mScientistCount++;
            if (rt->healthInfo->health <= 0) {
                mScientistsKilled++;
            }
        } else if (type == TYPE_SUBJECT) {
            mSubjectCount++;
            CASRequestAction(i, CAS_ACTION_SUBJECT_IDLE);
            if (rt->flags0 & GOBJ_FLAG0_USED) {
                mSubjectsInoculated++;
            }
        }
    }
    /* the player always carries the antigen syringe here */
    if (!ChurchBitTest(gWeaponsAvailable, WEAPON_SYRINGE)) {
        WeaponAdd(WEAPON_SYRINGE, 1);
    }
    ChurchUpdateScientistsText();
    ChurchUpdateSubjectsText();
    gDefaultLevelDmgFX = DMGFX_DEFAULT;
}
