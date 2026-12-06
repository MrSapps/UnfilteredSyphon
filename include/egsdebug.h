#ifndef EGSDEBUG_H
#define EGSDEBUG_H

#include "common.h"

/* Defined in egsdebug.c */
/* egsdebug.c defines it as int (returning nothing) and does not include this header: the
 * callers were built against a void prototype, which changes their code */
void EGSDebugAssert(u8 halt, char *msg, char *file, int line);
s32 EGSDebugInit(u8 level);

#endif /* EGSDEBUG_H */
