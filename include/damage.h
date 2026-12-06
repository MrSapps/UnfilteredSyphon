#ifndef DAMAGE_H
#define DAMAGE_H

#include "common.h"

/* A thrown grenade (passed to its fuse timer callback). */
typedef struct Grenade {
    /* 0x00 */ VECTOR pos;
    /* 0x10 */ s32 owner; /* gameObjectsInfo index of the thrower */
    /* 0x14 */ s32 fuse;
    /* 0x18 */ u8 active;
} Grenade;

/* Delayed bullet impact (mDamagePackets[], 0x20 bytes each) */
typedef struct DamagePacket {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 z;
    /* 0x08 */ s16 y;
    /* 0x0A */ s16 nx;
    /* 0x0C */ s16 ny;
    /* 0x0E */ s16 nz;
    /* 0x10 */ s16 target; /* -1: terrain */
    /* 0x12 */ s16 damage;
    /* 0x14 */ s16 from;
    /* 0x16 */ s16 by; /* what the shooter hit with */
    /* 0x18 */ s32 kind;
    /* 0x1C */ u8 delay;
    /* 0x1D */ u8 next;
    /* 0x1E */ u8 aimed;
    /* 0x1F */ u8 pad1F;
} DamagePacket;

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

void iDamageGasCloudTick(Grenade *g);
void DamagePacketFree(DamagePacket *packet, s32 prev); /* frees a packet */
DamagePacket *DamagePacketAlloc(void); /* allocates a damage packet */

#endif /* DAMAGE_H */
