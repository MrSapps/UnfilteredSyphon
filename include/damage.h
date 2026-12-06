#ifndef DAMAGE_H
#define DAMAGE_H

#include "common.h"

/* Weapon ids of the explosives (gWeaponInfo[] indices) */

/* Blast damage of an explosive weapon */
#define WEAPON_BLAST_DAMAGE(w) (gWeaponInfo[w].damageNear)

typedef void (*DamageCallback)(s16 id, s16 by);

/* Defined in damage.c */
void DamageGOBJHierarchy(s16 id, s16 by);
void DamageInit(void);
void DamagePacketUpdate(void);
void DamageDeathCAS(s16 id, s32 action);
void DamageDestroyImmediately(s32 by, s32 id);
void DamageExplosion(s32 id, VECTOR *pos, u8 grenade);
void DamageGOBJ(s16 from, s16 by, s16 to, s16 amount, s16 type);
void DamageGasCloud(s32 id, VECTOR *pos, s8 active);
void DamageGobjCAS(s16 id, s32 action);
void DamageKillAllPeople(s32 by, s16 kind);
s32 DamageRadius(s16 id, VECTOR *pos, s32 damage, s32 inner, s32 outer, s32 kind, u8 self);
DamageCallback DamageSetDamagedCallback(DamageCallback cb);
DamageCallback DamageSetDestroyedCallback(DamageCallback cb);
void DamageShowFlakJacketMsg();
void DamageTerrain(s32 id, VECTOR *pos, s32 unused, VECTOR *normal, s32 kind);

void DamageGobjCAS2(s16 target, s16 from, s16 by, s32 amount, s32 kind, s32 aimed, VECTOR *pos, VECTOR *normal);
void DamageShowObjectBulletHole(s16 id, void *pos, void *normal);

#endif /* DAMAGE_H */
