#include "common.h"
#include "onevector.h"
#include "system.h"
#include "level.h"
#include "gameobj.h"
#include "gobj.h"
#include "egsmath.h"
#include "gamecam.h"
#include "npc.h"
#include "player.h"
#include "sniper.h"
#include "strings.h"
#include "text.h"
#include "target.h"
#include "egsdisp.h"
#include "camera.h"

/* the original was built with gcc's builtin abs() */
#define abs(x) __builtin_abs(x)

/* target.c's data, defined in original order (docs/data_migration.md). */

/* Weapon ids (gWeaponInfo[] index) used here; proposed for weapon.h */
#define WEAPON_SHOTGUN_BENELLI 6
#define WEAPON_SHOTGUN_ITHACA 7
#define WEAPON_M79 16
#define WEAPON_GRENADE 19
#define WEAPON_GAS_GRENADE 20

/* gWeaponInfo[].kind */
#define WEAPON_KIND_HANDGUN 1 /* pistols, SMGs, taser */
#define WEAPON_KIND_LONG 2 /* rifles/shotguns: aimed with the body, narrow cone */

/* Object types (GOBJ_TYPE) used here */
#define GOBJ_TYPE_PLAYER 2
#define GOBJ_TYPE_3 3 /* always in view range */
#define GOBJ_TYPE_2C 0x2C
#define GOBJ_TYPE_37 0x37
#define GOBJ_TYPE_4C 0x4C
#define GOBJ_TYPE_5C 0x5C

/* CAS actions requested here */
#define CAS_ACTION_AIM_SNIPER_OFF 13
#define CAS_ACTION_TARGET_ON 0x2B
#define CAS_ACTION_TARGET_OFF 0x2C
#define CAS_ACTION_TARGET_LOST 0x2D
#define CAS_ACTION_TARGET_RELEASE 0x41

/* TargetAcquire modes */
#define TARGET_ACQUIRE_AUTO 0
#define TARGET_ACQUIRE_NEXT 1
#define TARGET_ACQUIRE_DROP 2

/* TargetAcquireCAS actions */
#define TARGET_CAS_PRESS 2
#define TARGET_CAS_HOLD 3

#define TARGET_VIEW_RANGE 0x7D00
#define NEAR_DISTANCE 0x3C0
#define DAMAGE_ACTION_ARMOR 0x892

/* .sdata */
static u8 mTargetUnused0 = 0;     /* unreferenced */
static u8 mReleasePending = 0;    /* drop the target when the deferred release runs */
static u8 mReacquireRequested = 0; /* target button held again while already in target mode */
static s32 mTargetUnused1 = 0;    /* unreferenced */
/* .sbss */
static s32 mPlayerHoldState; /* player: CAS flag 0x100000 when the hold timer last restarted */
static u16 mNoTargetString;  /* "No Target Available" status text */
/* .data: targeting profiles for kinds 1..3 */
static TargetProfile mTargetProfiles[3] = {
    { 0xA00, { 1, 1, 0 }, 0, 0, 0, { 0, 0, 0 }, 3, 0x64, 0, 0, { 0, 0 }, 0, 0, { 0, 0 }, -0x3E8, -1, 0x4B,
      { 0, 0, 0, 0 } },
    { 0xA00, { 1, 1, -0x32 }, 0, 0, 0, { 0, 0, 0 }, 0, 0, 3, 0xC8, { 0, 0 }, -0x32, -0x64, { 0, 0 }, -0x3E8, 0,
      -0xA, { 0, 0, 0, 0 } },
    { 0xB40, { 1, 1, -0x1E }, 5, 0x50, 0x28, { 0xA, 0, -0xA }, 0xA, 0x14, 0x10, 0x50, { 0xA, 0 }, -0x14, -0x28,
      { 0x28, 0 }, -0x3E8, -0xA, -0xA, { 0, -0xA, 0, 0x14 } },
};
extern u8 gTargetModeFlag;
typedef struct TargetTimer {
    s16 id;
    u8 unk02[2];
    s32 tick;
} TargetTimer;
extern TargetTimer mTargetTimerList[8];
extern u8 *gLevData;

/* level header (gLevData) +0x4C: engage score step */
#define LEVEL_ENGAGE_STEP (*(s16 *)(gLevData + 0x4C))

/*
 * gWeaponInfo[] (weapon.c's WeaponInfo, 0x20 bytes per weapon) with the bitfields read
 * here; weapon.h's GameWeaponInfo lacks them so far (so weapon.h is not included).
 */
typedef struct TargetWeaponInfo {
    /* 0x00 */ u8 unk00[0xC];
    /* 0x0C */ u32 clipShift : 3;
    /* 0x0C */ u32 kind : 3; /* WEAPON_KIND_* */
    /* 0x0C */ u32 unk0C_6 : 26;
    /* 0x10 */ u32 unk10;
    /* 0x14 */ u32 accuracy : 6;
    /* 0x14 */ u32 damageNear : 10; /* within NEAR_DISTANCE */
    /* 0x14 */ u32 damageFar : 10;
    /* 0x14 */ u32 unk14_26 : 6;
    /* 0x18 */ u8 unk18[8];
} TargetWeaponInfo;
extern TargetWeaponInfo gWeaponInfo[];
extern s32 gCurrentWeapon;
extern s16 gTaserGobjID;
#define WEAPON_INFO(w) (gWeaponInfo[w])
#define WEAPON_KIND(w) (WEAPON_INFO(w).kind)

/* Weapon a gobj carries: its placement's weapon, else a grenade kind, the player's current one */
#define GOBJ_WEAPON(id)                                                                         \
    ((id) != gPlayerOffset                                                                      \
         ? (GOBJ_INFO_WEAPON(&gameObjectsInfo[id]) != 0                                                           \
                ? GOBJ_INFO_WEAPON(&gameObjectsInfo[id])                                                          \
                : ((GOBJ_INFO_WORD(&gameObjectsInfo[id]) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GRENADES           \
                       ? WEAPON_GRENADE                                                         \
                       : ((GOBJ_INFO_WORD(&gameObjectsInfo[id]) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GAS_GRENADES \
                              ? WEAPON_GAS_GRENADE                                              \
                              : 0)))                                                            \
         : gCurrentWeapon)

void EGSGeometry_GetFuzzyDistancePoint2Point(void *a, void *b, s32 *dist);
void EGSGeometryINT_VectorGetAngleFromXZPlane(void *v, s32 *angle);
void EGSGeometry_VectorGetXZAngleFromZAxis(VECTOR *v, s32 *angle);
s32 GameSysFuzzyMathXZDistance(VECTOR *a, VECTOR *b);
void EGSFrameGetOrientation(struct EGSFrame *frame, s32 arg1, VECTOR *out);

extern s32 gCASJoystickGobjID;
void AnimateGobjRequestAim(GameObjectRuntime *rt, VECTOR *target, u8 arg2, u8 mode);
GameObjectRuntime *GameCameraGetPrimaryGobj();

extern s16 gDefaultLevelDmgFX;
void AnimateGobjRequestShotRecoil(GameObjectRuntime *rt, s32 player);
void DamageGOBJ(s16 from, s16 by, s16 target, s16 damage, s16 action);
void DamageTerrain(s32 id, VECTOR *pos, VECTOR *normal, VECTOR *dir, s16 fx);
s32 BulletTextureGet(s16 fx);
void EGSDisplayRegisterDamage(VECTOR *pos, VECTOR *normal, VECTOR *dir, s32 tex, s32 arg4);
s16 WeaponGetDeathAction(s16 weapon);
s32 NPCDoNoDamage();

#define CAMERA_DISPLAY gCamera->display
int ratan2(int y, int x);

extern u16 gActivationDistance;
extern s32 npcList[6];
int NPCPickNPCTarget(s16 id);

/* NPCInfo fields past the shared definition */
typedef struct TargetNPC {
    /* 0x00 */ u8 unk00[0x20];
    /* 0x20 */ u32 flags;
    /* 0x24 */ u8 unk24[4];
    /* 0x28 */ s16 playerDist; /* distance to the player */
} TargetNPC;
#define TARGET_NPC(rt) ((TargetNPC *)(rt)->npc)
#define NPC_FLAG_ENGAGE_MOVING 0x100
#define NPC_FLAG_GUARDS_REF 0x20000000 /* shoots at what its gameObjectsInfo refId attacks */

/* MoveInfo +0x20: head position */
#define MOVE_HEAD(m) (*(VECTOR *)&(m)->unk010[0x10])

typedef struct TargetPoly {
    /* 0x00 */ s32 numVerts;
    /* 0x04 */ u32 *data; /* usable when word-aligned and data[-1] & 0x7FFFFFFF */
    /* 0x08 */ SVECTOR *normal;
    /* 0x0C */ u8 unk0C[8];
    /* 0x14 */ SVECTOR *verts[1];
} TargetPoly;

typedef struct TargetPolyNode {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ struct TargetPolyNode *next;
    /* 0x08 */ TargetPoly poly;
} TargetPolyNode;

/* GameObjectAnim +0x1C: ambient light at the gobj */
typedef struct TargetLight {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ s16 r, g, b;
} TargetLight;
#define GOBJ_LIGHT(rt) (*(TargetLight **)&(rt)->anim->unk1C[0])
#define GOBJ_POLYS(rt) ((TargetPolyNode *)(rt)->anim->faceList)

void GameCameraSetModeTarget(s32 on, s32 arg1, GameObjectRuntime *target, s32 arg3);
void TextChangeStringDuration(u16 str, s32 ticks);
void TextRemoveString(u16 str);
extern s32 gExeTick;
void TargetScoreRange(GameObjectRuntime *rt);
void TargetScorePose(GameObjectRuntime *rt);
void TargetScoreEngage(GameObjectRuntime *rt);
void TargetScoreHoldStance(GameObjectRuntime *rt);
void TargetScoreAngle(GameObjectRuntime *rt);
void TargetScoreAim(GameObjectRuntime *rt);
void TargetAcquire(GameObjectRuntime *rt, s32 mode);
int TargetFindNearest();
u8 TargetCanSee(GameObjectRuntime *rt, s32 targetId, u8 wide);
s32 TargetViewConeCheck(s32 id, VECTOR *from, VECTOR *dir, s32 range, s32 fov, VECTOR *to);
int TargetFindNext(GameObjectRuntime *rt);
void TargetResetScores(TargetInfo *target);
static u8 TargetRandomPointOnGobj(GameObjectRuntime *rt, VECTOR *eye, VECTOR *point, VECTOR *normal);

/*
 * Target scoring actions (TargetInfo.actions[], set by TargetInitGobj) and the reset.
 * They follow sniper.c's code, but target.c's .sbss starts with mPlayerHoldState,
 * which TargetScoreHoldStance uses, and psylink starts every .sbss contribution 8-aligned.
 */
extern u8 gPlayerRadioFlag;
void NPCPickAimer(s16 id, s32 angle);
void EGSGeometry_GetFuzzyXZDistancePoint2Point(void *a, void *b, s32 *dist);

void TargetScoreRange(GameObjectRuntime *rt) {
    TargetInfo *target = rt->target;
    GameObjectRuntime *other = gameObjectsInfo[target->targetId].runtime;
    s32 dist;

    if (rt->kind == GOBJ_KIND_NPC && other->id == gPlayerOffset) {
        dist = TARGET_NPC(rt)->playerDist;
    } else if (other->kind == GOBJ_KIND_NPC && rt->id == gPlayerOffset) {
        dist = TARGET_NPC(other)->playerDist;
    } else {
        EGSGeometry_GetFuzzyXZDistancePoint2Point(rt->move, other->move, &dist);
    }
    target->scores[TARGET_SCORE_RANGE] = (target->profile->range - dist) >> 5;
}

void TargetScorePose(GameObjectRuntime *rt) {
    TargetInfo *target = rt->target;
    GameObjectRuntime *other = gameObjectsInfo[target->targetId].runtime;
    if (rt->id == gPlayerOffset) {
        if ((rt->cas->flags & 0x100002) == 0x100002) {
            target->scores[TARGET_SCORE_POSE] = target->profile->pose2Score;
        }
    } else if (other->cas->active == 2) {
        target->scores[TARGET_SCORE_POSE] = target->profile->pose2Score;
    }
}

static inline u32 TargetEngaged(TargetInfo *target) {
    return target->flags & TARGET_FLAG_ENGAGED;
}

void TargetScoreEngage(GameObjectRuntime *rt) {
    TargetInfo *target = rt->target;
    s32 engaged = 0;
    u32 time;

    if (rt->id == gPlayerOffset) {
        engaged = TargetEngaged(target) != 0;
    } else if ((target->flags & TARGET_FLAG_ENGAGED) && (TARGET_NPC(rt)->flags & NPC_FLAG_ENGAGE_MOVING)) {
        engaged = 1;
    }
    if (engaged) {
        if (rt->id != gPlayerOffset) {
            if (target->engageTick == 0) {
                target->engageTick = gExeTick;
            }
            time = (u32)(gExeTick - target->engageTick) >> 2;
            if (time > 100) {
                time = 100;
            }
            if (GOBJ_TYPE(rt->id) != GOBJ_TYPE_PLAYER) {
                target->scores[TARGET_SCORE_ENGAGE] = LEVEL_ENGAGE_STEP * time;
            } else {
                target->scores[TARGET_SCORE_ENGAGE] = time * 10;
            }
            if (target->profile->engageMax < target->scores[TARGET_SCORE_ENGAGE]) {
                target->scores[TARGET_SCORE_ENGAGE] = target->profile->engageMax;
            }
        }
    } else {
        target->scores[TARGET_SCORE_ENGAGE] = target->profile->engageIdle;
        target->engageTick = 0;
    }
}

void TargetScoreHoldStance(GameObjectRuntime *rt) {
    TargetInfo *target = rt->target;
    GameObjectRuntime *other = gameObjectsInfo[target->targetId].runtime;
    u32 flags;
    u32 bit;
    u32 time;

    if (rt->id == gPlayerOffset) {
        flags = rt->cas->flags;
        bit = (flags & 0x100000) != 0;
        if (!(flags & 2) || bit != mPlayerHoldState || (flags & 0x1001400)) {
            mPlayerHoldState = bit;
            target->startTick = gExeTick;
        }
        time = (u32)(gExeTick - target->startTick) >> 2;
        if (time > 100) {
            time = 100;
        }
        target->scores[TARGET_SCORE_HOLD] = target->profile->holdStep * time;
        if (target->profile->holdMax < target->scores[TARGET_SCORE_HOLD]) {
            target->scores[TARGET_SCORE_HOLD] = target->profile->holdMax;
        }
    } else {
        u32 otherFlags = other->cas->flags;

        if (otherFlags & 0x400) {
            target->scores[TARGET_SCORE_STANCE] = target->profile->targetCasFlag400Score;
        } else if (otherFlags & 8) {
            target->scores[TARGET_SCORE_STANCE] = target->profile->targetCasFlag8Score;
        }
    }
}

void TargetScoreAngle(GameObjectRuntime *rt) {
    TargetInfo *target = rt->target;
    GameObjectRuntime *other = gameObjectsInfo[target->targetId].runtime;
    VECTOR otherPos;
    VECTOR myPos;
    VECTOR diff;
    VECTOR fwd;
    EGSFrame *frame;
    s32 heading;
    s32 bearing;
    s32 angle;
    s32 score = 0;

    frame = rt->anim->frame;
    myPos = rt->move->pos;
    otherPos = other->move->pos;
    fwd.vx = frame->matrix.m[0][2];
    fwd.vy = frame->matrix.m[1][2];
    fwd.vz = frame->matrix.m[2][2];
    fwd.vy = -fwd.vy;
    heading = ratan2(fwd.vz, fwd.vx);
    diff.vz = otherPos.vz - myPos.vz;
    diff.vx = otherPos.vx - myPos.vx;
    diff.vy = otherPos.vy - myPos.vy;
    bearing = ratan2(diff.vz, diff.vx);
    angle = heading - bearing;
    if (angle < 0) {
        angle += 0x1000;
    }
    if (angle > 0x800) {
        angle = 0x1000 - angle;
    }
    if (rt->kind == GOBJ_KIND_NPC) {
        NPCPickAimer(rt->id, angle);
    }
    if (rt->id == gPlayerOffset) {
        if (angle < 0x71) {
            score = (0x71 - angle) >> 1;
        } else if (angle > 0x400) {
            score = (0x400 - angle) >> 5;
        }
        if (WEAPON_KIND(GOBJ_WEAPON(rt->id)) == WEAPON_KIND_LONG && angle > 0x4B0) {
            score = -3000;
        }
        target->scores[TARGET_SCORE_ANGLE] = score;
    } else if (gPlayerRadioFlag && other->id == gPlayerOffset) {
        target->scores[TARGET_SCORE_FACING] = -5000;
    } else if (other->cas->flags & 8) {
        VECTOR b;
        VECTOR a;
        VECTOR d;

        a = MOVE_HEAD(other->move);
        b = MOVE_HEAD(rt->move);
        d.vz = a.vz - b.vz;
        d.vx = a.vx - b.vx;
        d.vy = a.vy - b.vy;
        angle = bearing - ratan2(d.vz, d.vx);
        if (angle < 0) {
            angle += 0x1000;
        }
        if (angle > 0x800) {
            angle = 0x1000 - angle;
        }
        if (angle > 0x400) {
            angle = 0x800 - angle;
        }
        score = -((angle * 120) >> 11);
        target->scores[TARGET_SCORE_FACING] = score;
    } else {
        target->scores[TARGET_SCORE_FACING] = 0;
    }
}

void TargetScoreAim(GameObjectRuntime *rt) {
    TargetInfo *target = rt->target;
    TargetProfile *profile = target->profile;
    s32 time = profile->aimTime;

    if (target->shotTargetId == target->targetId && (u32)(gExeTick - target->shotTick) <= time &&
        target->shotTick - target->prevShotTick <= time) {
        target->scores[TARGET_SCORE_AIM] = (s16)profile->aimStep * target->shotCount;
        if (target->profile->aimMax < target->scores[TARGET_SCORE_AIM]) {
            target->scores[TARGET_SCORE_AIM] = target->profile->aimMax;
        }
        return;
    }
    target->shotTargetId = -1;
    target->shotCount = 0;
    target->prevShotTick = 0;
    target->shotTick = 0;
    target->scores[TARGET_SCORE_AIM] = 0;
}

void TargetResetScores(TargetInfo *target) {
    target->startTick = gExeTick;
    target->shotTargetId = -1;
    target->shotCount = 0;
    target->prevShotTick = 0;
    target->shotTick = 0;
    target->hitChance = 0;
}

/* Recompute the chance (target->hitChance) that a gobj hits its target. */
void TargetCalcProb(s32 id) {
    GameObjectRuntime *rt;
    TargetInfo *target;
    TargetLight *light;
    s32 penalty;
    s16 i;

    rt = gameObjectsInfo[id].runtime;
    target = rt->target;
    penalty = 0;
    if (rt->healthInfo->health <= 0 || gTaserGobjID == id) {
        TargetResetScores(target);
        target->targetId = -1;
        return;
    }
    if (target->targetId < 0) {
        TargetResetScores(target);
        return;
    }
    for (i = 0; i < TARGET_SCORE_MAX; i++) {
        target->scores[i] = 0;
    }
    for (i = 0; i < 10; i++) {
        if (target->actions[i] == NULL) {
            break;
        }
        target->actions[i](rt);
    }
    light = GOBJ_LIGHT(gameObjectsInfo[target->targetId].runtime);
    if (light->r + light->g + light->b < 0x400) {
        if (rt->id == gPlayerOffset) {
            if (!gPlayerFlashlight) {
                penalty = -20;
            }
        } else {
            penalty = -40;
        }
    }
    target->hitChance = WEAPON_INFO(GOBJ_WEAPON(rt->id)).accuracy + penalty;
    for (i = 0; i < TARGET_SCORE_MAX; i++) {
        target->hitChance += target->scores[i];
    }
    if (target->hitChance < 0) {
        target->hitChance = 0;
    }
    if (id == gPlayerOffset && target->hitChance < 15 && (target->flags & TARGET_FLAG_ENGAGED) && gTargetModeFlag
        && WEAPON_KIND(GOBJ_WEAPON(rt->id)) == WEAPON_KIND_HANDGUN) {
        target->hitChance = 15;
    }
}

/* Threat (0..0x1000) a gobj poses to its target; zero when it has none or is unarmed. */
void TargetSetThreatLevel(s32 id) {
    GameObjectRuntime *rt;
    TargetInfo *target;
    s32 kind;

    rt = gameObjectsInfo[id].runtime;
    target = rt->target;
    if (target->targetId < 0
        || (rt->id != gPlayerOffset
                ? GOBJ_INFO_WEAPON(&gameObjectsInfo[rt->id]) == 0
                      && (kind = GOBJ_INFO_WORD(&gameObjectsInfo[rt->id]) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GRENADES
                      && kind != GOBJ_INFO_GAS_GRENADES
                : gCurrentWeapon == 0)) {
        target->unkB8 = 0;
        target->threat = 0;
        target->flags &= ~TARGET_FLAG_ENGAGED;
        target->unkB0 = target->unkAC;
    } else if (rt->kind != GOBJ_KIND_NPC || rt->npc->unk48 == 2) {
        if (target->threat < 0xAB8) {
            target->unkB8 = 0;
        }
        target->threat = (target->hitChance << 12) / 100;
        if (target->threat <= 0) {
            target->threat = 1;
        }
    } else {
        target->threat = 1;
    }
    if (target->threat > 0x1000) {
        target->threat = 0x1000;
    }
}

void TargetCameraUpdate(void) {
    s16 id;

    if (gTargetModeFlag && (id = gObjPlayer->target->targetId) >= 0) {
        GameCameraSetModeTarget(1, 0, gameObjectsInfo[id].runtime, 0);
    } else {
        GameCameraSetModeTarget(0, 0, NULL, 0);
    }
}

/* Can rt see gobj `targetId`? 0: no; else TargetViewConeCheck's result, 3 when only in
 * target mode. `wide` selects the narrow aiming cone instead of all around. */
u8 TargetCanSee(GameObjectRuntime *rt, s32 targetId, u8 wide) {
    VECTOR tpos;
    VECTOR me;
    VECTOR dir;
    VECTOR side;
    MATRIX m;
    s32 angle;
    GameObjectRuntime *t;
    s32 fov;
    s32 dist;
    u8 vis;

    t = gameObjectsInfo[targetId].runtime;
    vis = 0;
    if (!(t->target->flags & TARGET_FLAG_TARGETABLE)) {
        goto invisible;
    }
    if (t->flags23 & GOBJ_FLAG23_DISABLED) {
        goto invisible;
    }
    me = rt->move->pos;
    tpos = t->move->pos;
    if (((void **)t->anim)[CAMERA_DISPLAY->id] == NULL) {
        goto invisible;
    }
    dist = GameSysFuzzyMathXZDistance(&me, &tpos);
    if (GOBJ_TYPE(t->id) == GOBJ_TYPE_3 || dist <= TARGET_VIEW_RANGE) {
        goto visible;
    }
invisible:
    return 0;
visible:
    if (rt->id == gPlayerOffset) {
        m.m[0][0] = CAMERA_DISPLAY->frame->matrix.m[0][0];
        m.m[0][1] = -CAMERA_DISPLAY->frame->matrix.m[0][1];
        m.m[0][2] = CAMERA_DISPLAY->frame->matrix.m[0][2];
        m.m[1][0] = -CAMERA_DISPLAY->frame->matrix.m[1][0];
        m.m[1][1] = CAMERA_DISPLAY->frame->matrix.m[1][1];
        m.m[1][2] = -CAMERA_DISPLAY->frame->matrix.m[1][2];
        m.m[2][0] = CAMERA_DISPLAY->frame->matrix.m[2][0];
        m.m[2][1] = -CAMERA_DISPLAY->frame->matrix.m[2][1];
        m.m[2][2] = CAMERA_DISPLAY->frame->matrix.m[2][2];
        side.vx = m.m[0][0];
        side.vy = m.m[1][0];
        side.vz = m.m[2][0];
        dir.vx = -side.vz;
        dir.vy = 0;
        dir.vz = side.vx;
    } else if (rt->cas->flags & 0x100000) {
        dir.vx = rt->anim->frame->matrix.m[0][2];
        dir.vy = rt->anim->frame->matrix.m[1][2];
        dir.vz = rt->anim->frame->matrix.m[2][2];
        dir.vy = -dir.vy;
    } else {
        EGSFrameGetOrientation(rt->anim->frames[14], 0, &dir);
        dir.vx = -dir.vx;
        dir.vy = -dir.vy;
        dir.vz = -dir.vz;
    }
    dir.vy = 0;
    EGSGeometry_VectorGetXZAngleFromZAxis(&dir, &angle);
    if (rt->id == gPlayerOffset) {
        if (t->healthInfo->health <= 0) {
            vis = 0;
            if (!gTargetModeFlag) {
                t->target->flags &= ~1;
                goto out;
            }
        } else if (!gTargetModeFlag) {
            vis = 0;
            if (!(t->target->flags & TARGET_FLAG_SEES_PLAYER)) {
                goto out;
            }
        }
        fov = gTargetModeFlag ? 0x800 : 0x271;
        if (!wide) {
            fov = 0x1000;
        }
        vis = TargetViewConeCheck(gPlayerOffset, &me, &dir, TARGET_VIEW_RANGE, fov, &tpos);
        if (gTargetModeFlag && !vis) {
            vis = 3;
        }
    }
out:
    return vis;
}

/* npc.c's NPC list iteration (npcList, getNPCIndex) */
#define FIRST_NPC(id)                       \
    {                                       \
        s32 i_;                             \
        getNPCIndex = 0;                    \
        for (i_ = 0; i_ < 6; i_++) {        \
            (id) = npcList[i_];             \
            if ((id) >= 0) {                \
                getNPCIndex = i_ + 1;       \
                break;                      \
            }                               \
        }                                   \
    }
#define NEXT_NPC(id)                                \
    {                                               \
        s32 i_;                                     \
        (id) = -1;                                  \
        for (i_ = getNPCIndex; i_ < 6; i_++) {      \
            (id) = npcList[i_];                     \
            if ((id) >= 0) {                        \
                getNPCIndex = i_ + 1;               \
                break;                              \
            }                                       \
        }                                           \
    }

/* Pick the nearest targetable NPC (fully visible first, else partly visible in target mode). */
/* old-style definition: TargetAcquire passes a stray second argument */
int TargetFindNearest(rt)
    GameObjectRuntime *rt;
{
    GameObjectRuntime *other;
    s32 best;
    s32 alt;
    u16 bestDist;
    u16 altDist;
    s32 id;
    s32 type;
    u8 ok;
    s32 vis;

    best = -1;
    alt = -1;
    altDist = gActivationDistance;
    bestDist = altDist;
    if (rt->kind == GOBJ_KIND_NPC) {
        best = gPlayerOffset;
        if (rt->npc != NULL && (rt->npc->flags & 1)) {
            best = NPCPickNPCTarget(rt->id);
        }
    } else {
        if (gTaserGobjID >= 0) {
            return gTaserGobjID;
        }
        FIRST_NPC(id);
        while (id >= 0) {
            other = gameObjectsInfo[id].runtime;
            if (other != NULL && other->healthInfo != NULL) {
                type = GOBJ_TYPE(id);
                if (rt->id == gPlayerOffset) {
                    ok = type != GOBJ_TYPE_COP && type != 0x4C && type != 0x5C;
                } else {
                    ok = 1;
                }
                if (other->healthInfo->health <= 0 || !ok) {
                    other->target->flags &= ~1;
                }
                if ((other->target->flags & TARGET_FLAG_IN_SIGHT) && other->id != rt->id) {
                    vis = TargetCanSee(rt, other->id, 1);
                    if (vis == 1 && gTargetModeFlag && !(other->target->flags & TARGET_FLAG_SEES_PLAYER)) {
                        vis = 2;
                    }
                    if (vis == 1) {
                        if (TARGET_NPC(other)->playerDist < (s16)bestDist) {
                            best = other->id;
                            bestDist = TARGET_NPC(other)->playerDist;
                        }
                    } else if (gTargetModeFlag && vis != 0) {
                        if (TARGET_NPC(other)->playerDist < (s16)altDist) {
                            alt = other->id;
                            altDist = TARGET_NPC(other)->playerDist;
                        }
                    }
                }
            }
            NEXT_NPC(id);
        }
    }
    if (alt != -1 && best == -1) {
        best = alt;
    }
    return best;
}

void TargetInit(void) {
    int i;

    mNoTargetString = 0;
    mReleasePending = 0;
    for (i = 0; i < 8; i++) {
        mTargetTimerList[i].id = -1;
    }
    mTargetProfiles[1].engageStep = *(u16 *)(gLevData + 0x4C);
}

void TargetInitGobj(GameObjectRuntime *rt, TargetInfo *target, s32 kind, u8 arg3) {
    int i;

    if (target == NULL) {
        target = EGSMemMalloc(sizeof(TargetInfo));
#line 1263
        ASSERT(target != NULL);
    }
    rt->target = (TargetInfo *)target;
    for (i = 0; i < TARGET_SCORE_MAX; i++) {
        target->scores[i] = 0;
    }
    target->profile = &mTargetProfiles[kind - 1];
    if (kind == 1) {
        target->actions[0] = TargetScoreRange;
        target->actions[1] = TargetScorePose;
        target->actions[2] = TargetScoreEngage;
        target->actions[3] = TargetScoreHoldStance;
        target->actions[4] = TargetScoreAngle;
        target->actions[5] = NULL;
    } else if (kind == 2) {
        target->actions[0] = TargetScoreRange;
        target->actions[1] = TargetScorePose;
        target->actions[2] = TargetScoreEngage;
        target->actions[3] = TargetScoreHoldStance;
        target->actions[4] = TargetScoreAngle;
        target->actions[5] = NULL;
    } else if (kind == 3) {
        target->actions[0] = TargetScoreRange;
        target->actions[1] = TargetScoreEngage;
        target->actions[2] = TargetScoreHoldStance;
        target->actions[3] = TargetScoreAngle;
        target->actions[4] = TargetScoreAim;
        target->actions[5] = NULL;
    } else if (kind == 0) {
        target->actions[0] = NULL;
    }
    target->unkAC = arg3;
    target->unkB0 = arg3;
    target->unkA8 = -1;
    target->unk52 = 0;
    target->unk54 = 0;
    target->unk56 = 0;
    target->engageTick = 0;
    target->dmgFX = 0;
    target->kind = 0;
    target->threat = 0;
    target->shotTick = 0;
    target->flags &= ~TARGET_FLAG_IN_SIGHT;
    target->flags &= ~TARGET_FLAG_ENGAGED;
    target->targetId = -1;
    target->shotTargetId = -1;
    target->hitId = -1;
    target->shotGobj = -1;
    target->startTick = gExeTick;
    target->lastTick = gExeTick;
    target->flags |= TARGET_FLAG_TARGETABLE;
}

/* Next target: the targetable NPC with the smallest clockwise angle from the current one. */
int TargetFindNext(GameObjectRuntime *rt) {
    VECTOR tpos;
    VECTOR me;
    VECTOR d;
    s32 base;
    GameObjectRuntime *cur;
    GameObjectRuntime *other;
    s32 best;
    s32 bestAngle;
    s32 id;
    s32 type;
    u8 ok;

    best = -1;
    bestAngle = 0x1000;
    cur = gameObjectsInfo[rt->target->targetId].runtime;
    me = rt->move->pos;
    tpos = cur->move->pos;
    d.vx = tpos.vx - me.vx;
    d.vy = tpos.vy - me.vy;
    d.vz = tpos.vz - me.vz;
    EGSGeometry_VectorGetXZAngleFromZAxis(&d, &base);
    FIRST_NPC(id);
    while (id >= 0) {
        other = gameObjectsInfo[id].runtime;
        if (other != NULL) {
            if (other->healthInfo->health <= 0) {
                other->target->flags &= ~1;
            }
            type = GOBJ_TYPE(other->id);
            if (rt->id == gPlayerOffset) {
                ok = type != GOBJ_TYPE_COP && type != 0x4C;
            } else {
                ok = 1;
            }
            if ((other->target->flags & TARGET_FLAG_IN_SIGHT) && other->kind == GOBJ_KIND_NPC && ok && id != rt->id && id != cur->id
                && TargetCanSee(rt, other->id, 0)) {
                VECTOR opos;
                s32 angle;

                opos = other->move->pos;
                d.vx = opos.vx - me.vx;
                d.vy = opos.vy - me.vy;
                d.vz = opos.vz - me.vz;
                EGSGeometry_VectorGetXZAngleFromZAxis(&d, &angle);
                angle -= base;
                if (angle < 0) {
                    angle += 0x1000;
                }
                if (angle >= 0 && angle <= bestAngle) {
                    best = id;
                    bestAngle = angle;
                }
            }
        }
        NEXT_NPC(id);
    }
    if (best < 0) {
        return rt->target->targetId;
    }
    return best;
}

static void TargetReleaseDeferred(void) {
    if (mReleasePending) {
        TargetAcquire(gameObjectsInfo[gPlayerOffset].runtime, TARGET_ACQUIRE_DROP);
    }
    mReleasePending = 0;
}

void TargetAcquireCAS(s16 id, s32 action) {
    GameObjectRuntime *rt;
    u8 wasTargeting;

    rt = gameObjectsInfo[id].runtime;
    if (action == TARGET_CAS_PRESS) {
        if (mReacquireRequested) {
            gTargetModeFlag = 1;
            TargetAcquire(rt, TARGET_ACQUIRE_NEXT);
            mReacquireRequested = 0;
            return;
        }
        wasTargeting = gTargetModeFlag;
        TargetAcquire(rt, TARGET_ACQUIRE_AUTO);
        if (wasTargeting) {
            if (TextIsStringShowing(mNoTargetString)) {
                if (rt->target->targetId < 0) {
                    TextChangeStringDuration(mNoTargetString, 40);
                    return;
                }
                TextRemoveString(mNoTargetString);
                return;
            }
            mNoTargetString = TextStatusMessage(gNoTgtMsg, 0);
        }
    } else if (action == TARGET_CAS_HOLD) {
        mReleasePending = 0;
        if (gTargetModeFlag) {
            mReacquireRequested = 1;
            return;
        }
        if (gSniperMode) {
            CASRequestAction(id, CAS_ACTION_AIM_SNIPER_OFF);
        }
        gTargetModeFlag = 1;
        rt->target->targetId = -1;
    }
}

void TargetAcquireNoneCAS(s16 id, s32 action) {
    GameObjectRuntime *rt;

    rt = gameObjectsInfo[id].runtime;
    if (action == CAS_ACTION_TARGET_RELEASE) {
        mReleasePending = 1;
        EGSDisplayQueueInterrupt(TargetReleaseDeferred, 5, (s32)&mReleasePending);
        return;
    }
    TargetAcquire(rt, TARGET_ACQUIRE_DROP);
}

/* CAS callback: aim at the current target, or straight ahead (camera or body facing). */
void TargetAimCAS(s16 id) {
    VECTOR dir;
    VECTOR aim;
    VECTOR side;
    MATRIX m;
    GameObjectRuntime *rt;
    GameObjectRuntime *t;

    rt = gameObjectsInfo[id].runtime;
    t = NULL;
    if (((rt->target->targetId >= 0
          && (t = gameObjectsInfo[rt->target->targetId].runtime, !(rt->cas->flags & 0x200)) && !gPlayerFlashlight)
         || (gTargetModeFlag && rt->target->targetId >= 0 && (rt->target->flags & TARGET_FLAG_IN_SIGHT)))
        && (!(t->kind == GOBJ_KIND_PLAYER || t->kind == GOBJ_KIND_NPC)
            || ((t->anim->model->flags & GOBJ_MODEL_FLAG_400000) && !(t->anim->unk00[8] & 0x10) && t->move != NULL))
        && t->target != NULL && t->move != NULL) {
        AnimateGobjRequestAim(rt, NULL, 0, 0);
        return;
    }
    if ((rt->cas->flags & 0x300) == 0x100) {
        if (rt->id == gCASJoystickGobjID && rt == GameCameraGetPrimaryGobj()
            && (GameCameraCheckMode(0) || GameCameraCheckMode(1) || GameCameraCheckMode(2) || GameCameraCheckMode(3)
                || GameCameraCheckMode(8) || GameCameraCheckMode(9))) {
            m.m[0][0] = CAMERA_DISPLAY->frame->matrix.m[0][0];
            m.m[0][1] = -CAMERA_DISPLAY->frame->matrix.m[0][1];
            m.m[0][2] = CAMERA_DISPLAY->frame->matrix.m[0][2];
            m.m[1][0] = -CAMERA_DISPLAY->frame->matrix.m[1][0];
            m.m[1][1] = CAMERA_DISPLAY->frame->matrix.m[1][1];
            m.m[1][2] = -CAMERA_DISPLAY->frame->matrix.m[1][2];
            m.m[2][0] = CAMERA_DISPLAY->frame->matrix.m[2][0];
            m.m[2][1] = -CAMERA_DISPLAY->frame->matrix.m[2][1];
            m.m[2][2] = CAMERA_DISPLAY->frame->matrix.m[2][2];
            side.vx = m.m[0][0];
            side.vy = m.m[1][0];
            side.vz = m.m[2][0];
            dir.vx = -side.vz;
            dir.vy = 0;
            dir.vz = side.vx;
        } else {
            VECTOR *v = &dir;

            v->vx = rt->anim->frame->matrix.m[0][2];
            v->vy = rt->anim->frame->matrix.m[1][2];
            v->vz = rt->anim->frame->matrix.m[2][2];
            v->vy = -v->vy;
            if (v->vy != 0) {
                v->vy = 0;
                GTEMath_VectorNormal((VECTOR *)v, (VECTOR *)v);
            }
        }
        aim.vx = EGSMathFIXMul(dir.vx, 0xA0000);
        aim.vy = EGSMathFIXMul(dir.vy, 0xA0000);
        aim.vz = EGSMathFIXMul(dir.vz, 0xA0000);
        aim.vx = rt->move->pos.vx + aim.vx;
        aim.vy = rt->move->pos.vy + aim.vy;
        aim.vz = rt->move->pos.vz + aim.vz;
        AnimateGobjRequestAim(rt, &aim, 1, 0);
    }
}

void TargetSetCAS(s16 id, s32 action) {
    int i;
    int freeSlot;
    u8 found;

    freeSlot = -1;
    found = 0;
    for (i = 0; i < 8; i++) {
        if (mTargetTimerList[i].id == id) {
            if (action == CAS_ACTION_TARGET_ON) {
                mTargetTimerList[i].tick = gExeTick;
            } else if (action == CAS_ACTION_TARGET_OFF) {
                mTargetTimerList[i].id = -1;
            } else if (action == CAS_ACTION_TARGET_LOST && (u32)(gExeTick - mTargetTimerList[i].tick) >= 61 &&
                       (id != gPlayerOffset || !gPlayerFlashlight)) {
                CASRequestAction(id, CAS_ACTION_TARGET_OFF);
            }
            found = 1;
            break;
        }
        if (mTargetTimerList[i].id == -1) {
            freeSlot = i;
        }
    }
    if (!found && freeSlot != -1 && action == CAS_ACTION_TARGET_ON) {
        mTargetTimerList[freeSlot].id = id;
        mTargetTimerList[freeSlot].tick = gExeTick;
    }
}

/* mode 0: keep/auto-pick, 1: pick next, 2: drop target */
void TargetAcquire(GameObjectRuntime *rt, s32 mode) {
    TargetInfo *target;
    int prev;
    s32 id;
    u8 targeting;

    target = rt->target;
    prev = target->targetId;
    if (rt->kind == GOBJ_KIND_NPC) {
        id = -1;
        if (rt->npc->flags & 0x20000000) {
            s32 ref = gameObjectsInfo[rt->id].refId;
            if (gameObjectsInfo[ref].runtime->healthInfo->health > 0) {
                id = ref;
            }
        }
        if (id < 0) {
            id = TargetFindNearest(rt, id);
        }
        target->targetId = id;
    } else {
        targeting = gTargetModeFlag;
        if (mode == TARGET_ACQUIRE_AUTO || (prev < 0 && mode != TARGET_ACQUIRE_DROP)) {
            if (targeting && prev >= 0) {
                if (!TargetCanSee(rt, prev, 0)) {
                    target->targetId = -1;
                }
            } else {
                target->targetId = TargetFindNearest(rt);
            }
        } else if (mode == TARGET_ACQUIRE_NEXT) {
            target->targetId = TargetFindNext(rt);
            target->flags |= TARGET_FLAG_IN_SIGHT;
        } else if (mode == TARGET_ACQUIRE_DROP) {
            target->targetId = -1;
            gTargetModeFlag = 0;
        }
        if (!(rt->cas->flags & 0x02000000) && !gPlayerFlashlight) {
            if (rt->target->targetId >= 0) {
                CASRequestAction(rt->id, CAS_ACTION_TARGET_ON);
            } else {
                if (mode != TARGET_ACQUIRE_DROP) {
                    CASRequestAction(rt->id, CAS_ACTION_TARGET_LOST);
                }
                gTargetModeFlag = 0;
            }
        }
    }
    if (target->targetId != prev) {
        TargetResetScores(target);
        TargetCameraUpdate();
    }
}

void TargetClear(GameObjectRuntime *rt) {
    TargetInfo *target;

    target = rt->target;
    target->targetId = -1;
    target->shotTargetId = -1;
    target->shotGobj = -1;
    target->threat = 0;
    target->unkB8 = 0;
    target->shotTick = 0;
    target->flags &= ~TARGET_FLAG_ENGAGED;
    target->unkB0 = target->unkAC;
}

/* Fire rt's weapon at its target. Returns the hit chance on a hit, 0 on a miss. */
s32 TargetShoot(GameObjectRuntime *rt, u8 canHit) {
    VECTOR muzzle;
    VECTOR me;
    VECTOR tpos;
    VECTOR dir;
    VECTOR tdir;
    s32 dist;
    TargetInfo *target;
    GameObjectRuntime *t;
    GameObjectRuntime *r;
    s32 value;
    u16 fx;
    s16 weapon;
    s32 ref;
    s32 type;
    u8 visible;

    t = NULL;
    visible = 1;
    target = rt->target;
    value = target->hitChance;
    if (rt->id == gPlayerOffset) {
        AnimateGobjRequestShotRecoil(rt, 0);
    } else {
        AnimateGobjRequestShotRecoil(rt, 1);
    }
    fx = target->dmgFX;
    if (target->dmgFX == 0) {
        fx = gDefaultLevelDmgFX;
    }
    weapon = GOBJ_WEAPON(rt->id);
    dir.vx = rt->anim->frame->matrix.m[0][2];
    dir.vy = rt->anim->frame->matrix.m[1][2];
    dir.vz = rt->anim->frame->matrix.m[2][2];
    dir.vy = -dir.vy;
    me = rt->move->pos;
    if (rt->target->targetId >= 0) {
        t = gameObjectsInfo[rt->target->targetId].runtime;
        tdir.vx = t->anim->frame->matrix.m[0][2];
        tdir.vy = t->anim->frame->matrix.m[1][2];
        tdir.vz = t->anim->frame->matrix.m[2][2];
        tdir.vy = -tdir.vy;
        tpos = t->move->pos;
        if (WEAPON_KIND(weapon) == WEAPON_KIND_LONG) {
            visible = TargetViewConeCheck(rt->id, &me, &dir, TARGET_VIEW_RANGE, 0x800, &tpos);
        }
    } else {
        CASRequestAction(rt->id, CAS_ACTION_TARGET_ON);
    }
    target->lastTick = gExeTick;
    if (target->shotGobj >= 0) {
        DamageGOBJ(rt->id, rt->id, target->shotGobj, WEAPON_INFO(weapon).damageFar, DAMAGE_ACTION_ARMOR);
    }
    ref = gameObjectsInfo[rt->id].refId;
    if (ref >= 0 && rt->kind == GOBJ_KIND_NPC && ref != target->shotGobj && (rt->npc->flags & NPC_FLAG_GUARDS_REF)) {
        r = gameObjectsInfo[ref].runtime;
        type = GOBJ_TYPE(r->id);
        if ((type == GOBJ_TYPE_37 || type == GOBJ_TYPE_2C) && r->healthInfo->health > 0) {
            DamageGOBJ(rt->id, rt->id, ref, WEAPON_INFO(weapon).damageNear, DAMAGE_ACTION_ARMOR);
        }
    }
    if (rt->target->targetId < 0 || !visible) {
        muzzle.vx = rt->anim->frame->matrix.t[0];
        muzzle.vy = rt->anim->frame->matrix.t[1];
        muzzle.vz = rt->anim->frame->matrix.t[2];
        muzzle.vy = -muzzle.vy;
        EGSGeometry_GetFuzzyDistancePoint2Point(&muzzle, &target->losPos, &dist);
        if (dist <= NEAR_DISTANCE) {
            value = WEAPON_INFO(weapon).damageNear;
        } else {
            value = WEAPON_INFO(weapon).damageFar;
        }
        if (target->losVictim >= 0) {
            if (target->losVictim != gPlayerOffset) {
                DamageGOBJ(rt->id, rt->id, target->losVictim, value, WeaponGetDeathAction(weapon));
            }
            goto done;
        }
        if ((u16)(weapon - WEAPON_SHOTGUN_BENELLI) < 2) {
            DamageRadius(rt->id, &target->losPos, value, 0x60, 0x20, 0x11, 0);
        }
        {
            s16 fx16;
            s32 id;
            s32 tex;
            VECTOR *hit;
            VECTOR *normal;

            fx16 = fx;
            id = rt->id;
            tex = BulletTextureGet(fx16);
            hit = &target->losPos;
            normal = &target->losNormal;
            if (tex != 0) {
                EGSDisplayRegisterDamage(hit, normal, &dir, tex, 0);
            }
            DamageTerrain(id, hit, normal, &dir, fx16);
        }
        if (rt->id == gPlayerOffset) {
            goto missed;
        }
        goto done;
    }
    if (target->shotTargetId != target->targetId) {
        target->shotTargetId = target->targetId;
        target->shotTick = target->prevShotTick = gExeTick;
        target->shotCount = 0;
    } else if (rt->target->flags & TARGET_FLAG_ENGAGED) {
        target->prevShotTick = target->shotTick;
        target->shotTick = gExeTick;
        if (++target->shotCount > 100) {
            target->shotCount = 100;
        }
    }
    if (rt->kind == GOBJ_KIND_NPC) {
        if (t->id == gPlayerOffset && NPCDoNoDamage(rt->id)) {
            value = 0;
        }
        if (value >= 120) {
            return value;
        }
    } else if (value >= 100 || weapon == WEAPON_M79) {
        return 100;
    }
    if (!canHit || value <= 0 || value < rand() % 100) {
        VECTOR v;

        if (rt->kind == GOBJ_KIND_NPC) {
            GameObjectRuntime *vic;

            vic = NULL;
            if (rt->target->losVictim >= 0) {
                vic = gameObjectsInfo[rt->target->losVictim].runtime;
            }
            if (vic != NULL && !(vic->kind == GOBJ_KIND_PLAYER || vic->kind == GOBJ_KIND_NPC) && vic->healthInfo->health > 0) {
                s32 saved = target->targetId;

                target->targetId = -1;
                DamageGOBJ(rt->id, rt->id, target->losVictim, WEAPON_INFO(weapon).damageFar, WeaponGetDeathAction(weapon));
                target->targetId = saved;
                goto done;
            }
            if ((rt->target->flags & TARGET_FLAG_ENGAGED) && target->targetId == gPlayerOffset) {
                if (TargetRandomPointOnGobj(t, &me, &me, &v) == 1) {
                    s16 fx2 = gDefaultLevelDmgFX;
                    s32 id = rt->id;
                    s32 tex = BulletTextureGet(fx2);

                    if (tex != 0) {
                        EGSDisplayRegisterDamage(&me, &v, &v, tex, 0);
                    }
                    DamageTerrain(id, &me, &v, &v, fx2);
                }
            }
            return 0;
        }
        if (rt->target->flags & TARGET_FLAG_ENGAGED) {
            v.vx = me.vx - target->losPos.vx;
            v.vy = me.vy - target->losPos.vy;
            v.vz = me.vz - target->losPos.vz;
            target->losPos.vx += (v.vx >> 4) + (rand() & 0xFF) - 0x7F;
            target->losPos.vy += (v.vy >> 4) + (rand() & 0xFF) - 0x7F;
            target->losPos.vz += (v.vz >> 4) + (rand() & 0xFF) - 0x7F;
            DamageTerrain(rt->id, &target->losPos, &target->losNormal, &v, (s16)fx);
        } else if (target->losVictim >= 0) {
            if (target->losVictim != gPlayerOffset) {
                muzzle.vx = rt->anim->frame->matrix.t[0];
                muzzle.vy = rt->anim->frame->matrix.t[1];
                muzzle.vz = rt->anim->frame->matrix.t[2];
                muzzle.vy = -muzzle.vy;
                EGSGeometry_GetFuzzyDistancePoint2Point(&muzzle, &target->losPos, &dist);
                DamageGOBJ(rt->id, rt->id, target->losVictim,
                           dist <= NEAR_DISTANCE ? WEAPON_INFO(weapon).damageNear : WEAPON_INFO(weapon).damageFar,
                           WeaponGetDeathAction(weapon));
            }
        } else {
            DamageTerrain(rt->id, &target->losPos, &target->losNormal,
                          &target->losNormal, (s16)fx);
        }
missed:
        gPlayerNumConsecutiveHits = gPlayerNumConsecutiveHits > 0 ? -1 : gPlayerNumConsecutiveHits - 1;
    done:
        return 0;
    }
    gPlayerNumConsecutiveHits = gPlayerNumConsecutiveHits < 0 ? 1 : gPlayerNumConsecutiveHits + 1;
    return value;
}

/* Pick a random polygon of rt's hit model facing `eye` (any if eye is NULL) and a random
 * point on it; returns 1 with the point and the polygon normal (y up), else 0. */
static u8 TargetRandomPointOnGobj(GameObjectRuntime *rt, VECTOR *eye, VECTOR *point, VECTOR *normal) {
    VECTOR step;
    TargetPolyNode *node;
    TargetPolyNode *pick;
    TargetPoly *poly;
    s32 count;
    s32 r;
    s32 t;
    u32 size;
    u8 found;

    count = 0;
    for (node = GOBJ_POLYS(rt); node != NULL; node = node->next) {
        count++;
    }
    if (count == 0) {
        return 0;
    }
    r = rand() % count;
    node = GOBJ_POLYS(rt);
    for (count = 0; count < r;) {
        count++;
        node = node->next;
    }
    pick = node;
    if (eye != NULL) {
        found = 0;
        do {
            VECTOR d;
            TargetPoly *p;
            SVECTOR *v;
            SVECTOR *n;

            p = &node->poly;
            if ((u32)p->data & 3) {
                size = 0;
            } else {
                size = p->data[-1] & 0x7FFFFFFF;
            }
            if (size != 0) {
                v = p->verts[0];
                n = p->normal;
                d.vx = v->vx - eye->vx;
                d.vy = -v->vy - eye->vy;
                d.vz = v->vz - eye->vz;
                if (n->vx * d.vx - n->vy * d.vy + n->vz * d.vz <= 0) {
                    found = 1;
                    pick = node;
                }
            }
            node = node->next;
            if (node == NULL) {
                node = GOBJ_POLYS(rt);
            }
        } while (!found && node != NULL && node != pick);
    } else {
        found = 1;
    }
    if (found == 1) {
        poly = &pick->poly;
        point->vx = poly->verts[0]->vx;
        point->vy = poly->verts[0]->vy;
        point->vz = poly->verts[0]->vz;
        for (count = 1; count < poly->numVerts; count++) {
            step.vx = poly->verts[count]->vx - point->vx;
            step.vy = poly->verts[count]->vy - point->vy;
            step.vz = poly->verts[count]->vz - point->vz;
            t = rand() & 0xFFF;
            step.vx = EGSMathFIXMul(step.vx, t);
            step.vy = EGSMathFIXMul(step.vy, t);
            step.vz = EGSMathFIXMul(step.vz, t);
            point->vx += step.vx;
            point->vy += step.vy;
            point->vz += step.vz;
        }
        point->vy = -point->vy;
        normal->vx = poly->normal->vx;
        normal->vy = -poly->normal->vy;
        normal->vz = poly->normal->vz;
    }
    return found;
}

/* Is `to` within `range` and the `fov` cone around `dir` seen from `from`?
 * 0: no, 1: inside the cone, 2: player only, close to the cone. */
s32 TargetViewConeCheck(s32 id, VECTOR *from, VECTOR *dir, s32 range, s32 fov, VECTOR *to) {
    s32 dist;
    s32 result;
    u8 visible;
    s32 d;

    result = 0;
    EGSGeometry_GetFuzzyDistancePoint2Point(from, to, &dist);
    visible = 1;
    if (dist < range) {
        VECTOR diff;
        struct {
            s32 dirYaw;
            s32 toYaw;
            s32 dYaw;
            s32 dirPitch;
            s32 toPitch;
            s32 dPitch;
        } a;
        s32 *yaw = &a.dirYaw; /* a plain (non-struct) store, free to sink past the diff loads */

        *yaw = ratan2(dir->vx, dir->vz);
        diff.vx = to->vx - from->vx;
        diff.vy = to->vy - from->vy;
        diff.vz = to->vz - from->vz;
        a.toYaw = ratan2(diff.vx, diff.vz);
        a.dYaw = a.toYaw - a.dirYaw;
        if (a.dYaw > 0x800) {
            a.dYaw -= 0x1000;
        } else if (a.dYaw < -0x800) {
            a.dYaw += 0x1000;
        }
        if (id == gPlayerOffset && WEAPON_KIND(gCurrentWeapon) == 2 && !gTargetModeFlag) {
            EGSGeometryINT_VectorGetAngleFromXZPlane(dir, &a.dirPitch);
            EGSGeometryINT_VectorGetAngleFromXZPlane(&diff, &a.toPitch);
            a.dPitch = a.toPitch - a.dirPitch;
            if (a.dPitch > 0x800) {
                a.dPitch -= 0x1000;
            } else if (a.dPitch < -0x800) {
                a.dPitch += 0x1000;
            }
            if (abs(a.dPitch) > fov >> 1) {
                visible = 0;
            }
        }
        d = abs(a.dYaw);
        if (fov >> 1 >= d) {
            result = 1;
        } else if (id == gPlayerOffset && (WEAPON_KIND(gCurrentWeapon) == 1 || dist < 0x281) && d < 0x401) {
            result = 2;
        }
    }
    if (!visible) {
        result = 0;
    }
    return result;
}

