#ifndef MAIN_H
#define MAIN_H

#include "common.h"

/*
 * System states (gSystemState and the SysStatePush stack). SYS_STATE_GAME 0,
 * SYS_STATE_MOVIE 3, SYS_STATE_TITLE 4, SYS_STATE_MENU 7 and SYS_STATE_STALL 9 repeat
 * system.h, for TUs that cannot include it.
 */
#define SYS_STATE_GAME 0
#define SYS_STATE_MOVIE 3
#define SYS_STATE_TITLE 4
#define SYS_STATE_MENU 7
#define SYS_STATE_STALL 9
#define SYS_STATE_LOADING 1    /* init.ovl is loading a level */
#define SYS_STATE_HALTED 2     /* MainLoop reinitialises according to gSysHaltState */
#define SYS_STATE_EOL 5        /* end of level: the game keeps running under the fade */
#define SYS_STATE_SKIP_SORT 6  /* display mode changed: skip one sort, then pop */
#define SYS_STATE_LOADED 8     /* "level loaded" message up until a button (not Start/Select) is pressed */

/* gSysHaltState: why the game was halted (SysHalt), i.e. how SysInit restarts it. */
#define SYS_HALT_NONE 0
#define SYS_HALT_BOOT 1         /* power on */
#define SYS_HALT_CRASH 2        /* restarted from the crash screen */
#define SYS_HALT_RESTART 3      /* restart the current level */
#define SYS_HALT_CHANGE_LEVEL 4 /* SysChangeLevel */
#define SYS_HALT_TITLE 5        /* back to the title screen */

/*
 * Message ids (SysMsg.id; an index into gSysMsgTable / the level message table, or
 * the object dispatcher's switch). SYS_MSG_END_OF_LEVEL 0x21 is in system.h.
 */
#define SYS_MSG_INIT 1               /* global: SysInit (data[0] = halt mode); level: level loaded */
#define SYS_MSG_OBJ_INIT 2           /* posted to every object after a level loads */
#define SYS_MSG_FRAME 4              /* level, every frame: controller input */
#define SYS_MSG_OBJ_UPDATE 10        /* objects that keep re-posting it to themselves */
#define SYS_MSG_INTERFACE_UPDATE 14
#define SYS_MSG_COUNTDOWN_UPDATE 15
#define SYS_MSG_PARTICLE_UPDATE 16
#define SYS_MSG_TERRAIN_ACTIVATE 17  /* re-activate terrain around the player */
#define SYS_MSG_TEXT_UPDATE 31
#define SYS_MSG_OBJ_SAVE 0x29        /* store state into a continue point: data[0] = &s32, data[1] = &s16 */
#define SYS_MSG_OBJ_RESTORE 0x2A     /* restore it (same arguments) */

/* SysPostMessage priorities: 0 is dispatched first, SYS_MSG_IMMEDIATE is not queued.
 * (SYS_MSG_IMMEDIATE, SYS_MSG_GLOBAL and SYS_MSG_LEVEL repeat system.h, for TUs that cannot include it.) */
#define SYS_MSG_IMMEDIATE 5
#define SYS_MSG_GLOBAL 0xFFFF
#define SYS_MSG_LEVEL 0xFFFE
#define SYS_MSG_PRIORITY_HIGH 0
#define SYS_MSG_PRIORITY_LOW 4

/* Levels: gSysInfo.level, an index into gLevelNames */
#define LEVEL_SUBWAY 0
#define LEVEL_SUBWAY2 1
#define LEVEL_SUBWAY3 2
#define LEVEL_PARK 3
#define LEVEL_PARK2 4
#define LEVEL_MUSEUM 5
#define LEVEL_MUSEUM2 6
#define LEVEL_BASEEXT 7
#define LEVEL_BUNKER 8
#define LEVEL_CHOPPER 9
#define LEVEL_BASEEXT2 10
#define LEVEL_CHURCH 11
#define LEVEL_CHURCH2 12
#define LEVEL_CATACOMB 13
#define LEVEL_WHOUSE 14
#define LEVEL_INWHOUSE 15
#define LEVEL_CAVE 16
#define LEVEL_CAVE2 17
#define LEVEL_SILO 18
#define LEVEL_TRANSTUN 19
#define LEVEL_COUNT 20

/* GameSysSetLetterBoxMode modes */
#define LETTERBOX_OFF 0       /* interface back on, animated */
#define LETTERBOX_ON 1        /* interface off, animated */
#define LETTERBOX_ON_NOW 2    /* interface off, no completion callback */
#define LETTERBOX_OFF_NOW 3   /* no completion callback; interface on unless it was off */

/* Defined in main.c */
void MainLoop(void);

#endif /* MAIN_H */
