#include "common.h"

#include "game.h"
#include "egstex.h"
#include "sprite.h"


typedef struct EGSListNode {
    /* 0x00 */ void *data;
    /* 0x04 */ struct EGSListNode *prev;
    /* 0x08 */ struct EGSListNode *next;
} EGSListNode;

/* A sprite plus the display list node it is linked by. */
typedef struct {
    /* 0x00 */ EGSSprite gs;
    /* 0x28 */ EGSListNode *node;
} SpriteEntry;

typedef struct {
    u8 r, g, b, pad;
} SpriteColor;

/* A group of sprites moved/shown together. */
typedef struct {
    /* 0x00 */ s16 x, y;
    /* 0x04 */ EGSListNode *sprites;
} SpriteMulti;

typedef struct {
    s16 x, y;
} ScreenPos;

#define SPRITE_TEMP_MAX 42

extern ScreenPos POSITION; /* screen offset */

/*
 * sprite.c's .rdata/.data/.sdata, defined in original order (docs/data_migration.md).
 * cc1 emits each table's names in reverse, the long ones into .rdata (which starts
 * with them), the short ones into .sdata.  The .bss (0x80115760-0x80117490: the extern
 * arrays below, contiguous in this order) is still part of splat's bss_80115754 blob.
 */
static char mEmptyTextureName[] = ""; /* .sdata; the empty name in mBulletHoleTextureNames */
extern EGSTexture mBreathTextures[], mVapourTextures[], mExplosionTextures[], mFireTextures[], mBulletHoleTextures[];

static char *mInterfaceTextureNames[64] = {
    "PISTOL1A.TIM", "PISTOL1B.TIM", "PISTOL4A.TIM", "PISTOL4B.TIM", "PISTOL5A.TIM", "PISTOL5B.TIM",
    "SHOT1A.TIM", "SHOT1B.TIM", "SHOT1C.TIM", "SHOT2A.TIM", "SHOT2B.TIM", "SHOT2C.TIM", "AS1A.TIM",
    "AS1B.TIM", "AS1C.TIM", "AS2A.TIM", "AS2B.TIM", "AS2C.TIM", "AS3A.TIM", "AS3B.TIM", "AS3C.TIM",
    "AS4A.TIM", "AS4B.TIM", "G3A.TIM", "G3B.TIM", "SNIPER1A.TIM", "SNIPER1B.TIM", "SNIPER1C.TIM",
    "SUPER1A.TIM", "SUPER1B.TIM", "SUPER1C.TIM", "TASERA.TIM", "TASERB.TIM", "GRENADEA.TIM",
    "GRENADEB.TIM", "GASGRENA.TIM", "GASGRENB.TIM", "GRENLANA.TIM", "GRENLANB.TIM", "GRENLANC.TIM",
    "FLASHLTA.TIM", "FLASHLTB.TIM", "SNIFFER.TIM", "FLAKA.TIM", "FLAKB.TIM", "SCOPED.TIM",
    "INFRA.TIM", "INFRA_R.TIM", "INFRAA.TIM", "INFRAB.TIM", "INFRAC.TIM", "SCP0.TIM", "SCP45.TIM",
    "SCP90.TIM", "SCP135.TIM", "SCP180.TIM", "SCP225.TIM", "SCP270.TIM", "SCP315.TIM",
    "KEYCARDA.TIM", "KEYCARDB.TIM", "DEVICE.TIM", "ANTIDOTA.TIM", "ANTIDOTB.TIM",
};
static char *mBreathTextureNames[16] = {
    "BRETH00.TIM", "BRETH01.TIM", "BRETH02.TIM", "BRETH03.TIM", "BRETH04.TIM", "BRETH05.TIM",
    "BRETH06.TIM", "BRETH07.TIM", "BRETH08.TIM", "BRETH09.TIM", "BRETH10.TIM", "BRETH11.TIM",
    "BRETH12.TIM", "BRETH13.TIM", "BRETH14.TIM", "BRETH15.TIM",
};
static char *mVapourTextureNames[8] = {
    "VAPOR000.TIM", "VAPOR001.TIM", "VAPOR002.TIM", "VAPOR003.TIM", "VAPOR004.TIM", "VAPOR005.TIM",
    "VAPOR006.TIM", "VAPOR007.TIM",
};
static char *mExplosionTextureNames[12] = {
    "EXPL000.TIM", "EXPL001.TIM", "EXPL002.TIM", "EXPL003.TIM", "EXPL004.TIM", "EXPL005.TIM",
    "EXPL006.TIM", "EXPL007.TIM", "EXPL008.TIM", "EXPL009.TIM", "EXPL010.TIM", "EXPL011.TIM",
};
static char *mFireTextureNames[16] = {
    "FIRE0000.TIM", "FIRE0001.TIM", "FIRE0002.TIM", "FIRE0003.TIM", "FIRE0004.TIM", "FIRE0005.TIM",
    "FIRE0006.TIM", "FIRE0007.TIM", "FIRE0008.TIM", "FIRE0009.TIM", "FIRE0010.TIM", "FIRE0011.TIM",
    "FIRE0012.TIM", "FIRE0013.TIM", "FIRE0014.TIM", "FIRE0015.TIM",
};
static char *mBulletHoleTextureNames[6] = { /* bullet holes */
    mEmptyTextureName, "BHOLE.TIM", "CBHOLE.TIM", "DBHOLE.TIM", "WBHOLE3.TIM", "GBHOLE2.TIM",
};
SpriteGroup gMultiTextures[5] = {
    { 6, mBulletHoleTextureNames, mBulletHoleTextures },  { 16, mFireTextureNames, mFireTextures }, { 12, mExplosionTextureNames, mExplosionTextures },
    { 16, mBreathTextureNames, mBreathTextures }, { 8, mVapourTextureNames, mVapourTextures },
};
static s32 mBulletTypeTexture[26] = { /* bullet type -> bullet texture */
    0, 0, 1, 0, 0, 5, 5, 0, 0, 0, 5, 2, 3, 0, 0, 0, 0, 0, 2, 0, 4, 5, 5, 0, 0, 0
};

/* .sdata */
static char *mFootFxTextureNames[2] = { "SNOPRTR.TIM", "SNOPRTL.TIM" }; /* foot fx texture names */
static SpriteColor mSpriteWhite = { 0xFF, 0xFF, 0xFF, 0 };
static s32 mSpriteUnused = 0; /* unreferenced */

extern SpriteEntry mInterfaceSprites[64]; /* interface sprites */
extern EGSTexture mFootFxTextures[2];
extern EGSTexture mTempTextures[SPRITE_TEMP_MAX]; /* temporary textures */
extern s32 mTempTextureRuns[SPRITE_TEMP_MAX];

s32 EGSHogGetBlockByName(void *hog, char *name, EGSTexture *tex);
void InterfaceHealthMeterTexture(EGSTexture *tex);
void *EGSListAdd(EGSListNode **list, void *data);
void EGSListRemove(EGSListNode **list, EGSListNode *node);
void EGSDisplayDeleteSprite(void *display, SpriteEntry *sprite);

u8 SpriteInitTextureRam(void *hog, char *name, EGSTexture *tex)
{
    u8 ok = EGSHogGetBlockByName(hog, name, tex) == 0;

    if (ok == 1 && EGSTextureCreate(tex) != 0) {
        ok = 0;
    }
    return ok;
}

void SpriteCreateMulti(SpriteMulti *multi, s32 n, SpriteEntry *sprites)
{
    ScreenPos pos;
    SpriteEntry *t = sprites;
    s32 k = n;
    SpriteEntry *s = sprites;
    s32 i = n;

    multi->x = multi->y = 0;
    multi->sprites = NULL;
    for (i = n - 1; i != -1; i--) {
        EGSListAdd(&multi->sprites, s++);
    }
    while (--k != -1) {
        EGSTextureGetSpriteXY(&t++->gs, &pos.x);
        multi->x += pos.x - POSITION.x;
        multi->y += pos.y - POSITION.y;
    }
    multi->x /= n;
    multi->y /= n;
}

void SpriteDestroyMulti(SpriteMulti *multi)
{
    while (multi->sprites != NULL) {
        EGSListRemove(&multi->sprites, multi->sprites);
    }
}

void SpriteSetMultiXY(SpriteMulti *multi, s32 x, s32 y)
{
    EGSListNode *node = multi->sprites;
    s32 dx = x - multi->x;
    s32 dy = y - multi->y;
    SpriteEntry *sprite;

    while (node != NULL) {
        sprite = node->data;
        sprite->gs.x += dx;
        sprite->gs.y += dy;
        node = node->next;
    }
    multi->x = x;
    multi->y = y;
}

void SpriteShowMulti(u8 *display, SpriteMulti *multi)
{
    EGSListNode *node = multi->sprites;
    SpriteEntry *sprite;

    while (node != NULL) {
        sprite = node->data;
        sprite->node = EGSListAdd((EGSListNode **)(display + 0x90), sprite);
        node = node->next;
    }
}

void SpriteHideMulti(void *display, SpriteMulti *multi)
{
    EGSListNode *node = multi->sprites;

    while (node != NULL) {
        EGSDisplayDeleteSprite(display, node->data);
        node = node->next;
    }
}

void SpriteRecenterMulti(SpriteMulti *multi)
{
    EGSListNode *node = multi->sprites;
    s32 n = 0;
    ScreenPos pos;

    if (node != NULL) {
        while (node != NULL) {
            EGSTextureGetSpriteXY(node->data, &pos.x);
            multi->x += pos.x - POSITION.x;
            multi->y += pos.y - POSITION.y;
            node = node->next;
            n++;
        }
        multi->x /= n;
        multi->y /= n;
    }
}

/* Lays out a row of 1-5 sprites centred on (x, y). */
void SpriteSuperSetXY(SpriteEntry *s, s32 count, s32 x, s32 y)
{
    s32 half;

    if (count == 2) {
        s[0].gs.x = x - s[0].gs.w / 2;
        s[0].gs.y = y;
        s[1].gs.x = x + s[1].gs.w / 2;
        s[1].gs.y = y;
    } else if (count == 3) {
        half = s[1].gs.w / 2;
        s[0].gs.x = x - s[0].gs.w / 2 - half;
        s[0].gs.y = y;
        s[1].gs.x = x;
        s[1].gs.y = y;
        s[2].gs.x = x + s[2].gs.w / 2 + half;
        s[2].gs.y = y;
    } else if (count == 1) {
        s[0].gs.x = x;
        s[0].gs.y = y;
    } else if (count == 4) {
        s[0].gs.x = x - s[0].gs.w / 2 - s[1].gs.w;
        s[0].gs.y = y;
        s[1].gs.x = x - s[1].gs.w / 2;
        s[1].gs.y = y;
        s[2].gs.x = x + s[2].gs.w / 2;
        s[2].gs.y = y;
        s[3].gs.x = s[2].gs.w + (x + s[3].gs.w / 2);
        s[3].gs.y = y;
    } else if (count == 5) {
        s[0].gs.x = x - s[0].gs.w / 2 - s[1].gs.w - s[2].gs.w / 2;
        s[0].gs.y = y;
        s[1].gs.x = x - s[1].gs.w / 2 - s[2].gs.w / 2;
        s[1].gs.y = y;
        s[2].gs.x = x;
        s[2].gs.y = y;
        s[3].gs.x = x + s[3].gs.w / 2 + s[2].gs.w / 2;
        s[3].gs.y = y;
        s[4].gs.x = s[3].gs.w + (x + s[2].gs.w / 2) + s[4].gs.w / 2;
        s[4].gs.y = y;
    }
}

u8 SpriteSetupInterface(void *hog)
{
    EGSTexture tex;
    SpriteColor color;
    SpriteEntry *sprite;
    u8 ok;
    s32 i;

    for (i = 0; i < 64; i++) {
        ok = SpriteInitTextureRam(hog, mInterfaceTextureNames[i], &tex);
        if (ok) {
            if (EGSTextureLoad(&tex) != 0) {
                ok = 0;
            }
            sprite = &mInterfaceSprites[i];
            if (EGSTextureCreateSprite(&tex, &sprite->gs, 0x80, 0x80, 0, 0) != 0) {
                ok = 0;
            }
            color = mSpriteWhite;
            sprite->gs.r = color.r;
            sprite->gs.g = color.g;
            sprite->gs.b = color.b;
            if (i == 0) {
                InterfaceHealthMeterTexture(&tex);
            }
            if (i >= 44) {
                EGSTextureSetSpriteTransparency(&sprite->gs, 0);
            } else {
                EGSTextureSetSpriteTransparency(&sprite->gs, 4);
            }
        }
    }
    return ok;
}

u8 SetupMultiTextures(void *hog, s16 count, SpriteGroup *groups)
{
    SpriteGroup *group;
    u8 ok = 1;
    s32 i, j, n;

    for (i = 0; i < count; i++) {
        n = groups[i].count;
        for (j = 0; j < n; j++) {
            group = &groups[i];
            if (group->names[j][0] != '\0') {
                ok = SpriteInitTextureRam(hog, group->names[j], &group->textures[j]);
                if (ok && EGSTextureLoad(&group->textures[j]) != 0) {
                    ok = 0;
                }
            }
        }
    }
    return ok;
}

SpriteEntry *SpriteGet(s32 i)
{
    return &mInterfaceSprites[i];
}

EGSTexture *BulletTextureGet(u32 type)
{
    s32 i;

    if (type < 26) {
        i = mBulletTypeTexture[type];
    } else {
        i = 2;
    }
    if (i == 0) {
        return NULL;
    }
    return &mBulletHoleTextures[i];
}

void SpriteCreateFootFx(void *hog)
{
    SpriteInitTextureRam(hog, mFootFxTextureNames[0], &mFootFxTextures[0]);
    SpriteInitTextureRam(hog, mFootFxTextureNames[1], &mFootFxTextures[1]);
}

EGSTexture *SpriteFootFxTextureGet(s32 i)
{
    return &mFootFxTextures[i];
}

void SpriteInitTemporary(void)
{
    int i;

    for (i = 0; i < SPRITE_TEMP_MAX; i++) {
        mTempTextures[i].unk28 = 0;
        mTempTextureRuns[i] = -1;
    }
}

/* mTempTextureRuns[i]: >0 first slot of a run of that many, 0 rest of a run, -1 free */
EGSTexture *SpriteGetTemporary(s32 count) {
    s32 i;
    s32 j;

    i = 0;
    while (i + count < SPRITE_TEMP_MAX) {
        if (mTempTextureRuns[i] <= 0) {
            for (j = i; mTempTextureRuns[j] < 0 && j < i + count; j++) {
            }
            if (j == i + count) {
                break;
            }
            i = j;
        }
        i += mTempTextureRuns[i];
    }
    if (i + count > SPRITE_TEMP_MAX) {
        return NULL;
    }
    mTempTextureRuns[i] = count;
    for (j = i + 1; j < i + count; j++) {
        mTempTextureRuns[j] = 0;
    }
    return &mTempTextures[i];
}

s32 SpriteDisposeTemporary(EGSTexture *tex)
{
    u32 idx = tex - mTempTextures;
    s32 ret = 0;
    s32 i;

    if (idx >= SPRITE_TEMP_MAX) {
        return 2;
    }
    if (mTempTextureRuns[idx] <= 0) {
        return 3;
    }
    for (i = 1; i < mTempTextureRuns[idx]; i++) {
        if (mTempTextureRuns[i + idx] != 0) {
            break;
        }
        mTempTextureRuns[i + idx] = -1;
    }
    if (mTempTextureRuns[i + idx] != 0) {
        ret = 3;
    }
    mTempTextureRuns[idx] = -1;
    return ret;
}
