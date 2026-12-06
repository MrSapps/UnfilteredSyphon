#ifndef STREAM_H
#define STREAM_H

#include "common.h"

typedef struct StreamReq {
    /* 0x00 */ void *addr;       /* destination buffer */
    /* 0x04 */ s32 sector;       /* absolute CD sector */
    /* 0x08 */ s32 numSectors;
    /* 0x0C */ u8 sync;          /* keep the CD busy / chain requests */
    /* 0x0D */ u8 pad0D[3];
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
void CheckStreamRequests(u8 noStart);
void FlushStreamRequests(); /* (s32 tag); unprototyped: terrain.c DeactivateSector calls it without one */
s32 OpenHogForStreaming(char *path, void *header);
void PauseTerrainStream(void);
s32 StreamHogBlock(s32 id, void *dst, u32 size, s32 tag, void (*done)(s32));
u8 StreamLock(void);
s32 StreamOverlay(char *path, void *dst, s32 size, u32 tag, void (*done)(s32));
void StreamSynchronous(void);
void UnpauseTerrainStream(void);

StreamReq *StreamRequest(void *addr, s32 sector, s32 numSectors, u8 sync, void (*callback)(StreamReq *), s32 arg);
void DataStreamCallback(StreamReq *req);
void DataStream(void *addr, s32 sector, s32 numSectors, s32 arg, void (*done)(s32));
void FlushStreamReqList(EGSListNode **list);

#endif /* STREAM_H */
