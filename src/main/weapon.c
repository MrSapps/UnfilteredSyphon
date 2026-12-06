#include "common.h"
#include "onevector.h"
#include "system.h"
#include "gameobj.h"
#include "gobj.h"
#include "game.h"
#include "egsmath.h"
#include "gamecam.h"
#include "interface.h"
#include "joystick.h"
#include "npc.h"
#include "particle.h"
#include "pickup.h"
#include "sniper.h"
#include "egsdisp.h"
#include "camera.h"

/* weapon.c's data, defined in original order (docs/data_migration.md). */

typedef void (*WeaponCallback)();
typedef void (*WeaponFiredCallback)(s16 id, s16 weapon);

/* Master anim of a weapon model, with its dropped ("X") variant */
typedef struct WeaponMasterAnim {
    /* 0x00 */ u8 unk00[0x24];
    /* 0x24 */ void *dropModel;
} WeaponMasterAnim;

/* Per-weapon constant data (gWeaponInfo[], 0x20 bytes each). */
typedef struct WeaponInfo {
    /* 0x00 */ char *name;
    /* 0x04 */ WeaponMasterAnim *masterAnim; /* NULL: no model */
    /* 0x08 */ u8 unk08; /* nonzero: usable weapon */
    /* 0x09 */ u8 clipSize;
    /* 0x0A */ u8 unk0A;
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ u32 clipShift : 3;
    /* 0x0C */ u32 unk0C_3 : 13;
    /* 0x0E */ s8 fireSong; /* SysPlaySong id, negative for none */
    /* 0x0F */ s8 npcFireSnd; /* SysPlayWpnSnd id; -2: use fireSong */
    /* 0x10 */ s16 npcAlertSnd;
    /* 0x12 */ s16 deathAction;
    /* 0x14 */ u32 unk14_0 : 6;
    /* 0x14 */ u32 damageNear : 10;
    /* 0x14 */ u32 damageFar : 10;
    /* 0x14 */ u32 fireDelay : 5;
    /* 0x14 */ u32 unk14_31 : 1;
    /* 0x18 */ u8 unk18[2];
    /* 0x1A */ s8 tipY; /* muzzle offset in the hand */
    /* 0x1B */ s8 tipZ;
    /* 0x1C */ u8 unk1C[4];
} WeaponInfo; /* size 0x20 */

/* Per-weapon ammo (gWeaponState[]). */
typedef struct WeaponState {
    /* 0x00 */ u16 reserve; /* rounds not in the clip */
    /* 0x02 */ u16 loaded;  /* rounds in the clip */
} WeaponState;

#define WEAPON_TASER 0xE

/* .sdata; the "" comes first, so it is a named array the table points at */
static char mWeaponNoName[1] = "";
static WeaponFiredCallback mWeaponFiredCallback = NULL; /* weapon fired callback */
static WeaponCallback mTaserHitNpcCallback = NULL; /* taser hit NPC callback */
/* .data (the long names go to .rdata, the short ones to .sdata) */
WeaponInfo gWeaponInfo[0x1A] = {
    { mWeaponNoName, NULL, 0, 0, 0, 0, 0, 0, -1, -1, 0, 0, 0xF, 0xF, 0, 0, 0, { 0, 0 }, 0, 0, { 0, 0, 0, 0 } },
    { "GLOKSIL.GMD", NULL, 1, 0xF, 0xF, 5, 5, 0xB01, 0, -2, 0x1E0, 0xF, 0xA, 0x32, 0x19, 4, 0, { 5, 0 }, -0x27, -9, { 8, 6, 4, 0 } },
    { "GLOCK17.GMD", NULL, 0, 0xF, 0xF, 0xA, 5, 0x301, 1, -2, 0x960, 0xF, 0xA, 0x32, 0x19, 0xC, 0, { 6, 0 }, -0x17, -9, { 0x50, 0x40, 0x30, 0 } },
    { mWeaponNoName, NULL, 0, 0, 0, 0, 0, 0, -1, -2, 0, 0, 0xF, 0xF, 0, 0, 0, { 0, 0 }, 0, 0, { 0x50, 0x40, 0x30, 0 } },
    { "COLT45.GMD", NULL, 2, 0xA, 0xA, 0xA, 5, 0x101, 2, -2, 0x960, 0xF, 5, 0x96, 0x4B, 8, 0, { 7, 0 }, -0x18, -8, { 0x50, 0x40, 0x30, 0 } },
    { "GLOCK18.GMD", NULL, 3, 0x21, 0x21, 0x21, 5, 0x241, 0x25, 0x1F, 0x960, 0xF, 5, 0x32, 0x19, 1, 0, { 0xD, 0 }, -0x17, -9, { 0x50, 0x40, 0x30, 0 } },
    { "BERELLI.GMD", NULL, 4, 0x1E, 5, 5, 0, 2, 0xC, -2, 0x960, 0x11, 0x1E, 0x12C, 0x96, 0x12, 0, { 9, 0 }, -0x4E, -0xF, { 0x50, 0x40, 0x30, 0 } },
    { "ITHICA37.GMD", NULL, 5, 0x19, 5, 5, 0, 0x42, 0xD, -2, 0x960, 0x11, 0x1E, 0xC8, 0x4B, 0xF, 0, { 8, 0 }, -0x4E, -0xB, { 0x50, 0x40, 0x30, 0 } },
    { "AK102.GMD", NULL, 6, 0x1E, 0x1E, 0xA, 5, 0x322, 0x2C, 0x26, 0x960, 0x10, 0, 0x32, 0x19, 2, 0, { 0xA, 0 }, -0x44, -8, { 0x50, 0x40, 0x30, 0 } },
    { "M16.GMD", NULL, 7, 0x1E, 0x1E, 0xF, 5, 0x322, 0x25, 0x1F, 0x960, 0x10, 0, 0x32, 0x19, 2, 0, { 0xB, 0 }, -0x53, -0xA, { 0x50, 0x40, 0x30, 0 } },
    { "BIZON2.GMD", NULL, 8, 0x42, 0x42, 0x42, 5, 0x241, 0x33, 0x2D, 0x960, 0x10, 0, 0x4B, 0x23, 2, 0, { 0xE, 0 }, -0x3B, -6, { 0x50, 0x40, 0x30, 0 } },
    { "MP5.GMD", NULL, 9, 0x20, 0x20, 8, 5, 0x341, 0x2C, 0x26, 0x960, 0x10, 0, 0x32, 0x19, 2, 0, { 0xC, 0 }, -0x24, -0x11, { 0x50, 0x40, 0x30, 0 } },
    { "DRAGSVD.GMD", NULL, 0xB, 0xA, 0xA, 0xA, 2, 0x902, 0, -2, 0x1E0, 0xF, 0x3C, 0xC8, 0x64, 0x14, 0, { 0x10, 0 }, -0x5A, -9, { 0x1A, 0x15, 0x10, 0 } },
    { "SUPERG.GMD", NULL, 0xC, 0xA, 0xA, 0xA, 2, 0x902, 0, -2, 0x1E0, 0xF, 0xF, 0x32, 0x19, 4, 0, { 0x11, 0 }, -0x43, -0xC, { 0x1A, 0x15, 0x10, 0 } },
    { "TASER.GMD", NULL, 0xD, 0, 0, 0, 0, 0x801, 0x11, -2, 0x960, 0x10, 0x23, 0x64, 0, 0, 0, { 0x15, 0 }, -0x2C, 0, { 0x50, 0x40, 0x30, 0 } },
    { "FLAMEGDF.GMD", NULL, 0, 0x5A, 0x5A, 0x5A, 5, 0x242, 0x12, -2, 0x960, 0x10, 0, 0x32, 0x32, 2, 0, { 0x15, 0 }, -0x5F, -0x11, { 0x50, 0x40, 0x30, 0 } },
    { "GRENLAUN.GMD", NULL, 0x10, 0xF, 5, 1, 0, 1, 0x1C, -2, 0x1E0, 0x11, 0, 0x258, 0x258, 0x14, 0, { 0x14, 0 }, 0, 0, { 0x50, 0x40, 0x30, 0 } },
    { "G3.GMD", NULL, 0xA, 0x14, 0x14, 0x14, 5, 0x322, 0x33, 0x2D, 0x960, 0x10, 0, 0x32, 0x19, 2, 0, { 0xF, 0 }, -0x53, -0xA, { 0x50, 0x40, 0x30, 0 } },
    { "FLASHLT.GMD", NULL, 0x13, 0, 0, 0, 0, 1, -1, -1, 0, 0, 0x28, 0, 0, 0, 0, { 0x17, 0 }, -0x22, 0, { 0, 0, 0, 0 } },
    { "GRENADE.GMD", NULL, 0xE, 0xA, 5, 1, 0, 4, 0xA, -2, 0x1E0, 0x11, 0, 0x258, 0, 0xF, 0, { 0x12, 0 }, 0, 0, { 0x50, 0x40, 0x30, 0 } },
    { "GRENADE.GMD", NULL, 0xF, 0xA, 5, 1, 0, 0x804, 0xA, -2, 0x1E0, 0x12, 0, 0x258, 0, 0xF, 0, { 0x13, 0 }, 0, 0, { 0x50, 0x40, 0x30, 0 } },
    { "FLASHLT.GMD", NULL, 0x12, 0, 0, 0, 0, 1, -1, -1, 0, 0, 0x28, 0, 0, 0, 0, { 0x16, 0 }, 0x22, 0, { 0, 0, 0, 0 } },
    { "CHNGUN.GMD", NULL, 0, 0x5A, 0x5A, 0x5A, 5, 0x122, 9, -2, 0x960, 0x10, 0, 0x64, 0x64, 2, 0, { 0x15, 0 }, -0x5F, -0x11, { 0xA0, 0x80, 0x60, 0 } },
    { "KEYCARD.ZZZ", NULL, 0x14, 0, 0, 0, 0, 4, -1, -1, 0, 0, 0x28, 0, 0, 0, 0, { 0x19, 0 }, 0x22, 0, { 0, 0, 0, 0 } },
    { "DEVICE.ZZZ", NULL, 0x15, 0, 0, 0, 0, 4, -1, -1, 0, 0, 0x28, 0, 0, 0, 0, { 0x1A, 0 }, 0x22, 0, { 0, 0, 0, 0 } },
    { "SYRINGE.ZZZ", NULL, 0x16, 0, 0, 0, 0, 4, -1, -1, 0, 0, 0x28, 0, 0, 0, 0, { 0x1B, 0 }, 0x22, 0, { 0, 0, 0, 0 } },
};
static u8 mWeaponNext[0x1C] = { /* next weapon in the selection order */
    1, 4, 0, 0, 9, 0xA, 5, 6, 7, 0xB, 0x11, 8, 0x13, 0xC, 0x15, 0, 0xE, 0xD, 0x17, 0x14, 0x10, 0x12, 0, 0x18, 0x19, 1, 0, 0,
};
static u8 mWeaponPrevious[0x1C] = { /* previous weapon in the selection order */
    1, 0x19, 0, 0, 1, 6, 7, 8, 0xB, 4, 5, 9, 0xD, 0x11, 0x10, 0, 0x14, 0xA, 0x15, 0xC, 0x13, 0xE, 0, 0x12, 0x17, 0x18, 0, 0,
};
/* .sdata */
s32 gCurrentWeapon = 1;
u32 gWeaponsAvailable[1] = { 0 }; /* bit per weapon */
static s32 mLastWeaponAnimSlot = 0; /* last allocated weapon anim slot */
s16 gTaserGobjID = -1;
static s16 mTaserHumSong = -1; /* taser hum song, -1 when not playing */
static s32 mTaserShockTicks = -1; /* taser shock ticks, -1 before the first */
static char mRoundsSeparator[2] = " "; /* first used by WeaponMakeRoundsString (still asm) */
/* 0x8010F938 (unreferenced, weapon or movement) stays in the blob */
/* .sbss */
static u8 mTaserReady;
static WeaponMasterAnim *mVestMasterAnim; /* body armour (VEST.GMD) */

extern WeaponState gWeaponState[];
extern s32 gPermHogFile;
s32 EGSHogGetBlockByName(s32 hog, char *name, void **out);
void LevelGetModel(char *name, void **out);
WeaponMasterAnim *EGSAnimCreateMasterAnim(void *model, s32 flags);
int rand(void);

/* Bit-string access that tolerates an unaligned base. */
#define BITS_WORD(arr, n, w, b)                    \
    {                                              \
        u32 _m;                                    \
        w = (u32 *)(arr);                          \
        b = (n);                                   \
        _m = (u32)w & 3;                           \
        if (_m) {                                  \
            b = (n) + _m * 8;                      \
            w = (u32 *)((u32)w & ~3);              \
        }                                          \
    }

extern s32 gPlayerOffset;

/* GameObjectInfo.flags24 viewed as the NPC weapon word: low byte = weapon, 0x3000 = default kind */
#define GOBJINFO_WEAPON(info) (*(u8 *)&(info)->flags24)
#define GOBJINFO_WORD24(info) (*(u32 *)&(info)->flags24)
/* Weapon an object holds (no player special case); a single expression, so the
 * compiler folds scaling/conversion into each arm. */
#define GOBJINFO_NPC_WEAPON(info)                                                            \
    (GOBJINFO_WEAPON(info) != 0                ? GOBJINFO_WEAPON(info)                        \
     : (GOBJINFO_WORD24(info) & 0x3000) != 0x1000 ? ((GOBJINFO_WORD24(info) & 0x3000) == 0x2000 ? 0x14 : 0) \
                                               : 0x13)

static inline s32 WeaponOfGobj(Gobj *gobj) {
    s32 weapon;
    s32 kind;

    if (gobj->id != gPlayerOffset) {
        weapon = GOBJINFO_WEAPON(&gameObjectsInfo[gobj->id]);
        if (weapon == 0) {
            kind = GOBJINFO_WORD24(&gameObjectsInfo[gobj->id]) & 0x3000;
            if (kind != 0x1000) {
                weapon = kind == 0x2000 ? 0x14 : 0;
            } else {
                weapon = 0x13;
            }
        }
    } else {
        weapon = gCurrentWeapon;
    }
    return weapon;
}

#define WEAPON_ANIM_MAX 30

typedef struct WeaponAnim {
    /* 0x00 */ u8 unk00[9];
    /* 0x09 */ u8 unk09;
    /* 0x0A */ u8 unk0A; /* 0x10: held */
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ struct WeaponFrame *frame; /* hand bone while held, its mWeaponFrames slot when dropped, NULL while unused */
    /* 0x10 */ WeaponMasterAnim *masterAnim;
    /* 0x14 */ u8 unk14[2];
    /* 0x16 */ u16 pickupData; /* low byte */
    /* 0x18 */ GameObjectAnim *holder; /* owner's anim while held */
} WeaponAnim;

extern s32 mWeaponAnimOwner[WEAPON_ANIM_MAX]; /* owner per slot: -1 free, negative = dropped */
extern WeaponAnim *mWeaponAnims[WEAPON_ANIM_MAX];

/* Placement frame of each weapon anim slot (0x24 bytes each). */
typedef struct WeaponFrame {
    /* 0x00 */ s16 m[3][3];
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 x, y, z;
    /* 0x20 */ s32 unk20;
} WeaponFrame; /* size 0x24 */
extern WeaponFrame mWeaponFrames[WEAPON_ANIM_MAX];

/* Saved dropped weapon (8 bytes). */
typedef struct WeaponSaveInfo {
    /* 0x00 */ s16 x, y, z;
    /* 0x06 */ u16 info; /* anim byte 0x16 | owner << 8, 0 when owned by an object */
} WeaponSaveInfo;

void WeaponDrop(Gobj *gobj, u8 keep);
WeaponAnim *iWeaponAllocateAnim(s32 owner, s32 *slotOut);

#define WEAPON_PREVIOUS 0x1C
#define WEAPON_NEXT 0x1B
/* Weapons that don't use ammo (clip size 0) */
#define WEAPON_NO_AMMO(w) (gWeaponInfo[w].clipSize * (gWeaponInfo[w].clipShift + 1) == 0)

extern Gobj *mFirstWeaponSelector[]; /* [0]: first object to select a weapon, -1 until then (an unsized array: a scalar extern would be $gp) */

s32 WeaponGetPreviousID(s32 weapon);
u8 WeaponReload(s32 weapon);
void CASRequestAction(s32 id, s32 action);

u16 TextReplaceString(u16 id, char *str, s32 arg2, s32 arg3);
s32 SysPlaySong(s32 arg0, s32 song, void *arg2, s32 arg3);
s32 WeaponAddAmmo(s32 weapon, s32 rounds);
s32 WeaponGetNextID(s32 weapon);
void WeaponSelect(Gobj *gobj, s32 weapon, s32 arg2);
void SysPlayWpnSnd(s32 arg0, s32 snd, Gobj *gobj, s32 arg3);
void NPCSoundGobj(s32 arg0, s32 id, void *arg2, s32 snd);

/* Terrain sector (gTerrSector[], 0x3C bytes); a dropped weapon shows while its model is loaded */
typedef struct WeaponTerrSector {
    /* 0x00 */ s32 *model;
    /* 0x04 */ u8 unk04[0x38];
} WeaponTerrSector;
extern WeaponTerrSector *gTerrSector;

void EGSDisplayAddAnim(void *display, void *anim);
void EGSDisplayDeleteAnim(void *display, void *anim);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR *a, void *b, s32 *dist);

extern MATRIX mWeaponHandMatrix; /* hand matrix with Y flipped, for WeaponGetTip */
void PickupObjectSet(); /* (s16 objId, u8 armor, u8 weapon, s16 amount, u8 showMsg), called unprototyped */
void MatrixNormal_0(void *in, void *out);

/* Terrain sector found by EGSDisplayGetPointSector */
typedef struct WeaponDropSectorDisplay {
    /* 0x00 */ u8 unk00[2];
    /* 0x02 */ s16 id;
} WeaponDropSectorDisplay;
typedef struct WeaponDropSectorModel {
    /* 0x00 */ u8 unk00[0x20];
    /* 0x20 */ WeaponDropSectorDisplay *display;
} WeaponDropSectorModel;
typedef struct WeaponDropSector {
    /* 0x00 */ u8 unk00[0x10];
    /* 0x10 */ WeaponDropSectorModel *model;
} WeaponDropSector;
WeaponDropSector *EGSDisplayGetPointSector(s32 *pos);

void EGSAnimSimpleCreate(void *model, s32 arg1, s32 flags, WeaponAnim **out);


void WeaponInit(void) {
    char name[16];
    void *model = NULL;
    s32 i;

    gWeaponsAvailable[0] = 0;
    for (i = 0; i < 0x1A; i++) {
        gWeaponState[i].loaded = 0;
        gWeaponState[i].reserve = 0;
        if (gWeaponInfo[i].name != NULL && gWeaponInfo[i].name[0] != 0 &&
            EGSHogGetBlockByName(gPermHogFile, gWeaponInfo[i].name, &model) == 0) {
            gWeaponInfo[i].masterAnim = EGSAnimCreateMasterAnim(model, 0x04010000);
            strcpy(name, gWeaponInfo[i].name);
            name[0] = 'X';
            if (EGSHogGetBlockByName(gPermHogFile, name, &model) == 0) {
                gWeaponInfo[i].masterAnim->dropModel = model;
            }
        } else {
            gWeaponInfo[i].masterAnim = NULL;
        }
    }
    LevelGetModel("VEST.GMD", &model);
#line 333
    ASSERT(model != NULL);
    mVestMasterAnim = EGSAnimCreateMasterAnim(model, 0x04010000);
    LevelGetModel("XEST.GMD", &model);
#line 336
    ASSERT(model != NULL);
    mVestMasterAnim->dropModel = model;
    /* one past the end: also resets mFirstWeaponSelector */
    for (i = 0; i <= WEAPON_ANIM_MAX; i++) {
        if (model != NULL) {
            EGSAnimSimpleCreate(model, 0, 0x04010000, &mWeaponAnims[i]);
            mWeaponAnims[i]->holder = NULL;
            mWeaponAnims[i]->unk09 = 0x11;
        }
        mWeaponAnimOwner[i] = -1;
    }
    gTaserGobjID = -1;
    mTaserReady = 1;
}

/* Dropped weapons: show them while their sector is visible, and let the player walk over them. */
void WeaponUpdate(void) {
    s32 i;
    WeaponAnim *anim;
    VECTOR pos;
    s32 dist;
    s16 armor;
    s16 weapon;
    u8 amount;

    for (i = 0; i < WEAPON_ANIM_MAX; i++) {
        anim = mWeaponAnims[i];
        if (mWeaponAnimOwner[i] >= 0) {
            if (*(s32 *)gTerrSector[mWeaponAnimOwner[i]].model != 0) {
                if (anim->frame == NULL) {
                    anim->frame = &mWeaponFrames[i];
                    EGSDisplayAddAnim(gCamera->display, anim);
                }
                pos = gObjPlayer->move->pos;
                pos.vy = -pos.vy;
                EGSGeometry_GetFuzzyDistancePoint2Point(&pos, &anim->frame->x, &dist);
                if (dist < 0xC0) {
                    PickupSetDataIDs(anim->pickupData, &armor, &weapon);
                    if (weapon != 0) {
                        amount = gWeaponInfo[weapon].unk0B;
                    } else {
                        amount = 0;
                    }
                    if (weapon != 0xF) {
                        PickupObjectSet(-1, armor, weapon, amount, 0);
                        if (PickupObjectTake(0)) {
                            mWeaponAnimOwner[i] = -1;
                            EGSDisplayDeleteAnim(gCamera->display, anim);
                        }
                    }
                }
            } else if (anim->frame != NULL) {
                anim->frame = NULL;
                EGSDisplayDeleteAnim(gCamera->display, anim);
            }
        }
    }
}

void WeaponAdd(s32 weapon, s32 rounds) {
    u32 *words;
    s32 bit;

    s32 word;
    u32 mask;

    BITS_WORD(gWeaponsAvailable, weapon, words, bit);
    word = bit >> 5;
    mask = 1 << (bit & 0x1F);
    words[word] |= mask;
    if (rounds) {
        WeaponAddAmmo(weapon, rounds);
    }
}

void WeaponRemove(s32 weapon) {
    WeaponState *state = &gWeaponState[weapon];
    u32 *words;
    s32 bit;
    s32 word;
    u32 mask;

    if (gCurrentWeapon == weapon) {
        WeaponSelect(gObjPlayer, WeaponGetNextID(weapon), 0);
    }
    state->reserve = 0;
    state->loaded = 0;
    BITS_WORD(gWeaponsAvailable, weapon, words, bit);
    word = bit >> 5;
    mask = 1 << (bit & 0x1F);
    words[word] &= ~mask;
}

void WeaponSpecialUse(s32 weapon) {
    WeaponState *state = &gWeaponState[weapon];

    if (weapon != WEAPON_TASER && gWeaponInfo[weapon].clipSize * (gWeaponInfo[weapon].clipShift + 1) == 0 &&
        state->loaded != 0) {
        state->loaded--;
        if (weapon == gCurrentWeapon) {
            InterfaceWeaponDisplayUpdate();
        }
    }
}

s32 WeaponHasMaxAmmo(s32 weapon) {
    WeaponState *state = &gWeaponState[weapon];
    s32 ret;
    s32 total;

    if (weapon == WEAPON_TASER ||
        gWeaponInfo[weapon].clipSize * (gWeaponInfo[weapon].clipShift + 1) != 0) {
        if (gWeaponInfo[weapon].clipShift != 0) {
            total = state->loaded;
            total += state->reserve;
            ret = total >= gWeaponInfo[weapon].clipSize * (gWeaponInfo[weapon].clipShift + 1);
        } else {
            ret = state->loaded >= gWeaponInfo[weapon].clipSize;
        }
    } else {
        ret = 0;
    }
    return ret;
}

s32 WeaponAddAmmo(s32 weapon, s32 rounds) {
    WeaponState *state = &gWeaponState[weapon];
    s32 shift;
    s32 clipSize;
    s32 reserve;
    s32 loaded;
    s32 max;
    s32 extra;

    if (weapon == WEAPON_TASER || !WEAPON_NO_AMMO(weapon)) {
        shift = gWeaponInfo[weapon].clipShift;
        if (shift != 0) {
            clipSize = gWeaponInfo[weapon].clipSize;
            reserve = state->reserve;
            loaded = state->loaded;
            if (reserve >= clipSize * (shift + 1)) {
                return 0;
            }
            reserve += rounds;
            max = clipSize * shift;
            if (max < reserve) {
                extra = reserve - max;
                reserve = max;
                if (extra != 0) {
                    loaded += extra;
                    if (clipSize < loaded) {
                        rounds -= loaded - clipSize;
                        loaded = clipSize;
                    }
                    state->loaded = loaded;
                }
            }
            state->reserve = reserve;
            if (state->loaded == 0) {
                WeaponReload(weapon);
            }
        } else {
            state->loaded += rounds;
            if (gWeaponInfo[weapon].clipSize < state->loaded) {
                rounds -= state->loaded - gWeaponInfo[weapon].clipSize;
                state->loaded = gWeaponInfo[weapon].clipSize;
            }
        }
    } else {
        state->loaded += rounds;
    }
    if (weapon == gCurrentWeapon) {
        InterfaceWeaponDisplayUpdate();
    }
    return rounds;
}

/* World position of the muzzle of the weapon in gobj's hand; 0 if it holds no valid weapon. */
s32 WeaponGetTip(Gobj *gobj, VECTOR *tip) {
    WeaponInfo *info;

    if (GOBJINFO_NPC_WEAPON(&gameObjectsInfo[gobj->id]) >= 0x1A) {
        return 0;
    }
    info = &gWeaponInfo[GOBJINFO_NPC_WEAPON(&gameObjectsInfo[gobj->id])];
    tip->vx = 0;
    tip->vy = info->tipY;
    tip->vz = info->tipZ;
    mWeaponHandMatrix.m[0][0] = gobj->anim->frames[8]->matrix.m[0][0];
    mWeaponHandMatrix.m[0][1] = -gobj->anim->frames[8]->matrix.m[0][1];
    mWeaponHandMatrix.m[0][2] = gobj->anim->frames[8]->matrix.m[0][2];
    mWeaponHandMatrix.m[1][0] = -gobj->anim->frames[8]->matrix.m[1][0];
    mWeaponHandMatrix.m[1][1] = gobj->anim->frames[8]->matrix.m[1][1];
    mWeaponHandMatrix.m[1][2] = -gobj->anim->frames[8]->matrix.m[1][2];
    mWeaponHandMatrix.m[2][0] = gobj->anim->frames[8]->matrix.m[2][0];
    mWeaponHandMatrix.m[2][1] = -gobj->anim->frames[8]->matrix.m[2][1];
    mWeaponHandMatrix.m[2][2] = gobj->anim->frames[8]->matrix.m[2][2];
    mWeaponHandMatrix.t[0] = gobj->anim->frames[8]->matrix.t[0];
    mWeaponHandMatrix.t[1] = -gobj->anim->frames[8]->matrix.t[1];
    mWeaponHandMatrix.t[2] = gobj->anim->frames[8]->matrix.t[2];
    ApplyMatrixLV(&mWeaponHandMatrix, (VECTOR *)tip, (VECTOR *)tip);
    tip->vx += mWeaponHandMatrix.t[0];
    tip->vy += mWeaponHandMatrix.t[1];
    tip->vz += mWeaponHandMatrix.t[2];
    return 1;
}

s32 WeaponGetPreviousID(s32 weapon) {
    s32 id = mWeaponPrevious[weapon];
    u32 *words;
    s32 bit;
    s32 word;
    u32 mask;

    while (id != gCurrentWeapon) {
        BITS_WORD(gWeaponsAvailable, id, words, bit);
        word = bit >> 5;
        mask = 1 << (bit & 0x1F);
        if (words[word] & mask) {
            break;
        }
        id = mWeaponPrevious[id];
    }
    return id;
}

s32 WeaponGetNextID(s32 weapon) {
    s32 id = mWeaponNext[weapon];
    u32 *words;
    s32 bit;
    s32 word;
    u32 mask;

    while (id != gCurrentWeapon) {
        BITS_WORD(gWeaponsAvailable, id, words, bit);
        word = bit >> 5;
        mask = 1 << (bit & 0x1F);
        if (words[word] & mask) {
            break;
        }
        id = mWeaponNext[id];
    }
    return id;
}

WeaponAnim *iWeaponAllocateAnim(s32 owner, s32 *slotOut) {
    s32 i = mLastWeaponAnimSlot + 1;
    s32 reuse = -1;

    if (i >= WEAPON_ANIM_MAX) {
        i = 0;
    }
    while (i != mLastWeaponAnimSlot) {
        if (mWeaponAnimOwner[i] == -1) {
            break;
        }
        if (!(mWeaponAnimOwner[i] & 0x80000000) && reuse < 0) {
            reuse = i;
        }
        i++;
        if (i >= WEAPON_ANIM_MAX) {
            i = 0;
        }
    }
    if (i == mLastWeaponAnimSlot && mWeaponAnims[i]->frame != NULL) {
        i++;
        if (reuse >= 0) {
            i = reuse;
        }
    }
    mWeaponAnimOwner[i] = owner;
    mLastWeaponAnimSlot = i;
    if (slotOut != NULL) {
        *slotOut = i;
    }
    return mWeaponAnims[i];
}

/* Show the object's current weapon in its hand (or hide it when it has none). */
void WeaponReplace(Gobj *gobj) {
    WeaponInfo *info;
    WeaponAnim *anim;
    s32 i;
    struct EGSFrame **frame;

    info = &gWeaponInfo[GOBJINFO_NPC_WEAPON(&gameObjectsInfo[gobj->id])];
    for (i = WEAPON_ANIM_MAX; i >= 0; i--) {
        if (mWeaponAnimOwner[i] == (s32)gobj) {
            break;
        }
    }
    if (i >= 0) {
        anim = mWeaponAnims[i];
    } else {
        anim = iWeaponAllocateAnim((s32)gobj, NULL);
    }
    if (info->masterAnim != 0) {
        anim->holder = NULL;
        anim->unk09 = 0x11;
        anim->holder = gobj->anim;
        frame = gobj->anim->frames;
        anim->frame = (WeaponFrame *)*(gobj->npcState != 8 ? &frame[8] : &frame[4]);
        anim->masterAnim = info->masterAnim;
        anim->pickupData = GOBJINFO_NPC_WEAPON(&gameObjectsInfo[gobj->id]);
        EGSDisplayAddAnim(gCamera->display, anim);
    } else {
        void *cam;
        anim->frame = NULL;
        mWeaponAnimOwner[mLastWeaponAnimSlot] = -1;
        cam = gCamera->display;
        mLastWeaponAnimSlot--;
        EGSDisplayDeleteAnim(cam, anim);
    }
}

void WeaponSelect(Gobj *gobj, s32 weapon, s32 quiet) {
    s32 next;

    if (gobj == gObjPlayer) {
        if (weapon == WEAPON_PREVIOUS) {
            weapon = WeaponGetPreviousID(gCurrentWeapon);
            gCurrentWeapon = weapon;
        } else if (weapon == WEAPON_NEXT) {
            next = WeaponGetNextID(gCurrentWeapon);
            if (!quiet) {
                while (next != WEAPON_TASER && WEAPON_NO_AMMO(next)) {
                    next = WeaponGetNextID(next);
                }
            }
            weapon = gCurrentWeapon = next;
        } else {
            gCurrentWeapon = weapon;
        }
        if (!quiet) {
            InterfaceWeaponChange();
            WeaponReload(weapon);
            CASRequestAction(gobj->id, 0x25);
        }
        if (mFirstWeaponSelector[0] == (Gobj *)-1) {
            mFirstWeaponSelector[0] = gobj;
        }
    }
    GOBJINFO_WEAPON(&gameObjectsInfo[gobj->id]) = weapon;
}

/* gobj lets go of its weapon: drop it on the floor (keep) or remove it. A player/armoured NPC
 * also drops its body armour. */
void WeaponDrop(Gobj *gobj, u8 keep) {
    s32 i;
    WeaponAnim *anim;
    WeaponAnim *vest;
    WeaponDropSector *sector;
    s32 slot;
    WeaponFrame *frame;

    for (i = 0; i < WEAPON_ANIM_MAX; i++) {
        if (mWeaponAnimOwner[i] == (s32)gobj) {
            anim = mWeaponAnims[i];
            anim->unk0A &= ~0x10;
            if (!keep) {
                mWeaponAnimOwner[i] = -1;
                anim->frame = NULL;
                EGSDisplayDeleteAnim(gCamera->display, anim);
            } else {
                sector = EGSDisplayGetPointSector(&anim->frame->x);
                if (sector != NULL) {
                    mWeaponAnimOwner[i] = sector->model->display->id;
                    mWeaponFrames[i] = *anim->frame;
                    frame = &mWeaponFrames[i];
                    mWeaponFrames[i].unk20 = 0;
                    anim->frame = frame;
                    anim->holder = NULL;
                    anim->unk09 = 0x11;
                    anim->holder = NULL;
                    frame->m[0][0] = 0;
                    frame->m[2][0] = 0;
                    frame->m[1][1] = 0;
                    frame->m[1][2] = 0;
                    MatrixNormal_0(frame, frame);
                    frame->y = -(((MoveInfo *)gobj->move)->unk12C + 0x28);
                    anim->pickupData = GOBJINFO_NPC_WEAPON(&gameObjectsInfo[gobj->id]);
                    if ((gobj->id == gPlayerOffset || (GOBJINFO_WORD24(&gameObjectsInfo[gobj->id]) & 0x4000)) &&
                        gobj->healthInfo->armor != 0) {
                        vest = iWeaponAllocateAnim(mWeaponAnimOwner[i], &slot);
                        mWeaponFrames[slot] = *(WeaponFrame *)gobj->anim->frames[0xD];
                        mWeaponFrames[slot].y = frame->y;
                        mWeaponFrames[slot].unk20 = 0;
                        vest->pickupData = 0x80;
                        if (gobj->id != gPlayerOffset) {
                            GOBJINFO_WORD24(&gameObjectsInfo[gobj->id]) &= ~0x4000;
                        }
                        vest->masterAnim = mVestMasterAnim;
                        EGSDisplayAddAnim(gCamera->display, vest);
                    }
                } else {
                    mWeaponAnimOwner[i] = -1;
                    anim->frame = NULL;
                    EGSDisplayDeleteAnim(gCamera->display, anim);
                }
                GOBJINFO_WEAPON(&gameObjectsInfo[gobj->id]) = 0;
            }
        }
    }
}

u8 WeaponReload(s32 weapon) {
    WeaponState *state = &gWeaponState[weapon];
    s32 reserve = state->reserve;
    s32 need;

    if (reserve != 0) {
        need = gWeaponInfo[weapon].clipSize - state->loaded;
        if (need > 0) {
            if (need < reserve) {
                state->reserve -= need;
                state->loaded += need;
            } else {
                state->loaded += reserve;
                state->reserve = 0;
            }
            InterfaceWeaponDisplayUpdate();
            return 1;
        }
    }
    return 0;
}

void WeaponPlayReloadSndCASAnimCB(s16 id, s32 arg1, s32 quiet) {
    Gobj *gobj = gameObjectsInfo[id].runtime;
    u32 weapon = WeaponOfGobj(gobj);

    if (weapon - 6 < 2) {
        if (!quiet) {
            SysPlaySong(1, 0xE, gobj, 0);
        }
    } else {
        SysPlaySong(1, 0x13, gobj, 0);
    }
}

void WeaponDoFiredCallback(s16 id, s16 weapon) {
    if (mWeaponFiredCallback != NULL) {
        mWeaponFiredCallback(id, weapon);
    }
}

static inline void WeaponFired(s32 id, s32 weapon) {
    if (mWeaponFiredCallback != NULL) {
        mWeaponFiredCallback(id, weapon);
    }
}

/* A shot was fired: sound, ammo and the reload animation when the clip/burst is empty. */
void WeaponSubRound(Gobj *gobj) {
    s32 weapon;
    u8 reload;
    WeaponState *state;

    if (gobj->id != gPlayerOffset) {
        weapon = GOBJINFO_NPC_WEAPON(&gameObjectsInfo[gobj->id]);
        if (gWeaponInfo[weapon].npcFireSnd == -2) {
            SysPlaySong(1, gWeaponInfo[weapon].fireSong, gobj, 0);
        } else if (gWeaponInfo[weapon].npcFireSnd >= 0) {
            SysPlayWpnSnd(1, gWeaponInfo[weapon].npcFireSnd, gobj, NPC_OF(gobj)->slot);
        }
        WeaponFired(gobj->id, weapon);
        if (!(NPC_OF(gobj)->flags & 0x100000)) {
            if (gWeaponInfo[weapon].clipShift) {
                NPC_OF(gobj)->shots--;
                if (gWeaponInfo[weapon].clipShift && NPC_OF(gobj)->shots == 0) {
                    reload = 1;
                    NPC_OF(gobj)->shots = gWeaponInfo[weapon].clipSize;
                } else {
                    reload = 0;
                }
            } else {
                reload = 1;
            }
            if (gobj->cas != NULL && reload) {
                if ((u32)(weapon - 6) >= 2 && weapon != 0x10) {
                    NPC_OF(gobj)->casAction = 0x3D;
                } else {
                    NPC_OF(gobj)->casAction = 0x54;
                }
                CASRequestAction(gobj->id, NPC_OF(gobj)->casAction);
            }
        }
    } else {
        state = &gWeaponState[gCurrentWeapon];
        if (state->loaded != 0) {
            if (gCurrentWeapon != WEAPON_TASER) {
                state->loaded--;
            }
            if (gWeaponInfo[gCurrentWeapon].fireSong >= 0) {
                SysPlaySong(1, gWeaponInfo[gCurrentWeapon].fireSong, gobj, 0);
                if ((u32)(gCurrentWeapon - 0x13) >= 2) {
                    NPCSoundGobj(0, gPlayerOffset, NULL, gWeaponInfo[gCurrentWeapon].npcAlertSnd);
                    WeaponFired(gPlayerOffset, gCurrentWeapon);
                }
            }
        }
        if (gobj->cas->active != 8 &&
            (!gWeaponInfo[gCurrentWeapon].clipShift || (state->loaded == 0 && state->reserve != 0))) {
            if ((u32)(gCurrentWeapon - 6) >= 2 && gCurrentWeapon != 0x10) {
                if (WeaponReload(gCurrentWeapon)) {
                    CASRequestAction(gobj->id, 0x3D);
                }
            } else {
                CASRequestAction(gobj->id, 0x54);
            }
        }
        InterfaceWeaponDisplayUpdate();
    }
}

void WeaponGetRounds(s32 weapon, s32 *rounds, s32 *clips) {
    if (weapon == WEAPON_TASER) {
        if (rounds != NULL) {
            if (particleTaserState == 0) {
                *rounds = 1;
            } else {
                *rounds = 0;
            }
        }
        if (clips != NULL) {
            *clips = 0;
        }
    } else {
        if (rounds != NULL) {
            *rounds = gWeaponState[weapon].loaded;
        }
        if (clips != NULL) {
            *clips = gWeaponState[weapon].reserve;
        }
    }
}

s32 WeaponGetDeathAction(s32 weapon) {
    return gWeaponInfo[weapon].deathAction;
}

WeaponFiredCallback WeaponSetWeaponFiredCallback(WeaponFiredCallback cb) {
    WeaponFiredCallback old = mWeaponFiredCallback;
    mWeaponFiredCallback = cb;
    return old;
}

WeaponCallback WeaponSetTaserHitNpcCallback(WeaponCallback cb) {
    WeaponCallback old = mTaserHitNpcCallback;
    mTaserHitNpcCallback = cb;
    return old;
}

/* TargetInfo fields used here */
typedef struct WeaponTargetInfo {
    /* 0x00 */ s16 targetId;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ u32 flags;
    /* 0x08 */ u8 unk08[0x52];
    /* 0x5A */ s16 aimBone; /* negative: aim at the body point */
    /* 0x5C */ u8 unk5C[2];
    /* 0x5E */ s16 windowId; /* window in the line of fire, -1 for none */
    /* 0x60 */ u8 unk60[4];
    /* 0x64 */ VECTOR bonePoint;
    /* 0x74 */ VECTOR bodyPoint;
} WeaponTargetInfo;

VECTOR *SniperGetTarget(s32 *outId);
void ParticleTaserSetTarget(Gobj *target, s32 bone);
void DamageShowFlakJacketMsg(s32 id);
void DamageGOBJ(s16 from, s16 by, s16 to, s16 amount, s16 type);
struct GameCamSlot;
void GameCameraSetModeInteraction(s32 on, Gobj *primary, VECTOR *pos, struct GameCamSlot *slot, s32 arg4);
void SysStopSong(s32 arg0, s32 song);
void AnimateGobjElectrocute(Gobj *gobj);
void EGSGeometry_VectorRotateYXZ(VECTOR *in, VECTOR *angle, VECTOR *out);
void NPCPutFireOnNPCShow(s32 id);
extern Gobj *sWindowArray[];
extern struct GameCamSlot mTaserCameraSlot; /* camera slot for the taser close-up */

#define GOBJ_TYPE_WINDOW 0x6D

/* Taser trigger: fire (shoot the darts, then keep shocking) or release. */
void WeaponTaser(Gobj *gobj, u8 fire) {
    Gobj *target;
    Gobj *hit;
    VECTOR *aim;
    s32 hitId;
    s32 bone;
    u32 bits;
    s32 b;
    u32 i;
    s32 id;

    if (fire) {
        if (particleTaserState == 0 && mTaserReady != 0) {
            mTaserShockTicks = -1;
            mTaserReady = 0;
            target = NULL;
            if (gSniperMode != 0) {
                aim = SniperGetTarget(&hitId);
                if (hitId >= 0) {
                    target = gameObjectsInfo[hitId].runtime;
                }
                if (target != NULL &&
                    ((target->id != gPlayerOffset && !(GOBJINFO_WORD24(&gameObjectsInfo[target->id]) & 0x4000)) ||
                     !(gSniperBonesHit & 0x6000)) &&
                    !(target->cas->flags & 0x400) &&
                    (target->npc == NULL || !(NPC_OF(target)->flags & 2)) && GOBJ_TYPE(hitId) != 2 &&
                    target->healthInfo->health > 0) {
                    bone = -1;
                    gTaserGobjID = hitId;
                    bits = gSniperBonesHit;
                    for (b = 0; b < 15; b++) {
                        if (bits & 1) {
                            bone = b;
                            break;
                        }
                        bits >>= 1;
                    }
                    ParticleTaserSetTarget(target, bone);
                    ParticleTaser(aim);
                    NPCDamagedByPC(gTaserGobjID);
                    if (mTaserHitNpcCallback != NULL) {
                        mTaserHitNpcCallback(target->id);
                    }
                } else {
                    gTaserGobjID = -1;
                    ParticleTaserSetTarget(NULL, -1);
                    ParticleTaser(aim);
                    if (gameObjectsInfo[hitId].runtime->id == gPlayerOffset ||
                        (GOBJINFO_WORD24(&gameObjectsInfo[gameObjectsInfo[hitId].runtime->id]) & 0x4000)) {
                        DamageShowFlakJacketMsg(hitId);
                    }
                }
                if (sWindowCount != 0) {
                    for (i = 0; i < sWindowCount; i++) {
                        id = sWindowArray[i]->id;
                        if (GOBJ_TYPE(id) != GOBJ_TYPE_WINDOW) {
                            DamageGOBJ(gPlayerOffset, gPlayerOffset, id, gWeaponInfo[0xD].damageNear, 0xF);
                        }
                    }
                }
            } else {
                if (gobj->target->targetId >= 0 && gTaserGobjID == -1) {
                    hit = gameObjectsInfo[gobj->target->targetId].runtime;
                    if ((u32)(hit->npcState - 1) < 2 && !(hit->cas->flags & 0x400) &&
                        (hit->npc == NULL || !(NPC_OF(hit)->flags & 2)) && hit->target->targetId >= 0 &&
                        GOBJ_TYPE(hit->target->targetId) != 2) {
                        if (hit->id != gPlayerOffset && !(GOBJINFO_WORD24(&gameObjectsInfo[hit->id]) & 0x4000)) {
                            target = hit;
                            if (mTaserHitNpcCallback != NULL) {
                                mTaserHitNpcCallback(hit->id);
                            }
                        } else {
                            DamageShowFlakJacketMsg(hit->id);
                        }
                    }
                }
                if (target != NULL) {
                    ParticleTaserSetTarget(target, -1);
                    gTaserGobjID = target->id;
                    DamageGOBJ(gobj->id, gobj->id, gTaserGobjID, 0, 0);
                } else if (((WeaponTargetInfo *)gobj->target)->aimBone >= 0) {
                    ParticleTaser(&((WeaponTargetInfo *)gobj->target)->bonePoint);
                } else {
                    ParticleTaser(&((WeaponTargetInfo *)gobj->target)->bodyPoint);
                }
                id = ((WeaponTargetInfo *)gobj->target)->windowId;
                if (id >= 0 && GOBJ_TYPE(id) != GOBJ_TYPE_WINDOW) {
                    DamageGOBJ(gPlayerOffset, gPlayerOffset, id, gWeaponInfo[0xD].damageNear, 0xF);
                }
            }
            SysPlaySong(1, 0x11, gobj, 0);
        } else if (particleTaserState == 2) {
            if (gTaserGobjID != -1) {
                if (mTaserShockTicks == -1) {
                    if (gameObjectsInfo[gTaserGobjID].runtime->healthInfo->health > 0) {
                        CASRequestAction(gTaserGobjID, 0x50);
                        NPCSoundGobj(1, gTaserGobjID, NULL, 0xC80);
                        mTaserShockTicks = 0;
                    }
                } else {
                    if (gSniperMode == 0) {
                        VECTOR from;
                        VECTOR to;
                        VECTOR dir;
                        VECTOR out;
                        VECTOR cam;
                        VECTOR rot = { 0, 0x200, 0, 0 };
                        s32 dist;

                        from = gobj->move->pos;
                        to = gameObjectsInfo[gTaserGobjID].runtime->move->pos;
                        dir.vx = from.vx - to.vx;
                        dir.vy = from.vy - to.vy;
                        dir.vz = from.vz - to.vz;
                        GTEMath_VectorNormal((VECTOR *)&dir, (VECTOR *)&dir);
                        EGSGeometry_VectorRotateYXZ(&dir, &rot, &out);
                        cam.vx = EGSMathFIXMul(out.vx, 0x140);
                        cam.vy = EGSMathFIXMul(out.vy, 0x140);
                        cam.vz = EGSMathFIXMul(out.vz, 0x140);
                        EGSGeometry_GetFuzzyDistancePoint2Point(&from, &to, &dist);
                        if (dist <= 0x280) {
                            cam.vx += from.vx;
                            cam.vy += from.vy;
                            cam.vz += from.vz;
                            cam.vy += 0xA0;
                        } else {
                            cam.vx += to.vx;
                            cam.vy += to.vy;
                            cam.vz += to.vz;
                        }
                        GameCameraSetModeInteraction(1, gameObjectsInfo[gTaserGobjID].runtime, &cam, &mTaserCameraSlot, 1);
                    } else {
                        JoystickDirInputDeactivate(-1, 0);
                    }
                    if (++mTaserShockTicks == 0x29) {
                        NPCPutFireOnNPCShow(gTaserGobjID);
                        NPCSoundGobj(1, gTaserGobjID, NULL, 0x3E80);
                    }
                    if (mTaserHumSong == -1) {
                        mTaserHumSong = SysPlaySong(1, 0x19, gameObjectsInfo[gTaserGobjID].runtime, 0);
                    }
                    AnimateGobjElectrocute(gameObjectsInfo[gTaserGobjID].runtime);
                    if (!(gobj->target->flags & 2)) {
                        CASRequestAction(gobj->id, 0x16);
                    }
                }
            } else {
                JoystickDirInputDeactivate(0, 0);
                ParticleTaserRetract();
            }
        }
        if (mTaserReady != 0) {
            JoystickDirInputDeactivate(-1, 0);
        }
    }
    if (!fire) {
        if (particleTaserState != 0) {
            if (gSniperMode == 0) {
                GameCameraSetModeInteraction(0, gobj, NULL, &mTaserCameraSlot, 1);
                GameCameraRequestGetBehind();
            }
            ParticleTaserRetract();
            if (gTaserGobjID != -1) {
                if (gameObjectsInfo[gTaserGobjID].runtime->healthInfo->health > 0) {
                    if (mTaserShockTicks >= 0x28) {
                        DamageGOBJ(gobj->id, gobj->id, gTaserGobjID, 0x7FFF, 0x51);
                    } else {
                        CASRequestAction(gTaserGobjID, 0x52);
                    }
                }
                gTaserGobjID = -1;
            }
            SysStopSong(1, mTaserHumSong);
            mTaserHumSong = -1;
        }
        JoystickDirInputDeactivate(0, 0);
        mTaserReady = 1;
        mTaserShockTicks = -1;
    }
}

s32 WeaponGetSaveInfo(WeaponSaveInfo *out) {
    s32 i;
    s32 owner;
    Gobj *gobj;
    WeaponFrame *frame;
    WeaponAnim *anim;

    for (i = 0; i < WEAPON_ANIM_MAX; i++) {
        gobj = (Gobj *)mWeaponAnimOwner[i];
        if (((s32)gobj & 0x80000000) && (s32)gobj != -1 && gobj->healthInfo->health <= 0) {
            WeaponDrop(gobj, 1);
        }
    }
    for (i = 0; i < WEAPON_ANIM_MAX; i++) {
        anim = mWeaponAnims[i];
        owner = mWeaponAnimOwner[i];
        frame = &mWeaponFrames[i];
        if (!(owner & 0x80000000)) {
            out[i].x = frame->x;
            out[i].y = frame->y;
            out[i].z = frame->z;
            out[i].info = (anim->pickupData & 0xFF) | ((owner & 0xFF) << 8);
        } else {
            out[i].info = 0;
        }
    }
    return 1;
}

s32 WeaponRestoreSaveInfo(WeaponSaveInfo *in) {
    s32 i;
    WeaponAnim *anim;
    WeaponFrame *frame;
    s16 (*m)[3];
    VECTOR side;
    VECTOR up;
    s32 info;

    for (i = 0; i < WEAPON_ANIM_MAX; i++) {
        anim = mWeaponAnims[i];
        if ((s16)in[i].info != 0) {
            frame = &mWeaponFrames[i];
            frame->x = in[i].x;
            frame->y = in[i].y;
            frame->z = in[i].z;
            anim->pickupData = in[i].info & 0xFF;
            mWeaponAnimOwner[i] = (s16)in[i].info >> 8;
            m = frame->m;
            if (m[1][0] != 1 && m[1][0] != -1) {
                side.vx = 0;
                up.vx = (rand() & 1) ? 0x1000 : -0x1000;
                up.vz = 0;
                up.vy = 0;
                m[1][0] = up.vx;
                m[1][1] = up.vy;
                m[1][2] = up.vz;
                while ((side.vy = rand() * 2) == 0 && (side.vz = rand() * 2) == 0) {
                }
                GTEMath_VectorNormal(&side, &side);
                OuterProduct12(&side, &up, &up);
                m[0][0] = side.vx;
                m[0][1] = side.vy;
                m[0][2] = side.vz;
                m[2][0] = up.vx;
                m[2][1] = up.vy;
                m[2][2] = up.vz;
            }
            info = in[i].info & 0x3F;
            if (info != 0) {
                anim->masterAnim = gWeaponInfo[info].masterAnim;
            } else {
                anim->masterAnim = mVestMasterAnim;
            }
        } else {
            anim->frame = NULL;
            mWeaponAnimOwner[i] = -1;
        }

    }
    return 1;
}

void WeaponUnlimitedAmmo(void) {
    s32 i;
    WeaponState *state;

    for (i = 0; i < 0x1A; i++) {
        if (gWeaponInfo[i].masterAnim != NULL && gWeaponInfo[i].unk08 != 0) {
            WeaponAdd(i, 0);
            state = &gWeaponState[i];
            state->loaded = 0xFFFF;
        }
    }
    InterfaceWeaponDisplayUpdate();
}

void WeaponTorchCASAnimCB(void) {
}

u16 WeaponMakeRoundsString(u16 textId, s32 weapon) {
    s32 reserve = gWeaponState[weapon].reserve;
    s32 loaded = gWeaponState[weapon].loaded;
    char buf[8];
    char *p;

    if (weapon != 0x18 && WEAPON_NO_AMMO(weapon)) {
        return TextReplaceString(textId, mRoundsSeparator, loaded, reserve);
    }
    if (loaded >= 100) {
        loaded = 99;
    }
    buf[0] = loaded / 10 + '0';
    buf[1] = loaded % 10 + '0';
    if (reserve > 0) {
        buf[2] = '/';
        if (reserve >= 100) {
            p = &buf[4];
            buf[3] = reserve / 100 + '0';
            reserve %= 100;
        } else {
            p = &buf[3];
        }
        p[2] = '\0';
        p[0] = reserve / 10 + '0';
        p[1] = reserve % 10 + '0';
    } else {
        buf[2] = '\0';
    }
    return TextReplaceString(textId, buf, loaded, reserve);
}
