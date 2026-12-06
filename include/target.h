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

/* Defined in target.c */
void TargetCalcProb(s32 id);
void TargetInit(void);
void TargetSetThreatLevel(s32 id);
void TargetInitGobj(Gobj *rt, TargetInfo *target, s32 kind, u8 level);

#endif /* TARGET_H */
