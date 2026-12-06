#include "common.h"
#include "game.h"
#include "system.h"
#include "egsmem.h"
#include "egsdebug.h"

/* This TU's .sdata is defined after EGSMemInit, which reaches it with lui/sw: aspsx
 * only uses $gp for symbols defined earlier in the file. */

extern u8 *gEndOfMemory;
extern u8 *gStaticChunk;        /* lowest usable address of the static heap */
extern u8 *gStaticChunkCurrent; /* heap grows down from the top */
extern u8 *gStaticChunkEnd;

/* Returns the heap size (v0 is left holding it; the caller ignores it). */
u32 EGSMemInit(u32 top) {
    u32 size;

    gEndOfMemory = (u8 *)top;
    size = top - (u32)_init_org;
    gStaticChunk = _init_org;
    gStaticChunkCurrent = _init_org + size;
    gStaticChunkEnd = _init_org + size;
    return size;
}

/* .sdata, in original order */
u8 *gStaticChunk = NULL;
u8 *gStaticChunkCurrent = NULL;
u8 *gStaticChunkEnd = NULL;
u8 *gEndOfMemory = NULL;

void EGSMemRegisterVariableOverlayEnd(void *end) {
#line 71
    ASSERT(((u32)end & 3) == 0);
    gStaticChunk = end;
}

u32 EGSMemAvail(void) {
    return gStaticChunkCurrent - gStaticChunk;
}

void EGSMemDumpHeap(void) {
}

void *EGSMemMalloc(u32 size) {
    u8 *cur = gStaticChunkCurrent;
    u8 *ptr;

    if (size == 0) {
        return NULL;
    }
#line 93
    ASSERT(cur != NULL);
    ptr = cur - size;
    ptr -= (u32)ptr & 3;
#line 100
    ASSERT(ptr >= gStaticChunk);
    gStaticChunkCurrent = ptr;
    return ptr;
}

void EGSMemFree(void *ptr) {
#line 108
    ASSERT(gStaticChunkCurrent != NULL);
    gStaticChunkCurrent = ptr;
}

void EGSMemSetHeap(void *heap) {
    gStaticChunkCurrent = heap;
}

void *EGSMemGetHeap(void) {
    return gStaticChunkCurrent;
}
