#ifndef EGSDEV_H
#define EGSDEV_H

#include "common.h"

/* Defined in egsdev.c */
extern s32 HANGpc;
extern s32 lastCounterTick;
extern s32 lastCounterTickSort;
void EGSDeviceUnhang(void);

#endif /* EGSDEV_H */
