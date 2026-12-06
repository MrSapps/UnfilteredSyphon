#ifndef PHYSICS_H
#define PHYSICS_H

#include "common.h"

/* Defined in physics.c */
extern VECTOR gPhysicsGravityAcceleration;
s32 PhysicsGobjBasicInit(Gobj *gobj, s32 mass, u8 gravity);
s32 PhysicsGobjRegisterForce(Gobj *gobj, VECTOR *force);
s32 PhysicsGobjUpdate(Gobj *gobj);

#endif /* PHYSICS_H */
