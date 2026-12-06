#ifndef WEAPON_H
#define WEAPON_H

#include "common.h"

/*
 * Per-weapon constant data: gWeaponInfo[] at 0x80105F4C, 0x20 bytes per weapon id.
 * (weapon.c and interface.c still use their own local views of this table.)
 */
typedef struct GameWeaponInfo {
    /* 0x00 */ char *name;   /* model file, "NAME.GMD" */
    /* 0x04 */ void *masterAnim; /* NULL: no model */
    /* 0x08 */ u8 sprite;    /* nonzero for usable weapons; HUD sprite index */
    /* 0x09 */ u8 clipSize;
    /* 0x0A */ u8 startAmmo;
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ u32 flags;    /* bits 0-2: clips per pickup - 1; 3-5: hold type; 8-10: fire mode
                              * (0 single, 1 burst, 2 auto); 11-13: tracer every n shots; 14: silenced;
                              * 16-23: fire song, 24-31: NPC fire sound */
    /* 0x10 */ s16 npcAlertSnd;
    /* 0x12 */ s16 deathAction;
    /* 0x14 */ u32 unk14_0 : 6;
    /* 0x14 */ u32 damageNear : 10; /* also the blast damage of the grenades */
    /* 0x14 */ u32 damageFar : 10;
    /* 0x14 */ u32 fireDelay : 5; /* ticks between shots */
    /* 0x14 */ u32 unk14_31 : 1;
    /* 0x18 */ s16 nameMsg;  /* index into gUseMsgs */
    /* 0x1A */ s8 tipY;      /* muzzle offset in the hand */
    /* 0x1B */ s8 tipZ;
    /* 0x1C */ u32 flashColor; /* muzzle flash 0x00BBGGRR */
} GameWeaponInfo; /* size 0x20 */

#define WEAPON_FLAG_SILENCED (1 << 14)
#define WEAPON_HOLD_TYPE(w) ((gWeaponInfo[w].flags >> 3) & 7)
#define WEAPON_FIRE_MODE(w) ((gWeaponInfo[w].flags >> 8) & 7)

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

#endif /* WEAPON_H */
