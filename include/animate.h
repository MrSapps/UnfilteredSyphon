#ifndef ANIMATE_H
#define ANIMATE_H

#include "common.h"

/* Defined in animate.c */
void AnimateInit(void);
void AnimateGobj(GameObjectRuntime *gobj, u8 active, u8 mode);
void AnimateGobjElectrocute(GameObjectRuntime *gobj);
void AnimateGobjRequestAim(GameObjectRuntime *gobj, VECTOR *target, u8 arg, u8 mode);
void AnimateGobjRequestHit(GameObjectRuntime *gobj, VECTOR *dir, u8 mode);
void AnimateGobjRequestShotRecoil(GameObjectRuntime *gobj, u8 mode);
void AnimateProcess(u8 paused);

#endif /* ANIMATE_H */
