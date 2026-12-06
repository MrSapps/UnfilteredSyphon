#ifndef WHOUSE_H
#define WHOUSE_H

#include "common.h"
#include "level.h"

/* Defined in whouse.c */
void PLATFORMObjDispatch(SysMsg *msg);
void iInwhouseInit(s32 mode);
void iWhouseInit(void);
extern Briefing inwhouseBriefings;
extern Briefing whouseBriefings;

void InwhouseTimerEndCallback(void);

#endif /* WHOUSE_H */
