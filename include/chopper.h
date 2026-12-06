#ifndef CHOPPER_H
#define CHOPPER_H

#include "common.h"
#include "level.h"

/* Defined in chopper.c */
void CHOPPERObjDispatch(SysMsg *msg);
void ChopperTargeting(s32 *mode, u8 *active);
extern VECTOR chopperPos;
void iChopperLevelInit(void);
extern Briefing chopperPreSwitchBriefings;

#endif /* CHOPPER_H */
