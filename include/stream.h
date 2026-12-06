#ifndef STREAM_H
#define STREAM_H

#include "common.h"

typedef struct StreamReq {
    /* 0x00 */ void *addr;       /* destination buffer */
    /* 0x04 */ s32 sector;       /* absolute CD sector */
    /* 0x08 */ s32 numSectors;
    /* 0x0C */ u8 sync;          /* keep the CD busy / chain requests */
    /* 0x0D */ u8 unk0D[3];
    /* 0x10 */ void (*callback)(struct StreamReq *req);
    /* 0x14 */ void (*doneCallback)(s32 arg);
    /* 0x18 */ s32 arg;          /* tag passed to doneCallback */
    /* 0x1C */ s32 free;         /* nonzero when the slot is unused */
    /* 0x20 */ s32 index;
} StreamReq; /* size 0x24 */

/* Defined in stream.c */
extern char cdError[];
void FlushAllStreamRequests(void);
void InitStreamRequests(void);

#endif /* STREAM_H */
