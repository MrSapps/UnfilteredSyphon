#include "common.h"
#include "system.h"
#include "game.h"
#include "movie.h"

/* EGS streaming movie player (MDEC via libpress, CD streaming via libcd's St* calls). */

typedef struct MovieRect {
    s16 x, y, w, h;
} MovieRect;

/* STR sector header */
typedef struct StHeader {
    /* 0x00 */ u16 status;
    /* 0x02 */ u16 type;    /* ST_TYPE_VIDEO */
    /* 0x04 */ u16 sector;  /* sector index within the frame */
    /* 0x06 */ u16 sectors; /* sectors per frame */
    /* 0x08 */ u32 frame;
    /* 0x0C */ u32 frameSize;
    /* 0x10 */ u16 width;
    /* 0x12 */ u16 height;
} StHeader;

typedef struct DrawEnv {
    /* 0x00 */ MovieRect clip;
} DrawEnv;

/* Head of an EGS file handle (egsfile.c's EGSFile). */
typedef struct MovieFile {
    /* 0x00 */ u32 pos;
    /* 0x04 */ u32 size;
} MovieFile;

/* STR sector type of a video frame sector */
#define ST_TYPE_VIDEO 0x8001

/* bytes per CD sector */
#define CD_SECTOR_SIZE 0x800

/* Error codes returned by the player (EGS error numbers). */
#define MOVIE_OK 0
#define MOVIE_ERR_BAD_ARG 1
#define MOVIE_ERR_NO_FIRST_FRAME 4
#define MOVIE_ERR_OPEN 5
#define MOVIE_ERR_NOT_OPEN 0x1C
#define MOVIE_ERR_NO_MEMORY 0x1F
#define MOVIE_ERR_RING 0x26
#define MOVIE_ERR_DRAW_TIMEOUT 0x27

/* EGSDeviceGraphicsGetColorMode */
#define COLOR_MODE_24BIT 1

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
static const char mMovieSourceFile[] = "bin/movie.c";
#define ASSERT_MOVIE(cond) if (!(cond)) EGSDebugAssert(1, 0, mMovieSourceFile, __LINE__)

/* Player state; the library modules linked after this TU own the rest of movie.ovl's data */
static s32 mMovieFile = 0;                  /* EGS file handle (MovieFile *) */
static s32 mMovieX = 0;                     /* screen position */
static s32 mMovieY = 0;
static s32 mMovieLastFrame = -1;            /* -1: play the whole stream */
static void (*mMovieDoneCallback)() = 0;
static void *mMovieWorkBuffer = 0;
static s32 mMovieWorkBufferSize = 0;
static s32 mMovieNumDecodeBuffers = 2;
static u32 *mMovieRingBuffer = 0;           /* CD stream ring buffer */
static u8 *mMovieDecodeBuffers[2] = {0, 0}; /* run-level data for the MDEC */
static u8 *mMovieSliceBuffers[2] = {0, 0};  /* decoded 16 pixel wide columns */
static s32 mMovieRingSectors = 35;
static s32 mMovieCurDecodeBuffer = 0;
static s32 mMovieCurSliceBuffer = 0;
u8 gMovieOpenFlag = 0;
static u8 mMovieNeedSetup = 0;      /* buffers are carved out on the first frame after MovieOpen */
static u8 mMovieNeedFirstFrame = 0; /* (re)started: seek the first frame before drawing */
static u8 mMovieFrameDrawn = 1;
static u8 mMovieEndOfStream = 1;
static u8 mMoviePaused = 0;
static u8 mMovieLoop = 0;
static u8 mMovieNeedRestart = 0;    /* the CD stream must be restarted before reading */
static s32 mMovieColorMode = 0;
static u32 mMovieFrameCount = 0x7FFFFFFF;
static u32 mMovieCurFrame = 0;
static u32 mMovieDecodeBufferSize;
static s32 mMovieSliceSize;         /* in words */
static MovieRect mMovieRect;        /* on screen */
static MovieRect mMovieSliceRect;   /* slice being uploaded */
u32 *gHuffmanTable;                 /* a common: laid out after the libraries' .bss */
extern s32 StCdIntrFlag;


s32 EGSFileRewind(s32 file);
void EGSFileStreamPlay(s32 file, s32 arg1, s32 arg2);
void EGSFileStreamPause(s32 on);
void EGSDeviceGraphicsGetDrawingEnvironment(DrawEnv **out);
void EGSDeviceGraphicsGetColorMode(s32 *mode);
void StSetMask(s32 mask, s32 start, s32 end);
void StClearRing(void);
void StUnSetRing(void);
void StSetRing(u32 *ring, s32 sectors);
void StSetStream(s32 trueColor, s32 start, s32 end, void *func1, void *func2);
s32 StGetNext(u32 **addr, StHeader **header);
s32 StFreeRing(u32 *base);
void StCdInterrupt(void);
void DecDCTReset(s32 mode);
s32 DecDCTBufSize(u32 *bs);
void DecDCTvlc2(u32 *bs, u32 *buf, u32 *table);
void DecDCTvlcBuild(u32 *table);
void DecDCTin(u32 *buf, s32 mode);
void DecDCTout(u32 *buf, s32 size);
void DecDCToutCallback(void (*func)(void));
void LoadImage(MovieRect *rect, u32 *p);
s32 MovieStreamRewind();
s32 MovieStreamStart(void);
void MovieSliceDoneCallback(void);
s32 MovieDecodeFrame();
s32 MovieStartSlices();
s32 MovieWaitTillFinishDrawFrame(void);
s32 MovieRewind(void);
s32 MoviePause(void);

/* Rewind the stream to the first frame. */
s32 MovieStreamRewind() {
    s32 err = EGSFileRewind(mMovieFile);

    if (err != 0) {
        MovieClose();
        return err;
    }
    StSetMask(1, 1, mMovieLastFrame);
    StClearRing();
    mMovieNeedRestart = 1;
    return 0;
}

s32 MovieStreamStart(void) {
    EGSFileStreamPlay(mMovieFile, 0, 0);
    StSetMask(0, 1, mMovieLastFrame);
    mMovieNeedRestart = 0;
    return 0;
}

/* Work out the on-screen rect and carve the slice and decode buffers out of the work buffer. */
s32 MovieSetupBuffers(StHeader *hdr, s32 x, s32 y, u8 *buf, s32 bufSize, s32 numDecode, s32 trueColor,
                  MovieRect *rect, MovieRect *slice, u8 **slices, s32 *sliceSize, u8 **decode, s32 *decodeSize) {
    DrawEnv *env;
    MovieRect clip;
    s32 i;

    EGSDeviceGraphicsGetDrawingEnvironment(&env);
    clip = env->clip;
    rect->w = MIN(hdr->width, MAX(0, clip.w - x));
    {
        s32 w = rect->w;

        if (trueColor == COLOR_MODE_24BIT) {
            rect->w = w * 24 / 16;
        } else {
            rect->w = w;
        }
    }
    rect->h = MIN(hdr->height, MAX(0, clip.h - y));
    slice->w = 16;
    if (trueColor == COLOR_MODE_24BIT) {
        slice->w = 24;
    } else {
        slice->w = slice->w;
    }
    slice->h = rect->h / 16 * 16;
    {
        s32 h = hdr->height;

        if (trueColor == COLOR_MODE_24BIT) {
            *sliceSize = h * 12;
        } else {
            *sliceSize = h * 8;
        }
    }
#line 213
    ASSERT_MOVIE(buf != NULL);
    for (i = 0; i < 2; i++) {
        slices[i] = buf;
        bufSize -= *sliceSize * 4;
        buf += *sliceSize * 4;
        if (bufSize < 0) {
            MovieClose();
            return MOVIE_ERR_NO_MEMORY;
        }
    }
    *decodeSize = hdr->sectors * 1710;
    for (i = 0; i < numDecode; i++) {
        decode[i] = buf;
        bufSize -= *decodeSize * 4;
        buf += *decodeSize * 4;
        if (bufSize < 0) {
            MovieClose();
            return MOVIE_ERR_NO_MEMORY;
        }
    }
    return 0;
}

/* Wait for the next frame from the CD ring buffer and check it is in sequence. */
s32 MovieGetNextFrame(u32 **addr, StHeader **hdr) {
    u32 limit = 300000;
    u32 tries;
    s32 ret;
    u32 frame;

    if (mMovieCurFrame == mMovieFrameCount && !mMovieNeedSetup) {
        mMovieEndOfStream = 1;
    }
    if (mMovieEndOfStream) {
        frame = 0;
    } else {
        ret = 1;
        tries = 0;
        do {
        } while (tries++ < limit && (ret = StGetNext(addr, hdr)) == 1);
        if (ret == 1 || (*hdr)->type != ST_TYPE_VIDEO || (*hdr)->sector != 0) {
            mMovieEndOfStream = 1;
        }
        if (mMovieEndOfStream) {
            frame = 0;
        } else {
            if (!mMovieNeedSetup) {
                u32 f = (*hdr)->frame;

                if (mMovieFrameCount < f || mMovieCurFrame >= f) {
                    mMovieEndOfStream = 1;
                }
            } else if (mMovieLastFrame > 0) {
                mMovieFrameCount = mMovieLastFrame;
            } else {
                mMovieFrameCount = ((MovieFile *)mMovieFile)->size / ((*hdr)->sectors * CD_SECTOR_SIZE);
            }
            if (mMovieEndOfStream) {
                frame = 0;
            } else {
                frame = (*hdr)->frame;
            }
        }
    }
    mMovieCurFrame = frame;
    return 0;
}

s32 MovieDecodeFrame(u32 *frame, u32 *size) {
    if (mMovieDecodeBufferSize < DecDCTBufSize(frame)) {
        StFreeRing(frame);
        return MOVIE_ERR_NO_MEMORY;
    }
    DecDCTvlc2(frame, size, gHuffmanTable);
    return StFreeRing(frame) == 1 ? MOVIE_ERR_RING : MOVIE_OK;
}

s32 MovieStartSlices(u32 *bs, u32 *buf, s32 trueColor, s32 *index, u32 **slices) {
    DecDCTReset(1);
    DecDCTin(bs, trueColor == COLOR_MODE_24BIT);
    DecDCTout(slices[*index], buf);
    *index = *index == 0;
    return 0;
}

/* DecDCTout callback: upload the finished slice and decode the next one. */
void MovieSliceDoneCallback(void) {
    s32 next;

    if (mMovieColorMode == COLOR_MODE_24BIT && StCdIntrFlag == mMovieColorMode) {
        StCdInterrupt();
        StCdIntrFlag = 0;
    }
    if (mMovieSliceRect.x + mMovieSliceRect.w * 2 <= mMovieRect.x + mMovieRect.w) {
        DecDCTout(mMovieSliceBuffers[mMovieCurSliceBuffer], mMovieSliceSize);
    } else {
        DrawSync(0);
        mMovieFrameDrawn = 1;
    }
    next = mMovieCurSliceBuffer == 0;
    mMovieCurSliceBuffer = next;
    LoadImage(&mMovieSliceRect, mMovieSliceBuffers[next]);
    mMovieSliceRect.x += mMovieSliceRect.w;
}

s32 MovieReadFrame(void) {
    u32 *addr;
    StHeader *hdr;
    s32 err = MovieGetNextFrame(&addr, &hdr);

    if (err == 0) {
        if (mMovieEndOfStream) {
            return 0;
        }
        if (mMovieNeedSetup) {
            err = MovieSetupBuffers(hdr, mMovieX, mMovieY, mMovieWorkBuffer, mMovieWorkBufferSize, mMovieNumDecodeBuffers, mMovieColorMode,
                                &mMovieRect, &mMovieSliceRect, mMovieSliceBuffers, &mMovieSliceSize, mMovieDecodeBuffers, &mMovieDecodeBufferSize);
            if (err != 0) {
                goto fail;
            }
        }
        err = MovieDecodeFrame(addr, mMovieDecodeBuffers[mMovieCurDecodeBuffer]);
        if (err == 0) {
            return 0;
        }
    }
fail:
    MovieClose();
    return err;
}

s32 MovieDrawFrame(void) {
    DrawEnv *env;
    MovieRect clip;
    s32 err;

    EGSDeviceGraphicsGetDrawingEnvironment(&env);
    clip = env->clip;
    mMovieSliceRect.x = mMovieRect.x = clip.x + mMovieX;
    mMovieSliceRect.y = mMovieRect.y = clip.y + mMovieY;
    mMovieFrameDrawn = 0;
    err = MovieStartSlices(mMovieDecodeBuffers[mMovieCurDecodeBuffer], mMovieSliceSize, mMovieColorMode, &mMovieCurSliceBuffer, mMovieSliceBuffers);
    if (err != 0) {
        MovieClose();
        return err;
    }
    return 0;
}

s32 MovieSetLoopFlag(u8 loop) {
    mMovieLoop = loop;
    return 0;
}

s32 MovieSetDoubleDecodeBuffers(u8 on) {
    mMovieNumDecodeBuffers = (on == 1) ? 2 : 1;
    return 1;
}

s32 MovieSetStreamBufferNumSectors(s32 sectors) {
    mMovieRingSectors = sectors;
    return 0;
}

s32 MovieOpen(char *path, s32 x, s32 y, s32 lastFrame, void (*done)(void), void *buf, s32 bufSize) {
    s32 err;
    s32 ringSize;

    if (path == NULL) {
        return MOVIE_ERR_BAD_ARG;
    }
    if (EGSFileOpen(path, &mMovieFile) != 0) {
        return MOVIE_ERR_OPEN;
    }
    gHuffmanTable = (u32 *)((u8 *)buf + bufSize);
    if (x < 0 || y < 0) {
        return MOVIE_ERR_BAD_ARG;
    }
    if (gMovieOpenFlag) {
        err = MovieClose();
        if (err != 0) {
            MovieClose();
            return err;
        }
    }
    mMovieX = x;
    mMovieY = y;
    mMovieLastFrame = lastFrame;
    if (lastFrame <= 0) {
        mMovieLastFrame = -1;
    }
    mMovieDoneCallback = done;
    mMovieWorkBuffer = buf;
    mMovieWorkBufferSize = bufSize;
    mMovieCurDecodeBuffer = 0;
    mMovieNeedSetup = 1;
    mMovieNeedFirstFrame = 1;
    mMovieFrameDrawn = 1;
    mMovieEndOfStream = 0;
    mMoviePaused = 0;
    mMovieNeedRestart = 1;
    EGSDeviceGraphicsGetColorMode(&mMovieColorMode);
#line 517
    ASSERT_MOVIE(mMovieWorkBuffer != NULL);
    DecDCTvlcBuild(gHuffmanTable);
    mMovieRingBuffer = mMovieWorkBuffer;
    ringSize = mMovieRingSectors * CD_SECTOR_SIZE;
    mMovieWorkBuffer = (u8 *)mMovieWorkBuffer + ringSize;
    mMovieWorkBufferSize -= ringSize;
    if (mMovieWorkBufferSize < 0) {
        MovieClose();
        return MOVIE_ERR_NO_MEMORY;
    }
    StSetRing(mMovieRingBuffer, mMovieRingSectors);
    StClearRing();
    StSetStream(mMovieColorMode == COLOR_MODE_24BIT, 1, mMovieLastFrame, NULL, NULL);
    DecDCTReset(0);
    DecDCToutCallback(MovieSliceDoneCallback);
    gMovieOpenFlag = 1;
    return 0;
}

s32 MovieRewind(void) {
    s32 err;

    if (!gMovieOpenFlag) {
        return MOVIE_ERR_NOT_OPEN;
    }
    mMovieNeedFirstFrame = 1;
    mMovieFrameDrawn = 1;
    mMovieEndOfStream = 0;
    mMoviePaused = 0;
    mMovieNeedRestart = 1;
    err = MovieStreamRewind(mMovieFile);
    if (err != 0) {
        MovieClose();
        return err;
    }
    DecDCTReset(0);
    return 0;
}

s32 MoviePlayNextFrame(void) {
    s32 err;
    s32 tries;

    if (!gMovieOpenFlag) {
        return MOVIE_ERR_NOT_OPEN;
    }
    if (mMovieNeedRestart && !mMoviePaused) {
        err = MovieStreamStart();
        if (err != 0) {
            goto fail;
        }
        mMovieNeedRestart = 0;
    }
    if (mMovieNeedFirstFrame && !mMoviePaused) {
        tries = 0;
        while (1) {
            mMovieEndOfStream = 0;
            err = MovieReadFrame();
            if (err != 0) {
                goto fail;
            }
            if (!mMovieEndOfStream) {
                break;
            }
            err = MovieStreamRewind(mMovieFile);
            if (err != 0) {
                goto fail;
            }
            err = MovieStreamStart();
            if (err != 0) {
                goto fail;
            }
            tries++;
            if (!mMovieEndOfStream) {
                break;
            }
            if (tries >= 10) {
                return MOVIE_ERR_NO_FIRST_FRAME;
            }
        }
        mMovieNeedFirstFrame = 0;
        mMovieNeedSetup = 0;
    }
    err = MovieDrawFrame();
    if (err != 0) {
        goto fail;
    }
    if (!mMoviePaused) {
        err = MovieReadFrame();
        if (err != 0) {
            goto fail;
        }
    }
    err = MovieWaitTillFinishDrawFrame();
    if (err != 0) {
        goto fail;
    }
    if (mMovieEndOfStream) {
        err = MovieWaitTillFinishDrawFrame();
        if (err != 0) {
            goto fail;
        }
        err = MovieRewind();
        if (err != 0) {
            goto fail;
        }
        if (!mMovieLoop) {
            err = MoviePause();
            if (err != 0) {
                goto fail;
            }
        }
        mMovieEndOfStream = 0;
        if (mMovieDoneCallback != NULL && !mMovieLoop) {
            mMovieDoneCallback = NULL;
            MovieClose();
        }
    }
    return 0;
fail:
    MovieClose();
    return err;
}

s32 MovieWaitTillFinishDrawFrame(void) {
    u32 i = 0;

    if (!gMovieOpenFlag) {
        return MOVIE_ERR_NOT_OPEN;
    }
    if (mMovieFrameDrawn) {
        return 0;
    }
    do {
    } while (i++ <= 1000000 && !mMovieFrameDrawn);
    if (!mMovieFrameDrawn) {
        mMovieFrameDrawn = 1;
        return MOVIE_ERR_DRAW_TIMEOUT;
    }
    return 0;
}

s32 MoviePause(void) {
    if (!gMovieOpenFlag) {
        return MOVIE_ERR_NOT_OPEN;
    }
    if (mMoviePaused) {
        return 0;
    }
    StSetMask(1, 0, mMovieLastFrame);
    EGSFileStreamPause(1);
    mMoviePaused = 1;
    return 0;
}

s32 MovieUnpause(void) {
    if (gMovieOpenFlag) {
        if (mMoviePaused) {
            mMovieNeedRestart = 1;
            mMoviePaused = 0;
            return 0;
        }
        return 0;
    }
    return MOVIE_ERR_NOT_OPEN;
}

s32 MovieClose(void) {
    if (gMovieOpenFlag) {
        MoviePause();
        StUnSetRing();
        DecDCTReset(0);
        DecDCToutCallback(NULL);
        EGSFileClose(&mMovieFile);
        gMovieOpenFlag = 0;
    }
    return 0;
}

s32 EGSMovieWaitTillFinishDrawFrame(void) {
    u32 i = 0;

    if (!gMovieOpenFlag) {
        return MOVIE_ERR_NOT_OPEN;
    }
    if (mMovieFrameDrawn) {
        return 0;
    }
    do {
    } while (i++ <= 1000000 && !mMovieFrameDrawn);
    if (!mMovieFrameDrawn) {
        mMovieFrameDrawn = 1;
        return MOVIE_ERR_DRAW_TIMEOUT;
    }
    return 0;
}
