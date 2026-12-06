#include "common.h"
#include "game.h"
#include "system.h"
#include "terrain.h"
#include "egsfile.h"
#include "main.h"

#define STREAM_NOT_INITIALISED ((EGSListNode *)0xCACACACA) /* gCurrentStreamReq before InitStreamRequests */

/* .sdata */
int cdInt = 0;
EGSListNode *gCurrentStreamReq = STREAM_NOT_INITIALISED;
u8 gTerrainStreamPause = 0;
static s32 mLastReadSector = -1; /* sector of the last read started */
static s32 mPauseWaitTicks = 0;  /* calls made while streaming is paused */
static s32 mLastSystemState = SYS_STATE_HALTED;
/* -G8 also puts the short string literals in .sdata, in order of first use:
 * "WAIT %d", "CDERR", "CD DATA", "V", "T"; two unreferenced "" (below) follow. */

/* .data */
char cdError[20] = { 0 }; /* status text shown while streaming */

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

#define STREAM_REQ_MAX 30
#define STREAM_TAG_OVERLAY 0xFF /* top byte of an overlay stream's tag; the low byte is its name's first char */

/* commons (psylink lays them out after all objects) */
EGSListNode *gStreamReqListRun;   /* requests issued while running the game */
EGSListNode *gStreamReqListPause; /* requests issued from other system states */
void *gHogHeader;
s32 gHogPos;
StreamReq gStreamReqs[STREAM_REQ_MAX];

/* commons defined (and $gp-addressed) elsewhere */
extern u8 cdResult[];

int CdControlF(u8 com, u8 *param);
int CdControl(u8 com, u8 *param, u8 *result);
int CdReadSync(int mode, u8 *result);
int CdSync(int mode, u8 *result);
int CdReset(int mode);
int CdPosToInt(CdlLOC *p);
CdlLOC *CdIntToPos(int i, CdlLOC *p);
int CdRead(int sectors, void *buf, int mode);
void EGSListAddToEnd(EGSListNode **list, EGSListNode *after, void *data);
u8 EGSHogGetBlockInfoFromHeader(void *header, s32 id, u32 *offset, u32 *size);
void VramSwap(StreamReq *req);
void AckVram(StreamReq *req);
void FlushedStreamCallback(StreamReq *req);
void CheckStreamRequests(u8 noStart);
StreamReq *StreamRequest(void *addr, s32 sector, s32 numSectors, u8 sync,
                         void (*callback)(StreamReq *), s32 arg);
void DataStreamCallback(StreamReq *req);
void DataStream(void *addr, s32 sector, s32 numSectors, s32 arg, void (*done)(s32));
void FlushStreamReqList(EGSListNode **list);

/* the active request list depends on whether the game is running */
#define STREAM_LIST() (gSystemState == SYS_STATE_GAME ? &gStreamReqListRun : &gStreamReqListPause)
#define STREAM_LIST_HEAD() (gSystemState != SYS_STATE_GAME ? gStreamReqListPause : gStreamReqListRun)

static const s32 mStreamUnitScale[4] = { 1, 1, 1, 0 }; /* starts every game TU's .rdata */

void InitStreamRequests(void) {
    s32 i;

    gTextureCache = D_801377E0;
    gCurrentStreamReq = NULL;
    gStreamReqListRun = NULL;
    gStreamReqListPause = NULL;
    for (i = 0; i < STREAM_REQ_MAX; i++) {
        gStreamReqs[i].free = -1;
        gStreamReqs[i].index = i;
    }
}

StreamReq *StreamRequest(void *addr, s32 sector, s32 numSectors, u8 sync,
                         void (*callback)(StreamReq *), s32 arg) {
    EGSListNode *node;
    EGSListNode *last;
    StreamReq *req;
    s32 i;

    node = gSystemState == SYS_STATE_GAME ? gStreamReqListRun : gStreamReqListPause;
    last = NULL;
    for (; node != NULL; node = node->next) {
        StreamReq *other = node->data;
        last = node;
        if (other->addr == addr && other->arg == arg) {
            return NULL;
        }
    }

    req = NULL;
    for (i = 0; i < STREAM_REQ_MAX; i++) {
        if (gStreamReqs[i].free != 0) {
            req = &gStreamReqs[i];
            req->addr = addr;
            req->sector = sector;
            req->numSectors = numSectors;
            req->arg = arg;
            req->callback = callback;
            req->doneCallback = NULL;
            req->free = 0;
            req->sync = sync;
            break;
        }
    }
#line 106
    ASSERT(req != NULL);
    EGSListAddToEnd(STREAM_LIST(), last, req);
    if (req->sync) {
        CheckStreamRequests(0);
    }
    return req;
}

void DataStreamCallback(StreamReq *req) {
    if (req->doneCallback != NULL) {
        req->doneCallback(req->arg);
    }
    if ((u32)req->arg >> 24 == STREAM_TAG_OVERLAY) {
        tcOverlay[0] = req->arg;
    }
}

void DataStream(void *addr, s32 sector, s32 numSectors, s32 arg, void (*done)(s32)) {
#line 132
    ASSERT(gCurrentStreamReq != STREAM_NOT_INITIALISED);
    StreamRequest(addr, sector, numSectors, 0, DataStreamCallback, arg)->doneCallback = done;
}

s32 StreamOverlay(char *path, void *dst, s32 size, u32 tag, void (*done)(s32)) {
    CdlFILE file;
    u32 fileSize;

    if (EGSFileSearchCD(&file, path) == 0) {
        return 0;
    }
    fileSize = file.size;
    fileSize = ((fileSize + CD_SECTOR_SIZE - 1) >> 11) << 11;
    if ((u32)size < fileSize) {
        return 0;
    }
    DataStream(dst, CdPosToInt(&file.pos), fileSize >> 11, tag, done);
    return 1;
}

u8 StreamLock(void) {
    if (gTerrainStreamPause) {
        return 0;
    }
    if (STREAM_LIST_HEAD() == NULL) {
        PauseTerrainStream();
        return 1;
    }
    return 0;
}

void StreamSynchronous(void) {
    while (STREAM_LIST_HEAD() != NULL) {
        CheckStreamRequests(0);
        CheckStreamRequests(0);
    }
}

s32 OpenHogForStreaming(char *path, void *header) {
    CdlFILE file;

    if (EGSFileSearchCD(&file, path) == 0) {
        return EGS_ERR_NOT_FOUND;
    }
    gHogHeader = header;
    gHogPos = CdPosToInt(&file.pos);
    return EGS_OK;
}

s32 StreamHogBlock(s32 id, void *dst, u32 size, s32 tag, void (*done)(s32)) {
    u32 offset;
    u32 blockSize;

    if (EGSHogGetBlockInfoFromHeader(gHogHeader, id, &offset, &blockSize) == 0) {
        return EGS_ERR_NOT_FOUND;
    }
    if (size < blockSize) {
        return EGS_ERR_TOO_SMALL;
    }
    DataStream(dst, gHogPos + (offset >> 11), blockSize >> 11, tag, done);
    return EGS_OK;
}

void FlushStreamReqList(EGSListNode **list) {
    EGSListNode *node;
    EGSListNode *next;

    node = *list;
    while (node != NULL) {
        next = node->next;
        EGSListRemove(list, node);
        node = next;
    }
}

void FlushAllStreamRequests(void) {
    CdControlF(CdlPause, 0);
    FlushStreamReqList(STREAM_LIST());
    gCurrentStreamReq = NULL;
    gTerrainStreamPause = 0;
}

void CheckStreamRequests(u8 noStart) {
    s32 state;
    u8 more;
    s32 readResult;
    s32 syncResult;
    StreamReq *req;
    CdlLOC loc;

    state = gSystemState;
    more = 1;
    if (state != mLastSystemState) {
        CdControlF(CdlPause, 0);
        if (state == SYS_STATE_GAME) {
            FlushStreamReqList(&gStreamReqListPause);
        }
        /* IRQ-shared state: only these accesses are volatile in the original (a volatile
         * declaration would also force reloads elsewhere in this function, which it does not do) */
        *(EGSListNode * volatile *)&gCurrentStreamReq = NULL;
        *(volatile u8 *)&gTerrainStreamPause = 0;
        mLastSystemState = *(volatile int *)&gSystemState;
    }
    if (gTerrainStreamPause) {
        if (STREAM_LIST_HEAD() == NULL) {
            return;
        }
        if (gPlayerRadioFlag) {
            return;
        }
        sprintf(cdError, "WAIT %d", (mPauseWaitTicks >> 3) + 1);
        if (++mPauseWaitTicks == 61) {
            SysStopXA();
            mPauseWaitTicks = 0;
        }
        return;
    }
    mPauseWaitTicks = 0;
    while (more) {
        if (gCurrentStreamReq != NULL) {
            readResult = CdReadSync(1, cdResult);
            req = gCurrentStreamReq->data;
            if (readResult == 0) {
                cdError[0] = 0;
                CdControlF(CdlPause, 0);
                if (req->sector == mLastReadSector) {
                    if (req->callback != NULL) {
                        req->callback(req);
                    }
                } else {
                    req->sync = 0;
                    req->free = -1;
                    EGSListRemove(STREAM_LIST(), gCurrentStreamReq);
                    gCurrentStreamReq = NULL;
                    return;
                }
                EGSListRemove(STREAM_LIST(), gCurrentStreamReq);
                gCurrentStreamReq = NULL;
                req->free = -1;
                req->sync = 0;
            } else if (readResult < 0) {
                gCurrentStreamReq = NULL;
                return;
            } else {
                if (req->sync) {
                    continue;
                }
                return;
            }
        }
        syncResult = CdSync(1, cdResult);
        cdError[0] = 0;
        if (syncResult == 0) {
            return;
        }
        if (syncResult == CdlDiskError) {
            __builtin_strcpy(cdError, "CDERR");
            CdReset(0);
        }
        if (gCurrentStreamReq != NULL && ((StreamReq *)gCurrentStreamReq->data)->sync == 0) {
            return;
        }
        if (STREAM_LIST_HEAD() == NULL) {
            return;
        }
        if (noStart) {
            return;
        }
        if (gCurrentStreamReq == NULL) {
            gCurrentStreamReq = gSystemState == SYS_STATE_GAME ? gStreamReqListRun : gStreamReqListPause;
#line 474
            ASSERT(gCurrentStreamReq != NULL);
        }
        req = gCurrentStreamReq->data;
        if (req->callback == DataStreamCallback) {
            __builtin_strcpy(cdError, "CD DATA");
        } else {
            sprintf(cdError, "CD %s%ld", req->callback == VramSwap ? "V" : "T",
                    req->arg & 0xFFF);
        }
        CdIntToPos(req->sector, &loc);
        CdControl(CdlSetloc, (u8 *)&loc, 0);
        CdRead(req->numSectors, req->addr, CdlModeSpeed);
        mLastReadSector = req->sector;
        if (!req->sync) {
            more = 0;
        }
    }
}

void PauseTerrainStream(void) {
    EGSListNode *cur;

    cur = gCurrentStreamReq;
    if (cur == STREAM_NOT_INITIALISED) {
        return;
    }
    if (cur != NULL) {
        do {
            CheckStreamRequests(1);
        } while (gCurrentStreamReq == cur);
    }
    gTerrainStreamPause = 1;
    SysLoadTextureCacheOverlay(NULL, 0);
}

void UnpauseTerrainStream(void) {
    gTerrainStreamPause = 0;
    cdError[0] = 0;
}

void FlushStreamRequests(s32 tag) {
    EGSListNode *node;
    EGSListNode *next;
    StreamReq *req;

    node = gSystemState == SYS_STATE_GAME ? gStreamReqListRun : gStreamReqListPause;
    if (gCurrentStreamReq != NULL) {
        StreamReq *cur = gCurrentStreamReq->data;
        if (cur->arg == tag && cur->callback != AckVram) {
            cur->callback = FlushedStreamCallback;
            cur->free = -1;
            gCurrentStreamReq = NULL;
        }
    }
    while (node != NULL) {
        req = node->data;
        next = node->next;
        if (req->arg == tag) {
            EGSListRemove(STREAM_LIST(), node);
            req->free = -1;
        }
        node = next;
    }
}

/* unreferenced; follow "T" in .sdata (that they are stream.c's is a guess) */
static char mUnusedEmptyString1[] = "";
static char mUnusedEmptyString2[] = "";
