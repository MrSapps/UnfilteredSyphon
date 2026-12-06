#ifndef EGSMISC_H
#define EGSMISC_H

#include "common.h"

struct EGSAnim;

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
s32 EGSCollideGetTransformedBox(struct EGSAnim *anim, s32 unused, VECTOR out[4]);
EGSListNode *EGSListAddToEnd(EGSListNode **list, EGSListNode *after, void *data);
u8 EGSListFind(EGSListNode **list, EGSListNode *node, void *data);

/* Defined in egsgte.s */
void EGSMiscMemcpy(void *dst, void *src, s32 words);

#endif /* EGSMISC_H */
