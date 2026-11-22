#ifndef EGSMEM_H
#define EGSMEM_H

#include "common.h"

/* Defined in egsmem.c */
void EGSMemFree(void *ptr);
void *EGSMemGetHeap(void);

#endif /* EGSMEM_H */
