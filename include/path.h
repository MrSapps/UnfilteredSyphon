#ifndef PATH_H
#define PATH_H

#include "common.h"
#include "gobj.h"

/* Defined in path.c */
u8 PathHandleOneWay(Gobj *gobj, s32 arg1, s32 orient, u8 *done, u8 *reachedEnd);

#endif /* PATH_H */
