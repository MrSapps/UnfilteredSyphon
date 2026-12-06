#ifndef SPRITE_H
#define SPRITE_H

#include "common.h"

/* A set of textures loaded together (0xC bytes). */
typedef struct SpriteGroup {
    /* 0x00 */ s16 count;
    /* 0x04 */ char **names;
    /* 0x08 */ struct EGSTexture *textures;
} SpriteGroup;

/* Defined in sprite.c */
extern SpriteGroup gMultiTextures[5]; /* bullet holes, fire, explosion, breath, vapour */

void SpriteInitTemporary(void);

#endif /* SPRITE_H */
