/* Absolute addresses for rodata now emitted by compiled C (as local labels)
 * but still referenced by functions that are asm. Remove entries once no asm
 * references them. */
mExeTickTimers = 0x801104A0; /* system.c static */
mDebugFlagStrings = 0x8010FF68; /* start of .sbss (system.c static), lib_sn __SN_ENTRY_POINT */
D_800FE5E8 = 0x800FE5E8; /* gPhysicsGravityAcceleration.vy (physics.c); movement.c reads it as a scalar */
D_800FE5EC = 0x800FE5EC; /* gPhysicsGravityAcceleration.vz */
D_801104A0 = 0x801104A0; /* start of .bss (system.c mExeTickTimers), the __bss word */
D_80107740 = 0x80107740; /* friendly.c mFaceCollect.foundCount (also lib_gte rcos %hi) */
chopperPos = 0x801457A0; /* chopper.ovl common (VECTOR), npc.c reads .vy */
