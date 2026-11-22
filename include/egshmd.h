#ifndef EGSHMD_H
#define EGSHMD_H

#include "common.h"

/* Defined in egshmd.c */
extern s32 gImagePtr;
void EGSDisplayRegisterSnifferAnim(void *anim);
s32 HMDInitOT(void);
void InitImages(void);

#endif /* EGSHMD_H */
