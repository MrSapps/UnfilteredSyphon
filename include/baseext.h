#ifndef BASEEXT_H
#define BASEEXT_H

#include "common.h"
#include "level.h"

/* Defined in baseext.c */
void ALERTLIGHTObjDispatch(SysMsg *msg);
void BunkerMissileAction(GameObjectRuntime *rt);
void SPOTLIGHTObjDispatch(SysMsg *msg);
void iBaseext2Init(s32 mode);
void iBaseextInit(s32 mode);
void iBunkerInit(s32 mode);
extern Briefing baseext2Briefings;
extern Briefing baseextBriefings;
extern Briefing bunkerBriefings;

void iBaseextDetonateExplosives(GameObjectRuntime *rt);
void iBaseextExplosivesDeath(s16 reason);
void BaseextAlert(void);

#endif /* BASEEXT_H */
