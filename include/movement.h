#ifndef MOVEMENT_H
#define MOVEMENT_H

#include "common.h"
#include "gobj.h"

/* Defined in movement.c */
s32 MovementGobjGetPosition(Gobj *gobj, VECTOR32 *out);
s32 MovementGobjUpdateMovement(Gobj *gobj, u8 translation, u8 rotation);
s32 MovementGobjUpdateVelocity(Gobj *gobj, u8 translation, u8 rotation);

#endif /* MOVEMENT_H */
