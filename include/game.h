#ifndef GAME_H
#define GAME_H

#include "common.h"

struct GameObjectRuntime;


/* Game-side assert: reports "s/<file>.c" and the line number. */
#define ASSERT(cond) \
    if (!(cond)) EGSDebugAssert(1, 0, __FILE__, __LINE__)

void GameSysClearMoveRequests(void);
void GameSysProcessMoveRequests(void);

/* Defined in game.c */
void GameSysEOL(void);
s32 GameSysFuzzyMathXZDistance(VECTOR *a, VECTOR *b);
void GameSysRequestMove(struct GameObjectRuntime *gobj);
void GameSysSetLetterBoxMode(u32 mode);
void GameSysTableHook(void);
void SYSGameInit(void);

#endif /* GAME_H */
