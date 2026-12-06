/* Absolute addresses for rodata now emitted by compiled C (as local labels)
 * but still referenced by functions that are asm. Remove entries once no asm
 * references them. */
mExeTickTimers = 0x801104A0; /* system.c static */
mDebugFlagStrings = 0x8010FF68; /* start of .sbss (system.c static), lib_sn __SN_ENTRY_POINT */
D_800FE5E8 = 0x800FE5E8; /* gPhysicsGravityAcceleration.vy (physics.c); movement.c reads it as a scalar */
D_800FE5EC = 0x800FE5EC; /* gPhysicsGravityAcceleration.vz */
D_801104A0 = 0x801104A0; /* start of .bss (system.c mExeTickTimers), the __bss word */
D_80105F58 = 0x80105F58; /* &gWeaponInfo[0] + 0xC */
/* inside strings.c's .data tables (damage, interface) */
D_80107818 = 0x80107818; /* gStringSniperSpareText[1] */
D_8010781C = 0x8010781C; /* gStringSniperSpareText[2] */
D_80107820 = 0x80107820; /* gStringSniperSpareText[3] */
D_80107828 = 0x80107828; /* gStringSnifferSpareText[1] */
D_8010782C = 0x8010782C; /* gStringSnifferSpareText[2] */
D_80107740 = 0x80107740; /* friendly.c mFaceCollect.foundCount (also lib_gte rcos %hi) */
