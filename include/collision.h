#ifndef COLLISION_H
#define COLLISION_H

#include "common.h"
#include "gobj.h"

/* Defined in collision.c */
void CollisionGobjBasicUpdate_Human(Gobj *obj);
void CollisionGobjBasicUpdate_NonHuman(Gobj *obj);
void CollisionGobjSetPushDetector(Gobj *obj, s32 which);
s32 CollisionGetRelativeMotion(Gobj *a, Gobj *b, VECTOR32 *rel, VECTOR32 *out);

#endif /* COLLISION_H */
