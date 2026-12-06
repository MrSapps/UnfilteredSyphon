#ifndef EGSFILE_H
#define EGSFILE_H

#include "common.h"

#define CD_SECTOR_SIZE 0x800

/* CdControl commands */
#define CdlSetloc 0x02
#define CdlReadN 0x06
#define CdlPause 0x09
#define CdlSetfilter 0x0D
#define CdlSetmode 0x0E
#define CdlGetlocL 0x10
#define CdlSeekL 0x15

/* CdSync/CdReadSync status */
#define CdlDataReady 0x01
#define CdlComplete 0x02
#define CdlDiskError 0x05

/* CdlSetmode bits */
#define CdlModeSpeed 0x80  /* double speed */
#define CdlModeRT 0x40     /* ADPCM (XA) on */
#define CdlModeSF 0x08     /* XA subheader filter */
#define CdlModeStream 0x100 /* CdRead2: streaming */

/* EGS library return codes (EGS_OK and EGS_ERR_NOMEM also in egsframe.h) */
#define EGS_OK 0
#define EGS_ERR_PARAM 1        /* NULL/invalid argument */
#define EGS_ERR_NOMEM 3        /* no free slot */
#define EGS_ERR_UNSUPPORTED 4  /* empty file, or not possible on a PC file */
#define EGS_ERR_NOT_FOUND 5
#define EGS_ERR_TOO_SMALL 0x1F /* destination buffer too small */
#define EGS_ERR_CD_READ 0x24
#define EGS_ERR_CD_SEEK 0x25

/* EGSFileStreamPlay modes */
#define EGS_STREAM_DATA 0 /* CdRead2 streaming (movies) */
#define EGS_STREAM_XA 1   /* XA audio; paused just before the end of the file */

/* An open file (0x14 bytes); the EGSFile* API hands it out as an s32 handle. */
typedef struct EGSFile {
    /* 0x00 */ CdlLOC pos; /* first sector */
    /* 0x04 */ u32 size; /* EGS_FILE_FREE when the slot is unused */
    /* 0x08 */ s32 last; /* last sector on CD; <= 0: -(PC file handle) */
    /* 0x0C */ CdlLOC cur; /* read position */
    /* 0x10 */ u32 remaining; /* bytes left to read */
} EGSFile;

#define EGS_FILE_FREE 0xCACACACA

/* Defined in egsfile.c */
CdlFILE *EGSFileSearchCD(CdlFILE *fp, char *name);
extern u8 gIsStreamingFlag;
int EGSFileClose(EGSFile **file);
int EGSFileGetBufferSize(EGSFile *file, u32 *size);
int EGSFileOpen(char *name, EGSFile **out);
int EGSFileOpenFog(char *name);
int EGSFileOpenPC(char *dir, char *name, EGSFile **out);
int EGSFileRead(EGSFile *file, void *buf, u32 size, u32 *nread);
int EGSFileRewind(EGSFile *file);
int EGSFileStreamPause(u8 stop);
int EGSFileStreamPlay(EGSFile *file, u8 mode, void (*done)(void));

EGSFile *FindFreeFile(void);

#endif /* EGSFILE_H */
