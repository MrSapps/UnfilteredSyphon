#ifndef EGSTEX_H
#define EGSTEX_H

#include "common.h"

/* libgs GsIMAGE (GsGetTimInfo) */
typedef struct GsIMAGE {
    /* 0x00 */ u32 pmode;
    /* 0x04 */ s16 px, py;
    /* 0x08 */ u16 pw, ph;
    /* 0x0C */ u32 *pixel;
    /* 0x10 */ s16 cx, cy;
    /* 0x14 */ u16 cw, ch;
    /* 0x18 */ u32 *clut;
} GsIMAGE;

/* libgs GsSPRITE plus one extra word */
typedef struct EGSSprite {
    /* 0x00 */ u32 attribute;
    /* 0x04 */ s16 x, y;
    /* 0x08 */ u16 w, h;
    /* 0x0C */ u16 tpage;
    /* 0x0E */ u8 u, v;
    /* 0x10 */ s16 cx, cy;
    /* 0x14 */ u8 r, g, b;
    /* 0x18 */ s16 mx, my;
    /* 0x1C */ s16 scalex, scaley;
    /* 0x20 */ s32 rotate;
    /* 0x24 */ s32 unk24;
} EGSSprite; /* size 0x28 */

/* A VRAM location an animated texture is moved to (pool of 50). */
typedef struct VramSlot {
    /* 0x00 */ s16 x, y;
    /* 0x04 */ u8 used;
    /* 0x08 */ struct VramSlot *next;
} VramSlot;

/* A TIM image and where it lives in VRAM. */
typedef struct EGSTexture {
    /* 0x00 */ u32 *tim;
    /* 0x04 */ VramSlot *slot; /* animated textures: where EGSTextureMove copies it */
    /* 0x08 */ u8 animated;
    /* 0x09 */ u8 loaded;
    /* 0x0C */ GsIMAGE image;
    /* 0x28 */ s32 unk28; /* zeroed on create, otherwise unused */
} EGSTexture; /* size 0x2C */

/* Defined in egstex.c */
s32 EGSTextureCreate(EGSTexture *tex);
s32 EGSTextureLoad(EGSTexture *tex);
s32 EGSTextureMove(EGSTexture *tex);
s32 EGSTextureCreateSprite(EGSTexture *tex, EGSSprite *sprite, s16 x, s16 y, s16 w, u16 h);
s32 EGSTextureSetSpriteDimensions(EGSSprite *sprite, u16 w, u16 h);
s32 EGSTextureGetSpriteXY(EGSSprite *sprite, s16 *xy);
s32 EGSTextureSetSpriteTransparency(EGSSprite *sprite, s32 mode);

#endif /* EGSTEX_H */
