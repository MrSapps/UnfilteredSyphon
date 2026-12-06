#ifndef SHADOW_H
#define SHADOW_H

#include "common.h"

/* Defined in shadow.c */
void ShadowProcess(void);
u8 ShadowCalculateProjectionMatrix(VECTOR *normal, MATRIX *out);
void ShadowInit(void);
void ShadowRequestDraw(void *gobj);

#endif /* SHADOW_H */
