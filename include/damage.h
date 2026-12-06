#ifndef DAMAGE_H
#define DAMAGE_H

#include "common.h"

/* Weapon ids of the explosives (gWeaponInfo[] indices) */
#define WEAPON_GRENADE 0x13
#define WEAPON_GAS_GRENADE 0x14

/* Blast damage of an explosive weapon: GameWeaponInfo.unk14 bits 6-15 */
#define WEAPON_BLAST_DAMAGE(w) ((gWeaponInfo[w].unk14 >> 6) & 0x3FF)

/* Defined in damage.c */
void DamageGOBJHierarchy(s16 id, s16 by);
void DamageInit(void);
void DamagePacketUpdate(void);

#endif /* DAMAGE_H */
