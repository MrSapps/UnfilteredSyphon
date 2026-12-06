#ifndef GAMEOBJ_H
#define GAMEOBJ_H

#include "common.h"

typedef struct GameObjectHealth {
    /* 0x00 */ u8 unk00[2];
    /* 0x02 */ s16 material; /* bullet texture kind (BulletTextureGet) */
    /* 0x04 */ s16 lastAttacker; /* gobj id of the last attacker */
    /* 0x06 */ s16 armor; /* flak jacket, 600 when undamaged */
    /* 0x08 */ s16 health; /* 0x7FFF: invulnerable, -1: dead */
    /* 0x0A */ s16 lastAttackerBy; /* what the last attacker hit with */
    /* 0x0C */ s16 damage; /* of the last hit */
    /* 0x0E */ s16 damageType; /* DAMAGE_TYPE_* of the last hit */
} GameObjectHealth; /* size 0x10 */

typedef struct GameObjectInfo {
    /* 0x00 */ s32 modelIndex; /* index into gameObjectsModelInfo */
    /* 0x04 */ MATRIX matrix; /* placement; t[] is the start position */
    /* 0x24 */ u16 flags24; /* GOBJ_INFO_*; low byte: carried weapon (NPCs) */
    /* 0x26 */ u8 unk26[2];
    /* 0x28 */ s32 pathStart;
    /* 0x2C */ s32 path;
    /* 0x30 */ s32 refId; /* linked object id, -1 if none */
    /* 0x34 */ struct GameObjectRuntime *runtime;
    /* 0x38 */ GameObjectHealth health; /* GameObjectRuntime.healthInfo points here */
    /* 0x48 */ u8 unk48[4];
} GameObjectInfo; /* size 0x4C */

/* Per-level model/type table (gameObjectsModelInfo[], 0x14 bytes each). */
typedef struct GameObjectModelInfo {
    /* 0x00 */ s16 type; /* index into gDispatchFunctions */
    /* 0x02 */ u8 unk02[2];
    /* 0x04 */ u8 *model;
    /* 0x08 */ u8 unk08[0xC];
} GameObjectModelInfo; /* size 0x14 */

/*
 * GameObjectAnim/GameObjectModel are egsanim.h's EGSAnim/EGSMasterAnim as the game code
 * still spells them (same layout; the unk arrays are EGSAnim's node/flags/lightAttr/
 * flags2/flags3, owner/side and light). Code that can include egsanim.h uses those.
 */
typedef struct GameObjectDisplay {
    /* 0x00 */ u8 unk00[0x10];
    /* 0x10 */ s32 unk10; /* HMDs: EGSHMDModel.cache */
} GameObjectDisplay;

typedef struct GameObjectModel {
    /* 0x00 */ VECTOR min; /* model space bounding box (EGSMasterAnim.box) */
    /* 0x10 */ VECTOR max;
    /* 0x20 */ GameObjectDisplay *display; /* EGSMasterAnim.model */
    /* 0x24 */ u8 unk24[4]; /* EGSMasterAnim.detail */
    /* 0x28 */ u32 flags; /* EGS_MASTER_* */
} GameObjectModel;

typedef struct GameObjectAnim {
    /* 0x00 */ u8 unk00[0xC]; /* EGSAnim.node[2], flags (EGS_ANIM_*), lightAttr (ANIM_LIGHT_*),
                                 * flags2, flags3 */
    /* 0x0C */ struct EGSFrame *frame;
    /* 0x10 */ GameObjectModel *model;
    /* 0x14 */ u8 unk14[4]; /* EGSAnim.owner, side */
    /* 0x18 */ struct EGSFrame **frames; /* HMDs: one frame per bone; ANIM_LIGHT_TERRAIN models:
                                         * the cached terrain colour (EGSAnim.data) */
    /* 0x1C */ u8 unk1C[4]; /* EGSAnim.light */
    /* 0x20 */ struct EGSListNode *haList; /* running hierarchical animations (HAnimation) */
    /* 0x24 */ SVECTOR *rot; /* per-bone rotations */
    /* 0x28 */ struct EGSFaceNode *faceList; /* collision faces gathered this frame */
} GameObjectAnim; /* size 0x2C */

/* GameObjectAnim.lightAttr (EGSAnim.lightAttr, egsanim.h's EGS_ANIM_LIGHT_*) */
#define ANIM_LIGHT_LEVEL 0xF    /* ANIM_LIGHT_FIXED: light level 0..15, 12 is normal */
#define ANIM_LIGHT_FIXED 0x10   /* fixed light level */
#define ANIM_LIGHT_TRANSLUCENT 0x20 /* semi-transparent this frame */
#define ANIM_LIGHT_TERRAIN 0x40 /* lit with the terrain colour under it (cached in frames) */
#define ANIM_LIGHT_FAR 0x80     /* still drawn half as far again into the fog */

/* Live game object ("gobj"): GameObjectInfo.runtime, pooled by GameGetGobj (0x24 bytes). */
typedef struct GameObjectRuntime {
    /* 0x00 */ u8 flags0;
    /* 0x01 */ u8 flags1;
    /* 0x02 */ s16 id; /* gameObjectsInfo index, -1 when the pool entry is free */
    /* 0x04 */ s32 typeData; /* per type: last-use tick (doors), linked camera id, state, ... */
    /* 0x08 */ GameObjectAnim *anim;
    /* 0x0C */ struct MoveInfo *move;
    /* 0x10 */ struct CASState *cas; /* character animation system; flags first */
    /* 0x14 */ struct TargetInfo *target;
    /* 0x18 */ GameObjectHealth *healthInfo;
    /* 0x1C */ struct NPC *npc; /* npc.h */
    /* 0x20 */ u8 flags20; /* GOBJ_FLAG20_* */
    /* 0x21 */ u8 activationRange; /* in 32 unit steps, 0: gActivationDistance */
    /* 0x22 */ u8 kind; /* GOBJ_KIND_* */
    /* 0x23 */ u8 flags23; /* GOBJ_FLAG23_* */
} GameObjectRuntime;

/* GameObjectRuntime.flags0 */
#define GOBJ_FLAG0_ON 0x02     /* switched on (lights, sensors) */
#define GOBJ_FLAG0_MOVING 0x08 /* running/moving (trains, missiles, falling objects); lit (sensor lights) */
#define GOBJ_FLAG0_LOCKED 0x10 /* can't be used yet */
#define GOBJ_FLAG0_USED 0x20   /* used/activated: switch thrown, door opened, charge planted... */
#define GOBJ_FLAG0_ACTIVE 0x40 /* inside the activation range (between MSG_ACTIVATE and MSG_DEACTIVATE) */
#define GOBJ_FLAG0_DEAD 0x80

/* GameObjectRuntime.flags1 */
#define GOBJ_FLAG1_DEFUSED 0x80 /* park bombs: disarmed by the CBDC */

/* GameObjectRuntime.flags20 */
#define GOBJ_FLAG20_NOTIFY_ACTIVATE 0x02   /* MSG_ACTIVATE to the object when it gets displayed */
#define GOBJ_FLAG20_NOTIFY_DEACTIVATE 0x04 /* MSG_DEACTIVATE when it stops being displayed */
#define GOBJ_FLAG20_ALIGN_TO_SURFACE 0x08  /* matrix follows the terrain face it stands on */
#define GOBJ_FLAG20_IGNORE_OBJECT_DAMAGE 0x10
#define GOBJ_FLAG20_KEEP_UPRIGHT 0x20
#define GOBJ_FLAG20_UPDATE_WHILE_SHOWN 0x40 /* MSG_UPDATE every frame while on screen */
#define GOBJ_FLAG20_BULLET_HOLES 0x80       /* shots leave bullet holes on it */

/* GameObjectRuntime.flags23 */
#define GOBJ_FLAG23_ALWAYS_ACTIVE 0x01     /* never deactivated by distance */
#define GOBJ_FLAG23_DISABLED 0x02          /* not drawn or updated (destroyed, waiting NPC) */
#define GOBJ_FLAG23_4 0x04
#define GOBJ_FLAG23_DISABLE_OFFSCREEN 0x08 /* becomes inactive once off screen */

/* GameObjectRuntime.kind: what sort of object it is (set by its init) */
#define GOBJ_KIND_GENERIC 0
#define GOBJ_KIND_PLAYER 1
#define GOBJ_KIND_NPC 2
#define GOBJ_KIND_TARGET 3
#define GOBJ_KIND_LIGHT 4
#define GOBJ_KIND_LASER 5
#define GOBJ_KIND_FALLING 6   /* cave: falling rocks */
#define GOBJ_KIND_TRAIN_CAR 7 /* subway */
#define GOBJ_KIND_CHOPPER 8
#define GOBJ_KIND_DOOR 9
#define GOBJ_KIND_GLASS 0xA
#define GOBJ_KIND_PICKUP 0xB
#define GOBJ_KIND_SPOTLIGHT 0xC /* baseext */
#define GOBJ_KIND_ELEVATOR 0xD
#define GOBJ_IS_CHARACTER(rt) ((rt)->kind == GOBJ_KIND_PLAYER || (rt)->kind == GOBJ_KIND_NPC)

/* GameObjectInfo.flags24. The game also reads it as a word (GOBJ_INFO_WORD). */
#define GOBJ_INFO_USED 0x20            /* special objects: their one-shot action has run */
#define GOBJ_INFO_ALERT_LEVEL 0x300    /* NPCs: starting awareness + 1 (>> 8) */
#define GOBJ_INFO_GRENADES 0x1000      /* NPC without a weapon byte: throws grenades */
#define GOBJ_INFO_GAS_GRENADES 0x2000  /* ... gas grenades */
#define GOBJ_INFO_WEAPON_KIND 0x3000
#define GOBJ_INFO_FLAK_JACKET 0x4000   /* wears a flak jacket (armor), cleared when it is shot away */
#define GOBJ_INFO_DISABLED 0x8000      /* NPCs: start disabled (GOBJ_FLAG23_DISABLED) */
#define GOBJ_INFO_WORD(info) (*(u32 *)&(info)->flags24)
#define GOBJ_INFO_WEAPON(info) (*(u8 *)&(info)->flags24) /* low byte: weapon id an NPC carries */
/* Weapon an NPC holds (no player special case): its weapon byte, else WEAPON_GRENADE (0x13) or
 * WEAPON_GAS_GRENADE (0x14) by its grenade kind; one expression, so the compiler folds
 * scaling/conversion into each arm. */
#define GOBJ_INFO_NPC_WEAPON(info)                                                                \
    (GOBJ_INFO_WEAPON(info) != 0 ? GOBJ_INFO_WEAPON(info)                                         \
     : (GOBJ_INFO_WORD(info) & GOBJ_INFO_WEAPON_KIND) != GOBJ_INFO_GRENADES                       \
         ? ((GOBJ_INFO_WORD(info) & GOBJ_INFO_WEAPON_KIND) == GOBJ_INFO_GAS_GRENADES ? 0x14 : 0) \
         : 0x13)

#define GOBJ_MODEL_FLAG_400000 0x400000 /* EGS_MASTER_HMD */

/* Who/what an object is targeting (GameObjectRuntime.target, target.c), 0xD8 bytes. */
typedef struct TargetInfo {
    /* 0x00 */ s16 targetId; /* gameObjectsInfo index, -1 for none */
    /* 0x02 */ s16 kind; /* TargetInitGobj resets it to 0; 1: NPC/chopper, 2: player */
    /* 0x04 */ u32 flags; /* TARGET_FLAG_* (target.h) */
    /* 0x08 */ void (*actions[10])(struct GameObjectRuntime *rt); /* scoring steps, NULL-terminated */
    /* 0x30 */ struct TargetProfile *profile;
    /* 0x34 */ s16 scores[15]; /* TARGET_SCORE_* (target.h) */
    /* 0x52 */ s16 unk52;
    /* 0x54 */ s16 unk54;
    /* 0x56 */ s16 unk56;
    /* 0x58 */ s16 hitChance; /* percent */
    /* 0x5A */ s16 hitId; /* gobj the aim ray hit, -1 for none (then aim at losPos) */
    /* 0x5C */ s16 losVictim; /* gobj the line of fire hits, -1 for none */
    /* 0x5E */ s16 shotGobj; /* window/gobj in the line of fire every shot also damages, -1 for none */
    /* 0x60 */ s16 dmgFX; /* surface damage fx of the last shot, 0: level default */
    /* 0x62 */ u8 unk62[2];
    /* 0x64 */ VECTOR targetPos;    /* aim point on the target */
    /* 0x74 */ VECTOR losPos;       /* where the line of fire ends */
    /* 0x84 */ VECTOR targetNormal;
    /* 0x94 */ VECTOR losNormal;
    /* 0xA4 */ s32 engageTick; /* when the NPC started attacking, 0 when not */
    /* 0xA8 */ s32 unkA8;
    /* 0xAC */ s32 unkAC; /* TargetInitGobj arg3; unkB0 is reset to it */
    /* 0xB0 */ s32 unkB0;
    /* 0xB4 */ s32 unkB4;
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
} TargetInfo; /* size 0xD8 */

/* Object id 666 is a fixed object with its own dispatch slot rather than a placed one. */
#define GOBJ_ID_666 0x29A
#define GOBJ_TYPE(id) \
    ((id) != GOBJ_ID_666 ? gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type : GOBJ_ID_666)

/* Object types seen so far */
#define GOBJ_TYPE_BOMB 0x2E
#define GOBJ_TYPE_COP 0x35

extern GameObjectInfo *gameObjectsInfo;
extern GameObjectModelInfo *gameObjectsModelInfo;
extern s32 gLevelGameObjCount;

#endif /* GAMEOBJ_H */
