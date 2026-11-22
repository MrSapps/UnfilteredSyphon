#ifndef OBJECT_H
#define OBJECT_H

#include "common.h"
#include "gobj.h"

/* Defined in object.c */
extern u8 gExploShakeVector[];
extern u8 gNotKilledByFallingObject;
void ObjectInitData(void);
void ObjectRemoveAndIgnoreBulletHoles(Gobj *gobj);
void ObjectTextureAnimationsHack(void);

#endif /* OBJECT_H */
