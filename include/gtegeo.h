#ifndef GTEGEO_H
#define GTEGEO_H

#include "common.h"
#include "cobj.h"
#include "collision.h"

/* Defined in gtegeo.c */
void LOSSortHits(void);
void GobjCollideLoop(GameObjectRuntime *gobj);
void GobjLOSLoop(CobjQuery *query, s32 type, u8 forcedOnly);
s32 LOSGeometry_GetIntersectLine2AnimFacePlane(LOSRay *ray, CollisionFace *face, VECTOR *out, VECTOR *normal);
void LOSVerifyHits(CobjQuery *query);
void WindowLOSLoop(CobjQuery *query);

u8 iLOSGeometry_IsIntersectPoint2CoplanarAnimFace(VECTOR *point, CollisionFace *face, s32 tolerance);

#endif /* GTEGEO_H */
