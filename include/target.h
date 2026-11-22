#ifndef TARGET_H
#define TARGET_H

#include "common.h"

/* Defined in target.c */
void TargetCalcProb(s32 id);
void TargetInit(void);
void TargetSetThreatLevel(s32 id);

#endif /* TARGET_H */
