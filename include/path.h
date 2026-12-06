#ifndef PATH_H
#define PATH_H

#include "common.h"
#include "gobj.h"

/* Defined in path.c */
u8 PathHandleOneWay(Gobj *gobj, s32 arg1, s32 orient, u8 *done, u8 *reachedEnd);
s32 PathGetNumPoints(Gobj *gobj);
void PathGetPoint(Gobj *gobj, s32 index, VECTOR *out);
s32 PathGetVelocity(Gobj *gobj);
u8 PathObjectIsAtClosestPoint(Gobj *gobj, Gobj *target, s16 indexA, s16 indexB, u8 notAtPoint);
u8 PathObjectIsAtPoint(Gobj *gobj, s32 index);
void PathSetPositionToPoint(Gobj *gobj, s32 index);
s32 PathSetupEX(Gobj *gobj, u8 force);

#endif /* PATH_H */
