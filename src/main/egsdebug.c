#include "common.h"

/* .sdata (explicitly zero-initialised: cc1 2.7.2 keeps "= 0" out of .sbss) */
static u8 mDebugLevel = 0;               /* debug output level */
static void (*mAssertCallback)(void) = NULL; /* assert callback */

void printf();

register s32 __sp asm("$29");

/* The stack lives in KSEG0 (negative) on the dev kit. The empty volatile asms
 * keep reorg from filling the bgez $sp delay slots, as in the original. */
#define ON_DEV_KIT() ({ __asm__ volatile(""); __sp < 0; })

s32 EGSDebugInit(u8 level) {
    mDebugLevel = level;
    return 0;
}

s32 EGSDebugPrinter(char *fmt, ...) {
    if (ON_DEV_KIT() && mDebugLevel == 1) {
        __asm__ volatile("");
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
        __asm__ volatile("");
        printf("Assertion Failed in file %s on line %d:\n", file, line);
        if (msg != NULL) {
            printf("\t%s\n", msg); /* -G8: this 5-byte literal lands in .sdata */
        }
    }
}
