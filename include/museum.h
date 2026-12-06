#ifndef MUSEUM_H
#define MUSEUM_H

#include "common.h"
#include "level.h"

/* Defined in museum.c */
void TGTMUSEUM2ObjDispatch(SysMsg *msg);
void TGTMUSEUMObjDispatch(SysMsg *msg);
void iMuseum2Init(void);
void iMuseumInit(void);
extern Briefing museum2Briefings;
extern Briefing museumBriefings;

void PlaneFallSetup(Gobj *m, s16 id);

#endif /* MUSEUM_H */
