#ifndef EGSMISC_H
#define EGSMISC_H

#include "common.h"

/* Doubly linked list node (EGSListAdd allocates them from a fixed pool). */
typedef struct EGSListNode {
    /* 0x00 */ void *data;
    /* 0x04 */ struct EGSListNode *prev;
    /* 0x08 */ struct EGSListNode *next;
} EGSListNode;

/* Defined in egsmisc.c */
EGSListNode *EGSListAdd(EGSListNode **list, void *data);
void EGSListRemove(EGSListNode **list, EGSListNode *node);
void EGSListFlush(EGSListNode **list);
void EGSListInit(void);

#endif /* EGSMISC_H */
