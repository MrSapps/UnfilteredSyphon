#ifndef GAMEOBJ_H
#define GAMEOBJ_H

#include "common.h"
#include "egsanim.h"

typedef struct GameObjectHealth {
    /* 0x00 */ u8 unused00[2];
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
    /* 0x26 */ u16 flags26; /* cleared with flags24 at level init (init.c) */
    /* 0x28 */ s32 pathStart;
    /* 0x2C */ s32 path;
    /* 0x30 */ s32 refId; /* linked object id, -1 if none */
    /* 0x34 */ struct GameObjectRuntime *runtime;
    /* 0x38 */ GameObjectHealth health; /* GameObjectRuntime.healthInfo points here */
    /* 0x48 */ u8 unused48[4];
} GameObjectInfo; /* size 0x4C */

/* Objects placed in a terrain sector (objActivationList[sector]). In the level file infos
 * is an offset to gameObjectsInfo indices; LevelLoadWorld turns both into pointers. */
typedef struct ActivationList {
    /* 0x00 */ s32 count;
    /* 0x04 */ GameObjectInfo **infos;
} ActivationList;

extern ActivationList *objActivationList;

/* Per-level model/type table (gameObjectsModelInfo[], 0x14 bytes each). */
typedef struct GameObjectModelInfo {
    /* 0x00 */ s16 type; /* index into gDispatchFunctions */
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ char *name;  /* model name ("GABE.HMD") */
    /* 0x08 */ void *data;  /* the model, found by name (LevelFindModels) */
    /* 0x0C */ char *xname; /* x-ray (detail) model name */
    /* 0x10 */ void *xdata;
} GameObjectModelInfo; /* size 0x14 */

/* Live game object ("gobj"): GameObjectInfo.runtime, pooled by GameGetGobj (0x24 bytes). */
typedef struct GameObjectRuntime {
    /* 0x00 */ u8 flags0;
    /* 0x01 */ u8 flags1;
    /* 0x02 */ s16 id; /* gameObjectsInfo index, -1 when the pool entry is free */
    /* 0x04 */ s32 typeData; /* per type: last-use tick (doors), linked camera id, state, ... */
    /* 0x08 */ EGSAnim *anim;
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
#define GOBJ_FLAG0_OPEN 0x01   /* doors: open */
#define GOBJ_FLAG0_ON 0x02     /* switched on (lights, sensors) */
#define GOBJ_FLAG0_MOVING 0x08 /* running/moving (trains, missiles, falling objects); lit (sensor lights) */
#define GOBJ_FLAG0_LOCKED 0x10 /* can't be used yet */
#define GOBJ_FLAG0_USED 0x20   /* used/activated: switch thrown, door opened, charge planted... */
#define GOBJ_FLAG0_ACTIVE 0x40 /* inside the activation range (between MSG_ACTIVATE and MSG_DEACTIVATE) */
#define GOBJ_FLAG0_DEAD 0x80

/* GameObjectRuntime.flags1 */
#define GOBJ_FLAG1_DEFUSED 0x80 /* park bombs: disarmed by the CBDC */
#define GOBJ_FLAG1_DOOR_NO_HOLES 0x80 /* doors: take no bullet holes (barriers, fences, gates, grates) */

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

/* Who/what an object is targeting (GameObjectRuntime.target, target.c), 0xD8 bytes. */
typedef struct TargetInfo {
    /* 0x00 */ s16 targetId; /* gameObjectsInfo index, -1 for none */
    /* 0x02 */ s16 kind; /* TargetInitGobj resets it to 0; 1: NPC/chopper, 2: player */
    /* 0x04 */ u32 flags; /* TARGET_FLAG_* (target.h) */
    /* 0x08 */ void (*actions[10])(struct GameObjectRuntime *rt); /* scoring steps, NULL-terminated */
    /* 0x30 */ struct TargetProfile *profile;
    /* 0x34 */ s16 scores[15]; /* TARGET_SCORE_* (target.h) */
    /* 0x52 */ s16 unused52[3]; /* cleared by TargetInitGobj, never read */
    /* 0x58 */ s16 hitChance; /* percent */
    /* 0x5A */ s16 hitId; /* gobj the aim ray hit, -1 for none (then aim at losPos) */
    /* 0x5C */ s16 losVictim; /* gobj the line of fire hits, -1 for none */
    /* 0x5E */ s16 shotGobj; /* window/gobj in the line of fire every shot also damages, -1 for none */
    /* 0x60 */ s16 dmgFX; /* surface damage fx of the last shot, 0: level default */
    /* 0x62 */ u8 pad62[2];
    /* 0x64 */ VECTOR targetPos;    /* aim point on the target */
    /* 0x74 */ VECTOR losPos;       /* where the line of fire ends */
    /* 0x84 */ VECTOR targetNormal;
    /* 0x94 */ VECTOR losNormal;
    /* 0xA4 */ s32 engageTick; /* when the NPC started attacking, 0 when not */
    /* 0xA8 */ s32 unusedA8; /* -1 from TargetInitGobj, never read */
    /* 0xAC */ s32 baseLevel; /* TargetInitGobj level: player 1, NPCs/chopper 2, others 0 */
    /* 0xB0 */ s32 level; /* back to baseLevel whenever the target is dropped; never read */
    /* 0xB4 */ s32 unusedB4; /* player 4, NPCs 0; never read */
    /* 0xB8 */ s32 unusedB8; /* cleared with the threat; never read */
    /* 0xBC */ s16 shotTargetId; /* target of the last shots, -1 for none */
    /* 0xBE */ u8 padBE[2];
    /* 0xC0 */ u32 shotTick;
    /* 0xC4 */ u32 prevShotTick;
    /* 0xC8 */ s8 shotCount; /* consecutive shots at shotTargetId, max 100 */
    /* 0xC9 */ u8 padC9[3];
    /* 0xCC */ s32 startTick; /* when the current aim started */
    /* 0xD0 */ s32 lastTick;  /* last shot */
    /* 0xD4 */ s32 threat; /* 0..0x1000 */
} TargetInfo; /* size 0xD8 */

/* Object id 666 is a fixed object with its own dispatch slot rather than a placed one. */
#define GOBJ_ID_666 0x29A
/* &gameObjectsInfo[id] with the scaled index as the first addend: the original's `addu idx, base`
 * (C pointer arithmetic always expands base first). */
#define GOBJ_INFO(id) ((GameObjectInfo *)((id) * sizeof(GameObjectInfo) + (u32)gameObjectsInfo))
#define GOBJ_TYPE(id) \
    ((id) != GOBJ_ID_666 ? gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type : GOBJ_ID_666)

/*
 * GameObjectModelInfo.type: index into gDispatchFunctions (system.c), the same in every
 * level and overlay. Each entry: [dispatcher] the level models of that type (from the
 * levels' .BIN model tables; "-" = no model, invisible) and what the code does with it.
 * "Dark" objects are unlit: their use message only shows with the flashlight on.
 * 0x26, 0x2B and 0x32 have no dispatcher.
 */
enum GobjType {
    GOBJ_TYPE_PLAYER = 0x00,          /* [PLAYER] - */
    GOBJ_TYPE_NPC = 0x01,             /* [NPC] SNOWY, SOSO, TERRO, ROBO, MIB, ... (+ level characters) */
    GOBJ_TYPE_NPC_BOSS = 0x02,        /* [NPC] MARA (SUBWAY3): no taser, spared by blast damage */
    GOBJ_TYPE_CHOPPER = 0x03,         /* [CHOPPER] CHOPPER */
    GOBJ_TYPE_COMPUTER = 0x04,        /* [COMPUTER] COMDISH, UPLINK, KOMPUTR, SATSWCH, SWITCHC */
    GOBJ_TYPE_COMPUTER_LOCKED = 0x05, /* [COMPUTER] RADIO, SWITCHA: starts locked */
    GOBJ_TYPE_DOOR = 0x06,            /* [DOOR] SDLFT, ELEVDR, HATCHA, WOODOORL, ...: path or swinging door */
    GOBJ_TYPE_GATE_07 = 0x07,         /* [DOOR] -: like GOBJ_TYPE_GATE but takes bullet holes; unused */
    GOBJ_TYPE_CAMERA = 0x08,          /* [CAMERA] -: script camera, the eye moves along its path */
    GOBJ_TYPE_CAMERA_TARGET = 0x09,   /* [CAMERA] -: what a script camera watches (its refId) */
    GOBJ_TYPE_DOOR_LOCKED = 0x0A,     /* [DOOR] RDOR (church): starts locked ("electronically locked") */
    GOBJ_TYPE_ELEVATOR = 0x0B,        /* [ELEVATOR] ELEV, ELEVB, XELEV */
    GOBJ_TYPE_ELEVATOR_LOCKED = 0x0C, /* [ELEVATOR] ELEVA, ELEVATOR: starts locked */
    GOBJ_TYPE_ELEVATOR_EXIT = 0x0D,   /* [ELEVATOR] ELEVTR (inwhouse): waits, then ends the level */
    GOBJ_TYPE_LEVEL_EXIT = 0x0E,      /* [SPECIAL] -: triggered: end of level */
    GOBJ_TYPE_FALLING_ROCK = 0x0F,    /* [FALLING] ROCKM, ROCKS (cave) */
    GOBJ_TYPE_FIRE_10 = 0x10,         /* [FIRE] -: no fire of its own; unused */
    GOBJ_TYPE_SCENERY = 0x11,         /* [GEN] CRYPTA, GASPIPE, MGATEL, NODE, ...: terrain-lit, bullet holes */
    GOBJ_TYPE_LASER = 0x12,           /* [LASER] LASA..LASD, ZLSRON: laser beam / motion sensor */
    GOBJ_TYPE_LIGHT = 0x13,           /* [LIGHT] ARMYLT, BARLITE, LABLT, FLATLT, ...: shootable lamp */
    GOBJ_TYPE_LIGHT_ANIMATED = 0x14,  /* [LIGHT] HOTELGL, YLT (subway): animated sector light, not switched */
    GOBJ_TYPE_LIGHT_GLOW = 0x15,      /* [LIGHT] GLOWLT, PLIT, RGLOW, YGLOW, ...: glow on a wall/floor */
    GOBJ_TYPE_SPOTLIGHT = 0x16,       /* [SPOTLIGHT] SPOTLT (baseext): searchlight */
    GOBJ_TYPE_PLATFORM = 0x17,        /* [PLATFORM] CATWLK (inwhouse) */
    GOBJ_TYPE_POINTER = 0x18,         /* [SPECIAL] -: triggered: direction pointer target (LevelSetPointer) */
    GOBJ_TYPE_SCENERY_UNLIT = 0x19,   /* [GEN] -: fixed light, bullet holes; unused */
    GOBJ_TYPE_INTERACT_1A = 0x1A,     /* [INTERACT] -: plain invulnerable use object; unused */
    GOBJ_TYPE_SWITCH = 0x1B,          /* [SWITCH] EDOWN, SWITCH: reusable, shooting it presses it */
    GOBJ_TYPE_KEYPAD = 0x1C,          /* [SWITCH] ACTIV, SSWTCH, SWITCHB: starts locked, can't be shot */
    GOBJ_TYPE_POWER_SWITCH = 0x1D,    /* [SWITCH] LSWTCH, MISACT, PSWON, SWITCHA: one-shot,
                                       * shooting it presses it */
    GOBJ_TYPE_TRAIN = 0x1E,           /* [TRAIN] TRAIN, TRNLIT (subway) */
    GOBJ_TYPE_TRAIN_2 = 0x1F,         /* [TRAIN] TRAIN, TRNLIT (subway3) */
    GOBJ_TYPE_GLASS = 0x20,           /* [GLASS] BWIN, GLASS, DGLAS, OBCASE, SWIN, ...: window; touching it hurts */
    GOBJ_TYPE_EXPLODING_BARREL = 0x21, /* [TGT] OILBRL (baseext): blows up in place */
    GOBJ_TYPE_MARKER = 0x22,          /* [SPECIAL] -: invisible point: the view/teleport spot of a use
                                       * object or door; triggered: level callback (movie/meeting trigger) */
    GOBJ_TYPE_LIGHT_SPOT = 0x23,      /* [LIGHT] TSPOT (park): glow */
    GOBJ_TYPE_SWITCH_PROTECTED = 0x24, /* [SWITCH] COMGSW, GENSWCH, PSTUFF, SWITCH, VSWTCH: reusable,
                                        * can't be shot (valves, fence power) */
    GOBJ_TYPE_FIRE_MEDIUM = 0x25,     /* [FIRE] CFIREB */
    GOBJ_TYPE_FIRE_SMALL = 0x27,      /* [FIRE] CFIREC */
    GOBJ_TYPE_LIGHT_GINGER = 0x28,    /* [LIGHT] GINGER (chopper): glow, animated light */
    GOBJ_TYPE_ANIMATED = 0x29,        /* [ANIMATED] -: no behaviour; unused */
    GOBJ_TYPE_NPC_GENERATOR = 0x2A,   /* [NPCGen] - */
    GOBJ_TYPE_CAR = 0x2C,             /* [TGT] CP (subway): police car, burns and falls; its top is GOBJ_TYPE_CAR_TOP */
    GOBJ_TYPE_GLASS_SKYLIGHT = 0x2D,  /* [GLASS] SKY, LONGLT: breaks when touched at any height */
    GOBJ_TYPE_BOMB = 0x2E,            /* [BOMB] BOMB (park, subway) */
    GOBJ_TYPE_SPARKS = 0x2F,          /* [EFFECTS2] PIPE (subway): spark shower */
    GOBJ_TYPE_FIRE_LARGE = 0x30,      /* [FIRE] CFIREA */
    GOBJ_TYPE_LAMP_GLASS = 0x31,      /* [LIGHT] CGLAS (subway): glass pane that is not pushed out along its normal */
    GOBJ_TYPE_LAMP_33 = 0x33,         /* [LIGHT] BARLIT, GLMP, LAMPY, TNLITE, HALO, ... */
    GOBJ_TYPE_LAMP = 0x34,            /* [LIGHT] LIGHT (subway): bullet box, glass sparks when shot */
    GOBJ_TYPE_COP = 0x35,             /* [NPC] CHEMO (CBDC agent), MEI: friendly */
    GOBJ_TYPE_SMOKE = 0x36,           /* [EFFECTS] SMOKE */
    GOBJ_TYPE_GLASS_PANE = 0x37,      /* [GLASS] ALABW/BLABW/CLABW (lab windows), GL*, MGLAS, BDOOR, ODOOR:
                                       * also hit by the shots of the NPC guarding it */
    GOBJ_TYPE_CAR_TOP = 0x38,         /* [TGT] CPTOP (subway): police car top, shares the car's health */
    GOBJ_TYPE_SPARKS_39 = 0x39,       /* [EFFECTS2] -: unused */
    GOBJ_TYPE_LOCK = 0x3A,            /* [SWITCH] LOCK, MASTA: shoot it to toggle what it is linked to */
    GOBJ_TYPE_GATE = 0x3B,            /* [DOOR] GATE (museum): no bullet holes, opens with its own sound */
    GOBJ_TYPE_BOSS = 0x3C,            /* [BOSS] HANS (park2) */
    GOBJ_TYPE_FLYING_BARREL = 0x3D,   /* [TGT] BARR, BARRA, BARREL, OILBRL: blows up and is thrown up */
    GOBJ_TYPE_GRATE = 0x3E,           /* [DOOR] DGRID, VGRID (museum): vent grate, swings open */
    GOBJ_TYPE_FAN = 0x3F,             /* [ROTATING] FANTRN (museum) */
    GOBJ_TYPE_ELEVATOR_CALLED = 0x40, /* [ELEVATOR] VADER (museum): starts at its top, called by
                                       * GOBJ_TYPE_ELEVATOR_SWITCH */
    GOBJ_TYPE_ELEVATOR_SWITCH = 0x41, /* [SWITCH] EUP (museum) */
    GOBJ_TYPE_BOSS_PACK = 0x42,       /* [TGT] HANPAK (park2): destroying it sets its ref's health to 1 */
    GOBJ_TYPE_LIFTER = 0x43,          /* [TGTMUSEUM] LIFTER (museum) */
    GOBJ_TYPE_CABLE = 0x44,           /* [TGT] CABLKA, CABLKB, CABMW (museum): plane cables, releases its ref */
    GOBJ_TYPE_ELECTRONIC = 0x45,      /* [TGT] TVA..TVF, TRMNL (museum2): shorts out when destroyed */
    GOBJ_TYPE_LIGHT_SUBLIT = 0x46,    /* [LIGHT] SUBLIT (subway) */
    GOBJ_TYPE_LIGHT_MET = 0x47,       /* [LIGHT] MET, RNLT (subway) */
    GOBJ_TYPE_LIGHT_SIGN = 0x48,      /* [LIGHT] SIGN (subway) */
    GOBJ_TYPE_BARRIER = 0x49,         /* [DOOR] BARRIER, BUNGL, COMGATE, GATE, MCAGE, SKATE, ...: path door,
                                       * no bullet holes */
    GOBJ_TYPE_TARGET_4A = 0x4A,       /* [TGT] -: unused */
    GOBJ_TYPE_TARGET_4B = 0x4B,       /* [TGT] -: unused */
    GOBJ_TYPE_PHAGAN = 0x4C,          /* [NPC] PHAGEN, PHAGENSM: Phagan, not a target, no "cop damaged" penalty */
    GOBJ_TYPE_GLASS_SHATTER = 0x4D,   /* [GLASS] BEAKA..C, BEERA..G: bottles, shatter their neighbours */
    GOBJ_TYPE_SCENERY_UPRIGHT = 0x4E, /* [GEN] -: terrain-lit, kept upright; unused */
    GOBJ_TYPE_CRATE_DARK = 0x4F,      /* [PICKUP] WEPCRATE, WEPCRABE (subway): dark weapon crate */
    GOBJ_TYPE_CRATE = 0x50,           /* [PICKUP] WEPCRATE, GLCKRA, LCKRA, LCKRC: weapon crate/locker */
    GOBJ_TYPE_GLASS_NO_COLLISION = 0x51, /* [GLASS] CBGLAS, DRGLAS, MIRROR, OWIN, PLACE, ...: no collision box */
    GOBJ_TYPE_GLASS_NO_COLLISION_52 = 0x52, /* [GLASS] -: same; unused */
    GOBJ_TYPE_VAPOR = 0x53,           /* [EFFECTS] VAPOR */
    GOBJ_TYPE_GATE_SWITCHED = 0x54,   /* [DOOR] GATEM (subway): locked, no bullet holes; its switch removes it */
    GOBJ_TYPE_GLASS_FALLING = 0x55,   /* [GLASS] MPOTA, OBURN, OBJAR, ... (museum exhibits): shards fall */
    GOBJ_TYPE_GLASS_CEILING = 0x56,   /* [GLASS] DOME (museum2): textured ceiling pane, invulnerable */
    GOBJ_TYPE_C4_CACHE = 0x57,        /* [INTERACT] TNTCRATE (subway2): dark explosives cache */
    GOBJ_TYPE_C4_SPOT = 0x58,         /* [INTERACT] DEVICE, BOMBSUB: hidden, use WEAPON_C4 on it */
    GOBJ_TYPE_VIRUS_CACHE = 0x59,     /* [INTERACT] BOMB (whouse): hidden crate of viral carriers to tag */
    GOBJ_TYPE_FIRE_TINY = 0x5A,       /* [FIRE] FIRE (museum, whouse) */
    GOBJ_TYPE_SPARKS_5B = 0x5B,       /* [EFFECTS2] -: unused */
    GOBJ_TYPE_SUBJECT = 0x5C,         /* [NPC] VIRO (church), RICHARD (whouse): test subject, not a target;
                                       * use WEAPON_SYRINGE on it */
    GOBJ_TYPE_SCRIPT_XA = 0x5D,       /* [SPECIAL] -: triggered: plays the XA track in pathStart (quip) */
    GOBJ_TYPE_LIGHT_FRAGILE = 0x5E,   /* [LIGHT] GLASRN (church2): solid, breaks when touched */
    GOBJ_TYPE_TRIGGER = 0x5F,         /* [SPECIAL] -: triggered: level callback (movie, objective,
                                       * launch, ambient zone); also a spotlight target (chopper) */
    GOBJ_TYPE_FENCE = 0x60,           /* [DOOR] GATEA..GATEZ (whouse): electric fence, locked */
    GOBJ_TYPE_DOOR_SWITCHED = 0x61,   /* [DOOR] TBAYDR (baseext): locked; its switch removes it */
    GOBJ_TYPE_TARGET_62 = 0x62,       /* [TGT] -: blocks the camera like the car; unused */
    GOBJ_TYPE_KEYCARD = 0x63,         /* [AUTOPICKUP] KEYCARD */
    GOBJ_TYPE_MISSILE_TO_SCAN = 0x64, /* [INTERACT] MSHELL, SRM, WESSL (bunker): missile to catalog */
    GOBJ_TYPE_SCIENTIST = 0x65,       /* [NPC] SCIFO */
    GOBJ_TYPE_FLYING_BARREL_66 = 0x66, /* [TGT] -: like GOBJ_TYPE_FLYING_BARREL; unused */
    GOBJ_TYPE_EXPLOSIVE_TANK = 0x67,  /* [TGT] DABOMB, GHOST: hidden, blows up (fuel tank) */
    GOBJ_TYPE_AMBIENT_SND_ON = 0x68,  /* [SPECIAL] -: triggered: starts its ambient sound (pairs with 0x69) */
    GOBJ_TYPE_AMBIENT_SND_OFF = 0x69, /* [SPECIAL] -: triggered: stops it */
    GOBJ_TYPE_ACTIVATOR = 0x6A,       /* [SWITCH] ACTIV (catacomb): one-shot, only NPCs can use it */
    GOBJ_TYPE_LIGHT_BLINKING = 0x6B,  /* [LIGHT] RGLO, RTGLO: blinking glow (motion sensor lamp) */
    GOBJ_TYPE_MISSILE = 0x6C,         /* [INTERACT] ROCKET (silo): the R-9 missile */
    GOBJ_TYPE_LAMP_FALLING = 0x6D,    /* [LIGHT] CAN (church): hanging lamp, falls along its path when
                                       * shot and explodes on landing */
    GOBJ_TYPE_ALERT_LIGHT = 0x6E,     /* [ALERTLIGHT] ALERT */
    GOBJ_TYPE_BEACON = 0x6F,          /* [LIGHT] GLYTE, GRGL, PLITE, RGLO: blinking glow, invulnerable */
    GOBJ_TYPE_GLASS_GAS = 0x70,       /* [GLASS] BEAKB, BEAKD (church): beaker, gas cloud when broken */
    GOBJ_TYPE_DOOR_BREAKABLE = 0x71,  /* [DOOR] DOORL, DOORR, HATCH (whouse): destroyed by damage */
    GOBJ_TYPE_BALLOON = 0x72,         /* [TGTMUSEUM2] BLOONB..BLOONY (museum2) */
    GOBJ_TYPE_AMBIENT = 0x73,         /* [SPECIAL] -: triggered: ambient setting (subway fog) */
    GOBJ_TYPE_SCRIM = 0x74,           /* [SPECIAL] -: triggered: scrim on/off (church) */
    GOBJ_TYPE_SCRIM_SCROLL = 0x75,    /* [EFFECTS] -: scrim scroll rate in pathStart while shown; unused */
    GOBJ_TYPE_RUBBLE = 0x76,          /* [DOOR] GATEM (subway2): destroyed by damage, no bullet holes */
    GOBJ_TYPE_USE_CAMERA = 0x77,      /* [CAMERA] -: fixed camera for using its linked object */
    GOBJ_TYPE_ELEVATOR_DARK = 0x78,   /* [ELEVATOR] -: dark; unused */
    GOBJ_TYPE_SWITCH_DARK = 0x79,     /* [SWITCH] -: dark GOBJ_TYPE_SWITCH, can't be shot; unused */
    GOBJ_TYPE_KEYPAD_DARK = 0x7A,     /* [SWITCH] -: dark GOBJ_TYPE_KEYPAD; unused */
    GOBJ_TYPE_SWITCH_PROTECTED_DARK = 0x7B, /* [SWITCH] GASPIPE, SWITCHB (subway): dark GOBJ_TYPE_SWITCH_PROTECTED */
    GOBJ_TYPE_POWER_SWITCH_DARK = 0x7C /* [SWITCH] SWITCHG (subway): dark power switch, but reusable and can't be shot */
};

extern GameObjectModelInfo *gameObjectsModelInfo;
extern s32 gLevelGameObjCount;
extern GameObjectInfo *gameObjectsInfo;
#endif /* GAMEOBJ_H */
