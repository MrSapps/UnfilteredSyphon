#ifndef WEAPON_H
#define WEAPON_H

#include "common.h"
#include "gobj.h"

/* Weapon/item ids: index into gWeaponInfo (model file in the comment) */
#define WEAPON_NONE 0
#define WEAPON_GLOCK_SILENCED 1   /* GLOKSIL: first in the selection order */
#define WEAPON_GLOCK17 2
#define WEAPON_COLT45 4           /* 3 is unused */
#define WEAPON_GLOCK18 5
#define WEAPON_SHOTGUN_BENELLI 6  /* BERELLI */
#define WEAPON_SHOTGUN_ITHACA 7   /* ITHICA37 */
#define WEAPON_AK102 8
#define WEAPON_M16 9
#define WEAPON_BIZON 0xA          /* BIZON2 */
#define WEAPON_MP5 0xB
#define WEAPON_NIGHTVISION_RIFLE 0xC /* DRAGSVD */
#define WEAPON_SNIPER_RIFLE 0xD   /* SUPERG */
#define WEAPON_TASER 0xE
#define WEAPON_FLAMETHROWER 0xF   /* FLAMEGDF */
#define WEAPON_M79 0x10           /* GRENLAUN: grenade launcher */
#define WEAPON_G3 0x11
#define WEAPON_VIRAL_SCANNER 0x12 /* FLASHLT */
#define WEAPON_GRENADE 0x13
#define WEAPON_GAS_GRENADE 0x14
#define WEAPON_FLASHLIGHT 0x15
#define WEAPON_CHAIN_GUN 0x16     /* CHNGUN */
#define WEAPON_KEYCARD 0x17
#define WEAPON_C4 0x18            /* DEVICE.ZZZ */
#define WEAPON_SYRINGE 0x19       /* antigen syringe */
#define WEAPON_COUNT 0x1A
#define WEAPON_NEXT 0x1B          /* WeaponSelect: the next/previous one in the selection order */
#define WEAPON_PREVIOUS 0x1C

/* Per-weapon constant data: gWeaponInfo[] (weapon.c), 0x20 bytes per weapon id. */
typedef struct GameWeaponInfo {
    /* 0x00 */ char *name;   /* model file, "NAME.GMD" */
    /* 0x04 */ struct EGSMasterAnim *masterAnim; /* NULL: no model */
    /* 0x08 */ u8 sprite;    /* nonzero for usable weapons; HUD sprite index */
    /* 0x09 */ u8 clipSize;
    /* 0x0A */ u8 startAmmo;
    /* 0x0B */ u8 dropAmmo;  /* rounds in a dropped one */
    /* 0x0C */ u32 spareClips : 3; /* full clips the reserve holds; 0: no clips (reload-less) */
    /* 0x0C */ u32 holdType : 3;   /* WEAPON_HOLD_*: draw animation, aiming */
    /* 0x0C */ u32 unused0C_6 : 2; /* 0 for every weapon */
    /* 0x0C */ u32 fireMode : 3;   /* WEAPON_FIRE_* */
    /* 0x0C */ u32 tracerRate : 3; /* a tracer every n shots, 0: none */
    /* 0x0C */ u32 silenced : 1;
    /* 0x0C */ u32 unused0C_15 : 1; /* 0 for every weapon */
    /* 0x0E */ s8 fireSong;  /* SysPlaySong id, negative for none */
    /* 0x0F */ s8 npcFireSnd; /* SysPlayWpnSnd id; -2: use fireSong */
    /* 0x10 */ s16 npcAlertSnd;
    /* 0x12 */ s16 deathAction;
    /* 0x14 */ u32 accuracy : 6;
    /* 0x14 */ u32 damageNear : 10; /* also the blast damage of the grenades */
    /* 0x14 */ u32 damageFar : 10;
    /* 0x14 */ u32 fireDelay : 5; /* ticks between shots */
    /* 0x14 */ u32 unused14_31 : 1; /* 0 for every weapon */
    /* 0x18 */ s16 nameMsg;  /* index into gUseMsgs */
    /* 0x1A */ s8 tipY;      /* muzzle offset in the hand */
    /* 0x1B */ s8 tipZ;
    /* 0x1C */ u32 flashColor; /* muzzle flash 0x00BBGGRR */
} GameWeaponInfo; /* size 0x20 */

/* GameWeaponInfo.holdType */
#define WEAPON_HOLD_HANDGUN 1 /* pistols, SMGs, taser */
#define WEAPON_HOLD_LONG 2    /* rifles/shotguns: aimed with the body, narrow cone */

/* GameWeaponInfo.fireMode */
#define WEAPON_FIRE_SINGLE 0
#define WEAPON_FIRE_RIFLE 1 /* rifles, chain gun */
#define WEAPON_FIRE_AUTO 2  /* SMGs, flamethrower */

#define WEAPON_NO_AMMO(w) (gWeaponInfo[w].clipSize * (gWeaponInfo[w].spareClips + 1) == 0)

extern GameWeaponInfo gWeaponInfo[];

extern s32 gCurrentWeapon;
extern s16 gTaserGobjID;
s32 WeaponAddAmmo(s32 weapon, s32 rounds);
s32 WeaponGetNextID(s32 weapon);
s32 WeaponGetPreviousID(s32 weapon);
void WeaponGetRounds(s32 weapon, s32 *rounds, s32 *clips);
void WeaponInit(void);
void WeaponSpecialUse(s32 weapon);
void WeaponUnlimitedAmmo(void);
void WeaponUpdate(void);

/* Saved dropped weapon (8 bytes). */
typedef struct WeaponSaveInfo {
    /* 0x00 */ s16 x, y, z;
    /* 0x06 */ u16 info; /* anim byte 0x16 | owner << 8, 0 when owned by an object */
} WeaponSaveInfo;

typedef void (*WeaponCallback)();

typedef void (*WeaponFiredCallback)(s16 id, s16 weapon);

/* Defined in weapon.c */
void WeaponAdd(s32 weapon, s32 rounds);
void WeaponDrop(Gobj *gobj, u8 keep);
s32 WeaponGetDeathAction(s32 weapon);
s32 WeaponGetSaveInfo(WeaponSaveInfo *out);
s32 WeaponGetTip(Gobj *gobj, VECTOR *tip);
u16 WeaponMakeRoundsString(u16 textId, s32 weapon);
void WeaponPlayReloadSndCASAnimCB(s16 id, s32 arg1, s32 quiet);
u8 WeaponReload(s32 weapon);
void WeaponRemove(s32 weapon);
void WeaponReplace(Gobj *gobj);
s32 WeaponRestoreSaveInfo(WeaponSaveInfo *in);
void WeaponSelect(Gobj *gobj, s32 weapon, s32 quiet);
WeaponCallback WeaponSetTaserHitNpcCallback(WeaponCallback cb);
WeaponFiredCallback WeaponSetWeaponFiredCallback(WeaponFiredCallback cb);
void WeaponSubRound(Gobj *gobj);
void WeaponTaser(Gobj *gobj, u8 fire);
extern u32 gWeaponsAvailable[1];

EGSAnim *iWeaponAllocateAnim(s32 owner, s32 *slotOut);
u8 WeaponHasMaxAmmo(s32 weapon);
void WeaponDoFiredCallback(); /* (s16 id, s16 weapon): the level's weapon-fired callback; old-style, callers pass ints */

#endif /* WEAPON_H */
