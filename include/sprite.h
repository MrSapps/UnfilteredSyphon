#ifndef SPRITE_H
#define SPRITE_H

#include "common.h"

/* A set of textures loaded together (0xC bytes). */
typedef struct SpriteGroup {
    /* 0x00 */ s16 count;
    /* 0x04 */ char **names;
    /* 0x08 */ struct EGSTexture *textures;
} SpriteGroup;

/* A group of sprites moved/shown together. */
typedef struct SpriteMulti {
    /* 0x00 */ s16 x, y;
    /* 0x04 */ EGSListNode *sprites;
} SpriteMulti;

/* Defined in sprite.c */
extern SpriteGroup gMultiTextures[5]; /* bullet holes, fire, explosion, breath, vapour */

void SpriteInitTemporary(void);

#endif /* SPRITE_H */
