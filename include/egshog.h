#ifndef EGSHOG_H
#define EGSHOG_H

#include "common.h"

/*
 * HOG archive: a 0x800-byte directory sector followed by the block data.
 * Offsets in the header are relative to the header itself.
 */
typedef struct HogHeader {
    /* 0x000 */ s32 timestamp; /* build time (time_t: Nov 1998 on the disc), never read */
    /* 0x004 */ s32 numBlocks;
    /* 0x008 */ s32 offsetTable; /* -> s32 blockOffset[numBlocks] (relative to dataStart) */
    /* 0x00C */ s32 names;       /* -> packed NUL-terminated block names */
    /* 0x010 */ s32 dataStart;   /* size of the directory */
    /* 0x014 */ u8 directory[0x7F8 - 0x14]; /* offset table (at offsetTable) and names */
    /* 0x7F8 */ s32 sector;      /* filled by EGSFileReadHogDirectory */
    /* 0x7FC */ s32 fileSize;
} HogHeader; /* size 0x800 */

typedef struct EGSHog {
    /* 0x00 */ HogHeader *header;
    /* 0x04 */ s32 unused4; /* never accessed */
} EGSHog; /* size 0x8 */

/* Defined in egshog.c */
s32 EGSHogClose(EGSHog **hog);
s32 EGSHogGetBlock(EGSHog *hog, s32 id, void **out);
s32 EGSHogGetBlockByName(EGSHog *hog, char *name, void **out);
s32 EGSHogGetBlockCount(EGSHog *hog);
u8 EGSHogGetBlockInfoFromHeader(HogHeader *hdr, char *name, u32 *offset, u32 *size);
s32 EGSHogGetBlockName(EGSHog *hog, s32 id, char **out);
s32 EGSHogOpen(char *path, s32 unused, EGSHog **hog);
s32 EGSHogOpenDirectoryOnly(char *path, s32 unused, HogHeader **out);

#endif /* EGSHOG_H */
