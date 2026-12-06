#include "common.h"
#include "system.h"
#include "gameobj.h"
#include "gobj.h"
#include "scratch.h"
#include "interface.h"
#include "joystick.h"
#include "particle.h"
#include "player.h"
#include "save.h"
#include "text.h"
#include "weapon.h"
#include "game.h"
#include "main.h"
#include "egsdev.h"

static void GameSysTerrainActivate(SysMsg *msg);
static void GameSysLevelStart(SysMsg *msg);
static void GameSysMsg3(SysMsg *msg);

/* .data: the message table installed as gSysInfo.levelMsgTable (level overlays post to it) */
static SysMsgDesc mGameMsgTable[46] = {
    { 0, NULL, NULL }, { SYS_MSG_INIT, GameSysLevelStart, NULL }, { 2, NULL, NULL },
    { 3, GameSysMsg3, NULL }, { SYS_MSG_FRAME, (SysMsgHandler)GameSysJoystick, NULL },
    { 5, NULL, NULL }, { 6, NULL, NULL }, { 7, NULL, NULL }, { 8, NULL, NULL }, { 9, NULL, NULL },
    { 10, NULL, NULL }, { 11, NULL, NULL }, { 12, NULL, NULL }, { 13, NULL, NULL },
    { SYS_MSG_INTERFACE_UPDATE, (SysMsgHandler)InterfaceUpdate, NULL },
    { SYS_MSG_COUNTDOWN_UPDATE, (SysMsgHandler)InterfaceCountdownUpdate, NULL },
    { SYS_MSG_PARTICLE_UPDATE, (SysMsgHandler)ParticleUpdate, NULL },
    { SYS_MSG_TERRAIN_ACTIVATE, GameSysTerrainActivate, NULL },
    { 18, NULL, NULL }, { 19, NULL, NULL }, { 20, NULL, NULL }, { 21, NULL, NULL },
    { 22, NULL, NULL }, { 23, NULL, NULL }, { 24, NULL, NULL }, { 25, NULL, NULL },
    { 26, NULL, NULL }, { 27, NULL, NULL }, { 28, NULL, NULL }, { 29, NULL, NULL },
    { 30, NULL, NULL }, { SYS_MSG_TEXT_UPDATE, (SysMsgHandler)TextUpdate, NULL }, { 32, NULL, NULL },
    { SYS_MSG_END_OF_LEVEL, (SysMsgHandler)GameSysEOL, NULL }, { 34, NULL, NULL }, { 35, NULL, NULL },
    { 36, NULL, NULL }, { 37, NULL, NULL }, { 38, NULL, NULL }, { 39, NULL, NULL },
    { 40, NULL, NULL }, { 41, NULL, NULL }, { 42, NULL, NULL }, { 43, NULL, NULL },
    { 44, NULL, NULL }, { 45, NULL, NULL },
};

/* .sdata */
static s16 mUnused8010F644 = 0; /* unreferenced */
s16 gMoveRequestCount = 0;
s32 gCheatEnabled = 1;
static s32 mGobjPoolCursor = -1; /* last slot GameGetGobj handed out */
static s32 mUnused8010F650 = 0;  /* unreferenced */

/* .bss */
static Gobj mGobjPool[GOBJ_POOL_SIZE]; /* gobj pool */
static Gobj *mMoveRequests[GOBJ_MOVE_REQUEST_MAX];


extern s32 gExeTick;

int ratan2(int y, int x);
void EGSFrameSetPosition(EGSFrame *frame, s32 arg1, VECTOR32 *pos, VECTOR32 *move);
void SysChangeLevel(u32 level);
void InterfaceSetMode(s32 mode);
void EGSDisplayFromLetterbox(void (*done)(void));
void EGSDisplayToLetterbox(void (*done)(void));
static void GameSysLetterboxDone(void);
u8 SaveIsPlayerVirginal(void);
void SaveRestoreContinue(void);
void SavePlayerRestore(void);

void SYSGameInit(void) {
    gMoveRequestCount = 0;
}

s32 GameSysInitMoveInfo(MoveInfo **out) {
    *out = EGSMemMalloc(sizeof(MoveInfo));
    if (*out == NULL) {
        return 0;
    }
    (*out)->unk174 = 0;
    (*out)->unk17C = 0;
    (*out)->unk190 = 0;
    (*out)->pendingMove.vx = 0;
    (*out)->pendingMove.vy = 0;
    (*out)->pendingMove.vz = 0;
    return 1;
}

s32 GameSysIsTime(s32 since, u32 ticks) {
    return (u32)(gExeTick - since) >= ticks;
}

void GameSysTableHook(void) {
    gSysInfo.levelMsgTable = mGameMsgTable;
}

/* Octagonal approximation of the XZ distance between two points. */
s32 GameSysFuzzyMathXZDistance(VECTOR32 *a, VECTOR32 *b) {
    s32 dx;
    s32 dz;
    s32 dist;
    s32 diff;
    s32 half;
    s32 quarter;

    dx = a->vx - b->vx;
    if (dx < 0) {
        dx = b->vx - a->vx;
    }
    dz = a->vz - b->vz;
    dist = dx + dz;
    if (dz < 0) {
        dz = b->vz - a->vz;
        dist = dx + dz;
    }
    diff = dx - dz;
    half = dist >> 1;
    quarter = dist >> 2;
    if (diff < 0) {
        diff = dz - dx;
    }
    if (diff < half) {
        dist -= quarter;
    } else if (half + quarter >= diff) {
        dist -= dist >> 3;
    }
    return dist;
}

/* Re-activate terrain for the current level (on the scratchpad stack), then notify the level. */
static void GameSysTerrainActivate(SysMsg *msg) {
    SCRATCH_CALL_DS(TerrainUpdateActivation, "addu $4, $0, $0");
    SysPostMessage(SYS_MSG_TERRAIN_ACTIVATE, SYS_MSG_PRIORITY_HIGH, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
}

void GameSysEOL(void) {
    EGSDeviceControllerVibrate(VIBRATE_STOP, 0, 0);
    if (gSysInfo.level < LEVEL_SILO) {
        gSysInfo.level++;
        SysChangeLevel(gSysInfo.level);
        TextInitialize(0);
        SysSaveScreen();
        return;
    }
    SysHalt(SYS_HALT_TITLE);
}

static const s32 mGameUnitScale[4] = { 1, 1, 1, 0 }; /* starts every game TU's .rdata */

/* Level loaded: set up the player either fresh, from the continue point, or carried over. */
static void GameSysLevelStart(SysMsg *msg) {
    GameSysJoystickInit();
    WeaponInit();
    if (SaveIsPlayerVirginal()) {
        SaveObjectivesNTimersClear();
        PlayerReinit();
    } else if (gContinueLevel[0]) {
        SaveRestoreContinue();
    } else {
        SaveObjectivesNTimersClear();
        switch (gSysInfo.level) {
        /* levels that start a new mission: no carried-over loadout */
        case LEVEL_SUBWAY:
        case LEVEL_MUSEUM:
        case LEVEL_BASEEXT:
        case LEVEL_CHURCH:
        case LEVEL_WHOUSE:
            PlayerReinit();
            break;
        default:
            SavePlayerRestore();
            break;
        }
    }
    SysPostMessage(SYS_MSG_TERRAIN_ACTIVATE, SYS_MSG_PRIORITY_HIGH, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
}

static void GameSysMsg3(SysMsg *msg) {
}

s32 GameSysGetYRotationFromZ(VECTOR32 *dir, s32 *rotY) {
    *rotY = ratan2(dir->vx, dir->vz);
    return 0;
}

void GameSysRestartLevel(void) {
}

void GameSysRequestMove(Gobj *gobj) {
#line 402
    ASSERT(gMoveRequestCount < GOBJ_MOVE_REQUEST_MAX);
    mMoveRequests[gMoveRequestCount++] = gobj;
}

/* follows "s/game.c" in .rdata, so it comes after the first assert */
static const VECTOR32 mZeroVector = { 0, 0, 0, 0 }; /* zero vector */

static void GameSysApplyPendingMove(Gobj *gobj) {
    VECTOR32 pos;
    MoveInfo *move;
    VECTOR32 *pending;
    EGSFrame *frame;

    move = gobj->move;
    if (move != NULL && ((pending = &move->pendingMove, move->pendingMove.vx != 0) || move->pendingMove.vy != 0 || move->pendingMove.vz != 0)) {
        frame = gobj->anim->frame;
        pos.vx = frame->pos.vx;
        pos.vy = frame->pos.vy;
        pos.vz = frame->pos.vz;
        pos.vy = -pos.vy;
        pos.vx += pending->vx;
        pos.vy += pending->vy;
        pos.vz += pending->vz;
        EGSFrameSetPosition(frame, 0, &pos, pending);
    }
}

void GameSysProcessMoveRequests(void) {
    s16 i;

    for (i = 0; i < gMoveRequestCount; i++) {
        GameSysApplyPendingMove(mMoveRequests[i]);
    }
}

void GameSysClearMoveRequests(void) {
    VECTOR32 zero;
    s16 i;

    zero = mZeroVector;
    for (i = 0; i < gMoveRequestCount; i++) {
        mMoveRequests[i]->move->pendingMove = zero;
    }
    gMoveRequestCount = 0;
}

Gobj *GameGetGobj(s16 id) {
    s32 start;
    Gobj *gobj;

    start = mGobjPoolCursor;
    if (++mGobjPoolCursor >= GOBJ_POOL_SIZE) {
        mGobjPoolCursor = 0;
    }
    while (mGobjPoolCursor != start) {
        gobj = &mGobjPool[mGobjPoolCursor];
        if (gobj->id == -1) {
            gobj->id = id;
            return gobj;
        }
        if (++mGobjPoolCursor >= GOBJ_POOL_SIZE) {
            mGobjPoolCursor = 0;
        }
    }
#line 502
    ASSERT(0);
    return NULL;
}

s32 GameFreeGobj(s16 id) {
    GameObjectInfo *info;

    info = &gameObjectsInfo[id];
#line 514
    ASSERT(info->runtime != NULL);
#line 515
    ASSERT(info->runtime->id == id);
    info->runtime->id = -1;
    info->runtime = NULL;
    return 1;
}

static void GameSysLetterboxDone(void) {
}

void GameSysSetLetterBoxMode(u32 mode) {
    switch (mode) {
    case LETTERBOX_OFF:
        InterfaceSetMode(1);
        EGSDisplayFromLetterbox(GameSysLetterboxDone);
        break;
    case LETTERBOX_ON:
        InterfaceSetMode(0);
        EGSDisplayToLetterbox(GameSysLetterboxDone);
        break;
    case LETTERBOX_ON_NOW:
        InterfaceSetMode(0);
        EGSDisplayToLetterbox(NULL);
        break;
    case LETTERBOX_OFF_NOW:
        EGSDisplayFromLetterbox(NULL);
        if (gInterfaceCurrentMode == 0) {
            InterfaceSetMode(1);
        }
        break;
    }
}
