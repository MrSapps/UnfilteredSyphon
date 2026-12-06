#ifndef CAVE_H
#define CAVE_H

#include "common.h"
#include "level.h"
#include "gobj.h"

/* Defined in cave.c */
void FALLINGObjDispatch(SysMsg *msg);
void SiloMissileStart(s16 id);
void iCave2Init(void);
void iCaveInit(void);
void iSiloInit(void);
void SiloMissileAction(Gobj *rt); /* the silo missile object action */
extern Briefing cave2Briefings;
extern Briefing caveBriefings;
extern Briefing siloBriefings;

#endif /* CAVE_H */
