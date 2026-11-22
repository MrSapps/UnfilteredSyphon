#ifndef TEXT_H
#define TEXT_H

#include "common.h"

/* Defined in text.c */
extern void *gTextCamera;
void TextInitialize(s32 createCamera);
s32 TextIsStringShowing(u16 id);
void TextSetWindowJustification(u8 id, s32 just);
void TextUpdate(void);

#endif /* TEXT_H */
