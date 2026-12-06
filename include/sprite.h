#ifndef SPRITE_H
#define SPRITE_H

#include "common.h"
#include "egsdisp.h"

struct EGSSprite;
struct EGSTexture;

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
struct EGSTexture *BulletTextureGet(u32 type);
u8 SetupMultiTextures(void *hog, s16 count, SpriteGroup *groups);
void SpriteCreateFootFx(void *hog);
void SpriteCreateMulti(SpriteMulti *multi, s32 n, struct EGSSprite *sprites);
void SpriteDestroyMulti(SpriteMulti *multi);
s32 SpriteDisposeTemporary(struct EGSTexture *tex);
struct EGSTexture *SpriteFootFxTextureGet(s32 i);
struct EGSSprite *SpriteGet(s32 i);
struct EGSTexture *SpriteGetTemporary(s32 count);
void SpriteHideMulti(EGSCamera *camera, SpriteMulti *multi);
void SpriteSetMultiXY(SpriteMulti *multi, s32 x, s32 y);
u8 SpriteSetupInterface(void *hog);
void SpriteShowMulti(EGSCamera *camera, SpriteMulti *multi);
void SpriteSuperSetXY(struct EGSSprite *s, s32 count, s32 x, s32 y);

void SpriteInitTemporary(void);

#endif /* SPRITE_H */
