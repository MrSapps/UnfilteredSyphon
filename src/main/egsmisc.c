#include "common.h"
#include "egsmisc.h"
#include "egsanim.h"
#include "egsgeom.h"
#include "game.h"

/* This TU's data is defined below in original order (docs/data_migration.md):
 * .sdata mListFreeNodes, mListNodesUsed; .bss mListNodePool.
 * Keep the line count: ASSERT bakes __LINE__ into .text. */

#define EGS_LIST_POOL_SIZE 800

static EGSListNode mListNodePool[EGS_LIST_POOL_SIZE]; /* node pool */
static EGSListNode *mListFreeNodes = NULL; /* free-node list */
static u16 mListNodesUsed = 0; /* nodes in use */

int EGSFrameGetMatrix(EGSFrame *frame, EGSFrame *ref, MATRIX *out); /* egsframe.c */

void EGSListInit(void) {
    s32 i;

    mListNodesUsed = 0;
    for (i = 0; i < EGS_LIST_POOL_SIZE; i++) {
        if (i < EGS_LIST_POOL_SIZE - 1) {
            mListNodePool[i].next = &mListNodePool[i + 1];
        } else {
            mListNodePool[i].next = NULL;
        }
        if (i != 0) {
            mListNodePool[i].prev = &mListNodePool[i - 1];
        } else {
            mListNodePool[i].prev = NULL;
        }
        mListNodePool[i].data = NULL;
    }
    mListFreeNodes = mListNodePool;
}

s32 EGSListFind(EGSListNode **list, EGSListNode *node, void *data) {
    EGSListNode *cur;

    for (cur = *list; cur != NULL; cur = cur->next) {
        if (cur == node) {
            return 1;
        }
        if (cur->data == data) {
            return 1;
        }
    }
    return 0;
}

EGSListNode *EGSListAdd(EGSListNode **list, void *data) {
    EGSListNode *node = mListFreeNodes;

#line 71
    ASSERT(node != NULL);
    mListFreeNodes = node->next;
    mListFreeNodes->prev = NULL;
    node->data = data;
    node->next = *list;
    node->prev = NULL;
    (*list)->prev = node;
    *list = node;
    mListNodesUsed++;
    return *list;
}

EGSListNode *EGSListAddToEnd(EGSListNode **list, EGSListNode *after, void *data) {
    EGSListNode *node = mListFreeNodes;

#line 91
    ASSERT(node != NULL);
    mListFreeNodes = node->next;
    mListFreeNodes->prev = NULL;
    node->data = data;
    node->next = NULL;
    node->prev = NULL;
    if (*list == NULL) {
        *list = node;
    } else {
        if (after == NULL) {
            after = *list;
            while (after->next != NULL) {
                after = after->next;
            }
        }
        after->next = node;
        node->prev = after;
    }
    mListNodesUsed++;
    return *list;
}

void EGSListRemove(EGSListNode **list, EGSListNode *node) {
    EGSListNode *next;
    EGSListNode *free;

    if (node == NULL || *list == NULL) {
        return;
    }
    next = node->next;
    if (node->prev != NULL) {
        node->prev->next = next;
    } else {
        *list = next;
    }
    if (next != NULL) {
        next->prev = node->prev;
    }
    free = mListFreeNodes;
    mListFreeNodes = node;
    free->prev = node;
    node->prev = NULL;
    node->next = free;
    mListNodesUsed--;
}

void EGSListFlush(EGSListNode **list) {
    EGSListNode *node;
    EGSListNode *next;

    node = *list;
    while (node != NULL) {
        next = node->next;
        EGSListRemove(list, node);
        node = next;
    }
    *list = NULL;
}

s32 EGSListCount(EGSListNode *node) {
    s32 count = 0;

    while (node != NULL) {
        node = node->next;
        count++;
    }
    return count;
}

void EGSMiscMemset(s32 *dst, s32 unused, u32 size) {
    s32 fill = -1;

    while (size >= 4) {
        *dst++ = fill;
        size -= 4;
    }
}

s32 EGSCollideGetUntransformedBox(EGSAnim *anim, EGSBox *box) {
    s32 ret;
    s32 t;

    ret = EGSAnimGetBox(anim, 0, box);
    if (ret == 0) {
        t = box->min.vy;
        box->min.vy = -box->max.vy;
        box->max.vy = -t;
        return 0;
    }
    return ret;
}

/* Halve rounding towards zero, written out by hand */
#define HALF(x) ((x) >= 0 ? (x) >> 1 : -(-(x) >> 1))

s32 EGSCollideGetTransformedCenterBottom(EGSAnim *anim, s32 unused, VECTOR *out) {
    EGSBox box;
    s32 half[3];
    VECTOR point;
    MATRIX mtx;

    EGSCollideGetUntransformedBox(anim, &box);
    half[0] = HALF(box.max.vx - box.min.vx);
    half[1] = 0;
    half[2] = HALF(box.max.vz - box.min.vz);
    point.vx = box.min.vx + half[0];
    point.vy = box.min.vy + half[1];
    point.vz = box.min.vz + half[2];
    EGSFrameGetMatrix(anim->frame, NULL, &mtx);
    EGSGeometry_TransformPoint(&point, &mtx, out);
    return 0;
}

/*
 * Turns a box into a transformed corner (row 0, by EGSGeometry_TransformPoint)
 * plus the three rotated edge vectors (rows 1..3).
 */
static s32 EGSCollideBoxToAxes(EGSBox *box, MATRIX *mtx, VECTOR out[4]) {
    VECTOR axes[3];

    axes[0].vx = mtx->m[0][0];
    axes[0].vy = mtx->m[1][0];
    axes[0].vz = mtx->m[2][0];
    axes[1].vx = mtx->m[0][1];
    axes[1].vy = mtx->m[1][1];
    axes[1].vz = mtx->m[2][1];
    axes[2].vx = mtx->m[0][2];
    axes[2].vy = mtx->m[1][2];
    axes[2].vz = mtx->m[2][2];
    out[1].vx = EGSMathFIXMul(axes[0].vx, box->max.vx - box->min.vx);
    out[1].vy = EGSMathFIXMul(axes[0].vy, box->max.vx - box->min.vx);
    out[1].vz = EGSMathFIXMul(axes[0].vz, box->max.vx - box->min.vx);
    out[2].vx = EGSMathFIXMul(axes[1].vx, box->max.vy - box->min.vy);
    out[2].vy = EGSMathFIXMul(axes[1].vy, box->max.vy - box->min.vy);
    out[2].vz = EGSMathFIXMul(axes[1].vz, box->max.vy - box->min.vy);
    out[3].vx = EGSMathFIXMul(axes[2].vx, box->max.vz - box->min.vz);
    out[3].vy = EGSMathFIXMul(axes[2].vy, box->max.vz - box->min.vz);
    out[3].vz = EGSMathFIXMul(axes[2].vz, box->max.vz - box->min.vz);
    EGSGeometry_TransformPoint(&box->min, mtx, &out[0]);
    return 0;
}

s32 EGSCollideGetTransformedBox(EGSAnim *anim, s32 unused, VECTOR out[4]) {
    EGSBox box;
    MATRIX mtx;
    EGSFrame *frame = anim->frame;

    EGSCollideGetUntransformedBox(anim, &box);
    EGSFrameGetMatrix(frame, NULL, &mtx);
    EGSCollideBoxToAxes(&box, &mtx, out);
    return 0;
}
