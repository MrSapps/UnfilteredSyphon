#ifndef MOVIE_H
#define MOVIE_H

#include "common.h"

/* Defined in movie.c */
extern u8 gMovieOpenFlag;
s32 MoviePlayNextFrame(void);
s32 MovieClose(void);
s32 MovieOpen(char *path, s32 x, s32 y, s32 lastFrame, void (*done)(void), void *buf, s32 bufSize);
s32 MovieSetDoubleDecodeBuffers(u8 on);
s32 MovieSetLoopFlag(u8 loop);
s32 MovieSetStreamBufferNumSectors(s32 sectors);

s32 MovieStreamRewind();
s32 MovieStreamStart(void);
void MovieSliceDoneCallback(void);
s32 MovieDecodeFrame();
s32 MovieStartSlices();
s32 MovieWaitTillFinishDrawFrame(void);
s32 MovieRewind(void);
s32 MoviePause(void);

#endif /* MOVIE_H */
