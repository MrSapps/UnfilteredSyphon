#ifndef PARTICLE_H
#define PARTICLE_H

#include "common.h"
#include "gobj.h"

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
    /* 0x16 */ s16 detonate; /* nonzero: explode (DamageExplosion) once the group is over */
    /* 0x18 */ s16 owner; /* object id of the shooter */
    /* 0x1A */ s16 wind;
    /* 0x1C */ s16 aux; /* floor height, or the texture set of sprite groups */
    /* 0x1E */ s16 head; /* first particle index, -1 when the group is free */
    /* 0x20 */ s16 id;
    /* 0x22 */ u8 halfLife;
    /* 0x23 */ u8 size;
    /* 0x24 */ u8 maxSize;
    /* 0x25 */ u8 subType; /* glass: shard plane (3: xy, 6: zy); sprites (drawType 4): sprites are in the display */
    /* 0x26 */ s8 depthBias; /* OT depth bias + 16 */
    /* 0x27 */ u8 count;
    /* 0x28 */ u8 index; /* own index in group[] */
    /* 0x29 */ u8 slot; /* index in groupUpdateList */
    /* 0x2A */ u8 pad2A[2];
    /* 0x2C */ s32 updateType; /* index into updateFunc[] */
    /* 0x30 */ s32 drawType; /* index into drawFunc[] */
} ParticleGroup; /* size 0x34 */

/* Defined in particle.c */
extern s32 particleBreathFlag;
extern s32 particleTaserState;
s32 ParticleDamageDelay(s32 id, VECTOR *target);
void ParticleFireWaveDeath(void);
void ParticleFuse(VECTOR *pos);
void ParticleInit(void);
void ParticleInitBreath(void);
s32 ParticleSmokeFade(s16 id);
void ParticleSparkShowerTime(VECTOR *pos, s32 size, s32 color, s32 count);
void ParticleStartRain(void);
void ParticleStartSnow(void);
void ParticleStopSnow(void);
void ParticleTaser(VECTOR *pos);
void ParticleTaserRetract(void);
void ParticleUpdate(void);
void ParticleBreath(s32 id);
ParticleGroup *ParticleExplosion(s32 id, VECTOR *pos, s32 unused, s32 size, s32 big);
ParticleGroup *ParticleFire(s32 a0, s32 a1, s32 a2, s32 color, s32 r, s32 gr, s32 b);
s32 ParticleFireFade(s16 id);
void ParticleFireShow(s16 id, VECTOR *pos, s32 size, s32 type);
void ParticleFootSplash(s32 foot);
ParticleGroup *ParticleGlassPaneCeiling(s32 unused, s32 id, VECTOR *min, VECTOR *max);
ParticleGroup *ParticleGlassPaneWall(s32 shooter, s32 id, VECTOR *min, VECTOR *max, VECTOR *dir);
ParticleGroup *ParticleGlassPoint(s32 unused, s32 id, VECTOR *pos);
void ParticleGrenadeLauncher(s32 id, VECTOR *target);
void ParticleGunFlash(s32 id, VECTOR *pos);
ParticleGroup *ParticleHitChopper(s32 arg0, VECTOR *pos, VECTOR *dir);
ParticleGroup *ParticleHitFlakJacket(s32 arg0, s32 id, VECTOR *pos, VECTOR *normal);
ParticleGroup *ParticleHitGobj(s32 arg0, s32 id, VECTOR *pos, VECTOR *normal);
ParticleGroup *ParticleHitSnow(s32 id, VECTOR *pos, s32 unused);
ParticleGroup *ParticleHitWall(s32 arg0, VECTOR *pos, VECTOR *normal, s32 color);
void ParticleHitWallChopper(s32 id, VECTOR *pos, VECTOR *normal, s32 color);
void ParticleSmoke(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4);
void ParticleSparkFence(VECTOR *pos, s32 color);
ParticleGroup *ParticleSparkShower(VECTOR *pos, s32 size, s32 color);
ParticleGroup *ParticleSparkSphere(VECTOR *pos, s32 color);
void ParticleTaserSetTarget(s32 arg0, s32 target);
void ParticleTracer(GameObjectRuntime *gobj, VECTOR *target, s32 unused);
ParticleGroup *ParticleWood(s32 arg0, VECTOR *pos, VECTOR *normal, s32 color);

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
void ParticleGroupFree(ParticleGroup *g);
ParticleGroup *ParticleFindGroup(s32 id);
ParticleGroup *ParticlePoolAllocate(s32 count, ParticleGroup *g);
s32 ParticleFindFloor(s32 y);
void ParticleInitLifeColorFade(s32 life, s32 color);
void ParticleInitEmitterPoint(VECTOR *pos);
void ParticleInitEmitterMask(VECTOR *pos, VECTOR *mask);
void ParticleInitDirection(VECTOR *dir, s32 range, s32 speed);
void ParticleInitNegativeDirection(VECTOR *dir, s32 range, s32 speed);
void particleGroupDelete(ParticleGroup *g);
void particleGroupAdd(ParticleGroup *g);
void ParticleGroupUpdateWind(ParticleGroup *g);
void ParticleInitLifeColorNoInfrared(s32 life, s32 color);
void ParticleInitLifeColor(s32 life, s32 color);
ParticleGroup *iParticleExplosion();
s32 ParticleRangeMask(s32 x);
void ParticleInitEmitterXZPlane(VECTOR *min, VECTOR *max, VECTOR *size);
void ParticleUpdateGrenadeLauncher(ParticleGroup *g);
void ssUpdateAndDisplay(ParticleGroup *g);
void ParticleUpdateFireLight(void);

struct Particle; /* particle.c */
void ParticleFree(ParticleGroup *g, struct Particle *p, s32 prev, s32 index);
void ParticleStart(ParticleGroup *g, s32 count);
void ParticleInitAngle(s32 a, s32 b, s32 c);
/* NPC fire effects; id: object id | flame index << 12 */
void ParticleNPCFireShow(s32 id, VECTOR *pos, s32 size);
void ParticleNPCFireHide(s32 id);
void ParticleNPCFireFade(s32 id);
s32 ParticleNPCFireMove(); /* (u16 id, VECTOR *pos, s32 unused); old-style: npc.c passes an s16 id unmasked */
void ParticleFireHide(); /* (s16 id); old-style: EFFECTSObjDispatch passes extra arguments */

#endif /* PARTICLE_H */
