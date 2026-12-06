/* Freedom Memorial (Washington DC): Girdeux, the flamethrower boss ("Hans" in the code), in park2.ovl. */
#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "level.h"
#include "system.h"
#include "egsframe.h"
#include "playcas.h"
#include "scratch.h"

/* Object types */
#define TYPE_HANS 0x3C /* the boss: killing him ends the level */
#define TYPE_42 0x42   /* breakable part (damage sets its ref's health to 1); the first one is drawn near only */

/* Objectives and mission parameters */
#define OBJ_KILL_GIRDEUX 0
#define PARAM_NO_GRENADES 0
#define OBJ_BIT(n) (1 << (n))
#define FAILED_PARAM 0

/* XA speech */
#define XA_PLAYER_KILLED 0x69
#define XA_BOMB_DESTROYED 0x82

/* Message ids (BOSSObjDispatch) */
#define MSG_INIT 2
#define MSG_OFFSCREEN 5
#define MSG_ONSCREEN 6
#define MSG_UPDATE 10
#define MSG_DAMAGED 13
#define MSG_DAMAGED_QUIET 32 /* as MSG_DAMAGED, without the pain speech */
#define MSG_SAVE_STATE 41
#define MSG_LOAD_STATE 42
#define MSG_SET_ON_FIRE 13 /* to the player, from object 666 */

#define WEAPON_GRENADE_LAUNCHER 0x10
#define WEAPON_GRENADE 0x13
#define SONG_FLAMETHROWER 0x12
#define SONG_FLAMETHROWER_END 0x13
#define DMGFX_DEFAULT 11
#define MODEL_FLAG_NEAR_DRAW 0x10000 /* drawn only within 2000 (4500 when attached), not to the fog distance */
#define GOBJ_FLAG23_INACTIVE 2
#define GOBJ_FLAG20_UPDATE_WHILE_SHOWN 0x40 /* GameObjectRuntime.unk20[0]: MSG_UPDATE every frame on screen */
#define NPC_FLAG_FLAME_READY 0x100    /* NPC flags: may start a flame burst */
#define NPC_FLAG_200000 0x200000
#define TARGET_FLAG_IN_SIGHT 2        /* TargetInfo.flags */
#define HANS_HEALTH 0x7FFF
#define CAS_NUM_ANIM_SETS 99
#define CAS_ACTION_HANS_STAND 5

/* Hans' bones (GameObjectAnim.frames) */
#define HANS_BONE_GUN 8   /* its matrix aims the flamethrower */
#define HANS_BONE_HAND 13 /* the weapon is attached here */

/* gHansAnimFiles / mHansAnimInfo */
enum {
    HANS_ANIM_DEATH,
    HANS_ANIM_IDLE,
    HANS_ANIM_IDLE2,
    HANS_ANIM_HIT,
    HANS_ANIM_HIT2,
    HANS_ANIM_TALK,
    HANS_ANIM_WALK,
    HANS_ANIM_COUNT
};

/* The flamethrower: a jet of FLAME_JET_COUNT segments (quads) fired one per tick. */
#define FLAME_JET_COUNT 48
#define FLAME_POOL_COUNT (FLAME_JET_COUNT / 8) /* a fire pool + light per 8 segments */
#define FLAME_JET_LIGHT_COUNT (FLAME_JET_COUNT / 16)
#define FLAME_TOUCH_DIST 0x30
#define OFFSCREEN_XY 0x04000400

/* The texture group the jet uses (gMultiTextures[]: the explosion frames) */
#define TEX_GROUP_EXPLOSION 2

/* Mission briefing shown while the level loads (init.ovl reads it through gBriefings). */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **text;
} Briefing;

/* SysSoundPlayRandXA table: plays a random track not yet used. */
typedef struct XARandTable {
    /* 0x00 */ u32 used; /* bit per track */
    /* 0x04 */ s16 tracks[32]; /* -1 terminated */
} XARandTable;

/* CAS tables (cas.c's layouts) */
typedef struct CASSequence {
    /* 0x00 */ s16 action; /* <= 0 terminates */
    /* 0x02 */ s16 sub;    /* 0: any */
    /* 0x04 */ u8 needFlags2;
    /* 0x05 */ u8 blockFlags2;
    /* 0x06 */ u8 actions[3]; /* applied when the sequence starts, 0xFF: none */
    /* 0x09 */ s8 unk09[3];
    /* 0x0C */ u8 prio; /* lower wins */
    /* 0x0D */ u8 unk0D; /* new CASState.active when nonzero */
    /* 0x0E */ u8 unk0E; /* new CASState.mode */
    /* 0x0F */ u8 nextAction; /* requested when the sequence ends */
    /* 0x10 */ void (*onStart)(s16 id, s32 arg);
    /* 0x14 */ u8 startMsg;
    /* 0x15 */ u8 unk15[3];
} CASSequence; /* size 0x18 */

typedef struct CASAnimSet {
    /* 0x00 */ u32 unk00;
    /* 0x04 */ u8 unk04; /* the set's action id */
    /* 0x05 */ u8 unk05[3];
    /* 0x08 */ u32 unk08;
    /* 0x0C */ u32 unk0C;
    /* 0x10 */ u32 setFlags; /* applied when no sequence action is */
    /* 0x14 */ u32 clearFlags;
    /* 0x18 */ CASSequence *sequences;
    /* 0x1C */ void (*onDone)(); /* called if the action asks for it */
    /* 0x20 */ s32 doneMsg;      /* message posted if the action asks for it */
    /* 0x24 */ u32 *modelData;   /* copied over the gobj's model header */
    /* 0x28 */ u8 unk28[2];
    /* 0x2A */ s16 numSequences; /* counted by CASInit */
} CASAnimSet; /* size 0x2C */

typedef struct CASAction {
    /* 0x00 */ u8 hasEvents;
    /* 0x01 */ u8 unk01[3];
    /* 0x04 */ u32 setFlags;
    /* 0x08 */ u32 clearFlags;
    /* 0x0C */ u32 setFlags2;
    /* 0x10 */ u32 clearFlags2;
    /* 0x14 */ u32 done[2];
    /* 0x1C */ void *events;
} CASAction; /* size 0x20 */

/* GameObjectRuntime.cas (gobj.h's CASState) */
struct CASState {
    /* 0x00 */ u32 flags;
    /* 0x04 */ u32 flags2;
    /* 0x08 */ u8 active;
    /* 0x09 */ u8 mode;
};

/* GameObjectRuntime.move: the fields used here of movement.c's MovementInfo */
typedef struct MovementInfo {
    /* 0x000 */ VECTOR pos;
    /* 0x010 */ u8 unk010[0x11C];
    /* 0x12C */ s32 unk12C; /* height of the ground below */
} MovementInfo;
#define MOVE(gobj) ((MovementInfo *)(gobj)->move)

/* NPCInfo fields past the shared definition (npc.c's NPC) */
typedef struct HansNPC {
    /* 0x00 */ VECTOR dir;
    /* 0x10 */ VECTOR lastSeenPos; /* where the player was last seen */
    /* 0x20 */ u32 flags;
    /* 0x24 */ u8 unk24[0xA];
    /* 0x2E */ s16 unk2E; /* ground height of the start point */
    /* 0x30 */ u8 unk30[0x11];
    /* 0x41 */ u8 flameTicks; /* ticks left of the current flame burst */
    /* 0x42 */ u8 unk42[0x12];
} HansNPC; /* size 0x54 */
#define HANS_NPC(rt) ((HansNPC *)(rt)->npc)

/* TargetInfo fields past the shared definition */
typedef struct TargetAim {
    /* 0x00 */ u8 unk00[0x64];
    /* 0x64 */ s32 aim[3];    /* where to aim when the target is not in sight */
    /* 0x70 */ u8 unk70[0x14];
    /* 0x84 */ s32 normal[3]; /* surface normal at the aim point */
} TargetAim;
#define TARGET_AIM(t) ((TargetAim *)(t))

/* EGS point light source */
typedef struct PointSource {
    /* 0x00 */ s32 on;
    /* 0x04 */ EGSFrame *frame;
    /* 0x08 */ u8 unk08[0x24];
} PointSource; /* size 0x2C */

/* A jet segment's motion */
typedef struct FlameJetPos {
    /* 0x00 */ EGSFrame *frame;
    /* 0x04 */ s16 vel[3];
} FlameJetPos; /* size 0xC */

/* EGS display polygon: the display's header, then a POLY_FT4 without its tag */
typedef struct FlamePoly {
    /* 0x00 */ s32 tag; /* 0: not in the display */
    /* 0x04 */ u32 otz;
    /* 0x08 */ u8 unk08[4];
    /* 0x0C */ union {
        s32 word;
        struct {
            u8 r, g, b, code;
        } c;
    } rgbc;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ u8 u0, v0;
    /* 0x16 */ u16 clut;
    /* 0x18 */ s32 xy1;
    /* 0x1C */ u8 u1, v1;
    /* 0x1E */ u16 tpage;
    /* 0x20 */ s32 xy2;
    /* 0x24 */ u8 u2, v2;
    /* 0x26 */ u16 pad2;
    /* 0x28 */ s32 xy3;
    /* 0x2C */ u8 u3, v3;
    /* 0x2E */ u16 pad3;
} FlamePoly; /* size 0x30 */

/* sprite.c's texture groups */
typedef struct EGSTexture {
    u8 unk00[0x2C];
} EGSTexture;

typedef struct SpriteGroup {
    /* 0x00 */ s32 count;
    /* 0x04 */ char **names;
    /* 0x08 */ EGSTexture *textures;
} SpriteGroup;

extern SpriteGroup gMultiTextures[];
extern u8 gPlayerOnFireFlag;
extern s32 gPlayerNumConsecutiveHits;

void SysSoundPlayRandXA(XARandTable *table);
s32 LevelDoEOL(s32 arg0);
s32 EGSHogOpen(char *path, s32 arg1, s32 *hog);
void EGSHogGetBlockByName(s32 hog, char *name, s32 *dst);
void CASInit(s16 id, CASAnimSet *sets, CASAction *actions, s32 maxRequests);
void CASReset(s16 id);
void InitAnimStruct(CASAction *actions, s32 count); /* init.ovl */
void LevelCreateGOBJ(s16 id, s32 *hmdBlocks);      /* init.ovl */
void CameraGetDisplay(void **camera, s32 *display);
void EGSDisplaySetupTransformWorldToScreen(s32 display);
void EGSDisplayTransformWorldToScreen(VECTOR *in, VECTOR *out);
void EGSGeometry_VectorReflectAboutUnitNormal(VECTOR *v, VECTOR *normal, VECTOR *out);
void EGSGeometry_GetFuzzyXZDistancePoint2Point(void *a, VECTOR *b, s32 *dist);
void EGSDisplayPointSourceParams(PointSource *ps, s32 radius, s32 color);
void EGSDisplayAddPoly(s32 display, void *poly);
void WeaponGetTip(GameObjectRuntime *obj, VECTOR *tip);
void AnimateGobjRequestAim(GameObjectRuntime *obj, VECTOR *at, s32 arg2, s32 arg3);
void EGSDisplayBuildPoly4FT(void *poly, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, EGSTexture *tex, s32 arg7);
void EGSDisplayDeletePoly(s32 display, void *poly);
void EGSFrameCreate(EGSFrame **frame);
void EGSFrameSetPosition(EGSFrame *frame, s32 arg1, VECTOR *pos);
void EGSDisplayPointSourceInit(PointSource *ps);
void EGSDisplayPointSourceFrame(PointSource *ps, EGSFrame *frame);
void EGSDisplayPointSourceOn();
void EGSDisplayPointSourceOff(PointSource *ps);
void ParticleFireFade(s16 handle);
void ParticleFireShow(s16 handle, VECTOR *pos, s32 arg2, s32 arg3);
void NPCDoAction(GameObjectRuntime *rt);
void NPCDoDamage(GameObjectRuntime *rt);
void NPCActivate(u16 id);
void NPCDeactivate(s32 id);
void NPCGobjInit(GameObjectRuntime *rt);
void EGSDisplayHMDCache(GameObjectAnim *anim, s32 arg1);
void LevelGetGameObjectMatrix(s16 id, MATRIX *mat);
void DamageDeathCAS(), DamageGobjCAS(), MovementGobjMoveCAS();

static void Park2DamagedCallback(s16 id, s16 by);
static s32 HansUpdateFlameBurst(void);
static void FlamethrowerInit(void);
static void FlamethrowerUpdate(void);
static s32 FlamethrowerFire(VECTOR *target);
static void FlamethrowerJetLanded(s32 seg, VECTOR *pos, s32 display);
static void Park2DestroyedCallback(s16 id, s16 by, s32 arg2, s32 arg3);
static void Park2WeaponFiredCallback(s32 by, s16 weapon, s32 arg2, s32 arg3);
static void HansAnimInit(void);

/* First .rdata word of every level overlay; being 0 it doubles as "". */

static char *mPark2BriefingText[2] = {
    "INCOMING FROM BENTON:\n\nLogan, it should be pretty simple now - take out Girdeux.  But check "
    "your fire.  If any explosives go off in that room, that viral bomb will blow and take out half "
    "the eastern seaboard.  Also, Girdeux is likely to be wearing full body armor.  You'll have to "
    "find a weakpoint in his defense.\n",
    "Don't let your history with Girdeux cloud your judgement, Logan.  If you fail, thousands will "
    "die tonight.  I don't want to see a repeat of Costa Rica.",
};
Briefing park2Briefings = {
    {"Washington DC", "Freedom Memorial", "08:24 01:15\n"}, 2, mPark2BriefingText,
};
static char *mObjectiveTexts[1] = {"Kill Girdeux"};
static char *mParamTexts[1] = {"Do not use grenades or Girdeux's bomb may be damaged"};
static LevelObjectives mPark2Objectives = {1, mObjectiveTexts, 1, mParamTexts};
static const s32 mUnusedConst = 2; /* unreferenced */
static XARandTable mHansSearchXA = {0, {0xEE, 0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xFD, 0xFF, 0xFA, 0x101, -1}};
static XARandTable mHansHitPlayerXA = {0, {0xEB, 0xEC, 0xF6, 0xFC, 0xF4, 0xFB, 0xF5, 0xED, -1}};
static XARandTable mHansHurtXA = {0, {0xE8, 0xE9, 0xEA, -1}};
static XARandTable mHansDeathXA = {0, {0xE6, 0xE7, -1}};
static XARandTable mHansTauntXA = {0, {0xF7, 0xF8, 0xF9, 0xFE, 0x100, -1}};
/* BOSS.HOG blocks, 0 terminated */
char *gHansAnimFiles[HANS_ANIM_COUNT + 1] = {
    "B1DEATH.HAN", "B1IDLE.HAN", "B1IDLE2.HAN", "B1STHIT.HAN", "B1STHIT2.HAN", "B1STTAL.HAN", "WK0.HAN", NULL,
};
/* Hans' action sequences and action table */
CASSequence seq_hans_stand[2] = {
    {3, 0, 0x2, 0x0, {0xFF, 0xFF, 0x1}, {0, 0, 0}, 0xFF, 0, 0, 0x0, NULL, 0},
    {-1, 0, 0x0, 0x0, {0xFF, 0xFF, 0xFF}, {0, 0, 0}, 0xFF, 0, 0, 0x0, NULL, 0},
};
CASSequence seq_hans_walk[2] = {
    {3, 0, 0x2, 0x0, {0xFF, 0xFF, 0x6}, {0, 0, 0}, 0xFF, 0, 0, 0x0, NULL, 0},
    {-1, 0, 0x0, 0x0, {0xFF, 0xFF, 0xFF}, {0, 0, 0}, 0xFF, 0, 0, 0x0, NULL, 0},
};
CASSequence seq_hans_death[2] = {
    {3, 0, 0x0, 0x0, {0xFF, 0xFF, 0x0}, {0, 0, 0}, 0xFF, 6, 49, 0x0, NULL, 0},
    {-1, 0, 0x0, 0x0, {0xFF, 0xFF, 0xFF}, {0, 0, 0}, 0xFF, 0, 0, 0x0, NULL, 0},
};
CASSequence seq_hans_hit[2] = {
    {3, 0, 0x0, 0x0, {0xFF, 0xFF, 0x3}, {0, 0, 0}, 0xFF, 0, 0, 0x0, NULL, 0},
    {-1, 0, 0x0, 0x0, {0xFF, 0xFF, 0xFF}, {0, 0, 0}, 0xFF, 0, 0, 0x0, NULL, 0},
};
CASSequence seq_hans_fall[4] = {
    {3, 1, 0x0, 0x0, {0xFF, 0xFF, 0x96}, {0, 0, 0}, 0xFF, 10, 35, 0x0, NULL, 0},
    {3, 2, 0x0, 0x0, {0xFF, 0xFF, 0x96}, {0, 0, 0}, 0xFF, 10, 35, 0x0, NULL, 0},
    {3, 3, 0x0, 0x0, {0xFF, 0xFF, 0x64}, {0, 0, 0}, 0xFF, 10, 35, 0x0, NULL, 0},
    {-1, 0, 0x0, 0x0, {0xFF, 0xFF, 0xFF}, {0, 0, 0}, 0xFF, 0, 0, 0x0, NULL, 0},
};
CASSequence seq_hans_land[5] = {
    {35, 1, 0x0, 0x0, {0xFF, 0xFF, 0x97}, {0, 0, 0}, 0xFF, 12, 43, 0x21, NULL, 0},
    {35, 2, 0x0, 0x0, {0xFF, 0xFF, 0x97}, {0, 0, 0}, 0xFF, 12, 43, 0x21, NULL, 0},
    {35, 3, 0x0, 0x0, {0xFF, 0xFF, 0x65}, {0, 0, 0}, 0xFF, 12, 43, 0x21, NULL, 0},
    {43, 0, 0x0, 0x0, {0xFF, 0xFF, 0xFF}, {0, 0, 0}, 0xFF, 1, 3, 0x0, NULL, 0},
    {-1, 0, 0x0, 0x0, {0xFF, 0xFF, 0xFF}, {0, 0, 0}, 0xFF, 0, 0, 0x0, NULL, 0},
};
CASAnimSet mHansActionInfo[CAS_NUM_ANIM_SETS] = {
    {0, 0, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {2, 1, {0}, 0, 0, 0x100, 0, NULL, NULL, 0, gBoxStand},
    {0, 2, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 3, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0x316, 4, {0}, 0, 0xC0280, 0, 0, NULL, MovementGobjMoveCAS, 0, NULL},
    {6, 5, {0}, 0, 0x83400, 2, 0xC, seq_hans_stand, NULL, 0, NULL},
    {6, 6, {0}, 0, 0x83400, 4, 0xA, seq_hans_walk, NULL, 0, NULL},
    {6, 7, {0}, 0, 0x1400, 8, 6, seq_hans_walk, NULL, 0, NULL},
    {0, 8, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 9, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0xA, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0xB, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0xC, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0xD, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0xE, {0}, 0, 0x40000, 0, 0, seq_hans_hit, DamageGobjCAS, 0xD, NULL},
    {0, 0xF, {0}, 0, 0, 0x40000, 0, seq_hans_death, DamageDeathCAS, 0x20, NULL},
    {0, 0x10, {0}, 0, 0, 0x40000, 0, seq_hans_death, DamageDeathCAS, 0x20, NULL},
    {0, 0x11, {0}, 0, 0, 0x40000, 0, seq_hans_death, DamageDeathCAS, 0x20, NULL},
    {0, 0x12, {0}, 0, 0, 0x40000, 0, seq_hans_death, DamageDeathCAS, 0x20, NULL},
    {0, 0x13, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x14, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {6, 0x15, {0}, 0, 0x1002400, 0, 0x80000, NULL, NULL, 7, NULL},
    {6, 0x16, {0}, 0, 0x1002400, 0, 0x80000, NULL, NULL, 8, NULL},
    {0, 0x17, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x19, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x1B, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x1C, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x1D, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x1E, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x1F, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x20, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x21, {0}, 0, 0x40000, 0, 0x18000, seq_hans_land, NULL, 0, NULL},
    {0, 0x22, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x23, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x24, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x25, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x26, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x27, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x28, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x29, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x2A, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x2B, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x2C, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x2D, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x2E, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x2F, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x30, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x31, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0x2012, 0x33, {0}, 0, 0x1008000, 0x8000, 0x800000, seq_hans_fall, NULL, 0, NULL},
    {0, 0x34, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x35, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x36, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x37, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x38, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x39, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x3A, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x3B, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x3C, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x3D, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x3E, {0}, 0, 0x40000, 0, 0x18000, seq_hans_land, NULL, 0, NULL},
    {0, 0x3F, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x40, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x41, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x42, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x43, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x44, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x45, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x46, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x47, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x48, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x49, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x4A, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x4B, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x4C, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x4D, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x4E, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x4F, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x50, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x51, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x52, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
    {0, 0x53, {0}, 0, 0, 0, 0, NULL, NULL, 0, gBoxStand},
};

static s32 mWeaponAttached = 0; /* the flamethrower object was attached to Hans' hand */
static s32 mNextJet = 0;        /* next jet segment to fire */

static s32 mSearchTicks;         /* ticks Hans has targeted the player without seeing him */
static s32 mUnusedTicks;         /* set to 180 at init, never read */
static s32 mLastConsecutiveHits; /* last seen gPlayerNumConsecutiveHits */
static u8 mBombDestroyed;
static GameObjectRuntime *mHans;
static PointSource mFlamePoolLights[FLAME_POOL_COUNT];
static PointSource mJetLights[FLAME_JET_LIGHT_COUNT];
static PointSource mMuzzleLight;
static s32 mBossHog;               /* BOSS.HOG handle */
static s32 mBossHogBlocks[8];      /* gHansAnimFiles, loaded */

/* commons: psylink lays them out after the .bss */
EGSFrame *mFlamePools[FLAME_POOL_COUNT];
VECTOR mFlamethrowerEnd[FLAME_JET_COUNT]; /* where each jet segment is aimed */
FlamePoly mFlamethrowerJet[FLAME_JET_COUNT];
s32 mFlameHandle[FLAME_POOL_COUNT];       /* fire particle handles */
VECTOR mFlamethrowerEndNormal[FLAME_JET_COUNT]; /* surface normal hit by each segment */
CASAction mHansAnimInfo[HANS_ANIM_COUNT];
FlameJetPos mFlamethrowerJetPos[FLAME_JET_COUNT];

static void Park2DamagedCallback(s16 id, s16 by) {
    if (by == gPlayerOffset) {
        ObjectBombDamagedCallback(id, by);
    }
}

/* arg3 is not passed by the caller: ObjectBombDeath gets $a3 unchanged. */
static void Park2DestroyedCallback(s16 id, s16 by, s32 arg2, s32 arg3) {
    int type;

    if (id == gPlayerOffset) {
        if (!gMissionFailed) {
            SysPlayXA(XA_PLAYER_KILLED, 0, 1);
        }
    } else if (id != GOBJ_ID_666) {
        type = gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type;
        if (type == GOBJ_TYPE_BOMB) {
            if (!gMissionFailed) {
                mBombDestroyed = 1;
                ObjectBombDeath(PARAM_NO_GRENADES, XA_BOMB_DESTROYED, FAILED_PARAM, arg3);
            }
        } else if (type == TYPE_HANS) {
            if (!gMissionFailed && SysSoundIsXAPlaying()) {
                SysStopXA();
            }
            SysSoundPlayRandXA(&mHansDeathXA);
            if (!gMissionFailed) {
                if (gObjectives != NULL) {
                    if (!(gObjectives->unk18 & OBJ_BIT(OBJ_KILL_GIRDEUX))) {
                        LevelObjectiveAdd(OBJ_KILL_GIRDEUX, -1);
                    }
                    gObjectives->completed |= OBJ_BIT(OBJ_KILL_GIRDEUX);
                }
                LevelDoEOL(0);
            }
        }
    }
}

/* Any grenade fired blows the bomb. */
static void Park2WeaponFiredCallback(s32 by, s16 weapon, s32 arg2, s32 arg3) {
    if (!gMissionFailed && (weapon == WEAPON_GRENADE || weapon == WEAPON_GRENADE_LAUNCHER)) {
        ObjectBombDeath(PARAM_NO_GRENADES, XA_BOMB_DESTROYED, FAILED_PARAM, arg3);
    }
}

void iPark2Init(void) {
    GameObjectModel *model;
    s32 count;
    s32 i;
    s32 j;

    mBombDestroyed = 0;
    SaveObjectivesNTimersReinit(&mPark2Objectives, 0);
    LevelObjectiveAdd(OBJ_KILL_GIRDEUX, -1);
    if (gObjectives != NULL) {
        count = gObjectives->count;
        for (i = 0; i < count; i++) {
            if (gObjectives != NULL) {
                gObjectives->unk24 |= 1 << i;
            }
        }
    }
    DamageSetDamagedCallback(Park2DamagedCallback);
    DamageSetDestroyedCallback((void (*)(s16, s16))Park2DestroyedCallback);
    WeaponSetWeaponFiredCallback(Park2WeaponFiredCallback);
    for (j = 0; j < gLevelGameObjCount; j++) {
        if (GOBJ_TYPE(j) == TYPE_42) {
            model = gameObjectsInfo[j].runtime->anim->model;
            model->flags |= MODEL_FLAG_NEAR_DRAW;
            break;
        }
    }
    gDefaultLevelDmgFX = DMGFX_DEFAULT;
}

static void HansAnimInit(void) {
    InitAnimStruct(mHansAnimInfo, HANS_ANIM_COUNT);
    mHansAnimInfo[HANS_ANIM_HIT].hasEvents = 1;
    mHansAnimInfo[HANS_ANIM_HIT].setFlags2 = 2;
    mHansAnimInfo[HANS_ANIM_HIT].clearFlags2 = 2;
}

void BossCASInit(GameObjectRuntime *obj, s32 mode, s32 arg2) {
    HansAnimInit();
    if (obj->cas == NULL) {
        CASInit(obj->id, mHansActionInfo, mHansAnimInfo, 5);
    } else {
        CASReset(obj->id);
    }
    obj->cas->active = 1;
    if (mode == 2) {
        obj->cas->mode = 3;
    } else if (mode == 1) {
        obj->cas->mode = 2;
    } else if (mode == 0) {
        obj->cas->mode = 1;
    } else if (mode == 4) {
        obj->cas->mode = 4;
    }
}

void iBossLoadHog(void) {
    char path[0x20];
    s32 i;

    sprintf(path, "\\%s\\BOSS.HOG;1", gLevelNames[gSysInfo.level]);
    if (EGSHogOpen(path, 0, &mBossHog) != 0) {
        EGSDebugAssert(1, 0, "bin/park2.c", 539);
    }
    for (i = 0; gHansAnimFiles[i] != NULL; i++) {
        EGSHogGetBlockByName(mBossHog, gHansAnimFiles[i], &mBossHogBlocks[i]);
    }
}

/* Flame bursts: start one when Hans is alarmed enough, nonzero while it lasts. */
static s32 HansUpdateFlameBurst(void) {
    HansNPC *npc;

    npc = HANS_NPC(mHans);
    if (gObjPlayer->healthInfo->health > 0 && (npc->flags & NPC_FLAG_FLAME_READY)) {
        if (npc->flameTicks != 0) {
            return npc->flameTicks != 0;
        }
        if (mHans->target->threat > 0x4CC) {
            npc->flameTicks = rand() & 0x1F;
            SysPlaySong(0, SONG_FLAMETHROWER, 0, 0);
        }
    } else if (npc->flameTicks != 0) {
        npc->flameTicks--;
    }
    return npc->flameTicks != 0;
}

void BOSSObjDispatch(SysMsg *msg) {
    MATRIX mat;
    GameObjectRuntime *boss;
    GameObjectRuntime *rt;
    HansNPC *npc;
    TargetInfo *target;
    PointSource *light;
    s32 id;
    s32 i;

    switch (msg->id) {
    case MSG_UPDATE:
        boss = mHans;
        if (!(boss->flags23 & GOBJ_FLAG23_INACTIVE)) {
            SCRATCH_CALL1(NPCDoAction, boss);
        }
        HANS_NPC(boss)->flags &= ~NPC_FLAG_200000;
        SCRATCH_CALL0(FlamethrowerUpdate);
        if (HansUpdateFlameBurst() & 0xFF) {
            SCRATCH_CALL1(FlamethrowerFire, &HANS_NPC(mHans)->lastSeenPos);
            break;
        }
        target = mHans->target;
        if (target->targetId == gPlayerOffset && gObjPlayer->healthInfo->health > 0) {
            if (!(target->flags & TARGET_FLAG_IN_SIGHT)) {
                if (++mSearchTicks > 100) {
                    mSearchTicks = 0;
                    SysSoundPlayRandXA(&mHansSearchXA);
                }
            } else {
                if (!(rand() & 0xFF)) {
                    SysSoundPlayRandXA(&mHansTauntXA);
                }
                mSearchTicks = 0;
            }
        }
        light = &mMuzzleLight;
        if (light->on != 0) {
            EGSDisplayPointSourceOff(light);
            SysStopSong(0, SONG_FLAMETHROWER);
            SysPlaySong(0, SONG_FLAMETHROWER_END, 0, 0);
        }
        break;
    case MSG_INIT:
        iBossLoadHog();
        LevelCreateGOBJ(msg->to, mBossHogBlocks);
        mHans = gameObjectsInfo[msg->to].runtime;
        EGSDisplayHMDCache(mHans->anim, 1);
        if ((mHans->npc = EGSMemMalloc(sizeof(HansNPC))) == NULL) {
            EGSDebugAssert(1, 0, "bin/park2.c", 668);
        }
        NPCGobjInit(mHans);
        BossCASInit(mHans, 2, 0);
        LevelGetGameObjectMatrix(mHans->id, &mat);
        npc = HANS_NPC(mHans);
        npc->unk2E = mat.t[1];
        mHans->unk20[0] |= GOBJ_FLAG20_UPDATE_WHILE_SHOWN;
        mSearchTicks = 0;
        mUnusedTicks = 180;
        mLastConsecutiveHits = 0;
        FlamethrowerInit();
        mHans->healthInfo->health = HANS_HEALTH;
        mWeaponAttached = 0;
        CASRequestAction(mHans->id, CAS_ACTION_HANS_STAND);
        break;
    case MSG_DAMAGED:
    case MSG_DAMAGED_QUIET:
        SCRATCH_CALL1(NPCDoDamage, mHans);
        if (msg->id != MSG_DAMAGED_QUIET) {
            if (!gMissionFailed) {
                SysStopXA();
            }
            SysSoundPlayRandXA(&mHansHurtXA);
        }
        break;
    case MSG_ONSCREEN:
        SCRATCH_CALL1(NPCActivate, (u16)mHans->id);
        if (mWeaponAttached == 0) {
            /* attach the flamethrower (the object linked to Hans) to his hand */
            id = msg->to;
            for (i = id - 1; i >= 0; i--) {
                rt = gameObjectsInfo[i].runtime;
                if (gameObjectsInfo[rt->id].refId == id) {
                    rt->anim->frame = mHans->anim->frames[HANS_BONE_HAND];
                    rt->anim->frames = NULL;
                    rt->anim->unk00[9] = 0x11;
                    rt->anim->frames = (struct EGSFrame **)mHans->anim; /* for an attached object: the holder's anim */
                    break;
                }
            }
            mWeaponAttached = 1;
        }
        break;
    case MSG_OFFSCREEN:
        SCRATCH_CALL1(NPCDeactivate, (u16)mHans->id);
        break;
    case MSG_SAVE_STATE:
    case MSG_LOAD_STATE:
        return;
    }
    if (gPlayerNumConsecutiveHits != mLastConsecutiveHits) {
        mLastConsecutiveHits = gPlayerNumConsecutiveHits;
        if (gPlayerNumConsecutiveHits % 10 == 0) {
            SysSoundPlayRandXA(&mHansHitPlayerXA);
        }
    }
}

static void FlamethrowerInit(void) {
    FlamePoly *poly;
    s32 i;

    poly = mFlamethrowerJet;
    for (i = 0; i < FLAME_JET_COUNT; i++, poly++) {
        EGSDisplayBuildPoly4FT(poly, 0, 0, 0, 0, 0, &gMultiTextures[TEX_GROUP_EXPLOSION].textures[2 + (i & 3)], 1);
        poly->tag = 0;
    }
    for (i = 0; i < FLAME_JET_COUNT; i++) {
        EGSFrameCreate(&mFlamethrowerJetPos[i].frame);
        if ((i & 0xF) == 3) {
            mFlameHandle[i >> 4] = 0;
            EGSDisplayPointSourceInit(&mJetLights[i >> 4]);
            EGSDisplayPointSourceFrame(&mJetLights[i >> 4], mFlamethrowerJetPos[i].frame);
        }
    }
    for (i = 0; i < FLAME_POOL_COUNT; i++) {
        EGSFrameCreate(&mFlamePools[i]);
        mFlamePoolLights[i].frame = mFlamePools[i];
        EGSDisplayPointSourceInit(&mFlamePoolLights[i]);
    }
    EGSDisplayPointSourceInit(&mMuzzleLight);
    mMuzzleLight.frame = mHans->anim->frame;
}

/* A jet segment hit the ground: every 8th leaves a fire pool. */
static void FlamethrowerJetLanded(s32 seg, VECTOR *pos, s32 display) {
    PointSource *ps;
    s32 n;
    s32 handle;

    if (!(seg & 7)) {
        n = seg >> 3;
        if (mFlameHandle[n] != 0) {
            ParticleFireFade(mFlameHandle[n]);
        } else {
            PointSource *lights = mFlamePoolLights;

            ps = lights + n;
            if (ps->on == 0) {
                EGSDisplayPointSourceOn(ps);
            }
        }
        handle = *(u16 *)&gSystemTick | 0x7FFF0000;
        mFlameHandle[n] = handle;
        ParticleFireShow(handle, pos, 0x800, 0);
        if (mFlamePoolLights[n].frame->node == NULL) {
            mFlamePoolLights[n].frame->matrix.t[0] = pos->vx;
            mFlamePoolLights[n].frame->matrix.t[1] = -pos->vy;
            mFlamePoolLights[n].frame->matrix.t[2] = pos->vz;
        } else {
            EGSFrameSetPosition(mFlamePoolLights[n].frame, 0, pos);
        }
    }
    n = seg >> 4;
    if ((seg & 0xF) == 3) {
        PointSource *lights = mJetLights;

        ps = lights + n;
        if (ps->on != 0) {
            EGSDisplayPointSourceOff(ps);
        }
    }
    EGSDisplayDeletePoly(display, &mFlamethrowerJet[seg]);
}

/* |a - b| is within half of the per-frame step tol */
#define WITHIN_HALF(a, b, tol) (ABS((tol) / 2) > ABS((a) - (b)))

/* 12-bit fixed point to integer, rounding toward zero */
#define FIX12(x) ((x) >= 0 ? (x) >> 12 : -(-(x) >> 12))

/* Move the flamethrower jet segments, rebuild their polygons, set the player on fire. */
static void FlamethrowerUpdate(void) {
    VECTOR playerPos;
    s32 display[2];
    VECTOR cur;
    VECTOR nxt;
    s32 dist;
    FlamePoly *poly;
    FlamePoly *nextPoly;
    FlameJetPos *jet;
    FlameJetPos *next;
    u8 onFire;
    s32 i;
    s32 dx;
    s32 dy;
    s32 dz;
    s16 w;
    s16 h;
    s32 z;
    u32 r;

    onFire = gPlayerOnFireFlag;
    CameraGetDisplay(gCamera, display);
    EGSDisplaySetupTransformWorldToScreen(display[0]);
    playerPos = MOVE(gObjPlayer)->pos;
    for (i = 0; i < FLAME_JET_COUNT; i++) {
        poly = &mFlamethrowerJet[i];
        if (i != FLAME_JET_COUNT - 1) {
            nextPoly = &mFlamethrowerJet[i + 1];
        } else {
            nextPoly = mFlamethrowerJet;
        }
        if (poly->tag == 0) {
            continue;
        }
        jet = &mFlamethrowerJetPos[i];
        jet->vel[1] -= 2;
        cur.vx = jet->frame->matrix.t[0];
        cur.vy = jet->frame->matrix.t[1];
        cur.vz = jet->frame->matrix.t[2];
        cur.vy = -cur.vy;
        if (WITHIN_HALF(cur.vy, mFlamethrowerEnd[i].vy, jet->vel[1])) {
            FlamethrowerJetLanded(i, &cur, display[0]);
            continue;
        }
        if (WITHIN_HALF(jet->frame->matrix.t[0], mFlamethrowerEnd[i].vx, jet->vel[0]) ||
            WITHIN_HALF(jet->frame->matrix.t[2], mFlamethrowerEnd[i].vz, jet->vel[2])) {
            cur.vx = jet->vel[0];
            cur.vy = jet->vel[1];
            cur.vz = jet->vel[2];
            EGSGeometry_VectorReflectAboutUnitNormal(&cur, &mFlamethrowerEndNormal[i], &cur);
            mFlamethrowerEndNormal[i].vx = 0;
            mFlamethrowerEndNormal[i].vy = 0;
            mFlamethrowerEndNormal[i].vz = 0;
            jet->vel[0] = cur.vx >> 2;
            jet->vel[2] = cur.vz >> 2;
        }
        cur.vx = jet->frame->matrix.t[0];
        cur.vy = jet->frame->matrix.t[1];
        cur.vz = jet->frame->matrix.t[2];
        cur.vy = -cur.vy;
        if (nextPoly->tag != 0) {
            if (i == FLAME_JET_COUNT - 1) {
                next = mFlamethrowerJetPos;
                nxt.vx = next->frame->matrix.t[0];
                nxt.vy = next->frame->matrix.t[1];
                nxt.vz = next->frame->matrix.t[2];
                nxt.vy = -nxt.vy;
                nxt.vx += next->vel[0];
                nxt.vy += next->vel[1] - 2;
                nxt.vz += next->vel[2];
            } else {
                next = &mFlamethrowerJetPos[i + 1];
                nxt.vx = next->frame->matrix.t[0];
                nxt.vy = next->frame->matrix.t[1];
                nxt.vz = next->frame->matrix.t[2];
                nxt.vy = -nxt.vy;
            }
            dx = ABS(nxt.vx - cur.vx) >> 3;
            dy = ABS(nxt.vy - cur.vy) >> 3;
            dz = ABS(nxt.vz - cur.vz) >> 3;
            if (ABS(jet->vel[0]) < dx || ABS(jet->vel[1]) < dy || ABS(jet->vel[2]) < dz) {
                nxt.vx -= cur.vx;
                nxt.vy -= cur.vy;
                nxt.vz -= cur.vz;
                nxt.vx /= 4;
                nxt.vy /= 4;
                nxt.vz /= 4;
                nxt.vx = cur.vx + nxt.vx;
                nxt.vy = cur.vy + nxt.vy;
                nxt.vz = cur.vz + nxt.vz;
            }
        } else {
            nxt.vx = cur.vx;
            nxt.vy = cur.vy;
            nxt.vz = cur.vz;
        }
        EGSDisplayTransformWorldToScreen(&nxt, &nxt);
        cur.vx += jet->vel[0];
        cur.vy += jet->vel[1];
        cur.vz += jet->vel[2];
        if (jet->frame->node == NULL) {
            jet->frame->matrix.t[0] = cur.vx;
            jet->frame->matrix.t[1] = -cur.vy;
            jet->frame->matrix.t[2] = cur.vz;
        } else {
            EGSFrameSetPosition(jet->frame, 0, &cur);
        }
        if (nxt.vz <= 0) {
            poly->xy3 = OFFSCREEN_XY;
            poly->xy2 = OFFSCREEN_XY;
            poly->xy1 = OFFSCREEN_XY;
            poly->xy0 = OFFSCREEN_XY;
            continue;
        }
        cur.vx += jet->vel[0] >> 1;
        cur.vy += jet->vel[1] >> 1;
        cur.vz += jet->vel[2] >> 1;
        if (!onFire) {
            EGSGeometry_GetFuzzyXZDistancePoint2Point(&cur, &playerPos, &dist);
            if (dist < FLAME_TOUCH_DIST) {
                SysPostMessage(MSG_SET_ON_FIRE, SYS_MSG_IMMEDIATE, GOBJ_ID_666, gPlayerOffset, 0, 0, 0, 0);
                onFire = 1;
            }
        }
        EGSDisplayTransformWorldToScreen(&cur, &cur);
        h = cur.vx - nxt.vx;
        w = cur.vy - nxt.vy;
        if (mFlamethrowerEndNormal[i].vx == 0 && mFlamethrowerEndNormal[i].vy == 0 &&
            mFlamethrowerEndNormal[i].vz == 0) {
            w >>= 1;
            h >>= 1;
        } else {
            w >>= 2;
            h >>= 2;
        }
        z = nxt.vz;
        if (cur.vz < nxt.vz) {
            z = cur.vz;
        }
        z >>= 2;
        if (z < 0) {
            z = 0;
        }
        poly->otz = (u32)(z * 3) >> 2;
        poly->xy0 = ((nxt.vx - w) & 0xFFFF) | ((-nxt.vy - h) << 16);
        poly->xy1 = ((nxt.vx + w) & 0xFFFF) | ((h - nxt.vy) << 16);
        poly->xy2 = ((cur.vx - w) & 0xFFFF) | ((-cur.vy - h) << 16);
        poly->xy3 = ((cur.vx + w) & 0xFFFF) | ((h - cur.vy) << 16);
    }
    for (i = 0; i < FLAME_POOL_COUNT; i++) {
        if (mFlameHandle[i] != 0) {
            r = (rand() & 0x1F) + 0x80;
            EGSDisplayPointSourceParams(&mFlamePoolLights[i], 100, (((r >> 1) + (rand() & 0x1F)) << 8) + r);
        }
    }
    if (!onFire) {
        for (i = 0; i < FLAME_POOL_COUNT; i++) {
            if (mFlameHandle[i] != 0) {
                EGSGeometry_GetFuzzyXZDistancePoint2Point(mFlamePools[i]->matrix.t, &playerPos, &dist);
                if (dist < FLAME_TOUCH_DIST) {
                    SysPostMessage(MSG_SET_ON_FIRE, SYS_MSG_IMMEDIATE, GOBJ_ID_666, gPlayerOffset, 0, 0, 0, 0);
                    return;
                }
            }
        }
    }
}

/* Fire the next flamethrower jet segment from Hans' weapon towards target. */
static s32 FlamethrowerFire(VECTOR *target) {
    VECTOR tip;
    VECTOR dir;
    s32 display;
    s32 dist;
    FlamePoly *poly;
    FlameJetPos *jet;
    VECTOR *nrm;
    PointSource *ps;
    s32 steps;
    s32 vy;
    s32 r;
    s32 g;
    s32 n;
    s32 rnd;
    s32 c0;
    s32 c1;
    s32 c2;
    s32 rnd2;
    s32 b;
    s32 gr;
    s32 rd;

    if (target != NULL) {
        jet = &mFlamethrowerJetPos[mNextJet];
        poly = &mFlamethrowerJet[mNextJet];
        if (poly->tag == 0) {
            CameraGetDisplay(gCamera, &display);
            EGSDisplayAddPoly(display, poly);
        }
        WeaponGetTip(mHans, &tip);
        dir.vx = target->vx - tip.vx;
        dir.vy = target->vy - tip.vy;
        dir.vz = target->vz - tip.vz;
        EGSGeometry_GetFuzzyXZDistancePoint2Point(target, &tip, &dist);
        if (mHans->target->flags & TARGET_FLAG_IN_SIGHT) {
            VECTOR *base = mFlamethrowerEnd;
            VECTOR *end = &base[mNextJet];

            end->vx = tip.vx;
            end->vy = tip.vy;
            end->vz = tip.vz;
            end->vx -= dir.vx;
            end->vy -= dir.vy;
            end->vz -= dir.vz;
        } else {
            VECTOR *base = mFlamethrowerEnd;
            VECTOR *end = &base[mNextJet];

            end->vx = TARGET_AIM(mHans->target)->aim[0];
            end->vy = TARGET_AIM(mHans->target)->aim[1];
            end->vz = TARGET_AIM(mHans->target)->aim[2];
        }
        mFlamethrowerEnd[mNextJet].vy = MOVE(gObjPlayer)->unk12C;
        nrm = &mFlamethrowerEndNormal[mNextJet];
        nrm->vx = TARGET_AIM(mHans->target)->normal[0];
        nrm->vy = TARGET_AIM(mHans->target)->normal[1];
        nrm->vz = TARGET_AIM(mHans->target)->normal[2];
        steps = dist / 48;
        vy = dir.vy / (steps + 1) + steps;
        {
            VECTOR aim;
            MATRIX mat;

            aim.vx = tip.vx + dir.vx;
            aim.vy = tip.vy + vy * steps;
            aim.vz = tip.vz + dir.vz;
            AnimateGobjRequestAim(mHans, &aim, 1, 0);
            mat.m[0][0] = mHans->anim->frames[HANS_BONE_GUN]->matrix.m[0][0];
            mat.m[0][1] = -mHans->anim->frames[HANS_BONE_GUN]->matrix.m[0][1];
            mat.m[0][2] = mHans->anim->frames[HANS_BONE_GUN]->matrix.m[0][2];
            mat.m[1][0] = -mHans->anim->frames[HANS_BONE_GUN]->matrix.m[1][0];
            mat.m[1][1] = mHans->anim->frames[HANS_BONE_GUN]->matrix.m[1][1];
            mat.m[1][2] = -mHans->anim->frames[HANS_BONE_GUN]->matrix.m[1][2];
            mat.m[2][0] = mHans->anim->frames[HANS_BONE_GUN]->matrix.m[2][0];
            mat.m[2][1] = -mHans->anim->frames[HANS_BONE_GUN]->matrix.m[2][1];
            mat.m[2][2] = mHans->anim->frames[HANS_BONE_GUN]->matrix.m[2][2];
            dir.vx = mat.m[0][1];
            dir.vy = mat.m[1][1];
            dir.vz = mat.m[2][1];
        }
        dir.vx = -dir.vx;
        dir.vy = 0;
        dir.vz = -dir.vz;
        GTEMath_VectorNormal(&dir, &dir);
        dir.vy = vy;
        dir.vx /= 85;
        dir.vz /= 85;
        jet->vel[0] = dir.vx;
        jet->vel[1] = dir.vy;
        jet->vel[2] = dir.vz;
        if (jet->frame->node == NULL) {
            jet->frame->matrix.t[0] = tip.vx;
            jet->frame->matrix.t[1] = -tip.vy;
            jet->frame->matrix.t[2] = tip.vz;
        } else {
            EGSFrameSetPosition(jet->frame, 0, &tip);
        }
        r = rand() & 0x7F;
        g = rand() & 0xCF;
        poly->rgbc.word = ((rand() & 0xFF) << 16) + ((g + 0x30) << 8) + (r + 0x80) + 0x2C000000;
        poly->xy3 = OFFSCREEN_XY;
        poly->xy2 = OFFSCREEN_XY;
        poly->xy1 = OFFSCREEN_XY;
        poly->xy0 = OFFSCREEN_XY;
        poly->rgbc.c.code |= 2; /* semi-transparent */
        if ((mNextJet & 0xF) == 3) {
            n = mNextJet >> 4;
            rnd = rand() & 0xFFF;
            c0 = FIX12(rnd * 220);
            c1 = FIX12(rnd * 200);
            c2 = FIX12(rnd * 160);
            ps = &mJetLights[n];
            EGSDisplayPointSourceOn(ps);
            EGSDisplayPointSourceParams(ps, (rand() & 0xFF) | 0x100, (c2 << 16) + (c1 << 8) + c0);
        }
        if (mMuzzleLight.on == 0) {
            EGSDisplayPointSourceOn(&mMuzzleLight);
        } else {
            rnd2 = rand() & 0xFFF;
            b = FIX12(rnd2 * 180);
            gr = FIX12(rnd2 * 160);
            rd = FIX12(rnd2 * 120);
            EGSDisplayPointSourceParams(&mMuzzleLight, 0x80, (rd << 16) + (gr << 8) + b);
        }
        if (++mNextJet >= FLAME_JET_COUNT) {
            mNextJet = 0;
        }
        return steps;
    }
    return -1;
}
