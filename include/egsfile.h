#ifndef EGSFILE_H
#define EGSFILE_H

#include "common.h"

/* libcd (Psy-Q) */
typedef struct CdlLOC {
    u8 minute;
    u8 second;
    u8 sector;
    u8 track;
} CdlLOC;

typedef struct CdlFILE {
    /* 0x00 */ CdlLOC pos;
    /* 0x04 */ u32 size;
    /* 0x08 */ char name[16];
} CdlFILE; /* size 0x18 */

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

/* Defined in egsfile.c */
extern u8 gIsStreamingFlag;

#endif /* EGSFILE_H */
