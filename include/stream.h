#ifndef STREAM_H
#define STREAM_H

#include "common.h"

/* Defined in stream.c */
extern char cdError[];
void FlushAllStreamRequests(void);
void InitStreamRequests(void);

#endif /* STREAM_H */
