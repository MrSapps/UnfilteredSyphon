#ifndef EGSHOG_H
#define EGSHOG_H

#include "common.h"

/*
 * HOG archive: a 0x800-byte directory sector followed by the block data.
 * Offsets in the header are relative to the header itself.
 */
typedef struct HogHeader {
    /* 0x000 */ s32 unk0;
    /* 0x004 */ s32 numBlocks;
    /* 0x008 */ s32 offsetTable; /* -> s32 blockOffset[numBlocks] (relative to dataStart) */
    /* 0x00C */ s32 names;       /* -> packed NUL-terminated block names */
    /* 0x010 */ s32 dataStart;   /* size of the directory */
    /* 0x014 */ u8 unk14[0x7F8 - 0x14];
    /* 0x7F8 */ s32 sector;      /* filled by EGSFileReadHogDirectory */
    /* 0x7FC */ s32 fileSize;
} HogHeader; /* size 0x800 */

typedef struct EGSHog {
    /* 0x00 */ HogHeader *header;
    /* 0x04 */ s32 unk4;
} EGSHog; /* size 0x8 */

#endif /* EGSHOG_H */
