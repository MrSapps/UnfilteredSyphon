#include "common.h"

/* .sdata (explicitly zero-initialised: cc1 2.7.2 keeps "= 0" out of .sbss) */
static u8 mDebugLevel = 0;               /* debug output level */
static void (*mAssertCallback)(void) = NULL; /* assert callback */


/* The stack lives in KSEG0 (negative) on the dev kit. $sp is read through an asm output into a
 * register variable bound to $29 (genuine: the original tests $sp directly, bgez $sp, and the
 * volatile read is what keeps reorg from moving the preceding insn into the bgez slot). */
#define ON_DEV_KIT() ({ register s32 sp __asm__("$29"); __asm__ volatile("" : "=r"(sp)); sp < 0; })

s32 EGSDebugInit(u8 level) {
    mDebugLevel = level;
    return 0;
}

s32 EGSDebugPrinter(char *fmt, ...) {
    if (ON_DEV_KIT() && mDebugLevel == 1) {
        printf(fmt);
    }
    return 0;
}

void EGSDebugAssertCallback(void (*callback)(void)) {
    mAssertCallback = callback;
}

void DoAssertPrint(char *msg) {
    printf("Assertion Failed in file %s on line %d:\n");
    if (msg != NULL) {
        printf("\t%s\n", msg); /* -G8: this 5-byte literal lands in .sdata */
    }
}

/* int (not void as in game.h): keeps $v0 live so reorg leaves the li v0,1 alone. */
int EGSDebugAssert(u8 halt, char *msg, char *file, int line) {
    if (halt) {
        if (ON_DEV_KIT()) {
            /* FAKE: an asm insn at the head of the body makes reorg's stop_search_p end the scan of the
             * fallthrough thread, so fill_eager_delay_slots doesn't steal `move a1,s1` into the bgez slot
             * (the original leaves a nop). No plain C stops it: the arg moves are always eligible. */
            __asm__ volatile("");
            printf("Assertion Failed in file %s on line %d:\n", file, line);
            if (msg != NULL) {
                printf("\t%s\n", msg); /* -G8: this 5-byte literal lands in .sdata */
            }
            printf("Program Halted!\n");
        }
        if (mAssertCallback != NULL) {
            mAssertCallback();
        } else {
            __asm__ volatile(".word 0x0000200D"); /* break 0, 128 */
        }
    }
    if (ON_DEV_KIT() && mDebugLevel == 1) {
        __asm__ volatile(""); /* FAKE: as above, for the bne slot */
        printf("Assertion Failed in file %s on line %d:\n", file, line);
        if (msg != NULL) {
            printf("\t%s\n", msg); /* -G8: this 5-byte literal lands in .sdata */
        }
    }
}
