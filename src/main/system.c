#include "common.h"
#include "onevector.h"
#include "system.h"
#include "gameobj.h"
#include "scratch.h"
#include "cas.h"
#include "friendly.h"
#include "game.h"
#include "gamecam.h"
#include "npc.h"
#include "pickup.h"
#include "shadow.h"
#include "stream.h"
#include "text.h"
#include "main.h"
#include "egsdev.h"
#include "egsdisp.h"
#include "camera.h"

void PLAYERObjDispatch(SysMsg *msg), NPCObjDispatch(SysMsg *msg), COMPUTERObjDispatch(SysMsg *msg);
void DOORObjDispatch(SysMsg *msg), CAMERAObjDispatch(SysMsg *msg), ELEVATORObjDispatch(SysMsg *msg);
void SPECIALObjDispatch(SysMsg *msg), FIREObjDispatch(SysMsg *msg), GENObjDispatch(SysMsg *msg);
void LASERObjDispatch(SysMsg *msg), LIGHTObjDispatch(SysMsg *msg), INTERACTObjDispatch(SysMsg *msg);
void SWITCHObjDispatch(SysMsg *msg), GLASSObjDispatch(SysMsg *msg), TGTObjDispatch(SysMsg *msg);
void ANIMATEDObjDispatch(SysMsg *msg), NPCGenDispatch(SysMsg *msg), BOMBObjDispatch(SysMsg *msg);
void EFFECTS2ObjDispatch(SysMsg *msg), EFFECTSObjDispatch(SysMsg *msg);
void ROTATINGObjDispatch(SysMsg *msg), PICKUPObjDispatch(SysMsg *msg);
static void SysMsgEnterOverlay(SysMsg *msg);
void ENTEROverlay(SysMsg *msg); /* init.ovl */
/* level overlays' object handlers */
void CHOPPERObjDispatch(SysMsg *msg);    /* chopper.ovl */
void FALLINGObjDispatch(SysMsg *msg);    /* cave.ovl */
void SPOTLIGHTObjDispatch(SysMsg *msg);  /* baseext.ovl */
void ALERTLIGHTObjDispatch(SysMsg *msg); /* baseext.ovl */
void PLATFORMObjDispatch(SysMsg *msg);   /* whouse.ovl */
void TRAINObjDispatch(SysMsg *msg);      /* subway.ovl */
void BOSSObjDispatch(SysMsg *msg);       /* park2.ovl */
void TGTMUSEUMObjDispatch(SysMsg *msg);  /* museum.ovl */
void TGTMUSEUM2ObjDispatch(SysMsg *msg); /* museum.ovl */
void TitleSaveScreen(void);     /* title.ovl */

/* .data */
SysMsgHandler gDispatchFunctions[125] = {
    PLAYERObjDispatch, NPCObjDispatch, NPCObjDispatch, CHOPPERObjDispatch,
    COMPUTERObjDispatch, COMPUTERObjDispatch, DOORObjDispatch, DOORObjDispatch, CAMERAObjDispatch,
    CAMERAObjDispatch, DOORObjDispatch, ELEVATORObjDispatch, ELEVATORObjDispatch,
    ELEVATORObjDispatch, SPECIALObjDispatch, FALLINGObjDispatch, FIREObjDispatch,
    GENObjDispatch, LASERObjDispatch, LIGHTObjDispatch, LIGHTObjDispatch, LIGHTObjDispatch,
    SPOTLIGHTObjDispatch, PLATFORMObjDispatch, SPECIALObjDispatch, GENObjDispatch,
    INTERACTObjDispatch, SWITCHObjDispatch, SWITCHObjDispatch, SWITCHObjDispatch,
    TRAINObjDispatch, TRAINObjDispatch, GLASSObjDispatch, TGTObjDispatch,
    SPECIALObjDispatch, LIGHTObjDispatch, SWITCHObjDispatch, FIREObjDispatch, NULL, FIREObjDispatch,
    LIGHTObjDispatch, ANIMATEDObjDispatch, NPCGenDispatch, NULL, TGTObjDispatch, GLASSObjDispatch,
    BOMBObjDispatch, EFFECTS2ObjDispatch, FIREObjDispatch, LIGHTObjDispatch, NULL, LIGHTObjDispatch,
    LIGHTObjDispatch, NPCObjDispatch, EFFECTSObjDispatch, GLASSObjDispatch, TGTObjDispatch,
    EFFECTS2ObjDispatch, SWITCHObjDispatch, DOORObjDispatch, BOSSObjDispatch,
    TGTObjDispatch, DOORObjDispatch, ROTATINGObjDispatch, ELEVATORObjDispatch, SWITCHObjDispatch,
    TGTObjDispatch, TGTMUSEUMObjDispatch, TGTObjDispatch, TGTObjDispatch, LIGHTObjDispatch,
    LIGHTObjDispatch, LIGHTObjDispatch, DOORObjDispatch, TGTObjDispatch, TGTObjDispatch,
    NPCObjDispatch, GLASSObjDispatch, GENObjDispatch, PICKUPObjDispatch, PICKUPObjDispatch,
    GLASSObjDispatch, GLASSObjDispatch, EFFECTSObjDispatch, DOORObjDispatch, GLASSObjDispatch,
    GLASSObjDispatch, INTERACTObjDispatch, INTERACTObjDispatch, INTERACTObjDispatch,
    FIREObjDispatch, EFFECTS2ObjDispatch, NPCObjDispatch, SPECIALObjDispatch, LIGHTObjDispatch,
    SPECIALObjDispatch, DOORObjDispatch, DOORObjDispatch, TGTObjDispatch, AUTOPICKUPObjDispatch,
    INTERACTObjDispatch, NPCObjDispatch, TGTObjDispatch, TGTObjDispatch, SPECIALObjDispatch,
    SPECIALObjDispatch, SWITCHObjDispatch, LIGHTObjDispatch, INTERACTObjDispatch, LIGHTObjDispatch,
    ALERTLIGHTObjDispatch, LIGHTObjDispatch, GLASSObjDispatch, DOORObjDispatch,
    TGTMUSEUM2ObjDispatch, SPECIALObjDispatch, SPECIALObjDispatch, EFFECTSObjDispatch,
    DOORObjDispatch, CAMERAObjDispatch, ELEVATORObjDispatch, SWITCHObjDispatch, SWITCHObjDispatch,
    SWITCHObjDispatch, SWITCHObjDispatch,
};
int mSystemStateStack[10] = { 0 };
char tcOverlay[16] = { 0 };
static SysMsgDesc gSysMsgTable[2] = { { 0, NULL, NULL }, { 1, SysMsgEnterOverlay, NULL } };
static u8 mMovieVramPages[SYS_MOVIE_VRAM_PAGES] = { /* texture pages the movie decoder overwrites */
    0x00, 0x01, 0x02, 0x06, 0x07, 0x08, 0x10, 0x11, 0x12, 0x16, 0x17, 0x18,
};

#define TEXT_WINDOW_NONE 0xFF
#define TEXT_CHAR_SIZE 0x2C /* sizeof(TextChar), text.c */
#define DEBUG_TEXT_CHARS 20

/* .sdata */
static char mBlankString[] = "";
int mSystemStateDepth = 1;
int gSystemState = 0;
u8 gSysHaltState = 1;
void (*gSysMovieDoneCallback)(void) = NULL;
s32 gSysFrameCounter = 0;
u8 gUsePCFiles = 0;
u8 gSystemStopDebugDisplay = 0; /* debug overlay (top-right status window) */
static u8 mDebugWindow = TEXT_WINDOW_NONE;
static s32 mDebugInvulnerableShown = 1;
static char mDebugFrameText[] = "FR ";
static char mDebugInvulnerableText[] = "INV";
static char mDebugPlaceholderText[] = "XX";
/* then SysStall's literals "%s.OVL" and "MENU" */

/* .sbss */
static u16 mDebugFlagStrings[2]; /* "FR ", "INV" */
static u16 mDebugSectorString;   /* sector name or CD error */
static u16 mDebugLoadString[4];  /* display load; only [0] is used, but the object is 8 bytes */

/* .bss */
static ExeTickTimer mExeTickTimers[SYS_EXE_TICK_TIMER_MAX];
static SysMsgQueue mSysMsgQueue;
static SysMsgQueue mSysMsgQueueNext;
static u8 mDebugTextChars[DEBUG_TEXT_CHARS][TEXT_CHAR_SIZE];

/* commons this TU reaches through $gp */
EGSListNode *exeTickTimerList;
void (*gStallCallback)(void);
u8 gStallFaded;
u8 gStallLoaded;

extern s16 gGabeSector;
extern char **gSectorMap; /* 0x10 bytes per sector, name first */
u8 TextAddWindow(s32 x, s32 y, s32 w, s32 h);
void TextSpriteInitialize(void *buf, s32 count);
u16 TextAddString(u8 window, char *str, s32 ticks, void *sprites);
void TextAddStringMulti(u8 window, s32 n, char **strs, s32 ticks, void *sprites, u16 *ids);
void TextSetStringIntensity(u16 str, s32 r, s32 g, s32 b);
u16 TextReplaceString(u16 str, char *text);
void TextRemoveWindow(u8 window);
void EGSDisplayGetLoad(s16 *a, s16 *b, s32 *c, char **text);
void FriendlyPreparePlayerAndCameraFaceListsBeforeUse(s32);
void MovementUpdateAfterDisplay(void);
void MovementUpdateBeforeDisplay(void);
void SysExeTickUpdate(void);
static void SysSortMsgQueue(SysMsgQueue *src, SysMsgQueue *dst);

/* Functions missing from siphon.map were static in system.c. */
static void SysEnterState(u32 state, int push);

void SysChangeLevel(u32 level) {
#line 329
    ASSERT(level < LEVEL_COUNT);
    gContinueLevel[0] = 0;
    SysHalt(SYS_HALT_CHANGE_LEVEL);
    gSysInfo.level = level;
}

void SysInit(u8 mode) {
    int i;
    GameObjectRuntime *rt;
    GameObjectModel *model;

    gSystemTick = 0;
    EGSDebugInit(0);
    EGSMemInit(0x801FF000);
    EGSDebugInit(0);

    if (mode == SYS_HALT_RESTART) {
        for (i = 0; i < gLevelGameObjCount; i++) {
            rt = gameObjectsInfo[i].runtime;
            model = NULL;
            if (rt != NULL) {
                if (rt->anim != NULL) {
                    model = rt->anim->model;
                }
                if (model != NULL && (model->flags & GOBJ_MODEL_FLAG_400000)) {
                    model->display->unk10 = 0;
                }
            }
        }
    }

    if (mode == SYS_HALT_BOOT) {
#line 471
        ASSERT(EGSDeviceGraphicsInit(384, 240, 0) == 0);
        EGSDeviceCounterInitSystemClock();
        EGSDeviceCdInit();
        SysLoadTextureCacheOverlay("MOVIE.OVL", 0);
        EGSDeviceControllerInit();
        EGSDisplayInit();
        if (mSystemStateDepth != mode) {
            mSystemStateDepth = mode;
        }
    } else {
        EGSDisplayInit();
        EGSDisplayReinitCameras();
        EGSDeviceRender();
        EGSDeviceRender();
        PauseTerrainStream();
        UnpauseTerrainStream();
        BreakDraw();
    }

    SysLoadOverlay("INIT.OVL", _init_org, 0);
    SYSCasInit();
    SYSCameraInit();
    SYSMovementInit();
    SYSGameInit();
    ShadowInit();

    for (i = 0; i < SYS_MSG_QUEUE_MAX; i++) {
        mSysMsgQueue.msgs[i].id = 0;
    }
    mSysMsgQueue.count = 0;

    GameSysTableHook();
    gLevelReady = 0;
    SysPostMessage(MSG_START, SYS_MSG_IMMEDIATE, SYS_MSG_GLOBAL, SYS_MSG_GLOBAL, mode, 0, 0, 0);
    if (mode != SYS_HALT_BOOT) {
        TerrainUpdateActivation(1);
    } else {
        SysStatePush(SYS_STATE_TITLE);
    }
    mDebugWindow = TEXT_WINDOW_NONE;
}

void CopyMsgToSysQueue(SysMsg *msg) {
    EGSMiscMemcpy(&mSysMsgQueue.msgs[mSysMsgQueue.count], msg, sizeof(SysMsg) / 4);
    mSysMsgQueue.count++;
}

/* Dispatch loop tells: the count test reads `queue->count` with queue re-set to the symbol
 * after msg = &SYM.msgs[i], so cse's use_related_value turns SYM into (SYM+4 reg) - 4
 * (`lw -4(s4)`); `table = gDispatchFunctions` inside the loop is hoisted by loop.c after the
 * duplicated exit test; the global/level arms call the handler directly (cross-jumping
 * merges their jalr with the dispatch arm's, skipping its NULL test); "XX" goes through a
 * local so it stays in s1; the final SPAD restore carries the load-delay nop itself. */
void SysExecute(void) {
    char *noDmgText[2];
    s16 loadA;
    s16 loadB;
    s32 loadC;
    char *loadText;
    SysMsg *msg;
    SysMsgHandler fn;
    SysMsgHandler *dispatch;
    SysMsgHandler *table;
    SysMsgQueue *queue;
    int i;
    int n;
    char *xx;
    s32 to;
    s32 noDamage;

    gExeTick++;
    FriendlyPreparePlayerAndCameraFaceListsBeforeUse(1);
    SPAD_ENTER();
    GameCameraUpdateLeadAndWatchOffsets();
    SPAD_LEAVE();
    CameraUpdateAfterDisplay();
    SPAD_ENTER();
    SysPostMessage(MSG_FRAME, SYS_MSG_IMMEDIATE, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
    SPAD_LEAVE();
    MovementUpdateAfterDisplay();
    SPAD_ENTER();
    GameSysProcessMoveRequests();
    SPAD_LEAVE();
    GameSysClearMoveRequests();
    FriendlyRevertPlayerAndCameraFaceListsAfterUse();
    CASProcess();
    SysExeTickUpdate();

    queue = &mSysMsgQueueNext;
    SysSortMsgQueue(&mSysMsgQueue, queue);
    n = queue->count;
    for (i = 0; i < n; i++) {
        table = gDispatchFunctions;
        msg = &mSysMsgQueueNext.msgs[i];
        queue = &mSysMsgQueueNext;
        to = msg->to;
        if (queue->count == 0) {
            break;
        }
        if (to == SYS_MSG_GLOBAL) {
            gSysMsgTable[msg->id].handle(msg);
        } else if (to == SYS_MSG_LEVEL || to == SYS_MSG_LEVEL_RAW) {
            gSysInfo.levelMsgTable[msg->id].handle(msg);
        } else {
            if (to != SYS_MSG_OBJ_666) {
                dispatch = &table[gameObjectsModelInfo[gameObjectsInfo[to].modelIndex].type];
            } else {
                dispatch = &table[SYS_MSG_OBJ_666];
            }
            fn = *dispatch;
            if (fn != NULL) {
                fn(msg);
            }
        }
    }

    if (!gSystemStopDebugDisplay) {
        if (!(gSystemTick & 3)) {
            noDamage = NPCDebugGetNoDamageFlag();
            if (mDebugWindow == TEXT_WINDOW_NONE) {
                noDmgText[0] = mDebugFrameText;
                noDmgText[1] = mDebugInvulnerableText;
                mDebugInvulnerableShown = 1;
                mDebugWindow = TextAddWindow(70, -85, 92, 75);
                TextSetWindowJustification(mDebugWindow, 1);
                TextSpriteInitialize(mDebugTextChars, DEBUG_TEXT_CHARS);
                xx = mDebugPlaceholderText;
                mDebugSectorString = TextAddString(mDebugWindow, xx, -1, mDebugTextChars);
                TextAddStringMulti(mDebugWindow, 2, noDmgText, -1, mDebugTextChars[16], mDebugFlagStrings);
                TextSetStringIntensity(mDebugSectorString, 0xA0, 0x60, 0xA0);
                TextSetStringIntensity(mDebugFlagStrings[1], 0x30, 0x60, 0xA0);
                mDebugLoadString[0] = TextAddString(mDebugWindow, xx, -1, mDebugTextChars[21]); /* past the end */
                mDebugFlagStrings[0] = TextReplaceString(mDebugFlagStrings[0], mBlankString);
                TextSetStringIntensity(mDebugLoadString[0], 0xA0, 0x50, 0x30);
            }
            mDebugSectorString = TextReplaceString(mDebugSectorString, cdError[0] ? cdError : gSectorMap[gGabeSector * 4]);
            EGSDisplayGetLoad(&loadA, &loadB, &loadC, &loadText);
            mDebugLoadString[0] = TextReplaceString(mDebugLoadString[0], loadText);
            if (noDamage != mDebugInvulnerableShown) {
                mDebugFlagStrings[1] = TextReplaceString(mDebugFlagStrings[1], noDamage ? mDebugInvulnerableText : mBlankString);
                mDebugInvulnerableShown = noDamage;
            }
        }
    } else if (mDebugWindow != TEXT_WINDOW_NONE) {
        TextRemoveWindow(mDebugWindow);
        mDebugWindow = TEXT_WINDOW_NONE;
    }

    MovementUpdateBeforeDisplay();
    SPAD_ENTER();
    ShadowProcess();
    SPAD_LEAVE();
    SPAD_ENTER();
    CameraUpdateBeforeDisplay();
    __asm__ volatile("lui $29, 0x1F80\n\tlw $29, 0($29)\n\tnop");
}

void SysPostMessage(u8 id, u8 priority, s32 from, s32 to, s32 d0, s32 d1, s32 d2, s32 d3) {
    SysMsg *msg;
    SysMsg local;
    SysMsgHandler fn;
    SysMsgHandler *dispatch;
    SysMsgHandler *table;
    int i;

    if (id == 0 || mSysMsgQueue.count >= SYS_MSG_QUEUE_MAX) {
        return;
    }
    msg = &mSysMsgQueue.msgs[mSysMsgQueue.count];

    if (from == SYS_MSG_GLOBAL) {
        if (gSysMsgTable[id].onPost != NULL) {
            gSysMsgTable[id].onPost(msg, d0, d1, d2, d3);
        }
    } else if (from == SYS_MSG_LEVEL) {
        if (gSysInfo.levelMsgTable[id].onPost != NULL) {
            gSysInfo.levelMsgTable[id].onPost(msg, d0, d1, d2, d3);
        }
    }

    if (priority == SYS_MSG_IMMEDIATE) {
        if (to == SYS_MSG_GLOBAL) {
            msg->data[0] = d0;
            gSysMsgTable[id].handle(msg);
        } else if (to == SYS_MSG_LEVEL) {
            gSysInfo.levelMsgTable[id].handle(msg);
        } else if (to == SYS_MSG_LEVEL_RAW) {
            local.id = id;
            local.priority = priority;
            local.from = from;
            local.to = to;
            gSysInfo.levelMsgTable[id].handle(&local);
        } else {
            table = gDispatchFunctions;
            if (to != SYS_MSG_OBJ_666) {
                dispatch = &table[gameObjectsModelInfo[gameObjectsInfo[to].modelIndex].type];
            } else {
                dispatch = &table[SYS_MSG_OBJ_666];
            }
            fn = *dispatch;
            local.id = id;
            local.priority = priority;
            local.from = from;
            local.to = to;
            local.data[0] = d0;
            local.data[1] = d1;
            local.data[2] = d2;
            local.data[3] = d3;
            if (fn != NULL) {
                fn(&local);
            }
        }
        return;
    }

    for (i = 0; i < mSysMsgQueue.count; i++) {
        if (mSysMsgQueue.msgs[i].id == id && mSysMsgQueue.msgs[i].from == from &&
            mSysMsgQueue.msgs[i].to == to && to != SYS_MSG_LEVEL) {
            return;
        }
    }
    msg->id = id;
    msg->priority = priority;
    msg->from = from;
    msg->to = to;
    mSysMsgQueue.count++;
}

/* Move queued messages from src to dst, highest priority (0) first. */
void SysSortMsgQueue(SysMsgQueue *src, SysMsgQueue *dst) {
    int count;
    int priority;
    int n;
    int i;
    u16 id;

    count = 0;
    n = src->count;
    for (priority = 0; priority < SYS_MSG_PRIORITY_COUNT; priority++) {
        if (n == 0) {
            break;
        }
        for (i = 0; i < n; i++) {
            if (src->msgs[i].priority == priority) {
                id = src->msgs[i].id;
                if (id != 0 && (gInEOLState == 0 || (id != MSG_UPDATE && id != MSG_TERRAIN_ACTIVATE))) {
                    EGSMiscMemcpy(&dst->msgs[count++], &src->msgs[i], sizeof(SysMsg) / 4);
                    src->msgs[i].id = 0;
                }
            }
        }
    }
    src->count = 0;
    dst->count = count;
}

void SysFlushMsgQueue(void) {
    int i;

    for (i = 0; i < SYS_MSG_QUEUE_MAX; i++) {
        mSysMsgQueue.msgs[i].id = 0;
        mSysMsgQueueNext.msgs[i].id = 0;
    }
    mSysMsgQueue.count = 0;
    mSysMsgQueueNext.count = 0;
}

s32 SysLoadData(char *name, void **buf, s32 size) {
    char path[56];
    s32 file;
    u32 len;
    s32 nread;
    s32 err;

    strcpy(path, name);
    if (EGSFileOpen(path, &file) != 0) {
        sprintf(path, "\\COMMON\\%s;1", name);
        if (EGSFileOpen(path, &file) != 0) {
            sprintf(path, "\\%s\\%s;1", gLevelNames[gSysInfo.level], name);
            if (EGSFileOpen(path, &file) != 0) {
                SysIsPaused();
                return 0;
            }
        }
    }

    if (size < 0) {
        EGSFileGetBufferSize(file, &len);
        if (len < ABS(size)) {
            len = ABS(size);
        }
        *buf = EGSMemMalloc(len);
    } else if (size != 0) {
        len = size;
    } else {
        EGSFileGetBufferSize(file, &len);
        *buf = EGSMemMalloc(len);
    }

    if (*buf == NULL) {
        EGSFileClose(&file);
        return 0;
    }
    err = EGSFileRead(file, *buf, len, &nread);
    EGSFileClose(&file);
    if (err != 0) {
        *buf = NULL;
        return 0;
    }
    return len;
}

/* Returns the loaded size. */
s32 SysLoadOverlay(char *name, u8 *addr, u8 viaBuffer) {
    char path[56];
    s32 file;
    u32 len;
    s32 nread;
    u8 *dst;
    u32 max;

    DrawSync(0);
    sprintf(path, "\\BIN\\%s;1", name);
#line 1135
    ASSERT(EGSFileOpen(path, &file) == 0);
    EGSFileGetBufferSize(file, &len);
    dst = _tcache_org;
    if (!viaBuffer) {
        dst = addr;
    }
#line 1139
    ASSERT(EGSFileRead(file, dst, len, &nread) == 0);
    if (viaBuffer) {
        len = (len + 3) & ~3;
        max = len < (u32)(_init_org - _levspec_org) ? len : (u32)(_init_org - _levspec_org);
        len = max;
        EGSMiscMemcpy(addr, _tcache_org, max >> 2);
        EGSMemRegisterVariableOverlayEnd(_levspec_org + len);
        tcOverlay[0] = 0;
    }
    EGSFileClose(&file);
    return len;
}

void SysLoadTextureCacheOverlay(char *name, u8 arg1) {
    if (name == NULL) {
        tcOverlay[0] = 0;
        return;
    }
    if (strcmp(name, tcOverlay) != 0) {
        SysLoadOverlay(name, _tcache_org, arg1);
        strcpy(tcOverlay, name);
    }
}

void SysStreamTextureCacheOverlay(char *name, void (*done)(s32)) {
    char path[56];

    DrawSync(0);
    sprintf(path, "\\BIN\\%s;1", name);
    if (strcmp(name, tcOverlay) == 0) {
        done(0);
        return;
    }
    StreamOverlay(path, _tcache_org, 0x9800, (u8)name[0] | 0xFF000000, done);
    /* first byte stays cleared until the stream finishes */
    strcpy(tcOverlay + 1, name + 1);
    tcOverlay[0] = 0;
}

void SysMenuStallDone(void) {
    InterfaceForceOff();
    EGSDisplayFadeOff();
    SysStatePop();
}

void StallOverlayCallback(void) {
    gStallLoaded = 1;
}

void StallFadeCallback(void) {
    gStallFaded = 1;
}

void SysStall(char *overlay, s32 fadeSpeed, void (*callback)(void)) {
    char name[24];

    SysStatePush(SYS_STATE_STALL);
    gStallLoaded = 0;
    gStallFaded = 0;
    gStallCallback = callback;
    GameSysSetLetterBoxMode(LETTERBOX_OFF_NOW);
    EGSDisplayFade(1, fadeSpeed, StallFadeCallback);
    SysStopXA();
    sprintf(name, "%s.OVL", overlay);
    SysStreamTextureCacheOverlay(name, (void (*)(s32))StallOverlayCallback);
}

void SysStallCheck(void) {
    if (gStallLoaded != 0 && gStallFaded != 0) {
        gStallCallback();
    }
}

static void SysEnterState(u32 state, int push) {
    gSystemState = state;
    switch (state) {
    case SYS_STATE_GAME:
        SysPauseSound(0);
        UnpauseTerrainStream();
        break;
    case SYS_STATE_LOADING:
    case SYS_STATE_HALTED:
    case SYS_STATE_EOL:
    case SYS_STATE_SKIP_SORT:
    case SYS_STATE_LOADED:
    case SYS_STATE_STALL:
        break;
    case SYS_STATE_MOVIE:
        PauseTerrainStream();
        break;
    case SYS_STATE_TITLE:
        StreamSynchronous();
        if (gLevelRestartHeap != NULL) {
            gObjPlayer = NULL;
            EGSDisplayStopLevel();
            DrawSync(0);
        }
        SysLoadOverlay("TITLE.OVL", _levspec_org, 1);
        SysLoadTextureCacheOverlay("MOVIE.OVL", 0);
        if (gLevelRestartHeap != NULL) {
            EGSMemSetHeap(gLevelRestartHeap);
            EGSDisplayResetOTs();
            EGSDisplayMalloc(EGSMemAvail());
        }
        break;
    case SYS_STATE_MENU:
        if (push) {
            SysStall("MENU", 14, SysMenuStallDone);
        }
        break;
    case SYS_STATE_COUNT:
#line 1350
        ASSERT(state < SYS_STATE_COUNT);
        break;
    default:
#line 1355
        ASSERT(0);
        break;
    }
}

void SysStatePush(int state) {
#line 1364
    ASSERT(mSystemStateDepth < SYS_STATE_STACK_MAX);
    mSystemStateStack[++mSystemStateDepth] = state;
    SysEnterState(state, 1);
}

void SysStatePop(void) {
#line 1379
    ASSERT(mSystemStateDepth > 0);
    mSystemStateDepth--;
    SysEnterState(mSystemStateStack[mSystemStateDepth], 0);
}

void SysSetState(int state) {
    mSystemStateStack[mSystemStateDepth] = state;
    SysEnterState(state, 1);
}

void SysSaveScreen(void) {
    GameSysSetLetterBoxMode(LETTERBOX_OFF_NOW);
    PauseTerrainStream();
    SysStatePush(SYS_STATE_TITLE);
    TitleSaveScreen();
}

int SysIsPaused(void) {
    return gSystemState != SYS_STATE_GAME && gSystemState != SYS_STATE_EOL && gSystemState != SYS_STATE_SKIP_SORT &&
           gSystemState != SYS_STATE_STALL;
}

void SysHalt(u8 mode) {
    EGSDeviceControllerVibrate(VIBRATE_STOP, 0, 0);
    if (mode == SYS_HALT_RESTART) {
        SysStopAllSongs();
    } else {
        SysStopSound();
    }
    SysStatePush(SYS_STATE_HALTED);
    gSysHaltState = mode;
}

void SysUnhalt(void) {
    UnpauseTerrainStream();
    SysStatePop();
    gSysHaltState = SYS_HALT_NONE;
}

u8 SysGetMovieStatus(void) {
    return gMovieInfo.playing;
}

/* MSG_START: run the init overlay (it reads the halt mode from msg->data[0]). */
static void SysMsgEnterOverlay(SysMsg *msg) {
    ENTEROverlay(msg);
}

void SysMovieFadeInDone(void) {
    if (gPlayerRadioFlag == 0) {
        GameSysSetLetterBoxMode(LETTERBOX_OFF);
    }
}

void SysStopMovie(void) {
    s32 volume;
    int i;
    u8 page;
    void *camera;

    volume = SysSoundGetMasterVolume(2);
    SysSoundSetMasterVolume(2, 0);
    camera = gCamera->display;
    gLevelReady = 1;
    EGSDisplayDeleteMovie(camera);
    EGSDeviceGraphicsSetResolution(384, 240);
    EGSDeviceGraphicsSetColorMode(0);
    EGSDisplayMovieMalloc(NULL, 0);
    MovieClose();
    UnpauseTerrainStream();
    UnpauseTerrainStream();

    if (gMovieInfo.playing) {
        EGSDisplayFlush();
        if (gSystemState != SYS_STATE_TITLE && gMovieInfo.doneMsgId != MSG_END_OF_LEVEL) {
            /* the decoder used these pages; stream their textures back in */
            for (i = 0; i < SYS_MOVIE_VRAM_PAGES; i++) {
                page = mMovieVramPages[i];
                if (gTexturePageMap[page]) {
                    StreamVramPage(page, 0);
                }
            }
            StreamSynchronous();
        }
    }
    if (gSystemState != SYS_STATE_TITLE) {
        GameSysSetLetterBoxMode(LETTERBOX_ON_NOW);
        EGSDisplayFade(-1, 7, SysMovieFadeInDone);
    }

    gMovieInfo.playing = 0;
    if (gMovieInfo.doneMsgId == MSG_END_OF_LEVEL) {
        EGSDisplayQueueInterrupt(GameSysEOL, 2, 0);
    } else if (gMovieInfo.doneMsgId != 0) {
        SysPostMessage(gMovieInfo.doneMsgId, 3, gMovieInfo.doneMsgFrom, gMovieInfo.doneMsgTo, 0, 0, 0, 0);
    }
    if (gSystemState == SYS_STATE_MOVIE) {
        SysStatePop();
    }
    SysSoundSetMasterVolume(2, volume);
    if (gSysMovieDoneCallback != NULL) {
        gSysMovieDoneCallback();
        gSysMovieDoneCallback = NULL;
    }
}

void SysPlayMovieCB(void) {
    EGSDisplayMovieMalloc(_init_org, gMovieInfo.bufferSize + 0x11000);
    if (gSystemState != SYS_STATE_TITLE) {
        SysStatePush(SYS_STATE_MOVIE);
        SysSetMusicExciteLevel(1);
    }
    gMovieInfo.playing = 1;
    EGSDisplayFlush();
    EGSDeviceGraphicsSetResolution(gMovieInfo.width, gMovieInfo.height);
    EGSDisplayAddMovie(gCamera->display, 1);
    PrepareMovieSound();
}

void SysPlayMovie(MovieInfo *info) {
    s32 pos[6];
    char path[56];
    u8 *buf;
    s32 err;

    buf = _init_org;
    err = 5;
    if (!StreamLock()) {
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        } else {
            PauseTerrainStream();
            UnpauseTerrainStream();
            StreamLock();
        }
    }
    SysLoadTextureCacheOverlay("MOVIE.OVL", 0);
    MovieSetStreamBufferNumSectors(25);
    if (gMovieInfo.playing) {
        SysStopMovie();
        gMovieInfo.playing = 0;
    }

    /* absolute paths are used as-is, bare names live in \\MOVIES\\ */
    sprintf(path, "%s%s.STR;1",
            (info->name[0] != '\\' && info->name[0] != '/') ? "\\MOVIES\\" : mBlankString, info->name);
    gMovieInfo = *info;

    if (gUsePCFiles) {
        err = 5;
    } else if (EGSFileSearchCD(pos, path) != 0) {
        MovieSetDoubleDecodeBuffers(0);
        if (info->trueColor) {
            EGSDeviceGraphicsSetColorMode(1);
        }
        if (info->halfSize) {
            gMovieInfo.bufferSize = 0x20F58;
        } else {
            gMovieInfo.bufferSize = 0x25D78;
        }
        err = MovieOpen(path, info->unk84, info->halfSize, -1, SysStopMovie, buf, gMovieInfo.bufferSize);
    }

    if (err == 0) {
        if (gSystemState != SYS_STATE_TITLE) {
            EGSDisplayFadeFull();
        }
        SysPlayMovieCB();
        return;
    }
    gMovieInfo.playing = 0;
    if (gSystemState != SYS_STATE_TITLE) {
        EGSDisplayFadeFull();
    }
    if (gSystemState == SYS_STATE_MOVIE) {
        SysStatePop();
    }
    SysStopMovie();
}

void SysExeTickQueueInit(void) {
    int i;

    exeTickTimerList = NULL;
    for (i = 0; i < SYS_EXE_TICK_TIMER_MAX; i++) {
        mExeTickTimers[i].callback = NULL;
        mExeTickTimers[i].ticks = 0;
        mExeTickTimers[i].arg = 0;
    }
}

void SysExeTickQueueTimer(void (*callback)(s32), s32 ticks, s32 arg) {
    EGSListNode *node;
    ExeTickTimer *timer;
    int i;

    for (node = exeTickTimerList; node != NULL; node = node->next) {
        timer = node->data;
        if (timer->callback == callback && timer->arg == arg) {
            if (ticks == 0) {
                EGSListRemove(&exeTickTimerList, node);
                timer->callback = NULL;
            } else {
                timer->ticks = ticks;
            }
            return;
        }
    }
    if (ticks != 0) {
        for (i = 0; i < SYS_EXE_TICK_TIMER_MAX; i++) {
            timer = &mExeTickTimers[i];
            if (timer->callback == NULL) {
                break;
            }
        }
#line 1780
        ASSERT(i < SYS_EXE_TICK_TIMER_MAX);
        timer->callback = callback;
        timer->ticks = ticks;
        timer->arg = arg;
        EGSListAdd(&exeTickTimerList, timer);
    }
}

s32 SysExeTickGetTimerTicks(void (*callback)(s32)) {
    int i;
    ExeTickTimer *timer;

    for (i = 0, timer = mExeTickTimers; i < SYS_EXE_TICK_TIMER_MAX; i++, timer++) {
        if (timer->callback == callback) {
            return timer->ticks;
        }
    }
    return 0;
}

void SysExeTickUpdate(void) {
    EGSListNode *node;
    EGSListNode *next;
    ExeTickTimer *timer;
    void (*callback)(s32);

    for (node = exeTickTimerList; node != NULL; node = next) {
        timer = node->data;
        next = node->next;
        if (--timer->ticks == 0) {
            callback = timer->callback;
            timer->callback = NULL;
            EGSListRemove(&exeTickTimerList, node);
            callback(timer->arg);
        }
    }
}

