#ifndef COMMON_H
#define COMMON_H

/*
 * Functions and rodata still in assembly (asm/<module>/nonmatchings/<tu>/<name>.s).
 * INCLUDE_ASM leaves `.psyq_include PART "file"` markers in two places: file scope for
 * part 1 (the function's literals, emitted in place like cc1's data) and a dummy
 * function for part 2 (the code, emitted in function order). tools/psyq_asm.py, run
 * between cc1psx and aspsx by tools/psyq_cc.py, replaces them with the .s rewritten
 * for aspsx and removes the dummy function (docs/psyq_build.md).
 * _PSYQ is predefined by the original ccpsx driver; anything else (m2c's context,
 * editors) sees no-ops.
 */
#ifdef _PSYQ
#define INCLUDE_PART1(FOLDER, NAME) \
    __asm__(".psyq_include 1 \"" FOLDER "/" #NAME ".s\"");
#define INCLUDE_PART2(FOLDER, NAME, HACK) \
    void HACK() { __asm__(".psyq_include 2 \"" FOLDER "/" #NAME ".s\""); }
#define INCLUDE_ASM(FOLDER, NAME)  \
    INCLUDE_PART1(FOLDER, NAME)    \
    INCLUDE_PART2(FOLDER, NAME, __psyq_include_asm_##NAME)
#define INCLUDE_RODATA(FOLDER, NAME) \
    INCLUDE_PART1(FOLDER, NAME)      \
    INCLUDE_PART2(FOLDER, NAME, __psyq_include_asm_rodata_##NAME)
#else
#define INCLUDE_ASM(FOLDER, NAME)
#define INCLUDE_RODATA(FOLDER, NAME)
#endif

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

#include "psyq.h"

/* SVECTOR / VECTOR without the pad, copied as one 6- or 12-byte block: a MATRIX row or
 * translation, or a position packed into a save-state message */
typedef struct SVECTOR3 {
    s16 vx, vy, vz;
} SVECTOR3;
typedef struct VECTOR3 {
    s32 vx, vy, vz;
} VECTOR3;

#ifndef NULL
#define NULL ((void *)0)
#endif

#endif /* COMMON_H */
