#include "common.h"

#include "game.h"
#include "egsmem.h"
#include "egsfile.h"

int CdControl(u8 com, u8 *param, u8 *result);
int CdPosToInt(CdlLOC *p);
CdlLOC *CdIntToPos(int i, CdlLOC *p);
CdlFILE *CdSearchFile(CdlFILE *fp, char *name);

char *strcpy(char *, const char *);
char *strcat(char *, const char *);
char *strchr(const char *, int);
char *strrchr(const char *, int);
int strcmp(const char *, const char *);

void *EGSMemMalloc(u32 size);
void EGSMiscMemcpy(void *dst, void *src, s32 words);

#define EGS_FILE_FREE 0xCACACACA
#define EGS_FILE_MAX 5
#define FOG_ENTRY_MAX 16
#define CD_TRIES 10

/* An open file (0x14 bytes). */
typedef struct EGSFile {
    /* 0x00 */ CdlLOC pos; /* first sector */
    /* 0x04 */ u32 size; /* EGS_FILE_FREE when the slot is unused */
    /* 0x08 */ s32 last; /* last sector on CD; <= 0: -(PC file handle) */
    /* 0x0C */ CdlLOC cur; /* read position */
    /* 0x10 */ u32 remaining; /* bytes left to read */
} EGSFile;

/* FOG: a directory of files packed together on the CD (0x190 bytes). */
typedef struct FogEntry {
    /* 0x00 */ char name[16];
    /* 0x10 */ s32 sector; /* relative to FogHeader.sector */
    /* 0x14 */ s32 sectors; /* size in sectors */
} FogEntry;

typedef struct FogHeader {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ s32 sector; /* absolute sector of the fog file */
    /* 0x0C */ u8 unk0C[4];
    /* 0x10 */ FogEntry entries[FOG_ENTRY_MAX];
} FogHeader;

typedef void (*EGSFileErrorCallback)(int err);

static EGSFile *mStreamFile = NULL;
u8 gIsStreamingFlag = 0;
static u8 mStreamMode = EGS_STREAM_DATA;
static u8 mUseCD = 1; /* cleared around EGSFileOpenPC's open */
static void (*mStreamDoneCallback)(void) = NULL; /* called when the stream stops */
static s32 mStreamEndCheckHandle = 0;
static s32 mStreamTickHandle = 0;
static EGSFileErrorCallback mErrorCallback = NULL;
EGSFile *gFogFilePtr = NULL;
FogHeader *gFogHeader = NULL;
static u8 mFilesInitialised = 0;
extern FogHeader fogHeader; /* common */
static EGSFile mFiles[EGS_FILE_MAX];

int EGSFileClose(EGSFile **file);
int EGSFileStreamPause(u8 stop);
static void EGSFileStreamTick(void);
static void EGSFileStreamCheckEnd(void);
int CdSync(int mode, u8 *result);
int CdRead2(long mode);
int EGSDeviceCounterSetPeriodicCallback(void (*func)(void), int period, s32 *handle);
void EGSDeviceCounterUnsetPeriodicCallback(s32 handle);
int EGSFileOpen(char *name, EGSFile **out);
int EGSFileRead(EGSFile *file, void *buf, u32 size, u32 *nread);
static void EGSFileError(int err);
static int EGSFileSeek(EGSFile *file);
EGSFile *FindFreeFile(void);
int PClseek(int fd, int offset, int whence);
int CdRead(int sectors, void *buf, int mode);
int CdReadSync(int mode, u8 *result);

CdlFILE *EGSFileSearchCD(CdlFILE *fp, char *name)
{
    char base[16];
    char *p;
    FogEntry *entry;
    int i;

    if (gFogHeader != NULL) {
        p = strrchr(name, '\\');
        if (p != NULL) {
            strcpy(base, p + 1);
        }
        p = strchr(base, ';');
        if (p != NULL) {
            *p = '\0';
        }
        for (i = 0; i < FOG_ENTRY_MAX; i++) {
            entry = &gFogHeader->entries[i];
            if (strcmp(entry->name, base) == 0) {
                CdIntToPos(gFogHeader->sector + entry->sector, &fp->pos);
                if (entry->sectors == 0) {
                    return NULL;
                }
                fp->size = entry->sectors * CD_SECTOR_SIZE;
                return fp;
            }
        }
    }
    return CdSearchFile(fp, name);
}

void FileCloseFog(void)
{
    if (gFogHeader != NULL) {
        EGSFileClose(&gFogFilePtr);
        gFogHeader = NULL;
    }
}

int EGSFileOpenFog(char *name)
{
    u8 *buf;
    u32 nread;

    FileCloseFog();
    if (EGSFileOpen(name, &gFogFilePtr) == 0) {
        EGSFileRead(gFogFilePtr, buf = EGSMemMalloc(CD_SECTOR_SIZE), CD_SECTOR_SIZE, &nread);
#line 131
        ASSERT(nread == sizeof(buf[0]) * CD_SECTOR_SIZE);
        EGSMiscMemcpy(&fogHeader, buf, sizeof(FogHeader) / 4);
        EGSMemFree(buf);
        gFogHeader = &fogHeader;
        gFogHeader->sector = CdPosToInt(&gFogFilePtr->pos);
        return 1;
    }
    return 0;
}

EGSFile *FindFreeFile(void)
{
    int i;

    if (!mFilesInitialised) {
        mFilesInitialised = 1;
        for (i = 0; i < EGS_FILE_MAX; i++) {
            mFiles[i].size = EGS_FILE_FREE;
        }
    }
    for (i = 0; i < EGS_FILE_MAX; i++) {
        if (mFiles[i].size == EGS_FILE_FREE) {
            mFiles[i].size = 0;
            return &mFiles[i];
        }
    }
    return NULL;
}

static int EGSFileSeek(EGSFile *file)
{
    int tries = 0;
    int ret = 0;

    while (ret == 0 && tries++ < CD_TRIES) {
        ret = CdControl(CdlSetloc, (u8 *)&file->cur, NULL);
        if (ret == 1) {
            ret = CdControl(CdlSeekL, NULL, NULL);
        }
    }
    if (ret == 0) {
        EGSFileError(EGS_ERR_CD_SEEK);
        return EGS_ERR_CD_SEEK;
    }
    return EGS_OK;
}

int EGSFileAccess(EGSFile *file, u32 offset)
{
    int start;

    if (file->last <= 0) {
        PClseek(-file->last, offset, 0);
    } else {
        start = CdPosToInt(&file->pos);
#line 203
        ASSERT((offset & (CD_SECTOR_SIZE - 1)) == 0);
        CdIntToPos(start + offset / CD_SECTOR_SIZE, &file->cur);
        file->remaining = file->size - offset;
    }
    return EGS_OK;
}

int EGSFileOpen(char *name, EGSFile **out)
{
    CdlFILE fp;
    CdlFILE *found;
    int tries;
    int ret;
    int start;

    if (name == NULL || out == NULL) {
        return EGS_ERR_PARAM;
    }
    if (gIsStreamingFlag == 1) {
        ret = EGSFileStreamPause(0);
        if (ret != 0) {
            return ret;
        }
    }
    *out = FindFreeFile();
    if (*out == NULL) {
        return EGS_ERR_NOMEM;
    }
    tries = 0;
    found = NULL;
    while (found == NULL && tries++ < 5) {
        found = EGSFileSearchCD(&fp, name);
    }
    if (found == NULL) {
        (*out)->size = EGS_FILE_FREE;
        *out = NULL;
        EGSFileError(EGS_ERR_NOT_FOUND);
        return EGS_ERR_NOT_FOUND;
    }
    if (fp.size == 0) {
        (*out)->size = EGS_FILE_FREE;
        *out = NULL;
        EGSFileError(EGS_ERR_UNSUPPORTED);
        return EGS_ERR_UNSUPPORTED;
    }
    start = CdPosToInt(&fp.pos);
    (*out)->pos = fp.pos;
    (*out)->size = fp.size;
    (*out)->last = start + (fp.size + CD_SECTOR_SIZE - 1) / CD_SECTOR_SIZE - 1;
    (*out)->cur = fp.pos;
    (*out)->remaining = fp.size;
    return EGSFileSeek(*out);
}

int EGSFileOpenPC(char *dir, char *name, EGSFile **out)
{
    char path[80];
    char *p;
    int ret;

    strcpy(path, dir);
    strcat(path, name);
    p = strchr(path, ';');
#line 297
    ASSERT(p != NULL);
    *p = '\0';
    mUseCD = 0;
    ret = EGSFileOpen(path, out);
    mUseCD = 1;
    return ret;
}

int EGSFileGetFileSize(EGSFile *file, u32 *size)
{
    if (file == NULL || size == NULL) {
        return EGS_ERR_PARAM;
    }
    *size = file->size;
    return EGS_OK;
}

int EGSFileGetBufferSize(EGSFile *file, u32 *size)
{
    if (file == NULL || size == NULL) {
        return EGS_ERR_PARAM;
    }
    if (file->last < 0) {
        *size = file->size;
    } else {
        *size = (file->size + CD_SECTOR_SIZE - 1) / CD_SECTOR_SIZE * CD_SECTOR_SIZE;
    }
    return EGS_OK;
}

int EGSFileRead(EGSFile *file, void *buf, u32 size, u32 *nread)
{
    u32 whole;
    u32 sectors;
    int err;
    int tries;
    int ret;

    if (file == NULL || buf == NULL || (file->last >= 0 && size < CD_SECTOR_SIZE) || nread == NULL) {
        *nread = 0;
        return EGS_ERR_PARAM;
    }
    if (file->remaining == 0) {
        *nread = 0;
        return EGS_OK;
    }
    if (gIsStreamingFlag == 1) {
        err = EGSFileStreamPause(0);
        if (err != 0) {
            *nread = 0;
            return err;
        }
    }
    whole = size / CD_SECTOR_SIZE;
    if (file->remaining >= whole * CD_SECTOR_SIZE) {
        sectors = whole;
        *nread = whole * CD_SECTOR_SIZE;
    } else {
        sectors = (file->remaining + CD_SECTOR_SIZE - 1) / CD_SECTOR_SIZE;
        *nread = file->remaining;
    }
    tries = 0;
    ret = 0;
    while (ret == 0 && tries++ < CD_TRIES) {
        ret = CdControl(CdlSetloc, (u8 *)&file->cur, NULL);
        if (ret != 0) {
            CdRead(sectors, buf, CdlModeSpeed);
            ret = CdReadSync(0, NULL) != -1;
        }
    }
    if (ret == 0) {
        *nread = 0;
        EGSFileError(EGS_ERR_CD_READ);
        return EGS_ERR_CD_READ;
    }
    CdIntToPos(CdPosToInt(&file->cur) + sectors, &file->cur);
    file->remaining -= *nread;
    return EGS_OK;
}

int EGSFileRewind(EGSFile *file)
{
    if (file == NULL) {
        return EGS_ERR_PARAM;
    }
    if (file->last < 0) {
        return EGS_ERR_UNSUPPORTED;
    }
    if (gIsStreamingFlag == 1) {
        EGSFileStreamPause(0);
    }
    file->cur = file->pos;
    file->remaining = file->size;
    return EGSFileSeek(file);
}

int EGSFileClose(EGSFile **file)
{
    if (file == NULL || *file == NULL) {
        return EGS_ERR_PARAM;
    }
    if (gIsStreamingFlag == 1 && *file == mStreamFile) {
        EGSFileStreamPause(1);
    }
    (*file)->size = EGS_FILE_FREE;
    *file = NULL;
    return EGS_OK;
}

int EGSFileSetErrorCallback(EGSFileErrorCallback cb)
{
    mErrorCallback = cb;
    return EGS_OK;
}

static void EGSFileError(int err)
{
    if (mErrorCallback != NULL) {
        mErrorCallback(err);
    }
}

/* Periodic callback while streaming: (re)starts the CD read once the drive is idle. */
static void EGSFileStreamTick(void)
{
    u8 result[8];
    int ret = 0;
    int tries = 0;

    CdSync(1, result);
    if (result[0] != CdlComplete) {
        return;
    }
    if (mStreamTickHandle != 0) {
        EGSDeviceCounterUnsetPeriodicCallback(mStreamTickHandle);
    }
    mStreamTickHandle = 0;
    while (ret == 0 && ++tries <= CD_TRIES) {
        ret = CdControl(CdlSetloc, (u8 *)&mStreamFile->cur, NULL);
        if (ret == 1) {
            ret = CdRead2(mStreamMode == EGS_STREAM_XA ? CdlModeSpeed | CdlModeRT
                                                       : CdlModeStream | CdlModeSpeed | CdlModeRT);
        }
    }
    if (ret == 0) {
        EGSFileError(EGS_ERR_CD_SEEK);
        EGSFileStreamPause(1);
        return;
    }
    if (mStreamMode == EGS_STREAM_XA && mStreamEndCheckHandle == 0) {
        EGSDeviceCounterSetPeriodicCallback(EGSFileStreamCheckEnd, 3, &mStreamEndCheckHandle);
    }
}

/* Periodic callback: pauses the stream when it gets near the end of the file. */
static void EGSFileStreamCheckEnd(void)
{
    u8 result[8];
    CdlLOC loc;

    if (CdControl(CdlGetlocL, NULL, result) == 1) {
        loc.minute = result[0];
        loc.second = result[1];
        loc.sector = result[2];
        if (CdPosToInt(&loc) > mStreamFile->last - 12) {
            EGSFileStreamPause(1);
        }
    }
}

int EGSFileStreamPlay(EGSFile *file, u8 mode, void (*done)(void))
{
    int ret;

    if (file == NULL) {
        return EGS_ERR_PARAM;
    }
#line 539
    ASSERT(file->last >= 0);
    if (gIsStreamingFlag == 1) {
        ret = EGSFileStreamPause(0);
        if (ret != 0) {
            return ret;
        }
    }
    mStreamFile = file;
    mStreamDoneCallback = done;
    mStreamMode = mode;
    gIsStreamingFlag = 1;
#line 554
    ASSERT(mStreamTickHandle == 0);
    ret = EGSDeviceCounterSetPeriodicCallback(EGSFileStreamTick, 1, &mStreamTickHandle);
    if (ret != 0) {
        return ret;
    }
    return EGS_OK;
}

int EGSFileStreamPause(u8 stop)
{
    u8 result[8];
    u8 param[8];
    int ret = 0;
    int tries;

    param[0] = CdlModeSpeed;
    if (gIsStreamingFlag) {
        if (mStreamTickHandle != 0) {
            EGSDeviceCounterUnsetPeriodicCallback(mStreamTickHandle);
        }
        mStreamTickHandle = 0;
        if (mStreamEndCheckHandle != 0) {
            EGSDeviceCounterUnsetPeriodicCallback(mStreamEndCheckHandle);
        }
        mStreamEndCheckHandle = 0;
    }
    if (!gIsStreamingFlag) {
        return EGS_OK;
    }
    gIsStreamingFlag = 0;
    if (mStreamDoneCallback != NULL) {
        mStreamDoneCallback();
    }
    mStreamDoneCallback = NULL;
    tries = 0;
    while (ret == 0 && ++tries <= CD_TRIES) {
        if (stop == 1) {
            ret = CdControl(CdlPause, NULL, NULL);
        } else {
            ret = CdControl(CdlSetmode, param, NULL);
        }
    }
    if (ret == 0) {
        EGSFileError(EGS_ERR_CD_SEEK);
        return EGS_ERR_CD_SEEK;
    }
    mStreamFile->cur.minute = result[0];
    mStreamFile->cur.second = result[1];
    mStreamFile->cur.sector = result[2];
    mStreamFile = NULL;
    return EGS_OK;
}

