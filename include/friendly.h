#ifndef FRIENDLY_H
#define FRIENDLY_H

#include "common.h"
#include "gobj.h"

/* Defined in friendly.c */
void FriendlyGobjUpdateAfterCollision(Gobj *gobj);
void FriendlyGobjUpdateBeforeCollision(Gobj *gobj);
void FriendlyInit(void);
void FriendlyRevertPlayerAndCameraFaceListsAfterUse(void);

#endif /* FRIENDLY_H */
