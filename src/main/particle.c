#include "common.h"
#include "game.h"
#include "system.h"
#include "gameobj.h"
#include "gobj.h"
#include "level.h"
#include "damage.h"
#include "sniper.h"
#include "weapon.h"
#include "npc.h"
#include "egstex.h"
#include "sprite.h"
#include "particle.h"

#line 46

/* A group of particles sharing an emitter (0x34 bytes, group[] has mNumGroups of them). */
typedef struct ParticleGroup {
    /* 0x00 */ u32 fade; /* 0x80000000 | fade steps when fading out */
    /* 0x04 */ u32 flags;
    /* 0x08 */ s16 x; /* emitter position */
    /* 0x0A */ s16 y;
    /* 0x0C */ s16 z;
    /* 0x0E */ s16 dx; /* group drift velocity */
    /* 0x10 */ s16 dy;
    /* 0x12 */ s16 dz;
    /* 0x14 */ s16 gobjId; /* object the particles stick to */
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s16 owner; /* object id of the shooter */
    /* 0x1A */ s16 wind;
    /* 0x1C */ s16 aux; /* floor height, or the texture set of sprite groups */
    /* 0x1E */ s16 head; /* first particle index, -1 when the group is free */
    /* 0x20 */ s16 id;
    /* 0x22 */ u8 halfLife;
    /* 0x23 */ u8 size;
    /* 0x24 */ u8 maxSize;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ s8 depthBias; /* OT depth bias + 16 */
    /* 0x27 */ u8 count;
    /* 0x28 */ u8 index; /* own index in group[] */
    /* 0x29 */ u8 slot; /* index in groupUpdateList */
    /* 0x2A */ u8 unk2A[2];
    /* 0x2C */ s32 updateType; /* index into updateFunc[] */
    /* 0x30 */ s32 drawType; /* index into drawFunc[] */
} ParticleGroup; /* size 0x34 */

/* One particle of the pool (0x68 bytes, PARTICLE_MAX of them). */
typedef struct Particle {
    /* 0x00 */ VECTOR32 pos; /* << 12 */
    /* 0x10 */ VECTOR32 vel;
    /* 0x20 */ s32 color;
    /* 0x24 */ s16 state; /* PARTICLE_FREE when unused */
    /* 0x26 */ s16 next; /* next particle index in the group, -1 at the end */
    /* 0x28 */ u8 prim[4]; /* display primitive starts here */
    /* 0x2C */ s32 depth;
    /* 0x30 */ u8 unk30[8];
    /* 0x38 */ s32 xy0; /* screen x | y << 16 */
    /* 0x3C */ u8 unk3C[4];
    /* 0x40 */ s32 xy1;
    /* 0x44 */ u8 unk44[0xC];
    /* 0x50 */ s16 wx; /* world position */
    /* 0x52 */ s16 wy;
    /* 0x54 */ s16 wz;
    /* 0x56 */ s16 size; /* triangles: angle of the second vertex */
    /* 0x58 */ u8 unk58[4];
    /* 0x5C */ s16 unk5C; /* size / 2 + 0x800; triangles: angle of the third vertex */
    /* 0x5E */ s16 unk5E;
    /* 0x60 */ s16 unk60;
    /* 0x62 */ s16 angle; /* sprites: texture set */
    /* 0x64 */ s16 spin; /* added to angle each frame; sprites: animation frame */
    /* 0x66 */ u8 unk66[2];
} Particle; /* size 0x68 */

#define PARTICLE_MAX 160
#define PARTICLE_FREE -0x8000

#define PARTICLE_UPDATE_NONE 10
#define PARTICLE_DRAW_NONE 5

/* .sbss (0x80110030..0x80110118): particle.c was assembled with aspsx 2.56, which
 * word-aligns every .lcomm, so the u8/s16 statics sit 4 apart. */
static s32 mWireSagAmplitude; /* wire sag amplitude */
static s32 mWireSwingAmplitude; /* wire swing amplitude */
static s32 mWireSwingPhase; /* wire swing phase */
static s32 mWindPhaseX; /* wind phases */
static s32 mWindPhaseZ;
static s32 mRainWindPhase; /* rain wind phase */
static s32 mRainWindPhase2;
static s32 mGlowPulsePhase; /* glow pulse phase */
static s32 mGlowPulseCounter; /* glow pulse counter */
static s32 mTriangleSizeShift; /* screen size shift of the current triangle group */
static u8 mFireLightFade; /* fire light fade */
static u8 mFireLightFlag19;
static s32 mNumGroups; /* number of groups */
static ParticleGroup *mLastShellGroup; /* last shell group */
static ParticleGroup *mLastTracerGroup; /* last tracer group */
static ParticleGroup *mSnowGroup; /* snow group */
static s32 mGroupUpdateCount; /* groupUpdateList count */
static s32 mFirstFreeParticle; /* lowest possibly free particle index */
static s32 mGroupsInUse; /* groups in use */
static s32 mParticlesInUse; /* particles in use */
static s32 mTrianglesDrawn; /* triangles drawn */
static Particle *mLastBouncedShell; /* last shell that bounced */
static s32 mDefaultFloorY; /* default floor height */
static EGSFrame **mCameraFrame; /* camera frame */
static s32 mGroupAllocCursor; /* group allocation cursor */
static ParticleGroup *mFireLightGroup; /* group carrying the fire light */
static ParticleGroup *mFireLightGroupLit;
static s32 mFireLightSize;
static s32 mEmitterSlope; /* XZ plane emitter slope (dz << 8) / dx */
static s32 mEmitterMode; /* emitter mode: 0 point, 1 mask */
static s32 mStartSize;
static s32 mStartSizeRange;
static s32 mStartAngleRange;
static s32 mStartFlags;
static s32 mStartLife; /* life */
static s32 mStartColor; /* color */
static s32 mStartColorFade; /* color fade */
static s32 mDirRange; /* direction random range >> 8 */
static s32 mDirSpeed; /* direction speed */
static s16 mWireLength; /* taser wire length (dist >> 8) */
static s16 mWireSegmentsFlying; /* wire segments still flying out */
static s16 mWireSag; /* wire sag */
static s16 mWireSagStart; /* initial sag amplitude */
static ParticleGroup *mWireGroup; /* taser wire group */
static GameObjectRuntime *mTaserShooter;
static u8 mTaserTargetBone; /* taser target bone */
static u8 mTaserTargetInfo60; /* player's target info byte 0x60 when fired */
static u8 mTaserFromSniper;
static s16 mGlassTPage; /* glass texture mapping, set up by the pane functions: tpage */
static s16 mGlassClut; /* clut */
static s16 mGlassTexX; /* texture VRAM x */
static s16 mGlassTexY; /* texture VRAM y */
static s16 mGlassTexW; /* texture width */
static s16 mGlassTexH; /* texture height */
static s16 mPaneX; /* pane origin x */
static s16 mPaneY; /* pane origin y */
static s16 mPaneW; /* pane width */
static s16 mPaneH; /* pane height */
/* commons (psylink places them after every object; tentative definitions so aspsx
 * reaches them through $gp) */
ParticleGroup *group;
u8 *groupUpdateList;
s32 particleBreathFlag;
s32 particleTaserState;
u8 particleFireWaveFlag;
#line 147


static const VECTOR32 mOriginVector; /* {0, 0, 0}: defined below */
static const VECTOR32 mUpVector; /* {0, 0x1000, 0} */
extern VECTOR32 mSmallMask; /* {7, 7, 7} */
extern VECTOR32 mWeatherMask; /* {0x3FF, 0x1FF, 0x3FF} */






void ParticleUpdateFragmentMeterFrictionFloor(ParticleGroup *g);
void ParticleUpdateExplosion(ParticleGroup *g);
void ParticleDisplayRain(ParticleGroup *g);
void ParticleUpdateSnow(ParticleGroup *g);
void ParticleUpdateGlass(ParticleGroup *g);
void ParticleUpdateTracer(ParticleGroup *g);
void ParticleUpdateTaser(ParticleGroup *g);
void ParticleUpdateShell(ParticleGroup *g);
void ParticleUpdateLineMeter(ParticleGroup *g);
void ParticleUpdateGrenadeLauncher(ParticleGroup *g);
void ParticleDisplayPolyFlat(ParticleGroup *g);
void ParticleDisplayPolyWorld(ParticleGroup *g);
void ParticleDisplayPolyFlat4(ParticleGroup *g);

/* .data (0x801062C4..0x80106438) */
/* per level: number of levelFloorY entries */
static u8 mLevelFloorCount[16] = { 7, 2, 5, 1, 3, 3, 3, 1, 1, 1, 1, 2, 2, 1, 6, 1 };
s16 levelFloorY[20][7] = {
    { 0x8BC, 0x4B4, 0xEC, 0x66, -0x1B8, -0x3F6, -0x477 },
    { 0xEC, -0x3F5, 0, 0, 0, 0, 0 },
    { -0x3F5, 0, 0, 0, 0, 0, 0 },
    { 0x6A, -0x16, -0x10A, -0x18E, -0x2CA, 0, 0 },
    { -0x9A, 0, 0, 0, 0, 0, 0 },
    { 0x9A6, 0x30F, 0x69, 0, 0, 0, 0 },
    { 0x2F0, 0x1CE, -0xD9, 0, 0, 0, 0 },
    { 0x6A, -0x19B, -0x2BC, 0, 0, 0, 0 },
    { -0x19B, -0x2BC, 0, 0, 0, 0, 0 },
    { 0x353, 0, 0, 0, 0, 0, 0 },
    { 0x6A, 0, 0, 0, 0, 0, 0 },
    { 0x150D, 0, 0, 0, 0, 0, 0 },
    { 0x78A, 0, 0, 0, 0, 0, 0 },
    { 0x613, 0x33E, 0, 0, 0, 0, 0 },
    { 0x201, 0x71, 0, 0, 0, 0, 0 },
    { 0x6A, 0, 0, 0, 0, 0, 0 },
    { 0x8EE, 0x803, 0x6F4, 0x491, 0x320, -0xB3, 0 },
    { 0x8EE, 0x803, 0x6F4, 0x491, 0x320, -0xB3, 0 },
    { -0x3F5, 0, 0, 0, 0, 0, 0 },
    { 0x8BC, 0x4B4, 0xEC, 0x66, -0x1B8, -0x3F6, -0x477 },
};
void (*updateFunc[])(ParticleGroup *) = {
    ParticleUpdateFragmentMeterFrictionFloor, ParticleUpdateExplosion, ParticleDisplayRain,
    ParticleUpdateSnow, ParticleUpdateGlass, ParticleUpdateTracer, ParticleUpdateTaser,
    ParticleUpdateShell, ParticleUpdateLineMeter, ParticleUpdateGrenadeLauncher,
};
void (*drawFunc[])(ParticleGroup *) = {
    ParticleDisplayPolyFlat, ParticleDisplayPolyWorld, NULL, NULL, ParticleDisplayPolyFlat4,
};
static VECTOR32 mDirZero = { 0, 0, 0, 0 };
#line 164

typedef struct PointSourceLight {
    /* 0x00 */ s32 on;
    /* 0x04 */ u8 unk04[0x28];
    /* 0x2C */ EGSFrame *frame;
} PointSourceLight;
/* .bss (0x80118FC0..0x8011D1D0) */
static VECTOR32 mShotDir; /* tracer direction / shell velocity */
static VECTOR32 mGunTip; /* gun tip */
static PointSourceLight mPointLights[2];
static Particle mParticles[PARTICLE_MAX];
static VECTOR32 mFireLightPos; /* NPC fire position followed by the fire light */
static VECTOR32 mEmitterPos; /* emitter position */
static VECTOR32 mEmitterEnd; /* XZ plane emitter end point */
static VECTOR32 mEmitterMask; /* emitter mask size */
static VECTOR32 mDirBase; /* direction base */
static VECTOR32 mWireStart; /* taser tip (wire start) */
static VECTOR32 mWireEnd; /* wire end */
static VECTOR32 mWireDir; /* wire direction */
static VECTOR32 mWind; /* wind (x, z used) */
#line 171

/* View of the player's GameObjectAnim used by the fence sparks. */
typedef struct PlayerAnimView {
    /* 0x00 */ u8 unk00[0xB];
    /* 0x0B */ u8 flags0B;
    /* 0x0C */ u8 unk0C[0xA];
    /* 0x16 */ s16 unk16;
} PlayerAnimView;

/* View of GameObjectAnim's per-bone frame table. */
typedef struct AnimFramesView {
    /* 0x00 */ u8 unk00[0x18];
    /* 0x18 */ EGSFrame **frames;
} AnimFramesView;

/* View of TargetInfo's aim position. */
typedef struct TargetPosView {
    /* 0x00 */ u8 unk00[0x74];
    /* 0x74 */ VECTOR32 pos;
} TargetPosView;

extern GameObjectRuntime *gObjPlayer;

int rand(void);
int rsin(int);
void ParticleFree(ParticleGroup *g, Particle *p, s32 prev, s32 index);
void ParticleGroupFree(ParticleGroup *g);
ParticleGroup *ParticleFindGroup(s32 id);
ParticleGroup *ParticlePoolAllocate(s32 count, ParticleGroup *g);
void ParticleStart(ParticleGroup *g, s32 count);
ParticleGroup *ParticleSparkShower(VECTOR32 *pos, s32 size, s32 color);
ParticleGroup *ParticleHitWall(s32 arg0, VECTOR32 *pos, VECTOR32 *normal, s32 color);
s32 ParticleFindFloor(s32 y);
void ParticleInitLifeColorFade(s32 life, s32 color);
void ParticleInitEmitterPoint(VECTOR32 *pos);
void ParticleInitEmitterMask(VECTOR32 *pos, VECTOR32 *mask);
void ParticleInitAngle(s32 a, s32 b, s32 c);
void ParticleInitDirection(VECTOR32 *dir, s32 range, s32 speed);
void ParticleInitNegativeDirection(VECTOR32 *dir, s32 range, s32 speed);
void particleGroupDelete(ParticleGroup *g);
void particleGroupAdd(ParticleGroup *g);
void CameraGetDisplay(void *camera, void **display);
void EGSDisplayDeleteSprite(void *display, void *prim);
void EGSDisplayDeletePoly(void *display, void *prim);
void GTEMath_VectorNormal(VECTOR32 *in, VECTOR32 *out);
int rcos(int);
ParticleGroup *ParticleHitSnow(s32 id, VECTOR32 *pos, s32 unused);
void ParticleGroupUpdateWind(ParticleGroup *g);
void ParticleInitLifeColorNoInfrared(s32 life, s32 color);
void ParticleInitLifeColor(s32 life, s32 color);
ParticleGroup *iParticleExplosion();
VECTOR32 *SniperGetTarget(s16 *buf);
void EGSDisplayTransformWorldToScreen(VECTOR32 *world, VECTOR32 *screen);
void EGSFrameSetPosition(EGSFrame *frame, s32 arg1, VECTOR32 *pos);
void EGSDisplayPointSourceOff(void *source);
void EGSDisplayPointSourceOn(void *source);
s32 ParticleRangeMask(s32 x);
void EGSDisplayPointSourceInit(void *source);
void EGSDisplayPointSourceFrame(void *source, EGSFrame *frame);
void EGSDisplayPointSourceParams(void *source, s32 radius, s32 color);
void EGSFrameCreate(EGSFrame **frame);

void debug(void) {
}

INCLUDE_RODATA("asm/main/nonmatchings/particle", D_80011FE0);

void ParticleInit(void) {
    s32 i;

    mNumGroups = 40;
    if (gSysInfo.level == 15 || gSysInfo.level == 1) {
        mNumGroups = 80;
    }
    group = EGSMemMalloc(mNumGroups * sizeof(ParticleGroup));
#line 378
    ASSERT(group != NULL);
    groupUpdateList = EGSMemMalloc(mNumGroups + 1);
#line 380
    ASSERT(groupUpdateList != NULL);
    for (i = 0; i < mNumGroups; i++) {
        group[i].head = -1;
        group[i].maxSize = 0xFF;
        group[i].count = 0;
        group[i].unk25 = 0;
        group[i].depthBias = 0;
        group[i].id = -1;
        group[i].unk16 = 0;
        group[i].index = i;
        groupUpdateList[i] = 0xFF;
    }
    groupUpdateList[mNumGroups] = 0xFF;
    mGroupUpdateCount = 0;
    mFirstFreeParticle = 0;
    for (i = 0; i < PARTICLE_MAX; i++) {
        mParticles[i].state = PARTICLE_FREE;
    }
    mGroupAllocCursor = 0;
    mGroupsInUse = 0;
    mParticlesInUse = 0;
    mDefaultFloorY = 0;
    particleBreathFlag = 0;
    particleFireWaveFlag = 0;
    mFireLightGroup = NULL;
    mFireLightGroupLit = NULL;
    particleTaserState = 0;
    mLastTracerGroup = 0;
    mLastShellGroup = 0;
    mSnowGroup = NULL;
    for (i = 0; i < 2; i++) {
        EGSDisplayPointSourceInit(&mPointLights[i]);
        EGSFrameCreate(&mPointLights[i].frame);
        EGSDisplayPointSourceFrame(&mPointLights[i], mPointLights[i].frame);
        EGSDisplayPointSourceParams(&mPointLights[i], 100, 0x20FFFFFF);
    }
    SysPostMessage(0x10, 4, 0xFFFE, 0xFFFE, 0, 0, 0, 0);
}

void particleGroupAdd(ParticleGroup *g) {
    groupUpdateList[mGroupUpdateCount] = g->index;
    g->slot = mGroupUpdateCount;
    mGroupUpdateCount++;
    mGroupsInUse++;
}

void particleGroupDelete(ParticleGroup *g) {
    mGroupsInUse--;
    mGroupUpdateCount--;
    groupUpdateList[g->slot] = groupUpdateList[mGroupUpdateCount];
    group[groupUpdateList[mGroupUpdateCount]].slot = g->slot;
    groupUpdateList[mGroupUpdateCount] = 0xFF;
}

void ParticleFree(ParticleGroup *g, Particle *p, s32 prev, s32 index) {
    void *display;

    CameraGetDisplay(gCamera, &display);
    if (g->updateType != 9) {
        if (g->drawType != 4) {
            EGSDisplayDeletePoly(display, p->prim);
        } else if (g->unk25) {
            EGSDisplayDeleteSprite(display, p->prim);
        }
    }
    p->state = PARTICLE_FREE;
    mParticlesInUse--;
    if (index == g->head) {
        g->head = p->next;
        if (g->head < 0) {
            /* divides by the size twice */
            mGroupAllocCursor = (g - group) / sizeof(ParticleGroup);
            g->unk16 = 0;
            g->count = 0;
            g->unk25 = 0;
            g->depthBias = 0;
            g->drawType = PARTICLE_DRAW_NONE;
            if (mFireLightGroup == g) {
                mFireLightGroup = NULL;
            }
            g->id = -1;
            g->maxSize = 0xFF;
            g->flags = 0;
            particleGroupDelete(g);
        }
    } else {
        mParticles[prev].next = p->next;
    }
    p->next = -1;
    if (index < mFirstFreeParticle) {
        mFirstFreeParticle = index;
    }
}

void ParticleGroupFree(ParticleGroup *g) {
    s32 i;
    s32 next;
    Particle *p;

    for (i = g->head; i >= 0; i = next) {
        p = &mParticles[i];
        next = p->next;
        ParticleFree(g, p, 0, i);
    }
}

ParticleGroup *ParticlePoolAllocate(s32 count, ParticleGroup *g) {
    ParticleGroup *found = NULL;
    s32 n = 0;
    s32 first = -1;
    s32 last = 0;
    s32 i;

    if (g == NULL) {
        if (mGroupsInUse < mNumGroups) {
            for (i = 0; i < mNumGroups; i++) {
                if (++mGroupAllocCursor >= mNumGroups) {
                    mGroupAllocCursor = 0;
                }
                if (group[mGroupAllocCursor].head == -1) {
                    found = &group[mGroupAllocCursor];
                    break;
                }
            }
        }
    } else {
        found = g;
    }
    if (found != NULL) {
        if (count > 8 && mParticlesInUse + count > 0x80) {
            count >>= 2;
        }
        if (count > 3 && mParticlesInUse + count > 0x78) {
            count >>= 1;
        }
        for (i = mFirstFreeParticle; i < PARTICLE_MAX; i++) {
            if (mParticles[i].state == PARTICLE_FREE) {
                if (first < 0) {
                    first = i;
                } else {
                    mParticles[last].next = i;
                }
                n++;
                mParticlesInUse++;
                last = i;
                if (n == count) {
                    break;
                }
            }
        }
        if (first >= 0) {
            if (g == NULL) {
                mParticles[last].next = -1;
                particleGroupAdd(found);
            } else {
                mParticles[last].next = found->head;
            }
            found->head = first;
            if (mFirstFreeParticle < last) {
                mFirstFreeParticle = last;
            }
        } else {
            return NULL;
        }
    }
    return found;
}

void ParticleInitEmitterPoint(VECTOR32 *pos) {
    mEmitterMode = 0;
    mEmitterPos = *pos;
}

void ParticleInitEmitterMask(VECTOR32 *pos, VECTOR32 *mask) {
    mEmitterMode = 1;
    mEmitterMask = *mask;
    mEmitterPos.vx = pos->vx - (mEmitterMask.vx >> 1);
    mEmitterPos.vy = pos->vy - (mEmitterMask.vy >> 1);
    mEmitterPos.vz = pos->vz - (mEmitterMask.vz >> 1);
}


void ParticleInitEmitterXZPlane(VECTOR32 *from, VECTOR32 *to, VECTOR32 *size) {
    VECTOR32 center;
    VECTOR32 mask;
    VECTOR32 center2;
    VECTOR32 mask2;
    s32 dx = to->vx - from->vx;
    s32 dz = to->vz - from->vz;

    if (dx == 0) {
        mask.vx = 0;
        mask.vy = size->vy;
        mask.vz = size->vz;
        center.vx = from->vx;
        center.vy = (from->vy + to->vy) >> 1;
        center.vz = (from->vz + to->vz) >> 1;
        ParticleInitEmitterMask(&center, &mask);
    } else if (dz == 0) {
        mask2.vx = size->vx;
        mask2.vy = size->vy;
        mask2.vz = 0;
        center2.vx = (from->vx + to->vx) >> 1;
        center2.vy = (from->vy + to->vy) >> 1;
        center2.vz = from->vz;
        ParticleInitEmitterMask(&center2, &mask2);
    } else {
        s32 slope = (dz << 8) / dx;

        mEmitterMode = 3;
        mEmitterPos = *from;
        mEmitterEnd = *to;
        mEmitterMask.vx = 0x7F;
        mEmitterMask.vy = size->vy;
        mEmitterSlope = slope;
    }
}

void ParticleInitAngle(s32 a, s32 b, s32 c) {
    mStartSize = a;
    mStartSizeRange = b;
    mStartAngleRange = c;
}

void ParticleInitLifeColorNoInfrared(s32 life, s32 color) {
    mStartLife = life;
    mStartColor = color;
    mStartColorFade = 0;
}

void ParticleInitLifeColor(s32 life, s32 color) {
    mStartLife = life;
    if (gSniperMode && gCurrentWeapon == 12) {
        /* infrared scope: grey of the same brightness */
        mStartColor = ((s32)((((u32)color >> 16) & 0xFF) + ((color & 0xFF00) >> 8) + (color & 0xFF)) >> 2) << 8;
    } else {
        mStartColor = color;
    }
    mStartColorFade = 0;
}

/* Like ParticleInitLifeColor, plus a fade that takes 3/4 of the color off over the life
 * (the step shift is the bit length of life, from the GTE leading-zero counter). */
void ParticleInitLifeColorFade(s32 life, s32 color) {
    s32 shift = 0;

    mStartLife = life;
    if (gSniperMode && gCurrentWeapon == 12) {
        color = ((s32)((((u32)color >> 16) & 0xFF) + ((color & 0xFF00) >> 8) + (color & 0xFF)) >> 2) << 8;
    }
    mStartColor = color;
    __asm__ volatile("mtc2 %0, $30" : : "r"(life));
    __asm__ volatile("nop\n\tnop\n\tmfc2 %0, $31" : : "r"(shift));
    shift = 31 - shift;
    mStartColorFade = ((((color & 0xFF0000) - ((color & 0xFF0000) >> 2)) >> shift) & 0xFF0000) |
                 ((((color & 0xFF00) - ((color & 0xFF00) >> 2)) >> shift) & 0xFF00) |
                 ((((color & 0xFF) - ((color & 0xFF) >> 2)) >> shift) & 0xFF);
}

void ParticleInitDirection(VECTOR32 *dir, s32 range, s32 speed) {
    s32 half = range >> 1;

    mDirBase.vx = dir->vx - half;
    mDirBase.vy = dir->vy - half;
    mDirRange = range >> 8;
    mDirSpeed = speed;
    mDirBase.vz = dir->vz - half;
}

void ParticleInitNegativeDirection(VECTOR32 *dir, s32 range, s32 speed) {
    s32 half = range >> 1;

    mDirBase.vx = -dir->vx - half;
    mDirBase.vy = -dir->vy - half;
    mDirRange = range >> 8;
    mDirSpeed = speed;
    mDirBase.vz = -dir->vz - half;
}
void EGSDisplayBuildPoly3F(void *prim, s32 color, s32 xy0, s32 xy1, s32 xy2);
void EGSDisplayBuildPoly3FT(void *prim, s32 color, s32 xy0, s32 uv0, s32 xy1, s32 uv1, s32 xy2, s32 uv2);
void EGSDisplayBuildLineF(void *prim, s32 color, s32 xy0, s32 xy1);
void EGSDisplayBuildLineG(void *prim, s32 color0, s32 xy0, s32 xy1, s32 color1);
void EGSDisplayAddPoly(void *display, void *prim);

/* Random velocity component: base + random spread, scaled by the direction speed.
 * (The sign test and the value each draw their own random number.) */
#define PARTICLE_RAND_VEL(base)                                                                          \
    ((base) + ((mDirRange & rand()) << 8) >= 0 ? ((base) + ((mDirRange & rand()) << 8)) >> (12 - mDirSpeed) \
                                                : -(-((base) + ((mDirRange & rand()) << 8)) >> (12 - mDirSpeed)))

/* Spawns every particle of g from the emitter/direction/life/color set up by the ParticleInit* calls. */
void ParticleStart(ParticleGroup *g, s32 count) {
    void *display;
    s32 lifeShift;
    void *prim;
    s32 i;
    Particle *p;
    s16 size;
    s32 rand1 = rand() & 1;
    s32 n = count;

    i = g->head;
    g->flags = mStartFlags;
    g->halfLife = mStartLife >> 1;
    g->fade = mStartColorFade;
    lifeShift = rand1 + 2;
    CameraGetDisplay(gCamera, &display);
    while (i >= 0) {
        p = &mParticles[i];
        if (mEmitterMode == 1) {
            p->pos.vx = mEmitterPos.vx + (mEmitterMask.vx & rand());
            p->pos.vy = mEmitterPos.vy + (mEmitterMask.vy & rand());
            p->pos.vz = mEmitterPos.vz + (mEmitterMask.vz & rand());
        } else if (mEmitterMode == 0) {
            p->pos = mEmitterPos;
        } else {
            p->pos.vx = mEmitterPos.vx + (rand() & mEmitterMask.vx) * (mEmitterEnd.vx - mEmitterPos.vx) / mEmitterMask.vx;
            p->pos.vy = mEmitterPos.vy - (mEmitterMask.vy & rand());
            p->pos.vz = mEmitterPos.vz + (((p->pos.vx - mEmitterPos.vx) * mEmitterSlope) >> 8);
        }
        if (mDirRange != 0) {
            p->vel.vx = PARTICLE_RAND_VEL(mDirBase.vx);
            p->vel.vy = (mDirBase.vy + ((mDirRange & rand()) << 8)) << mDirSpeed;
            p->vel.vz = PARTICLE_RAND_VEL(mDirBase.vz);
        } else {
            p->vel.vx = mDirBase.vx >> (12 - mDirSpeed);
            p->vel.vy = mDirBase.vy << mDirSpeed;
            p->vel.vz = mDirBase.vz >> (12 - mDirSpeed);
        }
        p->pos.vx += p->vel.vx;
        p->pos.vy += p->vel.vy >> 12;
        p->pos.vz += p->vel.vz;
        p->state = mStartLife + (n >> lifeShift);
        n--;
        if ((u32)g->drawType < 2) {
            p->color = mStartColor;
            p->angle = rand();
            size = (mStartSizeRange & rand()) - (mStartSizeRange >> 1) + mStartSize;
            p->size = size;
            p->unk5C = (size >> 1) + 0x800;
            p->spin = (mStartAngleRange & rand()) - (mStartAngleRange >> 1);
            prim = p->prim;
            if (g->flags & 0x8000) {
                do {
                    EGSDisplayBuildPoly3FT(prim, mStartColor, 0x190, 0, 0x190, 0, 0x190, 0);
                } while (0);
            } else {
                do {
                    EGSDisplayBuildPoly3F(prim, mStartColor, 0x190, 0x190, 0x190);
                } while (0);
            }
        } else if (g->drawType == 4) {
            EGSTextureCreateSprite(gMultiTextures[1].textures, (EGSSprite *)p->prim, 0x80, 0x80, 0, 0);
            p->color = mStartColor;
            *(s32 *)p->prim &= ~0x40;
            goto next;
        } else if (g->drawType == 2) {
            s32 c = mStartColor;
            /* FAKE: an empty asm that "stores" display keeps combine from merging the color
             * load into `lw a1` (mem_last_set), so sched1 births it after a2 as in the original. */
            __asm__("" : "=m"(display));
            prim = p->prim;
            EGSDisplayBuildLineF(prim, c, 0x190, 0x190);
        } else if (g->drawType == 3) {
            prim = p->prim;
            p->color = mStartColor;
            EGSDisplayBuildLineG(prim, 0, 0x190, 0x190, mStartColor);
        } else {
            goto next;
        }
        do {
            do {
                do {
                    do {
                        EGSDisplayAddPoly(display, prim);
                    } while (0);
                } while (0);
            } while (0);
        } while (0);
    next:
        do {
            do {
                do {
                    do {
                        i = p->next;
                    } while (0);
                } while (0);
            } while (0);
        } while (0);
    }
}

void ParticleInitBreath(void) {
    particleBreathFlag = 1;
}



/* x >> n rounded towards zero */
#define SHIFT_TO_ZERO(x, n) ((x) >= 0 ? (x) >> (n) : -(-(x) >> (n)))

/* A puff of cold breath in front of the head (bone 0) of object id. */
void ParticleBreath(s32 id) {
    VECTOR32 dir;
    VECTOR32 pos;
    GameObjectRuntime *gobj = gameObjectsInfo[id].runtime;
    ParticleGroup *g;
    Particle *p;
    PlayerAnimView *anim;
    s32 side;

    if (id == gPlayerOffset && gSniperMode && gCurrentWeapon == 13) {
        return;
    }
    pos.vx = ((AnimFramesView *)gobj->anim)->frames[0]->pos.vx;
    pos.vy = ((AnimFramesView *)gobj->anim)->frames[0]->pos.vy;
    pos.vz = ((AnimFramesView *)gobj->anim)->frames[0]->pos.vz;
    pos.vy = -pos.vy + 8;
    dir.vx = ((AnimFramesView *)gobj->anim)->frames[0]->m[0][2];
    dir.vy = ((AnimFramesView *)gobj->anim)->frames[0]->m[1][2];
    dir.vz = ((AnimFramesView *)gobj->anim)->frames[0]->m[2][2];
    dir.vy = -dir.vy;
    ParticleInitLifeColorNoInfrared(8, 0x1E1E1E);
    mStartFlags = 0x10;
    g = iParticleExplosion(-1, &pos, 1, 0, -1, 0xFFF, 0);
    if (g != NULL) {
        g->size = 3;
        p = &mParticles[g->head];
        anim = (PlayerAnimView *)gobj->anim;
        if (!(anim->flags0B & 0x20) && anim->unk16 != -1) {
            side = anim->unk16 == 1 ? 0x18 : 0;
        } else {
            side = -0x18;
        }
        g->depthBias = side;
        if (id == gPlayerOffset) {
            g->depthBias = side + 0x1E;
        }
        g->aux = 3;
        p->spin = gMultiTextures[3].count - 1;
        p->vel.vx = -SHIFT_TO_ZERO(dir.vx, 10);
        p->vel.vy = -dir.vy << 2;
        p->vel.vz = -SHIFT_TO_ZERO(dir.vz, 10);
        p->pos.vx = pos.vx + (p->vel.vx << 2);
        p->pos.vy = pos.vy;
        p->pos.vz = pos.vz + (p->vel.vz << 2);
        p->state = (rand() & 7) + 12;
        p->unk60 = p->state;
        EGSTextureSetSpriteTransparency((EGSSprite *)p->prim, 1);
    }
}

void WeaponGetTip(GameObjectRuntime *gobj, VECTOR32 *tip);
s32 EGSMathFIXMul(s32 a, s32 b);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR32 *a, VECTOR32 *b, s32 *dist);

/* GameObjectInfo.flags24 low byte: NPC weapon */
#define GOBJINFO_WEAPON(info) (*(u8 *)&(info)->flags24)
#define GOBJ_WEAPON_IS(g, w)                                                                         \
    ((g)->id != gPlayerOffset ? (GOBJINFO_WEAPON(&gameObjectsInfo[(g)->id]) != 0 &&                   \
                                 GOBJINFO_WEAPON(&gameObjectsInfo[(g)->id]) == (w))                   \
                              : gCurrentWeapon == (w))

/* Frames until a shot from object id reaches target (0 for instant weapons). */
s32 ParticleDamageDelay(s32 id, VECTOR32 *target) {
    VECTOR32 tip;
    VECTOR32 dir;
    s32 dist;
    GameObjectRuntime *gobj;
    EGSFrame *gun;
    s32 delay;

    if (gSniperMode && id == gPlayerOffset && (gCurrentWeapon == 12 || gCurrentWeapon == 13 || gCurrentWeapon == 18)) {
        return 0;
    }
    gobj = gameObjectsInfo[id].runtime;
    if (gobj->npcState == 1 || gobj->npcState == 2) {
        WeaponGetTip(gobj, &tip);
    } else {
        if (GOBJ_TYPE(gobj->id) != 3) {
            return 0;
        }
        gun = ((AnimFramesView *)gobj->anim)->frames[4];
        tip.vx = gun->pos.vx;
        tip.vy = gun->pos.vy;
        tip.vz = gun->pos.vz;
        tip.vy = -tip.vy;
        dir.vx = gun->m[0][2];
        dir.vy = gun->m[1][2];
        dir.vz = gun->m[2][2];
        dir.vy = -dir.vy;
        dir.vx = EGSMathFIXMul(dir.vx, 0x100);
        dir.vy = EGSMathFIXMul(dir.vy, 0x100);
        dir.vz = EGSMathFIXMul(dir.vz, 0x100);
        tip.vx += dir.vx;
        tip.vy += dir.vy;
        tip.vz += dir.vz;
    }
    EGSGeometry_GetFuzzyDistancePoint2Point(&tip, target, &dist);
    if (!GOBJ_WEAPON_IS(gobj, 16)) {
        delay = (dist - 0x200) >> 9;
    } else {
        delay = dist >> 7;
    }
    if (delay < 0) {
        delay = 0;
    }
    return delay;
}

void ParticleTaserRetract(void) {
    if (particleTaserState != 3) {
        particleTaserState = 3;
        if (mPointLights[0].on) {
            EGSDisplayPointSourceOff(&mPointLights[0]);
        }
    }
}

void ParticleTaserSetTarget(s32 arg0, s32 target) {
    if (target < 0) {
        mTaserTargetBone = 13;
    } else {
        mTaserTargetBone = target;
    }
}

void ParticleTaserGetDestination(GameObjectRuntime *target, VECTOR32 *out) {
    s16 tmp[4];

    if (mTaserFromSniper) {
        *out = *SniperGetTarget(tmp);
    } else if (target != NULL) {
        out->vx = ((AnimFramesView *)target->anim)->frames[mTaserTargetBone]->pos.vx;
        out->vy = ((AnimFramesView *)target->anim)->frames[mTaserTargetBone]->pos.vy;
        out->vz = ((AnimFramesView *)target->anim)->frames[mTaserTargetBone]->pos.vz;
        out->vy = -out->vy;
    } else {
        *out = ((TargetPosView *)mTaserShooter->target)->pos;
    }
}


void WeaponGetTip(GameObjectRuntime *gobj, VECTOR32 *tip);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR32 *a, VECTOR32 *b, s32 *dist);

/* Fires the taser wire from the player's gun at the taser target (or at pos when there is none). */
void ParticleTaser(VECTOR32 *pos) {
    VECTOR32 dir;
    VECTOR32 dest;
    s32 dist;
    GameObjectRuntime *target = NULL;
    ParticleGroup *g;

    if (gTaserGobjID >= 0) {
        target = gameObjectsInfo[gTaserGobjID].runtime;
    }
    WeaponGetTip(gObjPlayer, &mWireStart);
    mTaserShooter = gObjPlayer;
    mTaserFromSniper = gSniperMode;
    if (target != NULL) {
        dest.vx = ((AnimFramesView *)target->anim)->frames[mTaserTargetBone]->pos.vx;
        dest.vy = ((AnimFramesView *)target->anim)->frames[mTaserTargetBone]->pos.vy;
        dest.vz = ((AnimFramesView *)target->anim)->frames[mTaserTargetBone]->pos.vz;
        dest.vy = -dest.vy;
    } else {
        dest = *pos;
    }
    dir.vx = mWireStart.vx - dest.vx;
    dir.vy = mWireStart.vy - dest.vy;
    dir.vz = mWireStart.vz - dest.vz;
    GTEMath_VectorNormal(&dir, &dir);
    EGSGeometry_GetFuzzyDistancePoint2Point(&mWireStart, &dest, &dist);
    if (dist > 0xA00) {
        mWireSag = 0x80;
    } else {
        mWireSag = dist / 20;
    }
    mWireDir.vx = -dir.vx >> 4;
    mWireDir.vy = -dir.vy >> 4;
    mWireDir.vz = -dir.vz >> 4;
    mWireLength = dist >> 8;
    if (mWireLength < 0) {
        mWireLength = 0;
    }
    mWireSegmentsFlying = mWireLength;
    ParticleInitEmitterPoint(&dest);
    ParticleInitLifeColor(1, 0xFFFFFF);
    ParticleInitDirection(&mWireDir, 0, 0);
    g = ParticlePoolAllocate(32, NULL);
    if (g != NULL) {
        g->size = 10;
        g->updateType = 6;
        g->aux = 0;
        g->wind = 0;
        g->drawType = 3;
        ParticleStart(g, 32);
        g->count = 0;
        g->depthBias = -5;
        mWireEnd = mWireStart;
        particleTaserState = 1;
        mWireGroup = g;
        EGSFrameSetPosition(mPointLights[0].frame, 0, &mWireStart);
        EGSDisplayPointSourceParams(&mPointLights[0], 100, 0xFF0000);
        if (!mPointLights[0].on) {
            EGSDisplayPointSourceOn(&mPointLights[0]);
        }
    }
    mTaserTargetInfo60 = ((TargetInfo *)gObjPlayer->target)->unk60;
}


/* EGS display wrapper around a PsyQ LINE_G2 (Particle.prim) */
typedef struct EGSLineG2 {
    /* 0x00 */ void *link;
    /* 0x04 */ s32 depth;
    /* 0x08 */ u32 tag;
    /* 0x0C */ s32 rgbc0; /* r0 g0 b0 code */
    /* 0x10 */ s32 xy0;
    /* 0x14 */ s32 rgb1;
    /* 0x18 */ s32 xy1;
} EGSLineG2;

void NPCSoundGobj(s32 arg0, s32 from, void *pos, s32 arg3);

/* `next` is block-local to the while body so its pseudo is numbered after the function-level ones, which puts
 * its spill slot at 0xC8 (the original skips 0xC0). Locals are declared in the original's spill-slot order. */
/* Animates the taser wire: flies out segment by segment, then sways and crackles until retracted. */
void ParticleUpdateTaser(ParticleGroup *unused) {
    VECTOR32 screen;
    VECTOR32 pos;
    VECTOR32 cur;
    VECTOR32 step;
    VECTOR32 dir;
    s32 bright = 100;
    s32 prev = 0;
    GameObjectRuntime *target = NULL;
    s32 bx;
    s32 by;
    s32 bz;
    s32 angle;
    s32 angleStep;
    s32 sag;
    s32 phaseStep;
    s32 i = 0;
    s32 idx;
    Particle *p;
    EGSLineG2 *line;
    s32 swing;
    s32 phase;
    s32 phase2;
    s32 amp;
    s32 a;
    s32 c;
    s32 e;
    s32 c2;
    s32 c3;
    s32 u;
    s32 t2;
    s32 flag;
    s32 floor;
    s32 count;
    ParticleGroup *g;

    if (particleTaserState != 3 && mTaserShooter->healthInfo->health <= 0) {
        particleTaserState = 3;
    }
    if (gTaserGobjID >= 0) {
        target = gameObjectsInfo[gTaserGobjID].runtime;
    }
    ParticleTaserGetDestination(target, &mWireEnd);
    dir.vx = mWireStart.vx - mWireEnd.vx;
    dir.vy = mWireStart.vy - mWireEnd.vy;
    dir.vz = mWireStart.vz - mWireEnd.vz;
    GTEMath_VectorNormal(&dir, &dir);
    mWireDir.vx = -dir.vx >> 4;
    mWireDir.vy = -dir.vy >> 4;
    mWireDir.vz = -dir.vz >> 4;
    EGSDisplayPointSourceParams(&mPointLights[0], rand() % 64 + 0x5A, ((rand() & 0x7F) + 0x7F) << 16);
    idx = mWireGroup->head;
    cur = mWireStart;
    if (mWireSegmentsFlying > 0) {
        mWireSegmentsFlying--;
        pos.vx = mWireStart.vx + mWireDir.vx * (mWireLength - mWireSegmentsFlying);
        pos.vy = mWireStart.vy + mWireDir.vy * (mWireLength - mWireSegmentsFlying);
        pos.vz = mWireStart.vz + mWireDir.vz * (mWireLength - mWireSegmentsFlying);
        angle = 0x200;
        c = mWireSag;
        t2 = c * 2;
        __asm__("" : "=r"(t2) : "0"(t2));
        sag = t2;
        mWireSwingAmplitude = 0;
        mWireSwingPhase = 0;
        mWireSagAmplitude = sag;
        mWireSagStart = sag;
        mWireEnd = pos;
        angleStep = ((mWireLength - mWireSegmentsFlying) << 5) / mWireLength;
        swing = 0;
        if (particleTaserState == 3) {
            mWireSegmentsFlying = 0;
        } else if (mWireSegmentsFlying <= 0) {
            mWireSwingAmplitude = c;
            if (!(rand() & 1)) {
                mWireSwingAmplitude = -mWireSwingAmplitude;
            }
            particleTaserState = 2;
            NPCSoundGobj(1, gPlayerOffset, &mWireEnd, 0x1E0);
        }
    } else {
        if (particleTaserState == 1) {
            particleTaserState = 2;
            NPCSoundGobj(1, gPlayerOffset, &mWireEnd, 0x1E0);
        }
        angle = 0x200;
        pos.vx = mWireEnd.vx;
        pos.vy = mWireEnd.vy;
        pos.vz = mWireEnd.vz;
        angleStep = 0x20;
        if (mWireSagAmplitude > 0) {
            mWireSagAmplitude -= mWireSagAmplitude >> 4;
        }
        if (mWireSwingAmplitude > 0) {
            mWireSwingAmplitude -= mWireSagAmplitude >> 4;
        }
        sag = (mWireSagAmplitude * rsin(mWireSwingPhase)) >> 12;
        swing = (mWireSwingAmplitude * rsin(mWireSwingPhase)) >> 12;
        mWireSwingPhase += ((mWireSag >> 1) << 12) / 360;
    }
    phase2 = (gSystemTick & 0x7F) * (0x80 - mWireSag / 2);
    phaseStep = ((mWireSag >> 2) << 12) / 360;
    phase = phase2;
    step.vx = (pos.vx - mWireStart.vx) / 32;
    step.vy = (pos.vy - mWireStart.vy) / 32;
    step.vz = (pos.vz - mWireStart.vz) / 32;
    bx = cur.vx;
    by = cur.vy;
    bz = cur.vz;
    while (idx >= 0) {
        s32 next;
        p = &mParticles[idx];
        next = p->next;
        if (particleTaserState == 3) {
            if (--p->state == 0) {
                ParticleFree(mWireGroup, p, prev, idx);
                mWireSwingAmplitude = 0x100;
            } else {
                prev = idx;
            }
        }
        if (p->state != PARTICLE_FREE) {
            line = (EGSLineG2 *)p->prim;
            if (i < 8) {
                amp = swing / (8 - i);
            } else {
                amp = swing;
            }
            __asm__("" : "=r"(line) : "0"(line));
            __asm__("" : : "r"(amp));
            pos = cur;
            angle += angleStep;
            bx += step.vx;
            by += step.vy;
            bz += step.vz;
            cur.vx = bx + ((amp / 16) * rsin(phase) >> 12);
            cur.vz = bz + ((amp / 16) * rcos(phase) >> 12);
            a = (sag * (rsin(angle) - rsin(0x200))) >> 12;
            c3 = (amp * rsin(phase2)) >> 12;
            cur.vy = by + (a + c3 / 16);
            e = a + c3;
            __asm__("" : "=r"(e) : "0"(e));
            phase += phaseStep * 2;
            phase2 += phaseStep;
            c2 = (bright << 16) + (bright << 8) + bright;
            if (c2 & 0xFF000000) {
                line->rgbc0 = (c2 & 0xFFFFFF) | 0x50000000;
            } else {
                line->rgbc0 = c2 | 0x50000000;
            }
            if (e <= 0) {
                bright = (e >> 1) + 100;
            } else {
                bright = e + 100;
                if (bright > 200) {
                    bright = 255;
                }
            }
            if (bright < 0) {
                bright = 0;
            }
            line->rgb1 = (bright << 16) + (bright << 8) + bright;
            EGSDisplayTransformWorldToScreen(&pos, &screen);
            if (screen.vz > 0) {
                line->xy0 = (u16)screen.vx - (screen.vy << 16);
                EGSDisplayTransformWorldToScreen(&cur, &screen);
                if (screen.vz > 0) {
                    line->xy1 = (u16)screen.vx - (screen.vy << 16);
                    c2 = (screen.vz >> 2) - (screen.vz >> 4);
                    u = mWireGroup->depthBias - 16;
                    c2 += u;
                    if (c2 >= 0) {
                        line->depth = c2;
                    } else {
                        line->depth = 0;
                    }
                } else {
                    line->xy0 = line->xy1 = 0x04000400;
                }
            } else {
                line->xy0 = line->xy1 = 0x04000400;
            }
            prev = idx;
        }
        i++;
        idx = next;
    }
    if (mWireGroup->head < 0) {
        particleTaserState = 0;
        return;
    }
    if (particleTaserState == 2) {
        if (target != NULL) {
            flag = gSystemTick & 1;
        } else {
            flag = mWireSag > 0x40;
        }
        if (mTaserTargetInfo60 != 25) {
            if (!flag) {
                g = ParticleHitWall(-1, &cur, &step, 0xFFC8C8);
            } else {
                VECTOR32 zero = mOriginVector;

                if (target != NULL) {
                    floor = mWireEnd.vy - 0x60;
                    if (mDefaultFloorY < floor) {
                        floor = mDefaultFloorY;
                    }
                    count = (rand() & 1) + 1;
                } else {
                    floor = mDefaultFloorY;
                    count = (rand() & 3) + 3;
                }
                mStartFlags = 0x40;
                ParticleInitEmitterPoint(&mWireEnd);
                ParticleInitLifeColorFade(0x18, 0xFFC8C8);
                ParticleInitDirection(&zero, 0x7FF, 0);
                g = ParticlePoolAllocate(count, NULL);
                if (g == NULL) {
                    return;
                }
                g->size = 3;
                g->wind = -0x2916;
                g->aux = floor;
                g->updateType = 10;
                g->drawType = 0;
                ParticleStart(g, count);
            }
            if (g != NULL) {
                g->depthBias = -5;
                g->maxSize = 3;
            }
        }
    }
}




/* Ambient light of the object's sector (GameObjectAnim 0x1C) */
typedef struct AnimLightView {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ s16 r;
    /* 0x06 */ s16 g;
    /* 0x08 */ s16 b;
} AnimLightView;

/* View of GameObjectAnim with the light and per-bone frames. */
typedef struct FootAnimView {
    /* 0x00 */ u8 unk00[0xC];
    /* 0x0C */ EGSFrame *frame;
    /* 0x10 */ u8 unk10[8];
    /* 0x18 */ EGSFrame **frames;
    /* 0x1C */ AnimLightView *light;
} FootAnimView;

#define GOBJINFO_FLAGS(info) (*(u32 *)&(info)->flags24)
/* Weapon held by gobj: an NPC's from its placement data, else the player's current one */
#define GOBJ_NPC_WEAPON(gobj)                                                                   \
    ((gobj)->npc != NULL                                                                        \
         ? (GOBJINFO_WEAPON(&gameObjectsInfo[(gobj)->id])                                       \
                ? GOBJINFO_WEAPON(&gameObjectsInfo[(gobj)->id])                                 \
            : (GOBJINFO_FLAGS(&gameObjectsInfo[(gobj)->id]) & 0x3000) == 0x1000 ? 19            \
            : (GOBJINFO_FLAGS(&gameObjectsInfo[(gobj)->id]) & 0x3000) == 0x2000 ? 20            \
                                                                                 : 0)           \
         : gCurrentWeapon)

/* callee-saved register assignment and some load scheduling differ (630 vs 634 insns) */
/* FAKE register steering (global.c priorities + sched.c): `light` is pinned to $20 (id's reg) and is set
 * twice (clamp, then light9 >> 8 before the third rand); steps stays a pseudo and four empty asm uses
 * at the end lift its priority above light9 (steps s5, light9 s6); the sum / rate temps are split.
 * `pa = p->prim` in $4 pins the a0 arg move: sched1 boosts a single-set birthing insn (the prim
 * addiu) to max priority, which put it after `sra c`; the original has addiu, move a0, sra. */
/* A tracer line from gobj's gun to target (every few NPC shots), and an ejected shell for the player. */
void ParticleTracer(GameObjectRuntime *gobj, VECTOR32 *target) {
    void *display;
    s32 dist;
    s32 id;
    s32 steps;
    s32 shots;
    s32 rate;
    ParticleGroup *g;
    Particle *line;
    Particle *p;
    void *prim;
    FootAnimView *anim;
    register s32 light __asm__("$20");
    s32 tmp;
    s32 light9;
    s32 floor;
    s32 c;
    s32 sd;
    VECTOR32 *fd;

    id = gobj->id;
    if (gSniperMode && id == gPlayerOffset && (gCurrentWeapon == 12 || gCurrentWeapon == 13 || gCurrentWeapon == 18)) {
        return;
    }
    CameraGetDisplay(gCamera, &display);
    if ((gobj->npcState == 1 || gobj->npcState == 2) && *(s32 *)gobj->anim != 0) {
        WeaponGetTip(gobj, &mGunTip);
    } else if (GOBJ_TYPE(id) == 3) {
        VECTOR32 dir;
        EGSFrame *gun;

        gun = ((AnimFramesView *)gobj->anim)->frames[4];
        mGunTip.vx = gun->pos.vx;
        mGunTip.vy = gun->pos.vy;
        mGunTip.vz = gun->pos.vz;
        mGunTip.vy = -mGunTip.vy;
        dir.vx = gun->m[0][2];
        dir.vy = gun->m[1][2];
        dir.vz = gun->m[2][2];
        dir.vy = -dir.vy;
        dir.vx = EGSMathFIXMul(dir.vx, 0x100);
        dir.vy = EGSMathFIXMul(dir.vy, 0x100);
        dir.vz = EGSMathFIXMul(dir.vz, 0x100);
        mGunTip.vx += dir.vx;
        mGunTip.vy += dir.vy;
        mGunTip.vz += dir.vz;
    } else {
        return;
    }
    mShotDir.vx = mGunTip.vx - target->vx;
    mShotDir.vy = mGunTip.vy - target->vy;
    mShotDir.vz = mGunTip.vz - target->vz;
    GTEMath_VectorNormal(&mShotDir, &mShotDir);
    EGSGeometry_GetFuzzyDistancePoint2Point(&mGunTip, target, &dist);
    mShotDir.vx = -mShotDir.vx >> 3;
    mShotDir.vy = -mShotDir.vy >> 3;
    mShotDir.vz = -mShotDir.vz >> 3;
    steps = (dist - 0x200) >> 9;
    if (gobj->npc != NULL) {
        shots = __builtin_abs(NPC_OF(gobj)->shots);
        rate = gWeaponInfo[GOBJ_NPC_WEAPON(gobj)].flags >> 11;
        rate &= 7;
    } else {
        rate = gWeaponInfo[gCurrentWeapon].flags >> 11;
        rate &= 7;
        shots = NPC_OF(gobj)->shots; /* NULL here */
    }
    if (steps >= 0 && id != gPlayerOffset && rate > 0 && shots % rate == 0) {
        g = ParticlePoolAllocate(1, mLastTracerGroup);
        if (g != NULL) {
            g->updateType = 5;
            g->drawType = 3;
            line = &mParticles[g->head];
            line->vel.vx = mShotDir.vx;
            line->vel.vy = mShotDir.vy << 12;
            line->vel.vz = mShotDir.vz;
            mLastTracerGroup = g;
            g->depthBias = 0;
            mGunTip.vx = target->vx - steps * mShotDir.vx;
            mGunTip.vy = target->vy - steps * mShotDir.vy;
            mGunTip.vz = target->vz - steps * mShotDir.vz;
            line->wx = mGunTip.vx - mShotDir.vx;
            line->wy = mGunTip.vy - mShotDir.vy;
            line->wz = mGunTip.vz - mShotDir.vz;
            line->state = steps + 2;
            line->pos = mGunTip;
            line->color = 0x96C8;
            prim = line->prim;
            if (gSniperMode && gCurrentWeapon == 12) {
                line->color = 0x9600;
            }
            EGSDisplayBuildLineG(prim, 0, 0x190, 0x190, line->color);
            EGSDisplayAddPoly(display, prim);
        }
    }
    if (id == gPlayerOffset && mParticlesInUse + 24 < 0x78 && !(gSniperMode && gCurrentWeapon == 12)) {
        anim = (FootAnimView *)gobj->anim;
        c = anim->light->r + anim->light->g + anim->light->b;
        light = c >> 1;
        if (light > 0x1000) {
            light = 0x1000;
        }
        {
            GOBJ_MATRIX mat; /* the shell bone's rotation, y flipped */

            fd = &mGunTip;
            fd->vx = anim->frames[8]->pos.vx;
            fd->vy = ((FootAnimView *)gobj->anim)->frames[8]->pos.vy;
            fd->vz = ((FootAnimView *)gobj->anim)->frames[8]->pos.vz;
            fd->vy = -fd->vy + 8;
            mat.m[0][0] = ((FootAnimView *)gobj->anim)->frames[8]->m[0][0];
            mat.m[0][1] = -((FootAnimView *)gobj->anim)->frames[8]->m[0][1];
            mat.m[0][2] = ((FootAnimView *)gobj->anim)->frames[8]->m[0][2];
            mat.m[1][0] = -((FootAnimView *)gobj->anim)->frames[8]->m[1][0];
            mat.m[1][1] = ((FootAnimView *)gobj->anim)->frames[8]->m[1][1];
            mat.m[1][2] = -((FootAnimView *)gobj->anim)->frames[8]->m[1][2];
            mat.m[2][0] = ((FootAnimView *)gobj->anim)->frames[8]->m[2][0];
            mat.m[2][1] = -((FootAnimView *)gobj->anim)->frames[8]->m[2][1];
            mat.m[2][2] = ((FootAnimView *)gobj->anim)->frames[8]->m[2][2];
            mShotDir.vx = mat.m[0][1];
            mShotDir.vy = mat.m[1][1];
            mShotDir.vz = mat.m[2][1];
        }
        mShotDir.vx = -mShotDir.vx;
        mShotDir.vy = -mShotDir.vy;
        mShotDir.vz = -mShotDir.vz;
        tmp = mShotDir.vz << 3;
        light9 = light * 9;
        mShotDir.vy = (rand() & 0x1FFF) | 0x8000;
        mShotDir.vz = (rand() & 0x1FFF) - (mShotDir.vx << 3);
        light = light9 >> 8;
        mShotDir.vx = tmp + (rand() & 0x1FFF);
        g = ParticlePoolAllocate(1, mLastShellGroup);
        if (g != NULL) {
            VECTOR32 hand;
            register void *pa __asm__("$4");

            p = &mParticles[g->head];
            hand.vx = ((FootAnimView *)gobj->anim)->frames[7]->pos.vx;
            hand.vy = ((FootAnimView *)gobj->anim)->frames[7]->pos.vy;
            hand.vz = ((FootAnimView *)gobj->anim)->frames[7]->pos.vz;
            hand.vy = -hand.vy;
            mLastShellGroup = g;
            floor = mDefaultFloorY;
            if (hand.vy + 0x20 < floor) {
                floor = hand.vy + 0x20;
            }
            g->wind = -0x2000;
            g->updateType = 7;
            g->aux = floor;
            g->drawType = 2;
            p->pos = *fd;
            p->state = 60;
            p->vel.vx = mShotDir.vx >> 12;
            p->vel.vy = mShotDir.vy;
            p->vel.vz = mShotDir.vz >> 12;
            p->angle = rand() & 0x7FF;
            p->spin = 0x100;
            p->unk60 = 7;
            pa = p->prim;
            c = light9 >> 10;
            EGSDisplayBuildLineF(pa, (c << 16) + ((light - c) << 8) + light, 0x190, 0x190);
            EGSDisplayAddPoly(display, p->prim);
        }
    }
    __asm__("" : : "r"(steps)); __asm__("" : : "r"(steps)); __asm__("" : : "r"(steps)); __asm__("" : : "r"(steps));
}

static const VECTOR32 mOriginVector = { 0, 0, 0, 0 };

static const VECTOR32 mUpVector = { 0, 0x1000, 0, 0 };

#define BONE_LEFT_FOOT 1
#define BONE_RIGHT_FOOT 7

/* Two splashes kicked sideways from the player's foot (right when foot != 0). */
void ParticleFootSplash(s32 foot) {
    VECTOR32 pos;
    VECTOR32 dir = mUpVector;
    VECTOR32 mask = {15, 0, 15};
    FootAnimView *anim;
    ParticleGroup *g;
    s32 light;
    s32 color;
    s32 bone;
    s32 tmp;

    if (mParticlesInUse + 16 < 0x78) {
        anim = (FootAnimView *)gObjPlayer->anim;
        light = (anim->light->r + anim->light->g + anim->light->b) >> 1;
        if (light > 0x1000) {
            light = 0x1000;
        }
        light = (light >> 6) + 0x40;
        color = ((light + (light >> 2)) << 16) + (light << 8) + light;
        bone = BONE_LEFT_FOOT;
        if (foot) {
            bone = BONE_RIGHT_FOOT;
        }
        pos.vx = anim->frames[bone]->pos.vx;
        pos.vy = ((FootAnimView *)gObjPlayer->anim)->frames[bone]->pos.vy;
        pos.vz = ((FootAnimView *)gObjPlayer->anim)->frames[bone]->pos.vz;
        pos.vy = -pos.vy;
        pos.vy = mDefaultFloorY; /* the foot height is overridden by the floor */
        ParticleInitAngle(0x555, 0, 0xFF);
        ParticleInitLifeColorFade(8, color);
        dir.vx = ((FootAnimView *)gObjPlayer->anim)->frame->m[0][2];
        dir.vy = ((FootAnimView *)gObjPlayer->anim)->frame->m[1][2];
        dir.vz = ((FootAnimView *)gObjPlayer->anim)->frame->m[2][2];
        dir.vy = -dir.vy;
        tmp = dir.vx;
        dir.vx = dir.vz;
        dir.vz = -tmp;
        mStartFlags = 0x688;
        dir.vy = (gObjPlayer->cas->flags & 8) ? 0x200 : 0x100;
        pos.vx += dir.vx >> 9;
        pos.vz += dir.vz >> 9;
        ParticleInitEmitterMask(&pos, &mask);
        ParticleInitDirection(&dir, 0x7FF, 3);
        g = ParticlePoolAllocate(8, NULL);
        if (g != NULL) {
            g->size = 2;
            g->wind = -0x2916;
            g->updateType = 8;
            g->drawType = 3;
            g->aux = mDefaultFloorY;
            ParticleStart(g, 8);
            g->depthBias = -10;
        }
        dir.vx = -dir.vx;
        dir.vz = -dir.vz;
        pos.vx += dir.vz >> 8;
        pos.vz += dir.vx >> 8;
        ParticleInitEmitterMask(&pos, &mask);
        ParticleInitDirection(&dir, 0x7FF, 3);
        g = ParticlePoolAllocate(8, NULL);
        if (g != NULL) {
            g->size = 2;
            g->wind = -0x2916;
            g->updateType = 8;
            g->drawType = 3;
            g->aux = mDefaultFloorY;
            ParticleStart(g, 8);
            g->depthBias = -10;
        }
    }
}

/* View of GameObjectHealth past health. */
typedef struct HealthView {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ s16 health;
    /* 0x0A */ u8 unk0A[2];
    /* 0x0C */ s16 unk0C;
} HealthView;

/* Blood (and dust or a floor splash) where object id was hit. */
ParticleGroup *ParticleHitGobj(s32 arg0, s32 id, VECTOR32 *pos, VECTOR32 *normal) {
    VECTOR32 n;
    VECTOR32 at;
    VECTOR32 view;
    GameObjectRuntime *gobj = gameObjectsInfo[id].runtime;
    s32 behind = 0;
    PlayerAnimView *anim;
    ParticleGroup *g;
    ParticleGroup *g2;
    s32 side;
    s32 update;
    s32 draw;
    s32 unk0C;

    if (gSniperMode && id == gPlayerOffset) {
        return NULL;
    }
    anim = (PlayerAnimView *)gobj->anim;
    if (!(anim->flags0B & 0x20) && anim->unk16 != -1) {
        side = anim->unk16 == 1 ? 0x18 : 0;
    } else {
        side = -0x18;
    }
    GTEMath_VectorNormal(normal, &n);
    at.vx = pos->vx + (n.vx >> 10);
    at.vy = pos->vy + (n.vy >> 10);
    at.vz = pos->vz + (n.vz >> 10);
    ParticleInitEmitterPoint(&at);
    ParticleInitAngle(0x555, 0, 0xFF);
    ParticleInitLifeColorFade(15, 0xC8);
    if (id == gPlayerOffset) {
        view.vx = (*(EGSFrame **)*gCamera)->m[0][2];
        view.vy = (*(EGSFrame **)*gCamera)->m[1][2];
        view.vz = (*(EGSFrame **)*gCamera)->m[2][2];
        view.vy = -view.vy;
        behind = 8;
        if (n.vx * view.vx + n.vz * view.vz > 0) {
            side += 0x32;
        } else {
            side -= 0x14;
        }
    }
    mStartFlags = behind | 0x10430;
    ParticleInitDirection(&n, 0x1FFF, 1);
    g = ParticlePoolAllocate(20, NULL);
    if (g != NULL) {
        g->size = 8;
        g->wind = -0x400;
        g->updateType = update = 8;
        g->drawType = draw = 3;
        g->aux = mDefaultFloorY;
        ParticleStart(g, 20);
        if (arg0 >= 0) {
            g->gobjId = id;
            if (id != gPlayerOffset) {
                unk0C = ((HealthView *)gobj->healthInfo)->unk0C;
                g->depthBias = side;
                if (unk0C < 0x33 && unk0C < ((HealthView *)gobj->healthInfo)->health) {
                    return g;
                }
                if (mDefaultFloorY < at.vy) {
                    ParticleInitLifeColor(12, 0xC8);
                    mStartFlags = 0x10490;
                    ParticleInitDirection(&n, 0x7FFF, 0);
                    g2 = ParticlePoolAllocate(8, NULL);
                    if (g2 != NULL) {
                        g2->size = 3;
                        g2->wind = -0x148B;
                        g2->updateType = update;
                        g2->drawType = draw;
                        g2->aux = mDefaultFloorY;
                        ParticleStart(g2, 8);
                        g2->depthBias = side;
                        g2->gobjId = id;
                    }
                }
            } else {
                g->depthBias = side;
                if (!(gobj->cas->flags & 2)) {
                    return g;
                }
                ParticleInitEmitterPoint(&at);
                ParticleInitAngle(0x555, 0, 0xFF);
                ParticleInitLifeColorFade(8, 0x80);
                mStartFlags = 0x20228;
                ParticleInitDirection(&n, 0x1FF, 0);
                g2 = ParticlePoolAllocate(6, NULL);
                if (g2 != NULL) {
                    g2->size = 6;
                    g2->wind = -0x10;
                    g2->aux = 0;
                    g2->updateType = 10;
                    g2->drawType = 0;
                    ParticleStart(g2, 6);
                    g2->depthBias = side;
                    g2->gobjId = id;
                }
            }
        }
    }
    return g;
}

/* Sparks (and dust when the object is in CAS state 2) off object id's flak jacket. */
ParticleGroup *ParticleHitFlakJacket(s32 arg0, s32 id, VECTOR32 *pos, VECTOR32 *normal) {
    VECTOR32 at;
    VECTOR32 n;
    VECTOR32 view;
    GameObjectRuntime *gobj = gameObjectsInfo[id].runtime;
    s32 behind = 0;
    PlayerAnimView *anim;
    ParticleGroup *g;
    ParticleGroup *dust;
    s32 side;

    if (gSniperMode && id == gPlayerOffset) {
        return NULL;
    }
    GTEMath_VectorNormal(normal, &n);
    at.vx = pos->vx + (n.vx >> 10);
    at.vy = pos->vy + (n.vy >> 10);
    at.vz = pos->vz + (n.vz >> 10);
    ParticleInitEmitterPoint(&at);
    ParticleInitAngle(0x555, 0, 0xFF);
    ParticleInitLifeColorFade(8, 0x406080);
    anim = (PlayerAnimView *)gobj->anim;
    if (!(anim->flags0B & 0x20) && anim->unk16 != -1) {
        side = anim->unk16 == 1 ? 0x18 : 0;
    } else {
        side = -0x18;
    }
    if (id == gPlayerOffset) {
        view.vx = (*(EGSFrame **)*gCamera)->m[0][2];
        view.vy = (*(EGSFrame **)*gCamera)->m[1][2];
        view.vz = (*(EGSFrame **)*gCamera)->m[2][2];
        view.vy = -view.vy;
        behind = 8;
        if (n.vx * view.vx + n.vz * view.vz > 0) {
            side += 0x32;
        } else {
            side -= 0x14;
        }
    }
    mStartFlags = behind | 0x10420;
    ParticleInitDirection(&n, 0x1FFF, 2);
    g = ParticlePoolAllocate(8, NULL);
    if (g != NULL) {
        g->size = 5;
        g->wind = -0x40;
        g->updateType = 8;
        g->aux = 0;
        g->drawType = 3;
        ParticleStart(g, 8);
        if (arg0 >= 0) {
            g->gobjId = id;
            g->maxSize = 3;
            g->depthBias = side;
            if (!(gobj->cas->flags & 2)) {
                return g;
            }
            ParticleInitEmitterPoint(&at);
            ParticleInitAngle(0x555, 0, 0xFF);
            ParticleInitLifeColorFade(5, 0x808080);
            mStartFlags = behind | 0x20220;
            ParticleInitDirection(&n, 0x1FF, 0);
            dust = ParticlePoolAllocate(6, NULL);
            if (dust != NULL) {
                dust->size = 6;
                dust->wind = -0x10;
                dust->aux = 0;
                dust->updateType = 10;
                dust->drawType = 0;
                ParticleStart(dust, 6);
                dust->depthBias = side;
                dust->gobjId = id;
            }
        }
    }
    return g;
}


ParticleGroup *iParticleExplosion(s32 unused, VECTOR32 *pos, s32 count, s32 type, s32 id, s32 size, s32 range) {
    VECTOR32 mask;
    VECTOR32 cam;
    VECTOR32 dir = mOriginVector;
    ParticleGroup *g;
    Particle *p;
    s32 i;
    s32 next;
    s32 base;
    s32 mode;
    s32 scale;
    s32 size64;

    cam.vx = (*(EGSFrame **)*gCamera)->pos.vx;
    cam.vy = (*(EGSFrame **)*gCamera)->pos.vy;
    cam.vz = (*(EGSFrame **)*gCamera)->pos.vz;
    cam.vy = -cam.vy;
    if (id < 0) {
        dir.vx = pos->vx - cam.vx;
        dir.vy = pos->vy - cam.vy;
        dir.vz = pos->vz - cam.vz;
        GTEMath_VectorNormal(&dir, &dir);
        range = 0x3FF;
        dir.vx = -dir.vx >> 5;
        dir.vy = -dir.vy >> 5;
        dir.vz = -dir.vz >> 5;
    }
    size64 = size << 6;
    mask.vz = mask.vy = mask.vx = (size64 - size) >> 12;
    ParticleInitEmitterMask(pos, &mask);
    ParticleInitDirection(&dir, range, 0);
    g = ParticlePoolAllocate(count, NULL);
    if (g != NULL) {
        g->size = 0x80;
        g->wind = -size << 8;
        g->aux = 0;
        g->updateType = 1;
        g->drawType = 4;
        ParticleStart(g, count);
        i = g->head;
        scale = (size64 + (size << 5)) >> 12;
        g->size = scale;
        g->unk25 = 0;
        if (type == 0) {
            if (id < 0) {
                g->aux = 2;
                base = gMultiTextures[2].count - 1;
            } else {
                g->aux = 2;
                base = gMultiTextures[2].count - 5;
            }
            mode = 1;
        } else {
            if (type == 3) {
                g->aux = 1;
                base = gMultiTextures[1].count - 1;
                mode = 1;
                g->wind = 0;
            } else {
                g->aux = type == 1 ? 3 : 4;
                base = gMultiTextures[g->aux].count - 1;
                mode = 3;
            }
        }
        for (; i >= 0; i = next) {
            p = &mParticles[i];
            next = p->next;
            if (p->pos.vy < pos->vy) {
                p->pos.vy = pos->vy * 2 - p->pos.vy;
            }
            p->vel.vy = p->vel.vy < 0 ? -p->vel.vy : p->vel.vy;
            p->state = (rand() & 7) + base;
            p->unk60 = p->state;
            EGSTextureSetSpriteTransparency((EGSSprite *)p->prim, mode);
            p->spin = base;
            p->angle = g->aux;
        }
        g->x = mEmitterPos.vx;
        g->y = mEmitterPos.vy;
        g->z = mEmitterPos.vz;
        g->id = id;
        g->fade = 0;
    }
    return g;
}

ParticleGroup *ParticleExplosion(s32 id, VECTOR32 *pos, s32 unused, s32 size, s32 big) {
    VECTOR32 v;
    ParticleGroup *g;
    s32 objId;
    s32 onObject = 0;
    s32 count;
    s32 i;

    objId = id;
    if (id == GOBJ_ID_666) {
        objId = -1;
    }
    ParticleInitLifeColorNoInfrared(16, 0x808080);
    mStartFlags = 16;
    count = 1;
    if (big) {
        count = 3;
    }
    if (objId >= 0 && GOBJ_TYPE(objId) == 0x6C) {
        onObject = 1;
        objId = -1;
    }
    g = iParticleExplosion(objId, pos, count, 0, 0, size, 0);
    if (g != NULL) {
        g->fade = 0x80000F00;
        if (onObject) {
            mParticles[g->head].pos.vx = pos->vx;
            mParticles[g->head].pos.vy = pos->vy;
            mParticles[g->head].pos.vz = pos->vz;
            mParticles[g->head].vel.vx = 0;
            mParticles[g->head].vel.vy = -0x8000;
            mParticles[g->head].vel.vz = 0;
        }
        if (big) {
            SysPlaySong(0, 0, 0, (s32)pos);
            g->flags |= 0x80000;
            if (id == GOBJ_ID_666 && mParticlesInUse + 24 < 0x78) {
                ParticleInitLifeColorNoInfrared(16, 0xFFFFFF);
                mStartFlags = 0x810;
                for (i = 0; i < (rand() & 1) + 2; i++) {
                    g = iParticleExplosion(-1, pos, 9, 0, GOBJ_ID_666, 0x100, 0);
                    if (g != NULL) {
                        v.vx = (rand() & 0xFFF) - 0x7FF;
                        v.vz = (rand() & 0xFFF) - 0x7FF;
                        v.vy = 0;
                        GTEMath_VectorNormal(&v, &v);
                        g->dx = v.vx >> 2;
                        g->dz = v.vz >> 2;
                        v.vx = (*(EGSFrame **)*gCamera)->pos.vx;
                        v.vy = (*(EGSFrame **)*gCamera)->pos.vy;
                        v.vz = (*(EGSFrame **)*gCamera)->pos.vz;
                        v.vy = -v.vy;
                        v.vx -= pos->vx;
                        v.vy -= pos->vy;
                        v.vz -= pos->vz;
                        GTEMath_VectorNormal(&v, &v);
                        g->dx += v.vx >> 1;
                        g->dz += v.vz >> 1;
                        g->dx >>= 1;
                        g->dz >>= 1;
                        g->dy = ((rand() & 0x1FF) + 700) * 2;
                        g->wind = -0x2916;
                        g->fade = 0x800007FF;
                    }
                }
            }
        }
    }
    return g;
}

void ParticleSmoke(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4) {
    ParticleInitLifeColorNoInfrared(16, 0x808080);
    mStartFlags = 16;
    iParticleExplosion(a0, a1, 2, a4, -1, a3, 0);
}

ParticleGroup *ParticleFire(s32 a0, s32 a1, s32 a2, s32 color, s32 r, s32 gr, s32 b) {
    s32 flag = 1;
    ParticleGroup *g;

    if (r == 0) {
        flag = gr == 0;
    }
    if (color < 0) {
        ParticleInitLifeColorNoInfrared(16, 0x808080);
    } else {
        ParticleInitLifeColorNoInfrared(16, color);
    }
    mStartFlags = 16;
    g = iParticleExplosion(a0, a1, 2, flag, GOBJ_ID_666, a2, 0);
    if (g != NULL) {
        if (r >= 0xFF) {
            r = 0xFE;
        }
        if (gr >= 0xFF) {
            gr = 0xFE;
        }
        if (b >= 0xFF) {
            b = 0xFE;
        }
        g->fade = 0x80000000 | ((r & 0xFF) << 16) | ((gr & 0xFF) << 8) | (b & 0xFF);
    }
    return g;
}

ParticleGroup *ParticleFindGroup(s32 id) {
    s32 i;
    ParticleGroup *found = NULL;

    for (i = 0; i < mNumGroups; i++) {
        if (group[i].head >= 0 && group[i].id == id) {
            found = &group[i];
            break;
        }
    }
    return found;
}

typedef struct PathPoint {
    s16 x, y, z, pad;
} PathPoint;

typedef struct PathData {
    /* 0x00 */ s32 numPoints;
    /* 0x04 */ PathPoint *points;
} PathData;

u8 LevelGetPathInfo(s32 id, s32 *velocity, PathData **path);

void ParticleFireShow(s16 id, VECTOR32 *pos, s32 size, s32 type) {
    s32 velocity;
    PathData *path = NULL;
    ParticleGroup *g;
    s32 div;
    s32 kind;
    s32 life;
    s32 i;
    Particle *p;

    if (id < gLevelGameObjCount) {
        LevelGetPathInfo(id, &velocity, &path);
    }
    if (path != NULL) {
        VECTOR32 v;

        ParticleInitLifeColorNoInfrared(16, 0x808080);
        v.vx = path->points[0].x;
        v.vy = path->points[0].y;
        v.vz = path->points[0].z;
        kind = 0;
        mStartFlags = 0x41010;
        if (gSysInfo.level != 18 || type != 0) {
            div = 9;
            if (gSysInfo.level == 18) {
                size >>= 1;
                kind = -16;
            }
            g = iParticleExplosion(-1, &v, 9, type, id, size >> 1, 0);
        } else {
            g = iParticleExplosion(-1, &v, 2, 0, 0, size + size / 2, 0);
            g->count = (rand() & 0xF) + (rand() & 7);
            div = 2;
            g->fade = !(id & 1) ? 0x801F7F7F : 0x80007F7F;
        }
        if (g != NULL) {
            v.vx = (path->points[1].x - v.vx) >> 4;
            v.vy = (path->points[1].y - v.vy) << 8;
            v.vz = (path->points[1].z - v.vz) >> 4;
            life = 1;
            for (i = g->head; i >= 0; i = p->next) {
                p = &mParticles[i];
                p->vel = v;
                p->unk60 = 18;
                p->state = life;
                life += p->unk60 / div;
            }
            g->dx = v.vx;
            g->dy = v.vy >> 12;
            g->dz = v.vz;
            g->wind = 0;
            if (kind) {
                g->depthBias = kind;
            }
        }
    } else {
        ParticleInitLifeColorNoInfrared(16, 0x808080);
        mStartFlags = 0x1010;
        g = iParticleExplosion(-1, pos, 2, type, id, size, 0);
        if (g != NULL) {
            g->depthBias = 16;
        }
    }
}

void ParticleFireHide(s16 id) {
    ParticleGroup *g = ParticleFindGroup(id);
    s32 i;
    s32 next;
    Particle *p;

    if (g != NULL) {
        for (i = g->head; i >= 0; i = next) {
            p = &mParticles[i];
            next = p->next;
            ParticleFree(g, p, 0, i);
        }
        g->id = -1;
    }
}

s32 ParticleSmokeFade(s16 id) {
    s32 ret = 0;
    ParticleGroup *g = ParticleFindGroup(id);

    if (g != NULL) {
        g->fade = (rand() & 0x1F) + 10 | 0x80000000;
        ret = 1;
    }
    return ret;
}

s32 ParticleFireFade(s16 id) {
    s32 ret = 0;
    ParticleGroup *g = ParticleFindGroup(id);

    if (g != NULL) {
        s32 r = rand();
        g->fade = ((r & 0x1F) + 10) << 8 | ((rand() & 0x1F) + 10) | 0x80000000;
        ret = 1;
    }
    return ret;
}

void ParticleNPCFireShow(s32 id, s32 a1, s32 a2) {
    s32 obj = id & 0xFFF;
    s32 taser = obj == gTaserGobjID;
    ParticleGroup *g;
    GameObjectRuntime *gobj;
    PlayerAnimView *anim;

    ParticleInitLifeColorNoInfrared(16, 0x808080);
    mStartFlags = 16;
    g = iParticleExplosion(-1, a1, 2, taser, (s16)(id | 0x4000), a2, 0);
    if (g != NULL) {
        gobj = gameObjectsInfo[obj].runtime;
        if (taser == 1) {
            g->fade = 0x8001FF00;
        }
        g->count = rand() & 0xF;
        anim = (PlayerAnimView *)gobj->anim;
        if (anim != NULL) {
            if (!(anim->flags0B & 0x20) && anim->unk16 != -1) {
                if (anim->unk16 == 1) {
                    g->depthBias = 0x27;
                } else {
                    g->depthBias = 0xF;
                }
            } else {
                g->depthBias = -9;
            }
        }
    }
}

void ParticleNPCFireHide(s32 id) {
    ParticleGroup *g = ParticleFindGroup((s16)(id | 0x4000));
    s32 i;
    s32 next;
    Particle *p;

    if (g != NULL) {
        for (i = g->head; i >= 0; i = next) {
            p = &mParticles[i];
            next = p->next;
            ParticleFree(g, p, 0, i);
        }
        g->id = -1;
    }
}

void ParticleNPCFireFade(s32 id) {
    ParticleGroup *g = ParticleFindGroup((s16)(id | 0x4000));

    if (g != NULL && ((s32)g->fade >= 0 || (g->fade & 0xFF00) == 0xFF00)) {
        if ((id & 0xFFF) == gPlayerOffset) {
            g->fade = 0x8000001F;
        } else {
            s32 r = rand();
            g->fade = ((r & 0x1F) + 10) << 8 | ((rand() & 0x1F) + 10) | 0x80000000;
        }
    }
}

s32 ParticleNPCFireMove(u16 id, VECTOR32 *pos) {
    s32 notFound = 0;
    ParticleGroup *g;
    s32 i;
    Particle *p;
    PlayerAnimView *anim;
    s32 kind;

    g = ParticleFindGroup((s16)(id | 0x4000));
    if (g != NULL) {
        i = g->head;
        if (g == mFireLightGroup) {
            mFireLightPos = *pos;
        }
        for (; i >= 0; i = p->next) {
            p = &mParticles[i];
            p->pos.vx += (pos->vx - g->x) >> 2;
            p->pos.vy += (pos->vy - g->y) >> 2;
            p->pos.vz += (pos->vz - g->z) >> 2;
        }
        anim = (PlayerAnimView *)gameObjectsInfo[id & 0xFFF].runtime->anim;
        if (anim != NULL) {
            if (!(anim->flags0B & 0x20) && anim->unk16 != -1) {
                if (anim->unk16 == 1) {
                    kind = 0x27;
                } else {
                    kind = 0xF;
                }
            } else {
                kind = -9;
            }
            g->depthBias = kind;
        }
        g->x = pos->vx;
        g->y = pos->vy;
        g->z = pos->vz;
    } else {
        notFound = 1;
    }
    return notFound;
}

void WeaponGetTip(GameObjectRuntime *gobj, VECTOR32 *tip);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR32 *a, VECTOR32 *b, s32 *dist);

void ParticleGrenadeLauncher(s32 id, VECTOR32 *target) {
    VECTOR32 dir;
    VECTOR32 tip;
    s32 dist;
    ParticleGroup *g;
    Particle *p;
    s32 steps;

    WeaponGetTip(gameObjectsInfo[id].runtime, &tip);
    dir.vx = target->vx - tip.vx;
    dir.vy = target->vy - tip.vy;
    dir.vz = target->vz - tip.vz;
    GTEMath_VectorNormal(&dir, &dir);
    EGSGeometry_GetFuzzyDistancePoint2Point(&tip, target, &dist);
    steps = dist / 128;
    if (steps <= 0) {
        steps = 1;
    }
    dir.vx <<= 7;
    dir.vy <<= 7;
    dir.vz <<= 7;
    g = ParticlePoolAllocate(1, NULL);
    if (g != NULL) {

        g->x = target->vx;
        g->y = target->vy;
        g->z = target->vz;
        g->unk16 = -1;
        g->updateType = 9;
        g->drawType = 5;
        g->owner = id;
        g->count = steps;
        p = &mParticles[g->head];
        p->pos.vx = tip.vx << 12;
        p->pos.vy = tip.vy << 12;
        p->pos.vz = tip.vz << 12;
        p->vel = dir;
        p->state = 1;
        EGSFrameSetPosition(mPointLights[0].frame, 0, &tip);
        EGSDisplayPointSourceParams(&mPointLights[0], 100, 0xFFFF);
        if (!mPointLights[0].on) {
            EGSDisplayPointSourceOn(&mPointLights[0]);
        }
        g->wind = dist >> 5;
        p->angle = 0;
        p->spin = 0x800 / steps;
    }
}

void ParticleUpdateGrenadeLauncher(ParticleGroup *g) {
    Particle *p = &mParticles[g->head];
    VECTOR32 v;
    s32 s;
    s32 color;
    s16 angle;

    p->pos.vx += p->vel.vx;
    p->pos.vy += p->vel.vy;
    p->pos.vz += p->vel.vz;
    angle = p->angle + p->spin;
    p->angle = angle;
    s = g->wind * rsin(angle);
    v.vx = p->pos.vx >> 12;
    v.vy = (p->pos.vy + s) >> 12;
    v.vz = p->pos.vz >> 12;
    color = (((rand() & 0x7F) + 0x20) << 8) + 0xFF;
    ParticleHitWall(-1, &v, &p->vel, color);
    EGSDisplayPointSourceParams(&mPointLights[0], 100, color);
    EGSFrameSetPosition(mPointLights[0].frame, 0, &v);
}

void EGSDisplaySetFlashTime(s32 ticks);

#ifdef NON_MATCHING
/* Fire wave death, once until ParticleInit clears particleFireWaveFlag: three fire bursts side by
 * side on the floor a quarter of the camera's facing vector (matrix column 2) ahead of it, spaced
 * across that direction, their particles thrown back along -facing; then a screen flash. Each
 * burst's particles start staggered (state counts up by 4 per particle).
 * 9/155 differing words: only the schedule of the prologue (orig computes pos.vx += vel.vx >> 2
 * before the m[1][2] load and stores the flag before the first vel.vy store); statement order
 * permutations (192 tried) do not reach it. */
void ParticleFireWaveDeath(void) {
    VECTOR32 pos;
    VECTOR32 vel;
    VECTOR32 step;
    ParticleGroup *g;
    Particle *p;
    s32 i;
    s32 idx;
    s32 delay;

    if (!particleFireWaveFlag) {
        pos.vx = (*mCameraFrame)->pos.vx;
        pos.vy = (*mCameraFrame)->pos.vy;
        pos.vz = (*mCameraFrame)->pos.vz;
        pos.vy = -pos.vy;
        vel.vx = (*mCameraFrame)->m[0][2];
        vel.vy = (*mCameraFrame)->m[1][2];
        vel.vz = (*mCameraFrame)->m[2][2];
        particleFireWaveFlag = 1;
        vel.vy = -vel.vy;
        pos.vx += vel.vx >> 2;
        pos.vy = mDefaultFloorY;
        pos.vz += vel.vz >> 2;
        ParticleInitLifeColorNoInfrared(16, 0x808080);
        mStartFlags = 0x3010;
        step.vx = -(vel.vz >> 3);
        step.vz = vel.vx >> 3;
        pos.vx -= step.vx;
        pos.vz -= step.vz;
        vel.vx = -vel.vx >> 7;
        vel.vy = -vel.vy << 5;
        vel.vz = -vel.vz >> 7;
        for (i = 0; i < 3; i++) {
            pos.vx += step.vx;
            pos.vz += step.vz;
            g = iParticleExplosion(-1, &pos, 3, -1, 0, 0x800, 0);
            if (g != NULL) {
                delay = 1;
                for (idx = g->head; idx >= 0; idx = p->next) {
                    p = &mParticles[idx];
                    p->vel = vel;
                    p->unk60 = 12;
                    p->state = delay;
                    delay += (s16)(p->unk60 / 3);
                }
                g->x = i - 1;
                g->wind = 0;
                g->depthBias = -127;
                g->fade = 0x8000FF00;
            }
        }
        EGSDisplaySetFlashTime(100);
    }
}
#else
INCLUDE_ASM("asm/main/nonmatchings/particle", ParticleFireWaveDeath);
#endif

ParticleGroup *ParticleHitWall(s32 arg0, VECTOR32 *pos, VECTOR32 *normal, s32 color) {
    VECTOR32 n;
    ParticleGroup *g;

    GTEMath_VectorNormal(normal, &n);
    ParticleInitEmitterPoint(pos);
    ParticleInitLifeColorFade((gSystemTick & 1) | 4, color);
    mStartFlags = 32;
    ParticleInitNegativeDirection(&n, 0x7FFF, 0);
    g = ParticlePoolAllocate(8, NULL);
    if (g != NULL) {
        g->size = 3;
        g->updateType = 8;
        g->aux = 0;
        g->wind = 0;
        g->drawType = 3;
        ParticleStart(g, 8);
    }
    return g;
}

void ParticleFuse(VECTOR32 *pos) {
    VECTOR32 dir = mOriginVector;
    VECTOR32 mask = mSmallMask;
    s32 c;
    ParticleGroup *g;

    ParticleInitEmitterMask(pos, &mask);
    c = (rand() & 0x3F) + 100;
    ParticleInitLifeColorFade(3, ((c << 16) + (c << 8)) | c);
    mStartFlags = 0x430;
    ParticleInitDirection(&dir, 0x1FF, 0);
    g = ParticlePoolAllocate(4, NULL);
    if (g != NULL) {
        g->size = 8;
        g->aux = 0;
        g->wind = 0;
        g->updateType = 10;
        g->drawType = 0;
        ParticleStart(g, 4);
        g->maxSize = 3;
    }
}

ParticleGroup *ParticleHitSnow(s32 id, VECTOR32 *pos, s32 unused) {
    s32 big = 0;
    ParticleGroup *g = NULL;
    VECTOR32 mask = mSmallMask;
    VECTOR32 dir = mUpVector;
    VECTOR32 *pMask = &mask;
    VECTOR32 *pDir = &dir;
    s32 speed;
    s32 count;

    if (pos->vy >= mDefaultFloorY - 0x40) {
        if (id != GOBJ_ID_666) {
            big = gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == 3;
        }
        ParticleInitEmitterPoint(pos);
        ParticleInitLifeColor(16, 0xA08282);
        mStartFlags = 0x692;
        speed = big + 3;
        ParticleInitDirection(pDir, 0x1FFF, speed);
        count = big * 8 + 8;
        g = ParticlePoolAllocate(count, NULL);
        if (g != NULL) {
            g->size = 3;
            g->wind = -0x1000;
            g->updateType = 8;
            g->aux = 0;
            g->drawType = 3;
            ParticleStart(g, count);
        }
        ParticleInitEmitterMask(pos, pMask);
        mStartFlags = 0x610;
        ParticleInitDirection(pDir, 0x1FFF, speed);
        ParticleInitLifeColorFade(4, 0xFFFFFF);
        g = ParticlePoolAllocate(count, NULL);
        if (g != NULL) {
            g->size = 3;
            g->updateType = 8;
            g->aux = 0;
            g->wind = 0;
            g->drawType = 3;
            ParticleStart(g, count);
        }
    }
    return g;
}

void ParticleHitWallChopper(s32 id, VECTOR32 *pos) {
    ParticleHitSnow(id, pos, 0);
}

ParticleGroup *ParticleHitChopper(s32 arg0, VECTOR32 *pos, VECTOR32 *dir) {
    ParticleGroup *g;

    ParticleInitEmitterPoint(pos);
    ParticleInitLifeColorFade(20, 0x50B4FF);
    mStartFlags = 16;
    ParticleInitNegativeDirection(dir, 0x7FFF, 3);
    g = ParticlePoolAllocate(20, NULL);
    if (g != NULL) {
        g->size = 3;
        g->wind = -0x1000;
        g->updateType = 8;
        g->aux = 0;
        g->drawType = 3;
        ParticleStart(g, 20);
    }
    return g;
}

s32 ParticleFindFloor(s32 y) {
    s32 floor;
    s32 i;
    s32 count;
    s16 *floors;

    if ((u16)gSysInfo.level < 16) {
        count = mLevelFloorCount[gSysInfo.level];
        floor = y;
        i = 0;
        floors = levelFloorY[gSysInfo.level];
        for (; i < count; i++) {
            if (floors[i] - 0x80 < y) {
                floor = floors[i] - 0x60;
                break;
            }
        }
    } else {
        floor = mDefaultFloorY;
    }
    return floor;
}

ParticleGroup *ParticleSparkShower(VECTOR32 *pos, s32 size, s32 color) {
    ParticleGroup *g = NULL;
    VECTOR32 dir = mUpVector;
    VECTOR32 mask;
    s32 floor;

    size--;
    mask.vz = size;
    mask.vy = size;
    mask.vx = size;
    if (mParticlesInUse + 16 < 0x78) {
        floor = ParticleFindFloor(pos->vy);
        ParticleInitEmitterMask(pos, &mask);
        ParticleInitLifeColorFade((rand() & 0x1F) + 4, color);
        mStartFlags = 0x450;
        ParticleInitDirection(&dir, ((rand() & 3) << 15) | 0x7FFF, 0);
        g = ParticlePoolAllocate((rand() & 7) + 1, NULL);
        if (g != NULL) {
            g->size = 2;
            g->wind = -0x2916;
            g->updateType = 8;
            g->aux = floor;
            g->drawType = 3;
            ParticleStart(g, (rand() & 7) + 1);
            g->depthBias = -20;
        }
    }
    return g;
}

void ParticleSparkShowerTime(VECTOR32 *pos, s32 size, s32 color, s32 count) {
    s32 i;
    ParticleGroup *g;

    for (i = 0; i < count; i++) {
        g = ParticleSparkShower(pos, size, color);
        if (g != NULL) {
            g->count = i;
        }
    }
}

ParticleGroup *ParticleSparkSphere(VECTOR32 *pos, s32 color) {
    VECTOR32 dir = mOriginVector;
    ParticleGroup *g;

    mStartFlags = 0x4090;
    ParticleInitEmitterPoint(pos);
    ParticleInitAngle(0x555, 0, 0xFF);
    ParticleInitLifeColorFade(40, color);
    ParticleInitDirection(&dir, ((rand() & 3) << 15) | 0x7FFF, 0);
    g = ParticlePoolAllocate((rand() & 0xF) + 4, NULL);
    if (g != NULL) {
        g->size = 8;
        g->wind = -0x148B;
        g->updateType = 10;
        g->drawType = 0;
        g->aux = mDefaultFloorY;
        ParticleStart(g, (rand() & 0xF) + 4);
        g->maxSize = 3;
    }
    return g;
}

ParticleGroup *ParticleWood(s32 arg0, VECTOR32 *pos, VECTOR32 *normal, s32 color) {
    VECTOR32 n;
    ParticleGroup *g;

    ParticleInitEmitterPoint(pos);
    GTEMath_VectorNormal(normal, &n);
    ParticleInitEmitterPoint(pos);
    ParticleInitLifeColorFade(5, color);
    mStartFlags = 32;
    ParticleInitNegativeDirection(&n, 0x7FFF, 0);
    g = ParticlePoolAllocate(8, NULL);
    if (g != NULL) {
        g->size = 3;
        g->updateType = 8;
        g->aux = 0;
        g->wind = 0;
        g->drawType = 3;
        ParticleStart(g, 8);
        ParticleInitAngle(0x555, 0, 0xFF);
        ParticleInitLifeColorFade(10, color);
        ParticleInitNegativeDirection(&n, ((rand() & 3) << 16) | 0xFFF, 0);
        g = ParticlePoolAllocate((rand() & 3) + 1, NULL);
        if (g != NULL) {
            g->size = 10;
            g->wind = -0x2916;
            g->aux = 0;
            g->updateType = 10;
            g->drawType = 0;
            ParticleStart(g, (rand() & 3) + 1);
            g->maxSize = 3;
        }
    }
    return g;
}

void ParticleSparkFence(VECTOR32 *pos) {
    VECTOR32 dir;
    VECTOR32 target;
    s32 kind;
    ParticleGroup *g;
    PlayerAnimView *anim = (PlayerAnimView *)gObjPlayer->anim;

    if (!(anim->flags0B & 0x20) && anim->unk16 != -1) {
        if (anim->unk16 == 1) {
            kind = 0x34;
        } else {
            kind = 0x1C;
        }
    } else {
        kind = 4;
    }
    target = *(VECTOR32 *)gObjPlayer->move;
    target.vy = pos->vy;
    dir.vx = target.vx - pos->vx;
    dir.vy = target.vy - pos->vy;
    dir.vz = target.vz - pos->vz;
    GTEMath_VectorNormal(&dir, &dir);
    g = ParticleHitWall(-1, pos, &dir, 0xFFC8C8);
    if (g != NULL) {
        g->depthBias = kind;
    }
}

void ParticleElectricalSparkShow(void) {
}

void ParticleElectricalSparkHide(void) {
}

ParticleGroup *ParticleElectricalSpark(s32 arg0, VECTOR32 *pos, s32 color) {
    VECTOR32 dir = mOriginVector;
    s32 count;
    s32 life;
    ParticleGroup *g;

    ParticleInitEmitterPoint(pos);
    count = (rand() & 7) + 1;
    life = (rand() & 7) + 5;
    ParticleInitAngle(0x555, 0, 0xFF);
    ParticleInitLifeColorFade(life, color);
    mStartFlags = 32;
    ParticleInitDirection(&dir, 0x7FF, 0);
    g = ParticlePoolAllocate(count, NULL);
    if (g != NULL) {
        g->size = 8;
        g->wind = -0x2000;
        g->updateType = 8;
        g->aux = 0;
        g->drawType = 3;
        ParticleStart(g, count);
    }
    return g;
}

void ParticleGunFlash(void) {
}

INCLUDE_RODATA("asm/main/nonmatchings/particle", mSmallMask);

ParticleGroup *ParticleGlassPoint(s32 unused, s32 id, VECTOR32 *pos) {
    VECTOR32 dir = mUpVector;
    GameObjectRuntime *gobj = gameObjectsInfo[id].runtime;
    ParticleGroup *g;
    ParticleGroup *flash;

    if (GOBJ_TYPE(id) == 0x4D) {
        ParticleInitEmitterPoint(pos);
        ParticleInitAngle(0x200, 0xFF, 0xFF);
        ParticleInitLifeColor(12, 0x204080);
        mStartFlags = 0x282;
        ParticleInitDirection(&dir, 0x7FFF, 2);
        g = ParticlePoolAllocate(8, NULL);
        if (g != NULL) {
            g->size = 4;
            g->aux = pos->vy - 16;
            g->wind = -0x2916;
            g->updateType = 10;
            g->drawType = 0;
            ParticleStart(g, 8);
        }
        dir.vy = 0x2000;
        ParticleInitAngle(0x555, 0, 0xFF);
        ParticleInitLifeColor(7, 0x6080C0);
        ParticleInitDirection(&dir, 0xFFF, 1);
        g = ParticlePoolAllocate(8, NULL);
        if (g != NULL) {
            g->size = 5;
            g->aux = pos->vy - 16;
            g->wind = -0x2916;
            g->updateType = 10;
            g->drawType = 0;
            ParticleStart(g, 8);
            g->maxSize = 3;
        }
    } else if (GOBJ_TYPE(id) == 0x55) {
        VECTOR32 mask = { 7, 0x3F, 7 };
        s32 floor;

        dir.vy = 0x4000;
        ParticleInitEmitterMask(pos, &mask);
        ParticleInitAngle(0x555, 0xFF, 0xFF);
        ParticleInitLifeColor(10, 0x102040);
        mStartFlags = 0x80;
        floor = pos->vy - 0x40;
        if (mDefaultFloorY < floor) {
            floor = mDefaultFloorY;
        }
        ParticleInitDirection(&dir, 0x7FFF, 1);
        g = ParticlePoolAllocate(20, NULL);
        if (g != NULL) {
            g->size = 5;
            g->wind = -0x2916;
            g->aux = floor;
            g->updateType = 10;
            g->drawType = 0;
            ParticleStart(g, 20);
            g->depthBias = -10;
        }
        ParticleInitLifeColor(10, 0xA152A);
        g = ParticlePoolAllocate(20, NULL);
        if (g != NULL) {
            g->size = 5;
            g->wind = -0x2916;
            g->aux = floor;
            g->updateType = 10;
            g->drawType = 0;
            ParticleStart(g, 20);
            g->maxSize = 3;
            g->depthBias = -10;
        }
    } else {
        s32 floor;

        ParticleInitEmitterPoint(pos);
        floor = ParticleFindFloor(pos->vy);
        ParticleInitAngle(0x200, 0xFF, 0xFF);
        ParticleInitLifeColor(12, 0xEF9F9F);
        mStartFlags = 0x202;
        ParticleInitDirection(&dir, 0x7FFF, 0);
        g = ParticlePoolAllocate(16, NULL);
        if (g != NULL) {
            g->size = 8;
            g->wind = -0x2916;
            g->aux = floor;
            g->updateType = 4;
            g->drawType = 0;
            ParticleStart(g, 16);
            g->flags |= 2;
        }
        if (gobj->flags0 & 2) {
            ParticleInitAngle(0x555, 0, 0xFF);
            ParticleInitLifeColorFade(8, 0xFFFF);
            mStartFlags = 2;
            ParticleInitDirection(&dir, 0xFFFF, 1);
            flash = ParticlePoolAllocate((rand() & 0xF) + 15, NULL);
            if (flash != NULL) {
                flash->size = 3;
                flash->wind = -0x148B;
                flash->aux = floor;
                flash->updateType = 10;
                flash->drawType = 0;
                ParticleStart(flash, (rand() & 0xF) + 15);
            }
        }
    }
    return g;
}



/* Texture coordinate of one POLY_FT3 vertex plus the clut/tpage halfword that follows it */
typedef struct GlassUV {
    /* 0x00 */ u8 u;
    /* 0x01 */ u8 v;
    /* 0x02 */ u16 attr;
} GlassUV;

/* Textured triangle as built by the display code (POLY_FT3 behind an 8-byte header) */
typedef struct GlassPoly {
    /* 0x00 */ u8 unk00[0x14];
    /* 0x14 */ GlassUV uv0; /* attr: clut */
    /* 0x18 */ u8 unk18[4];
    /* 0x1C */ GlassUV uv1; /* attr: tpage */
    /* 0x20 */ u8 unk20[4];
    /* 0x24 */ GlassUV uv2;
} GlassPoly;

void particleGlassTexture(GlassPoly *poly, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2) {
    GlassUV *uv;
    s32 page;
    s32 u;
    s32 v;

    u = mGlassTexX + (x0 - mPaneX) * mGlassTexW / mPaneW;
    v = mGlassTexY + mGlassTexH - (y0 - mPaneY) * mGlassTexH / mPaneH;
    uv = &poly->uv0;
    page = mGlassTPage & 0x1F;
    uv->u = (u - (page < 16 ? page << 6 : (page - 16) << 6)) * 2;
    uv->v = v;
    uv->attr = mGlassClut;
    u = mGlassTexX + (x1 - mPaneX) * mGlassTexW / mPaneW;
    v = mGlassTexY + mGlassTexH - (y1 - mPaneY) * mGlassTexH / mPaneH;
    uv = &poly->uv1;
    uv->u = (u - (page < 16 ? page << 6 : (page - 16) << 6)) * 2;
    uv->v = v;
    uv->attr = mGlassTPage;
    u = mGlassTexX + (x2 - mPaneX) * mGlassTexW / mPaneW;
    v = mGlassTexY + mGlassTexH - (y2 - mPaneY) * mGlassTexH / mPaneH;
    uv = &poly->uv2;
    uv->u = (u - (page < 16 ? page << 6 : (page - 16) << 6)) * 2;
    uv->v = v;
}

/* View of a Particle used as a glass shard */
typedef struct GlassShard {
    /* 0x00 */ VECTOR32 pos; /* centre */
    /* 0x10 */ u8 unk10[0x18];
    /* 0x28 */ GlassPoly poly;
    /* 0x50 */ s16 corner[3][3]; /* per corner: angle, radius, offset along the pane normal */
    /* 0x62 */ s16 spin;
} GlassShard;

int ratan2(int y, int x);
int SquareRoot0(int a);

void ParticleBuildGlass(GlassShard *shard, VECTOR32 *a, VECTOR32 *b, VECTOR32 *c, s32 plane, s32 textured) {
    s32 tx, ty, tz;
    s32 cx, cy, cz;
    s32 x0, y0, z0;
    s32 x1, y1, z1;
    s32 x2, y2, z2;
    s32 scale;

    tx = (a->vx + (b->vx >> 1) + c->vx) >> 1;
    ty = (a->vy + (b->vy >> 1) + c->vy) >> 1;
    tz = (a->vz + (b->vz >> 1) + c->vz) >> 1;
    shard->pos.vx = cx = (a->vx + (b->vx >> 1) + tx) >> 1;
    shard->pos.vy = cy = (a->vy + (b->vy >> 1) + ty) >> 1;
    shard->pos.vz = cz = (a->vz + (b->vz >> 1) + tz) >> 1;
    x0 = a->vx - cx;
    y0 = a->vy - cy;
    z0 = a->vz - cz;
    x1 = x0 + b->vx;
    y1 = y0 + b->vy;
    z1 = z0 + b->vz;
    scale = (rand() & 0xF) + 8;
    x2 = (tx - cx) * scale >> 3;
    y2 = (ty - cy) * scale >> 3;
    z2 = (tz - cz) * scale >> 3;
    if (plane == 3) {
        if (textured) {
            particleGlassTexture(&shard->poly, cx + x0, cy + y0, cx + x1, cy + y1, cx + x2, cy + y2);
        }
        shard->corner[0][0] = ratan2(y0, x0);
        shard->corner[0][1] = SquareRoot0(y0 * y0 + x0 * x0);
        shard->corner[0][2] = z0;
        shard->corner[1][0] = ratan2(y1, x1);
        shard->corner[1][1] = SquareRoot0(y1 * y1 + x1 * x1);
        shard->corner[1][2] = z1;
        shard->corner[2][0] = ratan2(y2, x2);
        shard->corner[2][1] = SquareRoot0(y2 * y2 + x2 * x2);
        shard->corner[2][2] = z2;
    } else if (plane == 6) {
        if (textured) {
            particleGlassTexture(&shard->poly, cz + z0, cy + y0, cz + z1, cy + y1, cz + z2, cy + y2);
        }
        shard->corner[0][0] = ratan2(y0, z0);
        shard->corner[0][1] = SquareRoot0(y0 * y0 + z0 * z0);
        shard->corner[0][2] = x0;
        shard->corner[1][0] = ratan2(y1, z1);
        shard->corner[1][1] = SquareRoot0(y1 * y1 + z1 * z1);
        shard->corner[1][2] = x1;
        shard->corner[2][0] = ratan2(y2, z2);
        shard->corner[2][1] = SquareRoot0(y2 * y2 + z2 * z2);
        shard->corner[2][2] = x2;
    }
    shard->spin = 0;
}

/* Bit-length mask of |x| via the GTE leading-zero counter (the mfc2 result is an input
 * operand, as in ParticleInitLifeColorFade, so the shift folds to 0).
 * shift = 0 at function scope: the pseudo spans blocks, gets no hard reg and is reloaded
 * from its REG_EQUIV constant (into v1) right before the one asm that uses it, so mtc2 and
 * mfc2 must be one asm statement for the `li v1,0` to land before the mtc2. */
s32 ParticleRangeMask(s32 x) {
    s32 shift = 0;
    s32 ret = 0;

    if (x < 0) {
        x = -x;
    }
    if (x > 0) {
        __asm__ volatile("mtc2 %1, $30\n\tnop\n\tnop\n\tmfc2 %0, $31" : : "r"(shift), "r"(x));
        ret = 0x7FFFFFFF >> shift;
    }
    return ret;
}

u16 GetTPage(int tp, int abr, int x, int y);
void ParticleInitEmitterXZPlane(VECTOR32 *min, VECTOR32 *max, VECTOR32 *size);

/* glass object type that is not pushed out along its normal */
#define GOBJ_TYPE_GLASS_FIXED 0x31

ParticleGroup *ParticleGlassPaneWall(s32 shooter, s32 id, VECTOR32 *min, VECTOR32 *max, VECTOR32 *dir) {
    VECTOR32 center;
    VECTOR32 size;
    VECTOR32 push = mOriginVector;
    VECTOR32 delta;
    VECTOR32 pos;
    VECTOR32 edge;
    s32 plane;
    s32 rows;
    s32 cols;
    s32 textured = 0;
    s32 stepX;
    s32 stepY;
    s32 stepZ;
    s32 spin;
    s32 dx, dy, dz;
    s32 floor;
    ParticleGroup *g;
    ParticleGroup *dust;
    Particle *p;
    s32 i;
    s32 n;
    s32 r;
    s32 s;
    s32 s2;
    GameObjectRuntime *gobj;

    if (gSysInfo.level == 0) {
        if ((id >= 9 && id <= 18) || (id >= 0x9D && id <= 0xA0)) {
            mGlassTexX = 0x240;
            mGlassTexY = 0xC0;
            mGlassTexW = 0xF;
            mGlassTexH = 0x3F;
            mGlassTPage = GetTPage(1, 1, 0x240, 0xC0);
            textured = 0x8000;
            mGlassClut = 0x79B0;
        } else if ((id >= 0x21 && id <= 0x24) || (id >= 0xE9 && id <= 0xED)) {
            mGlassTexX = 0x1B0;
            mGlassTexY = 0xC0;
            mGlassTexW = 0xF;
            mGlassTexH = 0x3F;
            mGlassTPage = GetTPage(1, 1, 0x1B0, 0xC0);
            textured = 0x8000;
            mGlassClut = 0x7A30;
        }
    }
    dx = __builtin_abs(max->vx - min->vx);
    dy = max->vy - min->vy;
    if (GOBJ_TYPE(id) == GOBJ_TYPE_GLASS_FIXED) {
        floor = dy > 0 ? min->vy : max->vy;
    } else {
        floor = dy > 0 ? min->vy : max->vy;
        floor = ParticleFindFloor(floor);
    }
    dz = __builtin_abs(max->vz - min->vz);
    size.vx = ParticleRangeMask(dx);
    size.vy = ParticleRangeMask(dy);
    size.vz = ParticleRangeMask(dz);
    center.vx = (min->vx + max->vx) >> 1;
    center.vy = (min->vy + max->vy) >> 1;
    center.vz = (min->vz + max->vz) >> 1;
    if (shooter >= 0) {
        gobj = gameObjectsInfo[shooter].runtime;
        pos.vx = gobj->anim->frame->pos.vx;
        pos.vy = gobj->anim->frame->pos.vy;
        pos.vz = gobj->anim->frame->pos.vz;
        pos.vy = -pos.vy;
        delta.vx = pos.vx - center.vx;
        delta.vy = pos.vy - center.vy;
        delta.vz = pos.vz - center.vz;
    } else {
        delta = *dir;
    }
    if (dz < dx) {
        plane = 3;
        if (GOBJ_TYPE(id) != GOBJ_TYPE_GLASS_FIXED) {
            push.vz = delta.vz > 0 ? -0x4000 : 0x4000;
        }
        if (textured) {
            mPaneW = dx;
            mPaneH = dy;
            mPaneX = min->vx;
            mPaneY = min->vy;
        }
    } else {
        plane = 6;
        if (GOBJ_TYPE(id) != GOBJ_TYPE_GLASS_FIXED) {
            push.vx = delta.vx > 0 ? -0x4000 : 0x4000;
        }
        if (textured) {
            mPaneW = dz;
            mPaneH = dy;
            mPaneX = min->vz;
            mPaneY = min->vy;
        }
    }
    rows = (rand() & 1) + 2;
    cols = rows - (rand() & 1);
    if (cols < 2) {
        cols = 1;
    }
    ParticleInitEmitterXZPlane(min, max, &size);
    ParticleInitAngle(0x555, 0, 0);
    if (textured == 0) {
        ParticleInitLifeColor(1, 0xEF9F9F);
    } else {
        ParticleInitLifeColor(1, 0x3F3F3F);
    }
    mStartFlags = textured | 0x202;
    ParticleInitDirection(&push, 0x1FF, 0);
    g = ParticlePoolAllocate((rows + cols) * 2, NULL);
    if (g != NULL) {
        g->size = 16;
        g->wind = -0x2916;
        g->updateType = 4;
        g->aux = floor;
        g->drawType = 1;
        ParticleStart(g, (rows + cols) * 2);
    }
    if (mParticlesInUse + 12 < 0x78) {
        ParticleInitEmitterMask(&center, &size);
        ParticleInitAngle(0x200, 3, 0x1F);
        mStartFlags = 0x282;
        ParticleInitDirection(&push, 0, 0);
        dust = ParticlePoolAllocate(6, NULL);
        if (dust != NULL) {
            dust->size = size.vy >> 3;
            dust->wind = -0x2996;
            dust->aux = floor;
            dust->updateType = 10;
            dust->drawType = 0;
            ParticleStart(dust, 6);
        }
        dust = ParticlePoolAllocate(6, NULL);
        if (dust != NULL) {
            dust->size = size.vy >> 3;
            dust->wind = -0x2816;
            dust->aux = floor;
            dust->updateType = 10;
            dust->drawType = 0;
            ParticleStart(dust, 6);
        }
    }
    if (g != NULL && (i = g->head) >= 0) {
        g->unk25 = plane;
        spin = (rand() & 0x3F) - 0x1F;
        stepY = (max->vy - min->vy) / rows;
        pos.vy = min->vy;
        for (n = 0; n < rows; n++) {
            p = &mParticles[i];
            r = (rand() & 7) + 7;
            pos.vx = min->vx;
            pos.vz = min->vz;
            edge.vx = 0;
            edge.vz = 0;
            edge.vy = r * stepY >> 4;
            ParticleBuildGlass((GlassShard *)p, &pos, &edge, &center, plane, textured);
            p->vel.vy = ((rand() & 0xF) + 1) << 11;
            s = spin >> (r & 1);
            p->spin = s;
            i = mParticles[i].next;
            if (i < 0) {
                return g;
            }
            p = &mParticles[i];
            pos.vx = max->vx;
            pos.vz = max->vz;
            ParticleBuildGlass((GlassShard *)p, &pos, &edge, &center, plane, textured);
            pos.vy += stepY;
            p->spin = s;
            i = mParticles[i].next;
            if (i < 0) {
                return g;
            }
        }
        stepX = (max->vx - min->vx) / cols;
        stepZ = (max->vz - min->vz) / cols;
        pos.vx = min->vx;
        pos.vz = min->vz;
        for (n = 0; n < cols; n++) {
            p = &mParticles[i];
            pos.vy = min->vy;
            r = (rand() & 7) + 7;
            edge.vy = 0;
            edge.vx = r * stepX >> 4;
            edge.vz = r * stepZ >> 4;
            ParticleBuildGlass((GlassShard *)p, &pos, &edge, &center, plane, textured);
            p->vel.vy = ((rand() & 0xF) + 1) << 11;
            s2 = spin >> (r & 1);
            p->spin = s2;
            pos.vy = max->vy;
            i = mParticles[i].next;
            if (i < 0) {
                return g;
            }
            p = &mParticles[i];
            ParticleBuildGlass((GlassShard *)p, &pos, &edge, &center, plane, textured);
            pos.vx += stepX;
            pos.vz += stepZ;
            p->spin = s2;
            i = mParticles[i].next;
            if (i < 0) {
                return g;
            }
        }
    }
    return g;
}

/* glass object type with a textured ceiling pane */
#define GOBJ_TYPE_GLASS_CEILING 0x56

ParticleGroup *ParticleGlassPaneCeiling(s32 unused, s32 id, VECTOR32 *min, VECTOR32 *max) {
    VECTOR32 center;
    VECTOR32 size;
    s32 velocity;
    PathData *path;
    s32 rows;
    s32 cols;
    s32 textured;
    s32 stepX;
    s32 stepY;
    s32 stepZ;
    s32 spin;
    s32 dx, dy, dz;
    s32 floor;
    ParticleGroup *g;
    ParticleGroup *dust;
    Particle *p;
    s32 i;
    s32 n;
    s32 r;
    s32 s;
    s32 s2;

    path = NULL;
    LevelGetPathInfo(id, &velocity, &path);
    textured = 0;
    if (path != NULL) {
        floor = path->points[1].y;
    } else {
        floor = ParticleFindFloor(min->vy);
    }
    if (GOBJ_TYPE(id) == GOBJ_TYPE_GLASS_CEILING) {
        textured = 0x8000;
        floor = -0x1BC;
    }
    dx = __builtin_abs(max->vx - min->vx);
    dy = __builtin_abs(max->vy - min->vy);
    dz = __builtin_abs(max->vz - min->vz);
    size.vx = ParticleRangeMask(dx);
    size.vy = ParticleRangeMask(dy);
    size.vz = ParticleRangeMask(dz);
    center.vx = (min->vx + max->vx) >> 1;
    center.vy = (min->vy + max->vy) >> 1;
    center.vz = (min->vz + max->vz) >> 1;
    if (textured) {
        mPaneW = dx;
        mPaneH = dz;
        mPaneX = min->vx;
        mPaneY = min->vz;
    }
    rows = (rand() & 3) + 1;
    cols = (rand() & 3) + 1;
    ParticleInitEmitterMask(&center, &size);
    ParticleInitAngle(0x555, 0, 0);
    ParticleInitLifeColor(1, 0xEF9F9F);
    mStartFlags = textured | 0x202;
    ParticleInitDirection(&mDirZero, 0, 0);
    g = ParticlePoolAllocate((rows + cols) * 2, NULL);
    if (g != NULL) {
        g->size = 16;
        g->wind = -0x2916;
        g->updateType = 4;
        g->aux = floor;
        g->drawType = 1;
        ParticleStart(g, (rows + cols) * 2);
    }
    if (mParticlesInUse + 12 < 0x78) {
        ParticleInitEmitterMask(&center, &size);
        ParticleInitAngle(0x200, 3, 0x1F);
        mStartFlags = 0x282;
        dust = ParticlePoolAllocate(6, NULL);
        if (dust != NULL) {
            dust->size = size.vx >> 4;
            dust->wind = -0x2996;
            dust->aux = floor;
            dust->updateType = 10;
            dust->drawType = 0;
            ParticleStart(dust, 6);
        }
        dust = ParticlePoolAllocate(6, NULL);
        if (dust != NULL) {
            dust->size = size.vx >> 3;
            dust->aux = floor;
            dust->wind = -0x2816;
            dust->updateType = 10;
            dust->drawType = 0;
            ParticleStart(dust, 6);
        }
    }
    if (g != NULL && (i = g->head) >= 0) {
        VECTOR32 pos;
        VECTOR32 edge;

        g->unk25 = 3;
        spin = (rand() & 0x3F) - 0x1F;
        stepY = (max->vy - min->vy) / rows;
        stepX = (max->vx - min->vx) / rows;
        pos.vx = min->vx;
        pos.vy = min->vy;
        for (n = 0; n < rows; n++) {
            p = &mParticles[i];
            pos.vz = min->vz;
            r = (rand() & 7) + 7;
            edge.vz = 0;
            edge.vx = r * stepX >> 4;
            edge.vy = r * stepY >> 4;
            ParticleBuildGlass((GlassShard *)p, &pos, &edge, &center, 3, textured);
            p->vel.vy = ((rand() & 0xF) + 1) << 11;
            s = spin >> (r & 1);
            p->spin = s;
            pos.vz = max->vz;
            i = mParticles[i].next;
            if (i < 0) {
                return g;
            }
            p = &mParticles[i];
            ParticleBuildGlass((GlassShard *)p, &pos, &edge, &center, 3, textured);
            pos.vx += stepX;
            pos.vy += stepY;
            p->vel.vy = ((rand() & 0xF) + 1) << 11;
            p->spin = s;
            i = mParticles[i].next;
            if (i < 0) {
                return g;
            }
        }
        stepY = (max->vy - min->vy) / cols;
        stepZ = (max->vz - min->vz) / cols;
        pos.vy = min->vy;
        pos.vz = min->vz;
        for (n = 0; n < cols; n++) {
            p = &mParticles[i];
            pos.vx = min->vx;
            r = (rand() & 7) + 7;
            edge.vx = 0;
            edge.vy = r * stepY >> 4;
            edge.vz = r * stepZ >> 4;
            ParticleBuildGlass((GlassShard *)p, &pos, &edge, &center, 6, textured);
            p->vel.vy = ((rand() & 0xF) + 1) << 11;
            s2 = spin >> (r & 1);
            p->spin = s2;
            pos.vx = max->vx;
            i = mParticles[i].next;
            if (i < 0) {
                return g;
            }
            p = &mParticles[i];
            ParticleBuildGlass((GlassShard *)p, &pos, &edge, &center, 6, textured);
            pos.vy += stepY;
            pos.vz += stepZ;
            p->vel.vy = ((rand() & 0xF) + 1) << 11;
            p->spin = s2;
            i = mParticles[i].next;
            if (i < 0) {
                return g;
            }
        }
    }
    return g;
}

void ParticleStartRain(void) {
    VECTOR32 mask = mWeatherMask;
    VECTOR32 pos;
    VECTOR32 dir = mOriginVector;
    ParticleGroup *g;

    pos = *(VECTOR32 *)gameObjectsInfo[gPlayerOffset].runtime->move;
    pos.vy += 0xFF;
    ParticleInitEmitterMask(&pos, &mask);
    ParticleInitLifeColor(1, 0x202020);
    mStartFlags = 0x200;
    ParticleInitDirection(&dir, 0, 0);
    g = ParticlePoolAllocate(80, NULL);
    if (g != NULL) {
        g->wind = -0x2916;
        g->updateType = 2;
        g->size = 0;
        g->aux = 0;
        g->drawType = 3;
        ParticleStart(g, 80);
    }
    g->drawType = PARTICLE_DRAW_NONE;
}

void ParticleStartSnow(void) {
    VECTOR32 mask;
    VECTOR32 pos;
    VECTOR32 dir;
    ParticleGroup *g;

    if (mSnowGroup == NULL) {
        mask = mWeatherMask;
        dir = mOriginVector;
        pos = *(VECTOR32 *)gameObjectsInfo[gPlayerOffset].runtime->move;
        mStartFlags = 0x200;
        pos.vy += 0xFF;
        ParticleInitEmitterMask(&pos, &mask);
        ParticleInitAngle(0x555, 0x3FF, 0xFF);
        ParticleInitLifeColor(3, 0xFFFFFF);
        ParticleInitDirection(&dir, 0, 0);
        g = ParticlePoolAllocate(80, NULL);
        if (g != NULL) {
            g->size = 8;
            g->wind = -0xA46;
            g->aux = 0;
            g->updateType = 3;
            g->drawType = 0;
            ParticleStart(g, 80);
            g->drawType = PARTICLE_DRAW_NONE;
            mSnowGroup = g;
        }
    }
}

void ParticleStopSnow(void) {
    if (mSnowGroup) {
        ParticleGroupFree(mSnowGroup);
        mSnowGroup = NULL;
    }
}

void ParticleGroupUpdateWind(ParticleGroup *g) {
    s32 c = rcos(mWindPhaseX);
    s32 s = rsin(mWindPhaseZ);
    s32 angle = (s >> 5) + 0x200;
    s32 bias;
    s32 mag = (s + (bias = c + 0x4000)) >> 6;

    c = rcos(angle);
    s = rsin(angle);
    mWindPhaseX += 3;
    mWindPhaseZ += 4;
    mWind.vx = (mag * c) >> 12;
    mWind.vz = (mag * s) >> 12;
}

void ParticleGroupUpdateRain(ParticleGroup *g) {
    s32 a = rsin(mRainWindPhase);
    s32 b = rsin(mRainWindPhase2);
    s32 bias;

    g->wind = (a >> 3) + (bias = (b >> 3) - 0x6000);
    mRainWindPhase += 0xC0;
    mRainWindPhase2 += 0x100;
    ParticleGroupUpdateWind(g);
}

void ParticleUpdateFragmentMeterFrictionFloor(ParticleGroup *g) {
    s32 prev = 0;
    s32 i = g->head;
    s32 next;
    Particle *p;
    s32 range;

    while (i >= 0) {
        p = &mParticles[i];
        next = p->next;
        if (--p->state == 0) {
            ParticleFree(g, p, prev, i);
        } else {
            p->pos.vx += p->vel.vx;
            p->pos.vy += p->vel.vy >= 0 ? p->vel.vy >> 12 : -(-p->vel.vy >> 12);
            p->pos.vz += p->vel.vz;
            p->vel.vy += g->wind;
            p->vel.vx -= (p->vel.vx + 1) >> 4;
            p->vel.vz -= (p->vel.vz + 1) >> 4;
            if (p->pos.vy < g->aux) {
                p->vel.vy = -p->vel.vy >> ((rand() & 1) + 2);
                range = ParticleRangeMask(p->vel.vy >> 11);
                p->vel.vx = (rand() & range) - (range >> 1);
                p->vel.vz = (rand() & range) - (range >> 1);
                p->pos.vy = g->aux;
            }
            p->angle += p->spin;
            prev = i;
        }
        i = next;
    }
}

/* Explosion fireballs: animated sprites respawned around the (drifting) group centre */
void ParticleUpdateExplosion(ParticleGroup *g) {
    VECTOR32 cam;
    VECTOR32 dir;
    Particle *p;
    s32 prev = 0;
    s32 set = 0;
    s32 i = g->head;
    u32 fade = g->fade;
    s32 next;
    s32 j;
    s32 min;
    s32 c;
    s32 col;
    s32 range;
    s32 spread;
    s32 offset;
    s32 frame;
    s32 mode;
    s32 shift;
    s32 tpage;
    s32 vy;
    s32 drag;
    EGSSprite *sprite;
    EGSTexture *tex;

    if ((s32)fade < 0) {
        if (fade & 0xFF0000) {
            set = 3;
            g->fade = fade - 0x10000;
        } else if (fade & 0xFF00) {
            set = 2;
            if ((fade & 0xFF00) != 0xFF00) {
                g->fade = fade - 0x100;
            }
            if (!(g->flags & 0x800)) {
                if ((g->id & 0x3FFF) < 0xFFF && mFireLightGroup != g) {
                    mFireLightGroup = g;
                    mFireLightSize = g->size;
                    mFireLightPos = mParticles[i].pos;
                }
                if (g->id == 0) {
                    mFireLightPos = mParticles[i].pos;
                }
            }
        } else {
            set = 3;
            if ((fade & 0xFF) != 0xFF && fade != 0x80000000) {
                g->fade = fade - 1;
            }
            if (mFireLightGroup == g) {
                mFireLightGroup = NULL;
            }
        }
    }
    if (g->flags & 0x800) {
        g->x += g->dx >= 0 ? g->dx >> 6 : -(-g->dx >> 6);
        g->y += g->dy >= 0 ? g->dy >> 6 : -(-g->dy >> 6);
        g->z += g->dz >= 0 ? g->dz >> 6 : -(-g->dz >> 6);
        g->dy += g->wind >> 7;
        if (g->y < mDefaultFloorY) {
            g->fade = 0x80000000;
            g->y = mDefaultFloorY;
        }
        min = 100;
        for (c = j = g->head; c >= 0; c = p->next) {
            p = &mParticles[c];
            if (--p->state < min) {
                j = c;
                min = p->state;
            }
        }
        mParticles[j].state = 0;
        /* separate from c: reusing c here made c outlive j, so cse took c as the head's class reg */
        col = (g->y - mDefaultFloorY) >> 1;
        if (col >= 0x100) {
            col = 0xFF;
        }
        mParticles[j].color = (col << 16) | (col << 8) | col;
    }
    while (i >= 0) {
        p = &mParticles[i];
        p->state--;
        next = p->next;
        if (g->id >= 0) {
            if (p->state > 0) {
                goto show;
            }
            if (g->fade == 0x80000000) {
                ParticleFree(g, p, prev, i);
                i = next;
                continue;
            }
            if ((s32)g->fade < 0) {
                p->angle = set;
                if (set == 3) {
                    EGSTextureSetSpriteTransparency((EGSSprite *)p->prim, 3);
                    p->spin = gMultiTextures[3].count - 1;
                } else {
                    if (!(g->flags & 0x800)) {
                        EGSTextureSetSpriteTransparency((EGSSprite *)p->prim, 1);
                    } else {
                        EGSTextureSetSpriteTransparency((EGSSprite *)p->prim, 3);
                    }
                    p->spin = gMultiTextures[set].count - 5;
                }
                if (!(g->fade & 0xFFFF00)) {
                    g->size -= g->size >> 4;
                }
            }
            p->state = p->unk60 = p->spin + (rand() & 7);
            range = g->size * 127;
            spread = range >> 7;
            p->pos.vx = (spread & rand()) - (offset = range >> 8) + g->x;
            p->pos.vz = (spread & rand()) - offset + g->z;
            if (g->flags & 0x2000) {
                cam.vx = (*mCameraFrame)->pos.vx;
                cam.vy = (*mCameraFrame)->pos.vy;
                cam.vz = (*mCameraFrame)->pos.vz;
                cam.vy = -cam.vy;
                dir.vx = (*mCameraFrame)->m[0][2];
                dir.vy = (*mCameraFrame)->m[1][2];
                dir.vz = (*mCameraFrame)->m[2][2];
                dir.vy = -dir.vy;
                p->pos.vx = cam.vx + (dir.vx >> 4);
                p->pos.vz = cam.vz + (dir.vz >> 4);
                p->pos.vy = cam.vy + (dir.vy >> 4);
                if (g->x < 0) {
                    p->pos.vx -= dir.vz >> 5;
                    p->pos.vz += dir.vx >> 5;
                }
                if (g->x > 0) {
                    p->pos.vx += dir.vz >> 5;
                    p->pos.vz -= dir.vx >> 5;
                }
                p->vel.vx = (rand() & 0xF) - 7;
                p->vel.vy = ((rand() & 0xF) - 7) << 12;
                p->vel.vz = (rand() & 0xF) - 7;
            } else if (g->flags & 0x40000) {
                if (g->aux != 1) {
                    p->pos.vy = (spread & rand()) - offset + g->y;
                    spread = range >> 9;
                    p->vel.vx = g->dx + (spread & rand()) - (range >> 10);
                    p->vel.vy = (g->dy + (spread & rand()) - (range >> 10)) << 12;
                    p->vel.vz = g->dz + (spread & rand()) - (range >> 10);
                }
            } else {
                range >>= 9;
                p->pos.vy = (spread & rand()) + g->y;
                p->vel.vx = (offset & rand()) - range;
                p->vel.vy = (offset & rand()) << 10;
                p->vel.vz = (offset & rand()) - range;
            }
        } else if (p->state <= 0) {
            ParticleFree(g, p, prev, i);
            i = next;
            continue;
        }
    show:
        frame = p->spin * p->state / p->unk60;
        sprite = (EGSSprite *)p->prim;
        if ((s32)g->fade >= 0) {
            set = g->aux;
        } else {
            set = p->angle;
        }
        tex = &gMultiTextures[set].textures[p->spin - frame];
        mode = tex->image.pmode & 3;
        shift = 2 - mode;
        tpage = GetTPage(mode, 0, tex->image.px, tex->image.py) & 0x1F;
        if (tpage < 16) {
            sprite->u = (tex->image.px - tpage * 64) << shift;
        } else {
            sprite->u = (tex->image.px - (tpage - 16) * 64) << shift;
        }
        sprite->v = tex->image.py;
        sprite->tpage = tpage;
        do { /* loop-depth ref weight: tex (s0) must outrank p (s1) in global-alloc */
            sprite->w = tex->image.pw << shift;
        } while (0);
        sprite->h = tex->image.ph;
        sprite->mx = sprite->w >> 1;
        sprite->my = sprite->h >> 1;
        sprite->cx = tex->image.cx;
        sprite->cy = tex->image.cy;
        sprite->attribute |= 0x80000000 | (mode << 24);
        if (!(g->flags & 0x800)) {
            p->pos.vx += p->vel.vx;
            p->pos.vy += (vy = p->vel.vy + g->wind) >= 0 ? vy >> 12 : -(-vy >> 12);
            p->pos.vz += p->vel.vz;
            if (g->flags & 0x10) {
                drag = (g->flags & 0x1000) ? 4 : 2;
                p->vel.vx -= (p->vel.vx + 1) >> drag;
                p->vel.vy -= (p->vel.vy + 1) >> drag;
                p->vel.vz -= (p->vel.vz + 1) >> drag;
            }
        }
        prev = i;
        i = next;
    }
}

/* GPU code word: r, g, b and the primitive code in the top byte */
typedef union ParticleRGBC {
    u32 word;
    struct {
        u8 r, g, b, code;
    } c;
} ParticleRGBC;

/* Particle display primitive (Particle + 0x28) drawn as a flat triangle */
typedef struct ParticlePolyF3 {
    /* 0x00 */ s32 data;
    /* 0x04 */ s32 z;
    /* 0x08 */ u8 unk08[4];
    /* 0x0C */ ParticleRGBC rgbc0;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ s32 xy1;
    /* 0x18 */ s32 xy2;
} ParticlePolyF3;


/* Same layout as libgte MATRIX (egsmath.h conflicts with this file's prototypes) */
typedef struct CameraMatrix {
    /* 0x00 */ s16 m[3][3];
    /* 0x14 */ s32 t[3];
} CameraMatrix;

/* Particle display primitive (Particle + 0x28) drawn as a scaled sprite */
typedef struct ParticleSprite {
    /* 0x00 */ u32 tag;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ u8 unk08[0xC];
    /* 0x14 */ u8 r;
    /* 0x15 */ u8 g;
    /* 0x16 */ u8 b;
    /* 0x17 */ u8 unk17[5];
    /* 0x1C */ s16 w;
    /* 0x1E */ s16 h;
    /* 0x20 */ u8 unk20[4];
    /* 0x24 */ s32 z;
} ParticleSprite;

typedef struct {
    s16 x, y;
} ParticleScreenPos;
extern ParticleScreenPos POSITION; /* screen centre */

void EGSDisplayAddSprite(void *display, void *prim);

#define CAMERA_MATRIX (*(CameraMatrix **)*gCamera)
#define SPRITE(p) ((ParticleSprite *)(p)->prim)

/* Glows: camera-facing sprites sized by the projected height of the group.
 * The delete/add loops use their own block-local pointers (e, f) and the main loop q
 * (`i = q->next`, as in ParticleDisplayPolyWorld). The do-while(0) around the tag store
 * raises sprite's loop-weighted refs so it outranks q for s0. */
static inline s16 ScreenOX(void) { return POSITION.x - 0xC0; }
static inline s16 ScreenOY(void) { return POSITION.y - 0x78; }
#define SCREEN_OX ScreenOX()
#define SCREEN_OY ScreenOY()
static inline s16 ScreenY(s32 vy) { vy = -vy; return vy - ScreenOY(); }
void ParticleDisplayPolyFlat4(ParticleGroup *g) {
    VECTOR32 screen;
    void *display[2];
    VECTOR32 pos;
    VECTOR32 up;
    CameraMatrix m;
    void *display2[6];
    s32 i;
    s32 height;
    s32 infrared;
    s32 prev;
    s32 added;
    s32 scale;
    s32 top;
    s32 w;
    s32 depth;
    s32 bias;
    Particle *p;
    Particle *q;
    Particle *e;
    Particle *f;
    ParticleSprite *sprite;

    CameraGetDisplay(gCamera, display);
    i = g->head;
    height = g->size;
    infrared = ((u8 *)display[0])[6] & 0x10;
    m.m[0][0] = CAMERA_MATRIX->m[0][0];
    m.m[0][1] = -CAMERA_MATRIX->m[0][1];
    m.m[0][2] = CAMERA_MATRIX->m[0][2];
    m.m[1][0] = -CAMERA_MATRIX->m[1][0];
    m.m[1][1] = CAMERA_MATRIX->m[1][1];
    m.m[1][2] = -CAMERA_MATRIX->m[1][2];
    m.m[2][0] = CAMERA_MATRIX->m[2][0];
    m.m[2][1] = -CAMERA_MATRIX->m[2][1];
    m.m[2][2] = CAMERA_MATRIX->m[2][2];
    prev = 0;
    added = 0;
    height *= 16;
    up.vx = m.m[0][1];
    up.vy = m.m[1][1];
    up.vz = m.m[2][1];
    p = &mParticles[i];
    pos.vx = p->pos.vx + ((up.vx * height) >> 12);
    pos.vy = p->pos.vy + ((up.vy * height) >> 12);
    pos.vz = p->pos.vz + ((up.vz * height) >> 12);
    EGSDisplayTransformWorldToScreen(&pos, &screen);
    scale = 0;
    if (screen.vz > 0 && (u32)(screen.vx + 0xFF) < 0x1FF) {
        scale = screen.vy;
        EGSDisplayTransformWorldToScreen(&p->pos, &screen);
        if (screen.vy >= scale) {
            scale = 0;
        } else {
            top = scale - screen.vy;
            scale = top << 6;
            if ((s32)g->fade >= 0 && g->aux == 3) {
                scale = top << 7;
            }
            if (scale > 0x7FFF) {
                scale = 0x7FFF;
            }
        }
    }
    if (g->unk25 == 0) {
        if (scale != 0) {
            added = 1;
            g->unk25 = 1;
        }
    } else if (scale == 0) {
        CameraGetDisplay(gCamera, display2);
        for (i = g->head; i >= 0; i = e->next) {
            e = &mParticles[i];
            EGSDisplayDeleteSprite(display2[0], e->prim);
        }
        g->unk25 = 0;
        return;
    }
    while (i >= 0) {
        q = &mParticles[i];
        sprite = SPRITE(q);
        if (i != g->head) {
            EGSDisplayTransformWorldToScreen(&q->pos, &screen);
        }
        if (screen.vz <= 0) {
            if (g->id < 0) {
                ParticleFree(g, q, prev, i);
                goto next;
            }
        } else {
            if (g->aux == 1) {
                mGlowPulseCounter++;
                mGlowPulsePhase += (rcos(gSystemTick) + 0x2000) >> 6;
                SPRITE(q)->w = scale + ((scale * rcos(mGlowPulsePhase * ((mGlowPulseCounter + 1) & 1))) >> 14);
                SPRITE(q)->h = scale + ((scale * rcos(mGlowPulsePhase * ((mGlowPulseCounter + 1) & 3))) >> 15);
                SPRITE(q)->x = screen.vx - SCREEN_OX;
                SPRITE(q)->y = ScreenY(screen.vy);
            } else {
                w = scale;
                if ((s32)g->fade < 0 && q->angle == 3 && w < 0x4000) {
                    w *= 2;
                }
                sprite->x = screen.vx - SCREEN_OX;
                sprite->y = ScreenY(screen.vy);
                sprite->w = w;
                sprite->h = w;
            }
            depth = (screen.vz >> 2) - (screen.vz >> 4);
                depth += (bias = g->depthBias - 16);
            if (depth >= 0) {
                sprite->z = depth;
            } else {
                sprite->z = 0;
            }
            do {
                sprite->tag &= 0x7FFFFFFF;
            } while (0);
            if (infrared) {
                sprite->r = 0;
                sprite->g = (u32)(((u8 *)&q->color)[2] + ((u8 *)&q->color)[1] + ((u8 *)&q->color)[0]) >> 2;
                sprite->b = 0;
            } else {
                sprite->r = q->color;
                sprite->g = (u32)q->color >> 8;
                sprite->b = ((u16 *)&q->color)[1];
            }
        }
        prev = i;
    next:
        i = q->next;
        mTrianglesDrawn++;
    }
    if (added) {
        for (i = g->head; i >= 0; i = f->next) {
            f = &mParticles[i];
            EGSDisplayAddSprite(display[0], f->prim);
        }
    }
}

INCLUDE_RODATA("asm/main/nonmatchings/particle", mWeatherMask);

/* Falling glass: shatters into shards when it reaches the floor */
void ParticleUpdateGlass(ParticleGroup *g) {
    VECTOR32 mask = { 0x1F, 0x1F, 0x1F };
    VECTOR32 pos;
    VECTOR32 screen;
    s32 prev = 0;
    s32 i = g->head;
    s32 next;
    s32 j;
    s32 angle;
    s32 depth;
    s32 bias;
    Particle *p;
    Particle *q;
    ParticleGroup *shards;

    while (i >= 0) {
        p = &mParticles[i];
        next = p->next;
        if (p->pos.vy < g->aux) {
            if (!(i & 1) && mParticlesInUse + 12 < PARTICLE_MAX - 40) {
                p->vel.vy = ~p->vel.vy >> 3;
                pos.vx = p->pos.vx;
                pos.vy = g->aux;
                pos.vz = p->pos.vz;
                ParticleInitEmitterMask(&pos, &mask);
                ParticleInitAngle(0x555, 3, 0);
                ParticleInitLifeColor(8, 0xEF9F9F);
                mStartFlags = 0x322;
                ParticleInitDirection(&p->vel, 0x7FF, 0);
                shards = ParticlePoolAllocate(6, NULL);
                if (shards != NULL) {
                    shards->size = 4;
                    shards->wind = -0x2916;
                    shards->aux = 0;
                    shards->updateType = PARTICLE_UPDATE_NONE;
                    shards->drawType = 0;
                    ParticleStart(shards, 6);
                    j = shards->head;
                    shards->wind = 0;
                    while (j >= 0) {
                        angle = rand();
                        q = &mParticles[j];
                        q->vel.vx = rcos(angle) >> 8;
                        q->vel.vy = 0;
                        q->vel.vz = rsin(angle) >> 8;
                        EGSDisplayTransformWorldToScreen(&q->pos, &screen);
                        depth = (screen.vz >> 2) - (screen.vz >> 4);
                depth += (bias = g->depthBias - 16);
                        if (depth >= 0) {
                            q->depth = depth;
                        } else {
                            q->depth = 0;
                        }
                        j = q->next;
                    }
                }
            }
            ParticleFree(g, p, prev, i);
        } else {
            prev = i;
            p->pos.vy += p->vel.vy >= 0 ? p->vel.vy >> 12 : -(-p->vel.vy >> 12);
            p->angle += p->spin;
            p->unk5E -= 3;
            p->pos.vx += p->vel.vx;
            p->pos.vz += p->vel.vz;
            p->vel.vy += g->wind;
        }
        i = next;
    }
}

/* View of GameObjectAnim's bounding box */
typedef struct SnowAnimView {
    /* 0x00 */ u8 unk00[0x1C];
    /* 0x1C */ struct {
        u8 unk00[4];
        s16 x, y, z;
    } *box;
} SnowAnimView;

/* Particle display primitive (Particle + 0x28) drawn as a gouraud line */
typedef struct ParticleLine {
    /* 0x00 */ s32 data;
    /* 0x04 */ s32 z;
    /* 0x08 */ u8 unk08[4];
    /* 0x0C */ ParticleRGBC rgbc0;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ u32 rgb1;
    /* 0x18 */ s32 xy1;
} ParticleLine;

/* Rain: falling gouraud lines in a box around the camera, with a splash at the floor */
void ParticleDisplayRain(ParticleGroup *g) {
    VECTOR32 cam;
    VECTOR32 old;
    VECTOR32 dir;
    VECTOR32 screen;
    VECTOR32 player;
    GameObjectRuntime *gobj = gameObjectsInfo[gPlayerOffset].runtime;
    s32 i = g->head;
    SnowAnimView *anim;
    s32 size;
    s32 fall;
    s32 top;
    s32 windX;
    s32 windZ;
    s32 floor;
    s32 c;
    u32 color;
    u32 head;
    u32 tail;
    s32 odd;
    s32 width;
    s32 x;
    s32 d;
    s32 depth;
    s32 height;
    Particle *p;
    ParticleLine *line;

    ParticleGroupUpdateRain(g);
    anim = (SnowAnimView *)gobj->anim;
    size = (anim->box->x + anim->box->y + anim->box->z) >> 1;
    windX = mWind.vx >> 3;
    fall = g->wind >> 8;
    windZ = mWind.vz >> 3;
    if (size > 0x1000) {
        size = 0x1000;
    }
    c = (size >> 6) + 0x10;
    color = (c << 16) + (c << 8) + c;
    if (color & 0xFF000000) {
        head = (color & 0xFFFFFF) | 0x50000000;
    } else {
        head = color | 0x50000000;
    }
    c >>= 1;
    tail = (c << 16) + (c << 8) + c;
    if (gSniperMode && gCurrentWeapon == 12) {
        head &= 0xFF00FF00;
        tail &= 0xFF00;
    }
    player.vx = ((AnimFramesView *)gobj->anim)->frames[13]->pos.vx;
    player.vy = ((AnimFramesView *)gobj->anim)->frames[13]->pos.vy;
    player.vz = ((AnimFramesView *)gobj->anim)->frames[13]->pos.vz;
    top = player.vy = -player.vy;
    floor = ParticleFindFloor(mDefaultFloorY);
    cam.vx = (*mCameraFrame)->pos.vx;
    cam.vy = (*mCameraFrame)->pos.vy;
    cam.vz = (*mCameraFrame)->pos.vz;
    cam.vy = -cam.vy;
    dir.vx = (*mCameraFrame)->m[0][2];
    dir.vy = (*mCameraFrame)->m[1][2];
    dir.vz = (*mCameraFrame)->m[2][2];
    dir.vy = -dir.vy;
    cam.vx += dir.vx >> 3;
    cam.vz += dir.vz >> 3;
    while (i >= 0) {
        p = &mParticles[i];
        line = (ParticleLine *)p->prim;
        odd = i & 1;
        if (p->state <= odd) {
            p->pos.vx = cam.vx + (rand() & 0x3FF) - 0x1FF;
            p->pos.vy = top - (height = (i & 0x1F) - 0x104);
            p->pos.vz = cam.vz + (rand() & 0x3FF) - 0x1FF;
            p->state = 3;
            line->rgbc0.word = head;
            line->rgb1 = tail;
        }
        if (p->pos.vx < cam.vx - 0x1FF) {
            p->pos.vx += 0x3FF;
        }
        if (cam.vx + 0x1FF < p->pos.vx) {
            p->pos.vx -= 0x3FF;
        }
        if (p->pos.vz < cam.vz - 0x1FF) {
            p->pos.vz += 0x3FF;
        }
        if (cam.vz + 0x1FF < p->pos.vz) {
            p->pos.vz -= 0x3FF;
        }
        mTrianglesDrawn++;
        old = p->pos;
        p->pos.vy += fall;
        if (p->pos.vy <= floor) {
            width = (4 - p->state) << 1;
            if (p->state == 3) {
                p->pos.vx = old.vx + windX * (floor - old.vy) / fall;
                p->pos.vz = old.vz + windZ * (floor - old.vy) / fall;
                if (!odd) {
                    line->rgb1 = head & 0xFFFFFF;
                    if (tail & 0xFF000000) {
                        line->rgbc0.word = (tail & 0xFFFFFF) | 0x50000000;
                    } else {
                        line->rgbc0.word = tail | 0x50000000;
                    }
                }
            }
            p->pos.vy = floor;
            EGSDisplayTransformWorldToScreen(&p->pos, &screen);
            if (screen.vz > 0) {
                width >>= (cam.vy - floor) >> 8;
                line->xy0 = -(screen.vy << 16) + (u16)(screen.vx - width);
                line->xy1 = -(screen.vy << 16) + (u16)(screen.vx + width);
                {
                    s32 bias; /* separate temp keeps (unk26 - 16) from reassociating */

                    depth = (screen.vz >> 2) - (screen.vz >> 4) + (bias = g->depthBias - 16);
                }
                if (depth >= 0) {
                    line->z = depth;
                } else {
                    line->z = 0;
                }
            } else {
                line->xy0 = line->xy1 = 0x4000400;
            }
            p->state--;
        } else {
            p->pos.vx += windX;
            p->pos.vz += windZ;
            EGSDisplayTransformWorldToScreen(&old, &screen);
            if (screen.vz > 0) {
                x = screen.vx;
                p->xy1 = -(screen.vy << 16) + (u16)x;
                EGSDisplayTransformWorldToScreen(&p->pos, &screen);
                if (screen.vz > 0 && (d = screen.vx - x, (d >= 0 ? d : -d) < 0x40)) {
                    p->xy0 = -(screen.vy << 16) + (u16)screen.vx;
                    {
                        s32 bias;

                        depth = (screen.vz >> 2) - (screen.vz >> 4) + (bias = g->depthBias - 16);
                    }
                    if (depth >= 0) {
                        p->depth = depth;
                    } else {
                        p->depth = 0;
                    }
                } else {
                    line->xy0 = line->xy1 = 0x4000400;
                }
            } else {
                p->xy0 = p->xy1 = 0x4000400;
            }
        }
        line->rgbc0.c.code |= 2;
        i = p->next;
    }
}


static s32 mSnowBrightness = 0x50; /* snow brightness, follows the player's size */
static s32 mParticleUnused = 0; /* .sdata, unreferenced (taken as this file's) */


/* Snow flakes: a box of flat triangles that follows the camera */
void ParticleUpdateSnow(ParticleGroup *g) {
    VECTOR32 center;
    VECTOR32 dir;
    VECTOR32 screen;
    s32 i = g->head;
    s32 size;
    s32 delta;
    s32 fall;
    s32 floor;
    s32 depth;
    s32 bias;
    s32 height;
    s32 c;
    s32 angle;
    s32 x;
    s32 y;
    u32 color;
    Particle *p;
    ParticlePolyF3 *poly;
    SnowAnimView *anim;

    ParticleGroupUpdateRain(g);
    anim = (SnowAnimView *)gameObjectsInfo[gPlayerOffset].runtime->anim;
    size = (anim->box->x + anim->box->y + anim->box->z) >> 1;
    fall = (g->wind >> 12) + (g->wind >> 13);
    if (size > 0x1000) {
        size = 0x1000;
    }
    delta = (size >> 7) + 0x20;
    delta -= mSnowBrightness;
    if (delta > 8) {
        delta = 8;
    } else if (delta < -8) {
        delta = -8;
    }
    mSnowBrightness += delta;
    floor = 0;
    if (mDefaultFloorY >= 0) {
        floor = levelFloorY[gSysInfo.level][0];
    }
    center.vx = (*mCameraFrame)->pos.vx;
    center.vy = (*mCameraFrame)->pos.vy;
    center.vz = (*mCameraFrame)->pos.vz;
    center.vy = -center.vy;
    dir.vx = (*mCameraFrame)->m[0][2];
    dir.vy = (*mCameraFrame)->m[1][2];
    dir.vz = (*mCameraFrame)->m[2][2];
    dir.vy = -dir.vy;
    center.vx += (dir.vx >> 2) - (dir.vx >> 4);
    center.vz += (dir.vz >> 2) - (dir.vz >> 4);
    while (i >= 0) {
        p = &mParticles[i];
        if (p->pos.vy < floor) {
            p->pos.vx = center.vx + (rand() & 0x3FF) - 0x1FF;
            p->pos.vy = floor + (height = i * 4 + 500);
            p->pos.vz = center.vz + (rand() & 0x3FF) - 0x1FF;
        }
        if (p->pos.vx < center.vx - 0x1FF) {
            p->pos.vx += 0x3FF;
        }
        if (center.vx + 0x1FF < p->pos.vx) {
            p->pos.vx -= 0x3FF;
        }
        if (p->pos.vz < center.vz - 0x1FF) {
            p->pos.vz += 0x3FF;
        }
        if (center.vz + 0x1FF < p->pos.vz) {
            p->pos.vz -= 0x3FF;
        }
        p->pos.vx += (mWind.vx - i + 40) >> 4;
        p->pos.vy += fall - ((i - 40) >> 4);
        p->pos.vz += (mWind.vz - i + 40) >> 4;
        angle = (s16)(p->angle += p->spin);
        EGSDisplayTransformWorldToScreen(&p->pos, &screen);
        poly = (ParticlePolyF3 *)p->prim;
        depth = (screen.vz >> 2) - (screen.vz >> 4);
                depth += (bias = g->depthBias - 16);
        if (depth >= 0) {
            poly->z = depth;
        } else {
            poly->z = 0;
        }
        c = (mSnowBrightness * ((0x7FB - screen.vz) >> 3)) >> 6;
        color = (c << 16) + (c << 8) + c;
        x = screen.vx + (rcos(angle) >> 11);
        y = (screen.vy + (rsin(angle) >> 11)) << 16;
        poly->xy0 = (u16)x - y;
        x = screen.vx + (rcos(angle + p->size) >> 11);
        y = (screen.vy + (rsin(angle + p->size) >> 11)) << 16;
        poly->xy1 = (u16)x - y;
        x = screen.vx + (rcos(angle + p->unk5C) >> 11);
        y = (screen.vy + (rsin(angle + p->unk5C) >> 11)) << 16;
        poly->xy2 = (u16)x - y;
        if (color & 0xFF000000) {
            poly->rgbc0.word = (color & 0xFFFFFF) | 0x20000000;
        } else {
            poly->rgbc0.word = color | 0x20000000;
        }
        poly->rgbc0.c.code |= 2;
        i = p->next;
        mTrianglesDrawn++;
    }
}

/* Triangle vertex in the particle's local frame: polar position plus an offset */
typedef struct ParticleTriVertex {
    /* 0x00 */ s16 angle;
    /* 0x02 */ s16 radius;
    /* 0x04 */ s16 offset;
} ParticleTriVertex;

/* View of a Particle as a world-space triangle (fields from 0x50 reused) */
typedef struct ParticleTriView {
    /* 0x00 */ u8 unk00[0x50];
    /* 0x50 */ ParticleTriVertex verts[3];
} ParticleTriView;

/* Particle display primitive (Particle + 0x28) drawn as a textured triangle */
typedef struct ParticlePolyFT3 {
    /* 0x00 */ s32 data;
    /* 0x04 */ s32 z;
    /* 0x08 */ u8 unk08[4];
    /* 0x0C */ ParticleRGBC rgbc0;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ u32 uv0;
    /* 0x18 */ s32 xy1;
    /* 0x1C */ u32 uv1;
    /* 0x20 */ s32 xy2;
} ParticlePolyFT3;

#define TRI(p) ((ParticleTriView *)(p))

/* World-space triangles (debris) spinning in the XY (type 3) or ZY (type 6) plane */
void ParticleDisplayPolyWorld(ParticleGroup *g) {
    VECTOR32 screen;
    VECTOR32 v;
    VECTOR32 w;
    Particle *p;
    s32 angle;
    s32 i;
    s32 prev;
    u32 color;
    s32 xy2;
    s32 xy0;
    s32 xy1;
    s32 depth;
    s32 bias;
    ParticlePolyF3 *poly;
    ParticlePolyFT3 *polyT;

    prev = 0;
    i = g->head;
    xy2 = 0x7FFFFFFF;

    while (i >= 0) {
        p = &mParticles[i];
        angle = p->angle;
        if (p->state > 0) {
            if (p->state < g->halfLife) {
                p->color -= g->fade;
            }
            /* do-while(0) keeps its loop notes: a sched barrier that keeps the color load ahead
             * of the unk25 test (else the birthing boost sinks it and reorg steals li 3) */
            do {
                color = p->color;
            } while (0);
            if (g->unk25 == 3) {
                v.vx = p->pos.vx + ((TRI(p)->verts[0].radius * rcos(angle + TRI(p)->verts[0].angle)) >> 12);
                v.vy = p->pos.vy + ((TRI(p)->verts[0].radius * rsin(angle + TRI(p)->verts[0].angle)) >> 12);
                v.vz = p->pos.vz + TRI(p)->verts[0].offset;
                EGSDisplayTransformWorldToScreen(&v, &screen);
                if (screen.vz <= 0) {
                    ParticleFree(g, p, prev, i);
                    goto done;
                }
                xy0 = (u16)screen.vx - (screen.vy << 16);
                v.vx = p->pos.vx + ((TRI(p)->verts[1].radius * rcos(angle + TRI(p)->verts[1].angle)) >> 12);
                v.vy = p->pos.vy + ((TRI(p)->verts[1].radius * rsin(angle + TRI(p)->verts[1].angle)) >> 12);
                v.vz = p->pos.vz + TRI(p)->verts[1].offset;
                EGSDisplayTransformWorldToScreen(&v, &screen);
                if (screen.vz <= 0) {
                    ParticleFree(g, p, prev, i);
                    goto done;
                }
                xy1 = (u16)screen.vx - (screen.vy << 16);
                v.vx = p->pos.vx + ((TRI(p)->verts[2].radius * rcos(angle + TRI(p)->verts[2].angle)) >> 12);
                v.vy = p->pos.vy + ((TRI(p)->verts[2].radius * rsin(angle + TRI(p)->verts[2].angle)) >> 12);
                v.vz = p->pos.vz + TRI(p)->verts[2].offset;
                EGSDisplayTransformWorldToScreen(&v, &screen);
                if (screen.vz <= 0) {
                    ParticleFree(g, p, prev, i);
                    goto done;
                }
                prev = i;
                xy2 = (u16)screen.vx - (screen.vy << 16);
            } else if (g->unk25 == 6) {
                w.vz = p->pos.vz + ((TRI(p)->verts[0].radius * rcos(angle + TRI(p)->verts[0].angle)) >> 12);
                w.vy = p->pos.vy + ((TRI(p)->verts[0].radius * rsin(angle + TRI(p)->verts[0].angle)) >> 12);
                w.vx = p->pos.vx + TRI(p)->verts[0].offset;
                EGSDisplayTransformWorldToScreen(&w, &screen);
                xy0 = (u16)screen.vx - (screen.vy << 16);
                if (screen.vz <= 0) {
                    ParticleFree(g, p, prev, i);
                    goto done;
                }
                w.vz = p->pos.vz + ((TRI(p)->verts[1].radius * rcos(angle + TRI(p)->verts[1].angle)) >> 12);
                w.vy = p->pos.vy + ((TRI(p)->verts[1].radius * rsin(angle + TRI(p)->verts[1].angle)) >> 12);
                w.vx = p->pos.vx + TRI(p)->verts[1].offset;
                EGSDisplayTransformWorldToScreen(&w, &screen);
                if (screen.vz <= 0) {
                    ParticleFree(g, p, prev, i);
                    goto done;
                }
                xy1 = (u16)screen.vx - (screen.vy << 16);
                w.vz = p->pos.vz + ((TRI(p)->verts[2].radius * rcos(angle + TRI(p)->verts[2].angle)) >> 12);
                w.vy = p->pos.vy + ((TRI(p)->verts[2].radius * rsin(angle + TRI(p)->verts[2].angle)) >> 12);
                w.vx = p->pos.vx + TRI(p)->verts[2].offset;
                EGSDisplayTransformWorldToScreen(&w, &screen);
                if (screen.vz <= 0) {
                    ParticleFree(g, p, prev, i);
                } else {
                    prev = i;
                    xy2 = (u16)screen.vx - (screen.vy << 16);
                }
            }
        done:
            if (xy2 != 0x7FFFFFFF) {
                if (g->flags & 0x8000) {
                    polyT = (ParticlePolyFT3 *)p->prim;
                    if (color & 0xFF000000) {
                        polyT->rgbc0.word = (color & 0xFFFFFF) | 0x24000000;
                    } else {
                        polyT->rgbc0.word = color | 0x24000000;
                    }
                    if (g->flags & 0x200) {
                        polyT->rgbc0.c.code |= 2;
                    }
                    polyT->xy0 = xy0;
                    polyT->xy1 = xy1;
                    polyT->xy2 = xy2;
                    depth = (screen.vz >> 2) - (screen.vz >> 4);
                depth += (bias = g->depthBias - 16);
                    if (depth >= 0) {
                        polyT->z = depth;
                    } else {
                        polyT->z = 0;
                    }
                } else {
                    poly = (ParticlePolyF3 *)p->prim;
                    if (color & 0xFF000000) {
                        poly->rgbc0.word = (color & 0xFFFFFF) | 0x20000000;
                    } else {
                        poly->rgbc0.word = color | 0x20000000;
                    }
                    if (g->flags & 0x200) {
                        poly->rgbc0.c.code |= 2;
                    }
                    poly->xy0 = xy0;
                    poly->xy1 = xy1;
                    poly->xy2 = xy2;
                    depth = (screen.vz >> 2) - (screen.vz >> 4);
                depth += (bias = g->depthBias - 16);
                    if (depth >= 0) {
                        poly->z = depth;
                    } else {
                        poly->z = 0;
                    }
                }
            }
        }
        i = p->next;
        mTrianglesDrawn++;
    }
}

/* View of MoveInfo's velocity */
typedef struct MoveVelView {
    /* 0x00 */ VECTOR32 pos;
    /* 0x10 */ VECTOR32 vel; /* << 12 */
} MoveVelView;

/* Shared particle step; returns 0 when the particle died */
s32 ParticleUpdateMovement(ParticleGroup *g, Particle *p) {
    u32 flags = g->flags;
    s32 alive = 1;
    MoveVelView *move;
    s16 life;
    s32 half;
    s32 quarter;
    s32 r0;
    s32 r1;
    s32 vy;

    if (!(flags & 0x80)) {
        p->state--;
    }
    if (p->state == 0) {
        goto dead;
    }
    if (p->state < g->halfLife) {
        p->color -= g->fade;
    }
    if (g->flags & 0x20000) {
        move = (MoveVelView *)gameObjectsInfo[g->gobjId].runtime->move;
        p->pos.vx += move->vel.vx >> 12;
        p->pos.vy += move->vel.vy >> 12;
        p->pos.vz += move->vel.vz >> 12;
    }
    p->pos.vy += p->vel.vy >= 0 ? p->vel.vy >> 12 : -(-p->vel.vy >> 12);
    p->pos.vx += p->vel.vx;
    p->pos.vz += p->vel.vz;
    if (flags & 0x4000) {
        p->pos.vx += mWind.vx >> 5;
        p->pos.vz += mWind.vz >> 5;
    }
    p->vel.vy += g->wind;
    if (flags & 0x10) {
        p->vel.vx -= (p->vel.vx + 1) >> 4;
        p->vel.vz -= (p->vel.vz + 1) >> 4;
    }
    if (!(flags & 0x20) && p->pos.vy < g->aux) {
        if (flags & 0x80) {
        dead:
            alive = 0;
        } else if (flags & 0x40) {
            life = p->state;
            { s32 rnd = rand() & life;
            /* empty do-while(0): its loop notes are a sched barrier that keeps the and ahead of the vel.vx load */
            do {
            } while (0);
            vy = p->vel.vx;
            half = life >> 1;
            p->vel.vx = (vy >> 1) + rnd - half; }
            p->vel.vz = (p->vel.vz >> 1) + (rand() & life) - half;
            r0 = rand();
            r1 = rand() & half;
            quarter = life >> 2;
            vy = p->vel.vy >> ((r0 & 1) + 1);
            vy = vy >= 0 ? vy : -vy;
            vy += r1;
            vy -= quarter;
            p->vel.vy = vy;
            p->pos.vy = g->aux;
        } else {
            p->pos.vy = g->aux;
            p->vel.vx = 0;
            p->vel.vy = 0;
            p->vel.vz = 0;
        }
    }
    return alive;
}


void ParticleUpdateLineMeter(ParticleGroup *g) {
    VECTOR32 screen;
    s32 prev = 0;
    s32 i = g->head;
    s32 next;
    Particle *p;
    ParticleLine *line;
    MoveVelView *move;
    s32 depth;
    s32 bias;
    u32 color;

    while (i >= 0) {
        p = &mParticles[i];
        next = p->next;
        if (g->flags & 0x10000) {
            move = (MoveVelView *)gameObjectsInfo[g->gobjId].runtime->move;
            p->pos.vx += move->vel.vx >> 13;
            p->pos.vy += move->vel.vy >> 13;
            p->pos.vz += move->vel.vz >> 13;
        }
        EGSDisplayTransformWorldToScreen(&p->pos, &screen);
        line = (ParticleLine *)p->prim;
        if (screen.vz <= 0 || !ParticleUpdateMovement(g, p)) {
            goto free;
        }
        line->xy1 = (u16)screen.vx - (screen.vy << 16);
        depth = (screen.vz >> 2) - (screen.vz >> 4);
                depth += (bias = g->depthBias - 16);
        if (depth >= 0) {
            line->z = depth;
        } else {
            line->z = 0;
        }
        EGSDisplayTransformWorldToScreen(&p->pos, &screen);
        if (screen.vz <= 0) {
        free:
            ParticleFree(g, p, prev, i);
            i = next;
        } else {
            color = p->color;
            if ((g->flags & 2) && !((gSystemTick + i) & 0xF)) {
                color = 0xFFFFFF;
            }
            line->xy0 = (u16)screen.vx - (screen.vy << 16);
            if (color & 0xFF000000) {
                line->rgbc0.word = (color & 0xFFFFFF) | 0x50000000;
            } else {
                line->rgbc0.word = color | 0x50000000;
            }
            if (g->flags & 0x400) {
                line->rgb1 = (u32)(p->color & 0xFEFEFE) >> 1;
            } else {
                line->rgb1 = p->color;
            }
            prev = i;
            if (g->flags & 0x200) {
                line->rgbc0.c.code |= 2;
            }
            i = next;
        }
    }
}

s32 getShift(s32 n) {
    s32 shift = 0;

    while (n > 0) {
        n >>= 1;
        shift++;
    }
    return shift - 1;
}

/* Spinning flat triangles (debris), scaled by the projected size of the group's first particle */
void ParticleDisplayPolyFlat(ParticleGroup *g) {
    VECTOR32 top;
    VECTOR32 screen;
    VECTOR32 center;
    s32 i = g->head;
    s32 prev;
    s32 next;
    s32 size = g->size;
    s32 depth;
    s32 bias;
    s32 color;
    s32 angle;
    s32 x;
    s32 y;
    Particle *p;
    Particle *first = &mParticles[i];
    ParticlePolyF3 *poly;

    EGSDisplayTransformWorldToScreen(&first->pos, &screen);
    top.vx = first->pos.vx;
    prev = 0;
    top.vy = first->pos.vy + size;
    size = screen.vy;
    top.vz = first->pos.vz;
    EGSDisplayTransformWorldToScreen(&top, &screen);
    size = screen.vy - size;
    if (g->maxSize < size) {
        size = g->maxSize;
    }
    mTriangleSizeShift = getShift(size);
    while (i >= 0) {
        p = &mParticles[i];
        angle = p->angle;
        next = p->next;
        if (g->updateType == PARTICLE_UPDATE_NONE && !ParticleUpdateMovement(g, p)) {
            ParticleFree(g, p, prev, i);
            goto cont;
        }
        poly = (ParticlePolyF3 *)p->prim;
        if (p->color & 0xFF000000) {
            poly->rgbc0.word = (p->color & 0xFFFFFF) | 0x20000000;
        } else {
            /* do-while(0) keeps its loop notes, so flow.c weights refs inside it by loop
             * depth 2: 0x20000000 refs 7 -> 8 outranks next, which is spilled as in the original */
            do {
                poly->rgbc0.word = p->color | 0x20000000;
            } while (0);
        }
        if ((g->flags & 2) && !((gSystemTick + i) & 0xF)) {
            color = 0xFFFFFF;
            if (gSniperMode && gCurrentWeapon == 12) {
                color = 0xFF00;
            }
            poly->rgbc0.word = color | 0x20000000;
        }
        EGSDisplayTransformWorldToScreen(&p->pos, &center);
        if (center.vz <= 0) {
        free:
            ParticleFree(g, p, prev, i);
        } else {
            if (!(g->flags & 0x100)) {
                depth = (center.vz >> 2) - (center.vz >> 4) + (bias = g->depthBias - 16);
                if (depth >= 0) {
                    poly->z = depth;
                } else {
                    poly->z = 0;
                }
            }
            x = center.vx + (rcos(angle) >> (12 - mTriangleSizeShift));
            y = center.vy + (rsin(angle) >> (12 - mTriangleSizeShift));
            poly->xy0 = -(y << 16) + (u16)x;
            x = center.vx + (rcos(angle + p->size) >> (12 - mTriangleSizeShift));
            y = center.vy + (rsin(angle + p->size) >> (12 - mTriangleSizeShift));
            poly->xy1 = -(y << 16) + (u16)x;
            x = center.vx + (rcos(angle + p->unk5C) >> (12 - mTriangleSizeShift));
            y = center.vy + (rsin(angle + p->unk5C) >> (12 - mTriangleSizeShift));
            poly->xy2 = -(y << 16) + (u16)x;
            if (g->flags & 0x200) {
                poly->rgbc0.c.code |= 2;
            }
            prev = i;
        }
    cont:
        i = next;
        mTrianglesDrawn++;
    }
}

void ParticleUpdateTracer(ParticleGroup *g) {
    s32 prev = 0;
    s32 i = g->head;
    s32 next;
    Particle *p;
    VECTOR32 screen;
    VECTOR32 world;
    s32 depth;
    s32 bias;
    s32 dy;

    while (i >= 0) {
        p = &mParticles[i];
        next = p->next;
        if (--p->state == 0) {
            ParticleFree(g, p, prev, i);
        } else {
            world.vx = p->wx;
            world.vy = p->wy;
            world.vz = p->wz;
            EGSDisplayTransformWorldToScreen(&p->pos, &screen);
            if (screen.vz > 0) {
                p->xy1 = (u16)screen.vx - (screen.vy << 16);
                EGSDisplayTransformWorldToScreen(&world, &screen);
                if (screen.vz > 0) {
                    p->xy0 = (u16)screen.vx - (screen.vy << 16);
                    depth = (screen.vz >> 2) - (screen.vz >> 4);
                depth += (bias = g->depthBias - 16);
                    if (depth >= 0) {
                        p->depth = depth;
                    } else {
                        p->depth = 0;
                    }
                } else {
                    p->xy1 = 0x4000400;
                    p->xy0 = 0x4000400;
                }
            } else {
                p->xy1 = 0x4000400;
                p->xy0 = 0x4000400;
            }
            p->pos.vx += p->vel.vx;
            p->wx += p->vel.vx;
            dy = p->vel.vy >= 0 ? p->vel.vy >> 12 : -(-p->vel.vy >> 12);
            p->pos.vy += dy;
            p->wy += dy;
            p->pos.vz += p->vel.vz;
            p->wz += p->vel.vz;
            prev = i;
        }
        i = next;
    }
    if (g->head < 0) {
        mLastTracerGroup = 0;
    }
}

/* Particle display primitive (Particle + 0x28) drawn as a flat line */
typedef struct ParticleLineF2 {
    /* 0x00 */ s32 data;
    /* 0x04 */ s32 z;
    /* 0x08 */ u8 unk08[4];
    /* 0x0C */ ParticleRGBC rgbc0;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ s32 xy1;
} ParticleLineF2;


/* Spent shell casings: a spinning line segment that bounces on the floor */
void ParticleUpdateShell(ParticleGroup *g) {
    VECTOR32 screen;
    VECTOR32 tip;
    s32 prev = 0;
    s32 i = g->head;
    s32 next;
    Particle *p;
    ParticleLineF2 *line;
    s32 depth;
    s32 bias;
    s16 energy;
    s32 half;

    while (i >= 0) {
        p = &mParticles[i];
        next = p->next;
        if (--p->state == 0) {
            goto free;
        }
        line = (ParticleLineF2 *)p->prim;
        p->angle += p->spin;
        tip.vx = p->pos.vx + (rcos(p->angle) >> 10);
        tip.vy = p->pos.vy;
        tip.vz = p->pos.vz + (rsin(p->angle) >> 10);
        p->angle += p->spin;
        EGSDisplayTransformWorldToScreen(&p->pos, &screen);
        if (screen.vz > 0) {
            line->xy1 = (u16)screen.vx - (screen.vy << 16);
            EGSDisplayTransformWorldToScreen(&tip, &screen);
            if (screen.vz > 0) {
                line->xy0 = (u16)screen.vx - (screen.vy << 16);
                depth = (screen.vz >> 2) - (screen.vz >> 4);
                depth += (bias = g->depthBias - 16);
                if (depth >= 0) {
                    line->z = depth;
                } else {
                    line->z = 0;
                }
            }
        }
        if (screen.vz <= 0) {
        free:
            ParticleFree(g, p, prev, i);
            i = next;
        } else {
            p->pos.vx += p->vel.vx;
            p->vel.vy += g->wind;
            p->pos.vy += p->vel.vy >> 12;
            p->pos.vz += p->vel.vz;
            if (p->pos.vy < g->aux) {
                energy = p->unk60;
                half = energy >> 1;
                p->unk60 = half;
                if (energy < 2) {
                    p->vel.vx = 0;
                    p->vel.vy = 0;
                    p->vel.vz = 0;
                    p->spin = 0;
                    p->pos.vy = g->aux;
                } else {
                    p->pos.vy = g->aux * 2 - p->pos.vy;
                    if ((rand() & 7) < 2) {
                        p->vel.vx = 0;
                        p->vel.vz = 0;
                    }
                    p->vel.vx += -(p->vel.vx >> 2) + (rand() & energy) - half;
                    p->vel.vz += -(p->vel.vz >> 2) + (rand() & energy) - half;
                    p->vel.vy = (-p->vel.vy >> 2) + (rand() & (energy * 4)) - energy * 2;
                    p->spin = (rand() & 0xFF) - 0x7F;
                    mLastBouncedShell = p;
                }
            }
            prev = i;
            i = next;
        }
    }
    if (g->head < 0) {
        mLastShellGroup = 0;
    }
}

void ssUpdateAndDisplay(ParticleGroup *g) {
    if (g->updateType != PARTICLE_UPDATE_NONE) {
        updateFunc[g->updateType](g);
    }
    if (g->drawType != PARTICLE_DRAW_NONE && drawFunc[g->drawType] != NULL) {
        drawFunc[g->drawType](g);
    }
}

void ParticleUpdateFireLight(void) {
    s32 r;
    s32 color;

    if (mFireLightGroup != mFireLightGroupLit) {
        if (mFireLightGroup != NULL) {
            if (mFireLightGroupLit == NULL) {
                if (!mPointLights[1].on) {
                    EGSDisplayPointSourceOn(&mPointLights[1]);
                }
                mFireLightFade = 4;
            }
        } else {
            mFireLightFade = 16;
        }
        mFireLightGroupLit = mFireLightGroup;
    }
    if (mFireLightGroup != NULL) {
        if (mFireLightFade) {
            mFireLightFade--;
        }
        r = (4 - mFireLightFade) * 32 + (rand() & 0x1F);
        EGSDisplayPointSourceParams(&mPointLights[1], mFireLightSize * 2 + 100, ((r / 2 + (rand() & 0x1F)) << 8) + r);
        EGSFrameSetPosition(mPointLights[1].frame, 0, &mFireLightPos);
        mFireLightFlag19 = (mFireLightGroup->flags >> 19) & 1;
    } else {
        if (mFireLightFade) {
            r = mFireLightFade * 8 + 15;
            color = (((u32)r >> 1) << 8) + r;
            if (mFireLightFlag19) {
                color |= 0x80000000;
            }
            mFireLightFade--;
            EGSDisplayPointSourceParams(&mPointLights[1], mFireLightSize * 2 + 100, color);
            if (mFireLightFade) {
                return;
            }
        }
        if (mPointLights[1].on) {
            EGSDisplayPointSourceOff(&mPointLights[1]);
            mFireLightGroupLit = NULL;
        }
    }
}

#include "scratch.h"

extern void *gSniperCam;
extern s32 gPlayerOffset;

void ParticleBreath(s32 gobj);
void DamageExplosion(s32 id, VECTOR32 *pos, s32 arg2);
void WeaponGetTip(GameObjectRuntime *gobj, VECTOR32 *tip);
void EGSDisplaySetupTransformWorldToScreen(EGSFrame **display);
void ParticleUpdateGrenadeLauncher(ParticleGroup *g);
void ssUpdateAndDisplay(ParticleGroup *g);
void ParticleUpdateFireLight(void);

/* View of the player's per-bone frame table (GameObjectAnim + 0x18) */
typedef struct TaserAnimView {
    /* 0x00 */ u8 unk00[0x18];
    /* 0x18 */ EGSFrame **frames;
} TaserAnimView;

void ParticleUpdate(void) {
    VECTOR32 pos;
    VECTOR32 base;
    s32 i;
    s32 index;
    s32 id;
    s32 floor;
    ParticleGroup *g;
    void **camera;

    mTrianglesDrawn = 0;
    mLastBouncedShell = NULL;
    if (particleBreathFlag && gObjPlayer->healthInfo->health > 0 &&
        (!gSniperMode || (gCurrentWeapon != 12 && gCurrentWeapon != 13 && gCurrentWeapon != 18)) &&
        !((gExeTick + gPlayerOffset * 4) & 0x1F)) {
        ParticleBreath(gPlayerOffset);
    }
    DamagePacketUpdate();
    ParticleUpdateFireLight();
    if (mGroupsInUse > 0) {
        for (i = 0; groupUpdateList[i] != 0xFF; i++) {
            g = &group[groupUpdateList[i]];
            if (g->head >= 0) {
                if (g->count == 0) {
                    if (g->unk16 != 0) {
                        if (g->updateType == 9) {
                            id = g->owner;
                            pos.vx = g->x;
                            pos.vy = g->y;
                            pos.vz = g->z;
                            ParticleFree(g, &mParticles[g->head], 0, g->head);
                            i--;
                            if (mPointLights[0].on) {
                                EGSDisplayPointSourceOff(&mPointLights[0]);
                            }
                            DamageExplosion(id, &pos, 1);
                        }
                        g->unk16 = 0;
                    }
                } else if (g->updateType == 9) {
                    ParticleUpdateGrenadeLauncher(g);
                }
            }
        }
        if (particleTaserState) {
            if (!gSniperMode) {
                WeaponGetTip(gObjPlayer, &mWireStart);
            } else {
                mWireStart.vx = ((TaserAnimView *)gObjPlayer->anim)->frames[11]->pos.vx;
                mWireStart.vy = ((TaserAnimView *)gObjPlayer->anim)->frames[11]->pos.vy;
                mWireStart.vz = ((TaserAnimView *)gObjPlayer->anim)->frames[11]->pos.vz;
                mWireStart.vy = -mWireStart.vy;
                base.vx = ((TaserAnimView *)gObjPlayer->anim)->frames[5]->pos.vx;
                base.vy = ((TaserAnimView *)gObjPlayer->anim)->frames[5]->pos.vy;
                base.vz = ((TaserAnimView *)gObjPlayer->anim)->frames[5]->pos.vz;
                base.vy = -base.vy;
                mWireStart.vx += mWireStart.vx - base.vx;
                mWireStart.vz += mWireStart.vz - base.vz;
                mWireStart.vy -= 0x40;
            }
            EGSFrameSetPosition(mPointLights[0].frame, 0, &mWireEnd);
        }
        floor = ((MoveInfo *)gameObjectsInfo[gPlayerOffset].runtime->move)->unk12C;
        if (floor > -0x7D00) {
            mDefaultFloorY = floor;
        }
        if (gCurrentWeapon == 13 && gSniperMode) {
            camera = &gSniperCam;
        } else {
            camera = gCamera;
        }
        CameraGetDisplay(camera, (void **)&mCameraFrame);
        EGSDisplaySetupTransformWorldToScreen(mCameraFrame);
        for (i = 0; groupUpdateList[i] != 0xFF;) {
            index = groupUpdateList[i];
            g = &group[index];
            if (g->head >= 0) {
                if (g->count) {
                    g->count--;
                } else {
                    SCRATCH_CALL1(ssUpdateAndDisplay, g);
                }
            }
            if (index == groupUpdateList[i]) {
                i++;
            }
        }
        if (mLastBouncedShell) {
            SysPlaySong(2, 0x17, 0, (s32)mLastBouncedShell);
        }
    }
    SysPostMessage(0x10, 4, 0xFFFE, 0xFFFE, 0, 0, 0, 0);
}

