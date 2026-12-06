#ifndef OBJECT_H
#define OBJECT_H

#include "common.h"
#include "gobj.h"

typedef void (*ObjectCallback)();

/* Defined in object.c */
extern VECTOR gExploShakeVector;
extern u8 gNotKilledByFallingObject;
void ObjectInitData(void);
void ObjectRemoveAndIgnoreBulletHoles(Gobj *gobj);
void ObjectTextureAnimationsHack(void);

#endif /* OBJECT_H */
