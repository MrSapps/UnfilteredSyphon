#ifndef PATH_H
#define PATH_H

#include "common.h"
#include "gobj.h"

/* Defined in path.c */
u8 PathHandleOneWay(Gobj *gobj, VECTOR *scale, s32 orient, u8 *done, u8 *reachedEnd);
s32 PathGetNumPoints(Gobj *gobj);
void PathGetPoint(Gobj *gobj, s32 index, VECTOR *out);
s32 PathGetVelocity(Gobj *gobj);
u8 PathObjectIsAtClosestPoint(Gobj *gobj, Gobj *target, s16 indexA, s16 indexB, u8 notAtPoint);
u8 PathObjectIsAtPoint(Gobj *gobj, s32 index);
void PathSetPositionToPoint(Gobj *gobj, s32 index);
s32 PathSetupEX(Gobj *gobj, u8 force);
u8 PathHandleEx(Gobj *gobj, VECTOR *scale, s32 orient, u8 pingPong, s16 first, s16 last, u8 *reachedEnd);

#endif /* PATH_H */
