#ifndef SYSTEM_H
#define SYSTEM_H

#include "game.h"
#include "egsmisc.h"
#include "egsfile.h"

#define SYS_STATE_STACK_MAX 10
#define SYS_MSG_QUEUE_MAX 100
#define SYS_MSG_PRIORITY_COUNT 5

/* System states (gSystemState and the SysStatePush stack). */
#define SYS_STATE_GAME 0
#define SYS_STATE_LOADING 1    /* init.ovl is loading a level */
#define SYS_STATE_HALTED 2     /* MainLoop reinitialises according to gSysHaltState */
#define SYS_STATE_MOVIE 3
#define SYS_STATE_TITLE 4
#define SYS_STATE_EOL 5        /* end of level: the game keeps running under the fade */
#define SYS_STATE_SKIP_SORT 6  /* display mode changed: skip one sort, then pop */
#define SYS_STATE_MENU 7
#define SYS_STATE_LOADED 8     /* "level loaded" message up until a button (not Start/Select) is pressed */
#define SYS_STATE_STALL 9
#define SYS_STATE_COUNT 10

/* gSysHaltState: why the game was halted (SysHalt), i.e. how SysInit restarts it. */
#define SYS_HALT_NONE 0
#define SYS_HALT_BOOT 1         /* power on */
#define SYS_HALT_CRASH 2        /* restarted from the crash screen */
#define SYS_HALT_RESTART 3      /* restart the current level */
#define SYS_HALT_CHANGE_LEVEL 4 /* SysChangeLevel */
#define SYS_HALT_TITLE 5        /* back to the title screen */

/* Levels: gSysInfo.level, an index into gLevelNames (and init.ovl's per-level tables) */
enum {
    LEVEL_SUBWAY,
    LEVEL_SUBWAY2,
    LEVEL_SUBWAY3,
    LEVEL_PARK,
    LEVEL_PARK2,
    LEVEL_MUSEUM,
    LEVEL_MUSEUM2,
    LEVEL_BASEEXT,
    LEVEL_BUNKER,
    LEVEL_CHOPPER,
    LEVEL_BASEEXT2,
    LEVEL_CHURCH,
    LEVEL_CHURCH2,
    LEVEL_CATACOMB,
    LEVEL_WHOUSE,
    LEVEL_INWHOUSE,
    LEVEL_CAVE,
    LEVEL_CAVE2,
    LEVEL_SILO,
    LEVEL_TRANSTUN,
    LEVEL_COUNT
};

/*
 * Message ids (SysMsg.id). Messages to SYS_MSG_GLOBAL index gSysMsgTable, those to
 * SYS_MSG_LEVEL index the level table (game.c's mGameMsgTable); any other endpoint is
 * an object, whose gDispatchFunctions handler switches on the id. Objects offering
 * the player an interaction post him its use message (MSG_TOGGLE..MSG_OPEN,
 * MSG_CALL_ELEVATOR, MSG_USE_DEVICE); when he uses it he posts the same id back.
 */
enum {
    MSG_START = 1,            /* global: SysInit (data[0] = halt mode); level: level loaded */
    MSG_INIT = 2,             /* to every placed object after a level loads */
    MSG_FRAME = 4,            /* level, every frame: controller input */
    MSG_DEACTIVATE = 5,       /* the object's sector left the active set (it went off screen) */
    MSG_ACTIVATE = 6,         /* ... and came back */
    MSG_FIRE = 7,             /* player: fire the weapon (CAS events, burst repeats) */
    MSG_FIRE_RELEASE = 8,     /* player: trigger released */
    MSG_UPDATE = 10,          /* per-tick update, re-posted by the object to itself */
    MSG_TARGET_TOGGLE = 11,   /* player: leave or enter target mode */
    MSG_DAMAGED = 13,         /* DamageGOBJ hit it (the player from object 666: set on fire) */
    MSG_INTERFACE_UPDATE = 14,
    MSG_COUNTDOWN_UPDATE = 15,
    MSG_PARTICLE_UPDATE = 16,
    MSG_TERRAIN_ACTIVATE = 17, /* re-activate terrain around the player */
    MSG_TRIGGER = 18,         /* player in reach / trigger box entered / start a camera shot */
    MSG_UNTRIGGER = 19,       /* player left the trigger box / stop the camera shot */
    MSG_TOGGLE = 20,          /* use a switch; to a linked object: activate it */
    MSG_USE_COMPUTER = 21,
    MSG_PICKUP_LOW = 22,      /* pick up, below the player's waist */
    MSG_PICKUP_HIGH = 23,
    MSG_OPEN = 24,            /* open a door */
    MSG_USE_CANCEL = 25,      /* the player moved away: no use offered any more */
    MSG_TOUCH = 26,           /* collided with the sender */
    MSG_UNLOCK = 27,          /* key used: clears GOBJ_LOCKED (fences: switch off) */
    MSG_RETARGET = 30,        /* player: back into target mode if still aiming */
    MSG_TEXT_UPDATE = 31,
    MSG_DAMAGED_QUIET = 32,   /* as MSG_DAMAGED without the pain speech; the player: game over */
    MSG_END_OF_LEVEL = 33,
    MSG_CALL_ELEVATOR = 35,
    MSG_USE_DEVICE = 36,      /* defuse a bomb, plant a charge */
    MSG_RIDE_START = 37,      /* player stepped onto a lift */
    MSG_RIDE_STOP = 38,
    MSG_USE = 39,             /* the use animation reached its action frame */
    MSG_RELOAD = 40,
    MSG_SAVE_STATE = 41,      /* store state into a continue point: data[0] = &s32, data[1] = &s16 */
    MSG_RESTORE_STATE = 42,   /* restore it (same arguments) */
    MSG_RADIO_START = 43,     /* player: incoming radio message */
    MSG_RADIO_DONE = 44,      /* its XA finished */
    MSG_MOVIE_DONE = 45,
    MSG_COUNT = 46
};

/* SysPostMessage priorities: 0 is dispatched first; SYS_MSG_IMMEDIATE is not queued. */
#define SYS_MSG_PRIORITY_HIGH 0
#define SYS_MSG_PRIORITY_LOW 4
#define SYS_MSG_IMMEDIATE 5

/* Special message endpoints (otherwise a gameObjectsInfo index). */
#define SYS_MSG_GLOBAL 0xFFFF    /* handled through gSysMsgTable */
#define SYS_MSG_LEVEL 0xFFFE     /* handled through the level overlay's table */
#define SYS_MSG_LEVEL_RAW 0xFFFD /* level handler, header only */
#define SYS_MSG_OBJ_666 0x29A    /* dispatched straight to gDispatchFunctions[0x29A] */

/* GameSysSetLetterBoxMode modes */
#define LETTERBOX_OFF 0       /* interface back on, animated */
#define LETTERBOX_ON 1        /* interface off, animated */
#define LETTERBOX_ON_NOW 2    /* interface off, no completion callback */
#define LETTERBOX_OFF_NOW 3   /* no completion callback; interface on unless it was off */

typedef struct SysMsg {
    /* 0x00 */ u16 id;
    /* 0x02 */ u16 priority;
    /* 0x04 */ s32 from;
    /* 0x08 */ s32 to;
    /* 0x0C */ s32 data[4];
} SysMsg; /* size 0x1C */

typedef struct SysMsgQueue {
    /* 0x000 */ s32 count;
    /* 0x004 */ SysMsg msgs[SYS_MSG_QUEUE_MAX];
} SysMsgQueue; /* size 0xAF4 */

typedef void (*SysMsgHandler)(SysMsg *msg);

/* One entry per message id, in gSysMsgTable and the level overlay's table. */
typedef struct SysMsgDesc {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ SysMsgHandler handle;
    /* 0x08 */ void (*onPost)(SysMsg *msg, s32 d0, s32 d1, s32 d2, s32 d3);
} SysMsgDesc; /* size 0xC */

extern SysMsgDesc gSysMsgTable[];

typedef struct SysInfo {
    /* 0x00 */ s16 level;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ SysMsgDesc *levelMsgTable; /* message table of the loaded level overlay */
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
} SysInfo; /* size 0x10 */

extern SysInfo gSysInfo;
extern SysMsgHandler gDispatchFunctions[];

#define SYS_EXE_TICK_TIMER_MAX 16

typedef struct ExeTickTimer {
    /* 0x00 */ void (*callback)(s32 arg);
    /* 0x04 */ s32 ticks;
    /* 0x08 */ s32 arg;
} ExeTickTimer; /* size 0xC */

/* Movie request; SysPlayMovie copies the caller's descriptor into gMovieInfo. */
typedef struct MovieInfo {
    /* 0x00 */ char name[0x80]; /* bare name -> \\MOVIES\\<name>.STR;1, or a full path */
    /* 0x80 */ s16 width;
    /* 0x82 */ s16 height;
    /* 0x84 */ s16 unk84;     /* passed to MovieOpen */
    /* 0x86 */ s16 halfSize;  /* selects the smaller decode buffer */
    /* 0x88 */ u8 trueColor;  /* 24-bit colour mode */
    /* 0x89 */ u8 doneMsgId;  /* message posted when the movie ends (0x21: end of level) */
    /* 0x8A */ u8 unk8A[2];
    /* 0x8C */ s32 doneMsgFrom;
    /* 0x90 */ s32 doneMsgTo;
    /* 0x94 */ s32 bufferSize;
    /* 0x98 */ u8 playing;
    /* 0x99 */ u8 unk99[3];
} MovieInfo; /* size 0x9C */

/* system.c statics, still defined in the asm .bss */
extern ExeTickTimer mExeTickTimers[SYS_EXE_TICK_TIMER_MAX];
extern EGSListNode *exeTickTimerList;
extern MovieInfo gMovieInfo;
extern u8 gUsePCFiles;
extern char mBlankString[]; /* "" (.sdata) */
extern char tcOverlay[];
extern u8 D_801377E0[]; /* load address of texture-cache/menu/movie overlays */
extern void (*gStallCallback)(void);
extern void (*gSysMovieDoneCallback)(void);
/* TODO: string literals; addressed directly until system.c's data moves to C */
extern char mOvlNameFmt[]; /* "%s.OVL" (.sdata) */
extern char mMenuOvlName[]; /* "MENU" (.sdata) */
extern char mOvlPathFmt[]; /* "\\BIN\\%s;1", used by SysLoadOverlay */
extern u8 gStallLoaded;
extern u8 gStallFaded;
extern u8 gPlayerRadioFlag;
extern SysMsgQueue mSysMsgQueue;
extern SysMsgQueue mSysMsgQueueNext;

extern int gSystemState;
extern int mSystemStateDepth;
extern int mSystemStateStack[];
extern u8 gSysHaltState;
extern s32 gSystemTick;
extern s32 gExeTick; /* game ticks while the game is running */
/*
 * save.c's continue flag. system.c and game.c reach it with absolute addressing, so
 * they saw a declaration without a size; save.c defines a plain u8 (an array would be
 * word aligned) and so must not see this one.
 */
#ifndef SAVE_C
extern u8 gContinueLevel[];
#endif
extern u8 gLevelReady;
extern u8 gInEOLState;
extern u8 mDebugWindow;
extern u8 D_80145BF0[]; /* load address of INIT.OVL */

void SysHalt(u8 mode);
void SysStatePush(int state);
void SysStatePop(void);
void SysStopSound(void);
void SysStopAllSongs(void);
void SysPostMessage(u8 id, u8 priority, s32 from, s32 to, s32 d0, s32 d1, s32 d2, s32 d3);
s32 SysLoadOverlay(char *name, u8 *addr, u8 viaBuffer);
void SysLoadTextureCacheOverlay(char *name, u8 arg1);

/* EGS file API; open/read return 0 on success. */
s32 EGSFileOpen(char *path, s32 *file);
void EGSFileGetBufferSize(s32 file, u32 *size);
s32 EGSFileRead(s32 file, void *buf, u32 size, s32 *nread);
void EGSFileClose(s32 *file);
void *EGSMemMalloc(u32 size);
void EGSMemRegisterVariableOverlayEnd(void *end);
int sprintf(char *, const char *, ...);
int DrawSync(int);
int SysIsPaused(void);

extern char *gLevelNames[];
extern u8 D_80140FE0[]; /* load address of level overlays */

#define ABS(x) ((x) < 0 ? -(x) : (x))

void SysSoundSetMasterVolume(s32 channel, s32 vol);
s32 SysSoundGetMasterVolume(s32 channel);
void GameSysSetLetterBoxMode(u32 mode);
void InterfaceForceOff(void);
void EGSDisplayFadeOff(void);
int strcmp(const char *, const char *);
char *strcpy(char *, const char *);
void EGSDisplayFade(s32 dir, s32 speed, void (*done)(void));
void SysStopXA(void);
void SysStreamTextureCacheOverlay(char *name, void (*done)(s32));
s32 StreamOverlay(char *path, void *dst, s32 size, u32 tag, void (*done)(s32));
void StallFadeCallback(void);
void SysPauseSound(u8 pause);
void StreamSynchronous(void);
void EGSDisplayStopLevel(void);
void EGSMemSetHeap(void *heap);
void EGSDisplayResetOTs(void);
void EGSDisplayMalloc(u32 size);
u32 EGSMemAvail(void);
void SysMenuStallDone(void);
void SysStall(char *overlay, s32 fadeSpeed, void (*callback)(void));
extern void *gLevelRestartHeap;
extern struct GameObjectRuntime *gObjPlayer; /* the player object */
void StallOverlayCallback(void);
void EGSDisplayMovieMalloc(void *buf, s32 size);
void SysSetMusicExciteLevel(u8 level);
void EGSDisplayFlush(void);
void EGSDeviceGraphicsSetResolution(s32 w, s32 h);
void EGSDisplayAddMovie(void *camera, s32 arg1);
void PrepareMovieSound(void);
u8 StreamLock(void);
u8 SysSoundIsXAPlaying(void);
void SysStopMovie(void);
void SysPlayMovieCB(void);
void EGSDisplayFadeFull(void);
void EGSDeviceGraphicsSetColorMode(s32 mode);
/* movie.ovl */
s32 MovieSetStreamBufferNumSectors(s32 sectors);
s32 MovieSetDoubleDecodeBuffers(u8 on);
s32 MovieOpen(char *path, s32 arg1, s32 arg2, s32 arg3, void (*done)(void), void *buf, s32 bufSize);
s32 MovieClose(void); /* falls off the end; callers use the junk result */
void EGSDisplayDeleteMovie(void *camera);
void EGSDisplayQueueInterrupt(void (*fn)(), s32 delay, s32 arg);
void StreamVramPage(s32 page, s32 arg1);
void GameSysEOL(void);
void SysMovieFadeInDone(void);

#define SYS_MOVIE_VRAM_PAGES 12
extern u8 mMovieVramPages[SYS_MOVIE_VRAM_PAGES]; /* texture pages the movie decoder overwrites */
extern u8 gTexturePageMap[];

void UnpauseTerrainStream(void);
void PauseTerrainStream(void);
void TerrainUpdateActivation(s32);
void GameSysTableHook(void);
void SYSCasInit(void);
void SYSCameraInit(void);
void SYSMovementInit(void);
void SYSGameInit(void);
void ShadowInit(void);

void EGSDebugInit(s32);
u32 EGSMemInit(u32 top);
s32 EGSDeviceGraphicsInit(s32 w, s32 h, s32);
s32 EGSDeviceCounterInitSystemClock(void);
s32 EGSDeviceCdInit(void);
s32 EGSDeviceControllerInit(void);
s32 EGSDeviceControllerVibrate(s32 cmd, s32 value, s32 ticks);
void EGSDeviceRender(void);
void EGSDisplayInit();
void EGSDisplayReinitCameras(void);
void EGSMiscMemcpy(void *dst, void *src, s32 words);
void BreakDraw(void);

extern u8 gSystemStopDebugDisplay;
s32 SysExeTickGetTimerTicks(void (*callback)(s32));
void SysExeTickQueueInit(void);
void SysExecute(void);
void SysInit(u8 mode);
void SysPlayMovie(MovieInfo *info);
void SysSaveScreen(void);
void SysStallCheck(void);

#endif /* SYSTEM_H */
