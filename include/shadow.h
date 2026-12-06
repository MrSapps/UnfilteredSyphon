#ifndef SHADOW_H
#define SHADOW_H

#include "common.h"

/* Defined in shadow.c */
void ShadowProcess(void);
u8 ShadowCalculateProjectionMatrix(VECTOR *normal, MATRIX *out);
void ShadowInit(void);
void ShadowRequestDraw(void *gobj);

u8 ShadowGetFootprint(Gobj *obj, VECTOR *center, VECTOR *points, s32 count);
u8 ShadowGetColor(Gobj *obj, u8 *rgb);

#endif /* SHADOW_H */
