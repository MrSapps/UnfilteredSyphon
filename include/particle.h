#ifndef PARTICLE_H
#define PARTICLE_H

#include "common.h"
#include "gobj.h"

/* Defined in particle.c */
extern s32 particleBreathFlag;
extern s32 particleTaserState;
s32 ParticleDamageDelay(s32 id, VECTOR32 *target);
void ParticleFireWaveDeath(void);
void ParticleFuse(VECTOR32 *pos);
void ParticleInit(void);
void ParticleInitBreath(void);
s32 ParticleSmokeFade(s16 id);
void ParticleSparkShowerTime(VECTOR32 *pos, s32 size, s32 color, s32 count);
void ParticleStartRain(void);
void ParticleStartSnow(void);
void ParticleStopSnow(void);
void ParticleTaser(VECTOR32 *pos);
void ParticleTaserRetract(void);
void ParticleUpdate(void);

#endif /* PARTICLE_H */
