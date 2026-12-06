#ifndef SUBWAY_H
#define SUBWAY_H

#include "common.h"
#include "level.h"

/* Defined in subway.c */
void TRAINObjDispatch(SysMsg *msg);
void iSubway3Init(s32 mode);
void iSubwayInit(void);
extern Briefing subway3Briefings;
extern Briefing subwayBriefings;

#endif /* SUBWAY_H */
