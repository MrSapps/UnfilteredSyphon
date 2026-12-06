#include "common.h"
#include "joystick.h"
#include "text.h"
#include "system.h"
#include "main.h"
#define STRINGS_C
#include "strings.h"

#define TEXT_STRING_NONE 0xFFFF

/*
 * strings.c's data. cc1 outputs a pointer's string literal while it reads the
 * initialiser, so each short literal lands in .sdata just before its pointer and each
 * long one in .rdata, in definition order; a table's literals come out in reverse
 * element order. Identical literals are shared ("%s%s %s", "Shotgun").
 */
static const s32 mStringsUnitScale[4] = { 1, 1, 1, 0 };

static char mStrEmpty[1] = "";
static char *mTakeObjectFmt = "%s%s %s";       /* take object */
static char *mTakeAmmoFmt = "%s%s%s %s";     /* take ammo */
static char *mAmmoMaxedFmt = "%s%ss maxed";   /* ammo maxed */
static char *mUndamagedFmt = "%s undamaged";  /* undamaged flak jacket */
static char *mConcatFmt = "%s%s";
static char *mTakenStr = "taken";
static char *mBulletStr = " bullet";
static char *mShellStr = " shell";
static char *mTwoWordFmt = "%s %s";
static char *mConcatWordFmt = "%s%s %s";
static char *mThreeWordFmt = "%s %s %s";
static char *mMissionStr = "Mission";
static char *mObjectiveStr = "Objective";
static char *mParameterStr = "Parameter";
static char *mFailedStr = "Failed";
static char *mCompleteStr = "Complete";
static char *mMarkinsonStr = "Markinson";
static char *mContactFmt = "Press %s to Contact %s";
static char *mEliminateFmt = "Eliminate %s";

char *gLevelPrettyNames[20] = {
    "Georgia Street Subway District",
    "Subway District: Disaster Area",
    "Subway District: Tunnel Chase",
    "Washington Park",
    "Freedom Memorial",
    "Pharcom Exposition Center: The Hunt",
    "Pharcom Exposition Center: The Search",
    "Rozovka Terrorist Base",
    "Terrorist Base: Bunker",
    "Terrorist Base: Radar-Comm Tower",
    "Terrorist Base: Escape",
    "Uzhorod Secret Prison: Upper Level",
    "Uzhorod Secret Prison: Lower Level",
    "Uzhorod Catacombs",
    "Kazakhstan Warehouse District",
    "Warehouse 76",
    "Kazakhstan Mining Tunnels",
    "Silo Access Tunnels",
    "Soviet Missile Silo",
    "TRANSTUN",
};

char *gUseMsgs[USE_MSG_COUNT] = {
    "Bomb",        "Computer",    "Elevator",      "*",          "Switch",            "Silenced 9mm",
    "9mm",         ".45",         "Shotgun",       "Shotgun",    "PK-102",            "M-16",
    "HK-5",        "G-18",        "BIZ-2",         "K3G4",       "Nightvision rifle", "Sniper rifle",
    "Grenade",     "Gas Grenade", "M-79",          "Taser",      "Flashlight",        "Viral Scanner",
    "Flak Jacket", "Keycard",     "C4 Explosives", "Antigen",
};

char *gObjectiveInstructionsMsg = "Press START to see objectives";
char *gHealthMsg = "health";
char *gArmorMsg = "armor";
char *gTargetMsg = "target";
char *gDangerMsg = "danger";
char *gCountdownFmt = "00:00:00";
char *gTargetLockMsg = "Target Lock";
char *gHeadShotMsg = "Head Shot";
char *gHeadMsg = "head";
char *gWeaponMsg = "weapon";
char *gHandMsg = "hand";
char *gBodyMsg = "body";
char *gLimbMsg = "limb";
char *gTargetFmt = "tgt: %s";
char *gZoomFmt = "zoom %dx";
char *gGameOverMsg = "Game Over";
char *gObjectiveAddedMsg = "Objective Added";
char *gCheckpointMsg = "Checkpoint";
char *gObjectivesIncompleteMsg = "Objectives Incomplete";
char *gLevelAlertedMsg = "Level alerted";
char *gLockedMsg = "Locked";
char *gElectronicallyLockedMsg = "Electronically Locked";
char *gLockCodeRequiredMsg = "Lock Code Required";
char *gElevatorCallSwitchMsg = "Elevator Call Switch";
char *gPowerSwitchMsg = "Power Switch";
char *gCommArrayMsg = "Communications array";
char *gNoTgtMsg = "No Target Available";
char *gRemainingMsg = " remaining";
char *gBodyArmorHitMsg = "Body Armor";
char *gCBCDAgentMsg = "CBDC Agent";
char *gMeiXingMsg = "Lian Xing";
char *gPhaganMsg = "Phagan";
char *gAramovMsg = "Aramov";
char *gRhoemerMsg = "Rhoemer";
char *gLoadingStringFmt = "Loading:\n%s";
char *gLoadedStringFmt = "%s loaded!\nPress %%x to continue";
s32 gStringNumFillers = 4;
char *gStringFillerText[4] = { "Status: ok", "diagnostic: ok", "power: ok", "monitoring..." };
char *gStringSniperSpareText[4] = { "SuperScope", "Dest LMF", "Castor OK", "Mag On" };
char *gStringSnifferSpareText[3] = { "Viral detector", "v 1.0c", "Init OK" };
char *gStringSnifferLock[4] = { "Scanning...", "Virus detected", "analysis complete", "notify hq" };
u16 gContactMeiXingMsgH = TEXT_STRING_NONE;
static char mPluralStr[2] = "s";
static char mSpaceStr[2] = " ";

/* .bss */
static char mContactMsgBuf[0x40]; /* "Press %s to Contact %s" */
static char mUseMsgBuf[0x20];     /* use message with a plural/ammo suffix */

/* Weapon table entry (0x20 bytes) */
typedef struct WeaponDesc {
    /* 0x00 */ u8 unk00[0x1E];
    /* 0x1E */ u8 count;
    /* 0x1F */ u8 unk1F;
} WeaponDesc;

#define STRING_SUB_OBJECTIVE_MAX 2

/* A "n objects remaining" status message */
typedef struct SubObjectiveInfo {
    /* 0x00 */ u16 handle; /* text string, TEXT_STRING_NONE when free */
    /* 0x04 */ char *fmt;
} SubObjectiveInfo;

extern WeaponDesc D_80105F58[];
extern char gEliminateRhoemerMsg[];
extern SubObjectiveInfo mStringSubObjectiveInfo[STRING_SUB_OBJECTIVE_MAX];

int sprintf(char *, const char *, ...);
void TextRemoveString(u16 handle);
u16 TextStatusMessage(char *msg, s32 ticks);
void LevelObjectivesIncomplete(char *msg);
void LevelRemoveContactMeiXingMsgForAddingObjectiveMsg(void);
void EGSDisplayQueueInterrupt(void (*fn)(void), s32 arg1, s32 arg2);

char *StringSetUseMsg(s16 id) {
    char *msg = gUseMsgs[id];

    if (id == USE_GRENADE) {
        sprintf(mUseMsgBuf, mConcatFmt, msg, D_80105F58[USE_GRENADE].count != 1 ? mPluralStr : mStrEmpty);
        msg = mUseMsgBuf;
    } else if (id == USE_GAS_GRENADE) {
        sprintf(mUseMsgBuf, mConcatFmt, msg, D_80105F58[USE_GAS_GRENADE].count != 1 ? mPluralStr : mStrEmpty);
        msg = mUseMsgBuf;
    }
    return msg;
}

/* What a weapon's ammo is called: nothing, " shell", " bullet", or " Grenade" for the M-79. */
static char *StringAmmoKind(s16 weapon, u8 named, u8 notShell) {
    sprintf(mUseMsgBuf, mConcatFmt, mSpaceStr, gUseMsgs[USE_GRENADE]);
    return named ? (notShell ? (weapon == USE_M79 ? mUseMsgBuf : mBulletStr) : mShellStr) : mStrEmpty;
}

void StringTakeAmmoMsg(char *buf, s16 count, s16 weapon, u8 named, u8 notShell) {
    char *s = StringAmmoKind(weapon, named, notShell);

    sprintf(buf, mTakeAmmoFmt, gUseMsgs[weapon], s, count != 1 ? mPluralStr : mStrEmpty, mTakenStr);
}

void StringMaxedAmmoMsg(char *buf, s16 weapon, u8 named, u8 notShell) {
    sprintf(buf, mAmmoMaxedFmt, gUseMsgs[weapon], StringAmmoKind(weapon, named, notShell));
}

void StringTakeObjectMsg(char *buf, s32 count, s16 id) {
    sprintf(buf, mTakeObjectFmt, gUseMsgs[id],
            (id == USE_GRENADE || id == USE_GAS_GRENADE) ? (count != 1 ? mPluralStr : mStrEmpty) : mStrEmpty, mTakenStr);
}

void StringUndamagedFlakJacket(char *buf) {
    sprintf(buf, mUndamagedFmt, gUseMsgs[USE_FLAK_JACKET]);
}

/* "Objective Complete", or "Mission Objective/Parameter Failed/Complete" */
void StringObjectiveMsg(char *buf, s16 objective, u8 isObjective, u8 complete) {
    if (isObjective && complete) {
        sprintf(buf, mTwoWordFmt, mObjectiveStr, mCompleteStr);
    } else {
        sprintf(buf, mThreeWordFmt, mMissionStr, isObjective ? mObjectiveStr : mParameterStr,
                complete ? mCompleteStr : mFailedStr);
    }
}

void StringMissionCompletedMsg(char *buf) {
    sprintf(buf, mTwoWordFmt, mMissionStr, mCompleteStr);
}

void StringMissionFailedMsg(void) {
    char buf[0x20];

    sprintf(buf, mConcatWordFmt, mMissionStr, mStrEmpty, mFailedStr);
    LevelObjectivesIncomplete(buf);
}

void StringInteractObjectsRemaining(char *fmt, s32 left) {
    char buf[0x80];
    s32 i;
    s32 free = STRING_SUB_OBJECTIVE_MAX;

    sprintf(buf, fmt, left, left != 1 ? mPluralStr : mStrEmpty);
    for (i = 0; i < STRING_SUB_OBJECTIVE_MAX; i++) {
        if (!TextIsStringShowing(mStringSubObjectiveInfo[i].handle)) {
            free = i;
        } else if (mStringSubObjectiveInfo[i].fmt == fmt) {
            TextRemoveString(mStringSubObjectiveInfo[i].handle);
        }
    }
    if (free != STRING_SUB_OBJECTIVE_MAX) {
        mStringSubObjectiveInfo[free].fmt = fmt;
        mStringSubObjectiveInfo[free].handle = TextStatusMessage(buf, 0);
    }
}

void StringObjectiveObjectsRemaining2(char *buf, char *fmt, char *what, char *arg3, s32 done, s32 total) {
    s32 left = total;

    if (done != total) {
        left = total - done;
    }
    sprintf(buf, fmt, left, left == total ? mStrEmpty : what, left != 1 ? mPluralStr : mStrEmpty, arg3);
}

void StringInitMessages(void) {
    s32 i;

    for (i = 0; i < STRING_SUB_OBJECTIVE_MAX; i++) {
        mStringSubObjectiveInfo[i].handle = TEXT_STRING_NONE;
        mStringSubObjectiveInfo[i].fmt = NULL;
    }
    sprintf(gEliminateRhoemerMsg, mEliminateFmt, gRhoemerMsg);
}

u16 StringContactMeiXingMsg(void) {
    u32 i;
    u32 action = JOY_ACTION_USE; /* the mapped action whose button the message names */
    char *button;

    for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
        if (gJoyMap[i] == action) {
            button = gButtonStrings[i];
            goto found;
        }
    }
    button = NULL;
found:
    sprintf(mContactMsgBuf, mContactFmt, button,
            (gSysInfo.level != LEVEL_BASEEXT2 && gSysInfo.level != LEVEL_CHURCH && gSysInfo.level != LEVEL_CHURCH2 &&
             gSysInfo.level != LEVEL_CATACOMB)
                ? gMeiXingMsg
                : mMarkinsonStr);
    gContactMeiXingMsgH = TextStatusMessage(mContactMsgBuf, 100);
    EGSDisplayQueueInterrupt(LevelRemoveContactMeiXingMsgForAddingObjectiveMsg, 99, 0xE0C00000);
    return gContactMeiXingMsgH;
}

void StringReplaceContactMeiXingMsg(char *msg) {
    if (gContactMeiXingMsgH != TEXT_STRING_NONE) {
        TextRemoveString(gContactMeiXingMsgH);
        if (msg != NULL) {
            TextStatusMessage(msg, 0);
        }
        gContactMeiXingMsgH = TEXT_STRING_NONE;
    }
}

