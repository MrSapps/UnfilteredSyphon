#ifndef EGSMEM_H
#define EGSMEM_H

#include "common.h"

/* Defined in egsmem.c */
void EGSMemFree(void *ptr);
void *EGSMemGetHeap(void);
u32 EGSMemAvail(void);
u32 EGSMemInit(u32 top);
void *EGSMemMalloc(u32 size);
void EGSMemRegisterVariableOverlayEnd(void *end);
void EGSMemSetHeap(void *heap);

#endif /* EGSMEM_H */
