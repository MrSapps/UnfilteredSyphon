#ifndef TARGET_H
#define TARGET_H

#include "common.h"
#include "gobj.h"

/* TargetInfo.flags */
#define TARGET_FLAG_TARGETABLE 1    /* cleared once the gobj is dead or not a valid target */
#define TARGET_FLAG_ENGAGED 2       /* attacking its target (cleared with no target / no weapon) */
#define TARGET_FLAG_IN_SIGHT 8      /* npc.c: seen; player: target picked by hand */
#define TARGET_FLAG_SEES_PLAYER 0x10

/* Targeting profile (TargetInfo.profile), one per targeting kind 1..3 (0x36 bytes). */
typedef struct TargetProfile {
    /* 0x00 */ s16 range;     /* rangeScore = (range - distance) >> 5 */
    /* 0x02 */ s16 unk02[3];
    /* 0x08 */ u16 aimStep;   /* aim score per consecutive shot */
    /* 0x0A */ s16 aimMax;
    /* 0x0C */ s16 aimTime;   /* max ticks between shots that still count as consecutive */
    /* 0x0E */ s16 unk0E[3];
    /* 0x14 */ s16 holdStep;  /* hold score per 4 ticks of steady aim */
    /* 0x16 */ s16 holdMax;
    /* 0x18 */ s16 engageStep; /* engage score per 4 ticks of attacking (kind 2: from the level header) */
    /* 0x1A */ s16 engageMax;
    /* 0x1C */ s16 unk1C[2];
    /* 0x20 */ u16 targetCasFlag8Score;   /* stance score when the target's CAS flags have 8 */
    /* 0x22 */ u16 targetCasFlag400Score; /* ... have 0x400 */
    /* 0x24 */ s16 unk24[2];
    /* 0x28 */ u16 engageIdle; /* engage score while not attacking */
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ u16 pose2Score; /* posture score (player crouched/aiming, NPC target in CAS state 2) */
    /* 0x2E */ s16 unk2E[4];
} TargetProfile; /* size 0x36 */

/* TargetInfo.scores[]: summed into the hit chance by TargetCalcProb */
#define TARGET_SCORE_RANGE 0
#define TARGET_SCORE_FACING 1 /* how directly the target faces us (NPC aimers) */
#define TARGET_SCORE_ANGLE 2  /* player: bonus for aiming straight at the target */
#define TARGET_SCORE_AIM 4    /* consecutive shots at the same target */
#define TARGET_SCORE_HOLD 6   /* player: aim held steady */
#define TARGET_SCORE_ENGAGE 7
#define TARGET_SCORE_STANCE 8 /* the target's CAS state */
#define TARGET_SCORE_POSE 10
#define TARGET_SCORE_MAX 15

/*
 * Full layout of gameobj.h's TargetInfo (GameObjectRuntime.target, 0xD8 bytes), as
 * target.c and sniper.c use it; proposed to replace that definition.
 */
typedef struct TargetData {
    /* 0x00 */ s16 targetId; /* gameObjectsInfo index, -1 for none */
    /* 0x02 */ s16 unk02;
    /* 0x04 */ u32 flags; /* TARGET_FLAG_* */
    /* 0x08 */ void (*actions[10])(GameObjectRuntime *rt); /* scoring steps, NULL-terminated */
    /* 0x30 */ TargetProfile *profile;
    /* 0x34 */ s16 scores[TARGET_SCORE_MAX];
    /* 0x52 */ s16 unk52;
    /* 0x54 */ s16 unk54;
    /* 0x56 */ s16 unk56;
    /* 0x58 */ s16 hitChance; /* percent */
    /* 0x5A */ s16 unk5A;
    /* 0x5C */ s16 losVictim; /* gobj the line of fire hits, -1 for none */
    /* 0x5E */ s16 shotGobj; /* gobj every shot also damages (cf. DamageGOBJ), -1 for none */
    /* 0x60 */ s16 dmgFX; /* surface damage fx of the last shot, 0: level default */
    /* 0x62 */ u8 unk62[2];
    /* 0x64 */ VECTOR32 targetPos;    /* aim point on the target */
    /* 0x74 */ VECTOR32 losPos;       /* where the line of fire ends */
    /* 0x84 */ VECTOR32 targetNormal;
    /* 0x94 */ VECTOR32 losNormal;
    /* 0xA4 */ s32 engageTick; /* when the NPC started attacking, 0 when not */
    /* 0xA8 */ s32 unkA8;
    /* 0xAC */ s32 unkAC; /* TargetInitGobj arg3; unkB0 is reset to it */
    /* 0xB0 */ s32 unkB0;
    /* 0xB4 */ u8 unkB4[4];
    /* 0xB8 */ s32 unkB8;
    /* 0xBC */ s16 shotTargetId; /* target of the last shots, -1 for none */
    /* 0xBE */ u8 unkBE[2];
    /* 0xC0 */ u32 shotTick;
    /* 0xC4 */ u32 prevShotTick;
    /* 0xC8 */ s8 shotCount; /* consecutive shots at shotTargetId, max 100 */
    /* 0xC9 */ u8 unkC9[3];
    /* 0xCC */ s32 startTick; /* when the current aim started */
    /* 0xD0 */ s32 lastTick;  /* last shot */
    /* 0xD4 */ s32 threat; /* 0..0x1000 */
} TargetData; /* size 0xD8 */

#define TARGET_DATA(rt) ((TargetData *)(rt)->target)

/* GameObjectInfo +0x24 read as a word (gameobj.h has it as u16 flags24): the low byte is
 * the weapon the object carries, bits 0x3000 its default weapon kind, 0x4000 friendly */
#define GOBJ_INFO_WORD(id) (*(u32 *)&gameObjectsInfo[id].flags24)
#define GOBJ_INFO_WEAPON(id) (*(u8 *)&gameObjectsInfo[id].flags24)
#define GOBJ_INFO_WEAPON_KIND 0x3000
#define GOBJ_INFO_GRENADES 0x1000
#define GOBJ_INFO_GAS_GRENADES 0x2000
#define GOBJ_INFO_FRIENDLY 0x4000

/* Defined in target.c */
void TargetCalcProb(s32 id);
void TargetInit(void);
void TargetSetThreatLevel(s32 id);

#endif /* TARGET_H */
