#ifndef EGSFRAME_H
#define EGSFRAME_H

#include "egsmath.h"

/*
 * An EGS frame (0x24 bytes, EGSMemMalloc'd): a world matrix, optionally in a hierarchy.
 * Column 2 of the rotation is the facing direction; y grows downwards.
 */
struct EGSFrameNode;

typedef struct EGSFrame {
    /* 0x00 */ MATRIX matrix; /* world (composed) matrix */
    /* 0x20 */ struct EGSFrameNode *node; /* hierarchy info, NULL if not linked */
} EGSFrame; /* size 0x24 */

/* Hierarchy node of a frame (0x30 bytes, EGSMemMalloc'd). */
typedef struct EGSFrameNode {
    /* 0x00 */ MATRIX local; /* matrix relative to the parent */
    /* 0x20 */ EGSFrame *parent;
    /* 0x24 */ EGSFrame *next; /* next sibling */
    /* 0x28 */ EGSFrame *child; /* first child */
    /* 0x2C */ u8 dirty; /* world matrix needs recomputing */
} EGSFrameNode; /* size 0x30 */

/* error codes */
#define EGS_OK 0
#define EGS_ERR_NOMEM 3
#define EGS_ERR_NULL 0x18
#define EGS_ERR_NONODE 0x2B

/* Defined in egsframe.c */
int EGSFrameCreateNode(EGSFrame *frame, EGSFrame *parent);
int EGSFrameAddNode(EGSFrame *frame, EGSFrame *parent);
int EGSFrameRemoveNode(EGSFrame *frame);
int EGSFrameUpdateNode(EGSFrame *frame);
int EGSFrameGetRotationMatrix(EGSFrame *frame, EGSFrame *ref, MATRIX *out);
int EGSFrameRotateYXZ(EGSFrame *frame, EGSFrame *ref, VECTOR *rot);
int EGSFrameRevolveYXZ(EGSFrame *frame, EGSFrame *ref, VECTOR *rot);
int EGSFrameRotateParentYXZ(EGSFrame *frame, VECTOR *rot);
int EGSFrameRevolveParentYXZ(EGSFrame *frame, VECTOR *rot);
int EGSFrameSetRotationLocalYXZ(EGSFrame *frame, VECTOR *rot);
int EGSFrameSetRotationMatrixParent(EGSFrame *frame, MATRIX *m);
int EGSFrameSetMatrixParent(EGSFrame *frame, MATRIX *m);
int EGSFrameRotationMatrixOrthonormalizeYXZ(EGSFrame *frame);
int EGSFrameRotationMatrixOrthonormalize(EGSFrame *frame);
int EGSFrameSetIdentityRotationMatrix(EGSFrame *frame, EGSFrame *ref);
int EGSFrameSetIdentityMatrix(EGSFrame *frame, EGSFrame *ref);
int EGSFrameSetPositionLocal(EGSFrame *frame, VECTOR *pos);
int EGSFrameSetPositionParent(EGSFrame *frame, VECTOR *pos);
int EGSFrameMove(EGSFrame *frame, EGSFrame *ref, VECTOR *delta);
int EGSFrameMoveLocal(EGSFrame *frame, VECTOR *delta);
int EGSFrameMoveParent(EGSFrame *frame, VECTOR *delta);
int EGSFrameGetLocalX(EGSFrame *frame, EGSFrame *ref, VECTOR *out);
int EGSFrameSetLocalX(EGSFrame *frame, EGSFrame *ref, VECTOR *axis);
int EGSFrameSetLocalY(EGSFrame *frame, EGSFrame *ref, VECTOR *axis);
int EGSFrameSetLocalZ(EGSFrame *frame, EGSFrame *ref, VECTOR *axis);
int EGSFrameLookAt_WithReferenceUpDirection(EGSFrame *frame, EGSFrame *target, VECTOR *up, s32 arg3);
int EGSFrameSetOrientation_WithReferenceUpDirection(EGSFrame *frame, EGSFrame *ref, VECTOR *dir, VECTOR *up, s32 roll);
int EGSFrameLookAtPoint_WithReferenceUpDirection(EGSFrame *frame, EGSFrame *ref, VECTOR *point, VECTOR *up, s32 arg4);
int EGSFrameScale(MATRIX *mat, VECTOR *scale);
int EGSFrameCreate(EGSFrame **out);
int EGSFrameCreateWithNode(EGSFrame **out, EGSFrame *parent);
int EGSFrameGetLocalAxes(EGSFrame *frame, EGSFrame *ref, VECTOR *x, VECTOR *y, VECTOR *z);
int EGSFrameGetLocalY(EGSFrame *frame, EGSFrame *ref, VECTOR *out);
int EGSFrameGetLocalZ(EGSFrame *frame, EGSFrame *ref, VECTOR *out);
int EGSFrameGetMatrix(EGSFrame *frame, EGSFrame *ref, MATRIX *out);
int EGSFrameGetOrientation(EGSFrame *frame, EGSFrame *ref, VECTOR *out);
int EGSFrameGetPosition(EGSFrame *frame, EGSFrame *ref, VECTOR *out);
int EGSFrameLookAt(EGSFrame *frame, EGSFrame *target, s32 arg2);
int EGSFrameLookAtPoint(EGSFrame *frame, EGSFrame *ref, VECTOR *point, s32 arg3);
int EGSFrameRotateLocalYXZ(EGSFrame *frame, VECTOR *rot);
int EGSFrameSetLocalAxes(EGSFrame *frame, EGSFrame *ref, VECTOR *x, VECTOR *y, VECTOR *z);
int EGSFrameSetMatrix(EGSFrame *frame, EGSFrame *ref, MATRIX *m);
int EGSFrameSetOrientation(EGSFrame *frame, EGSFrame *ref, VECTOR *dir, s32 roll);
int EGSFrameSetPosition(EGSFrame *frame, EGSFrame *ref, VECTOR *pos);
int EGSFrameSetRotationMatrix(EGSFrame *frame, EGSFrame *ref, MATRIX *m);
int EGSFrameSetRotationParentYXZ(EGSFrame *frame, VECTOR *rot);
int EGSFrameSetRotationYXZ(EGSFrame *frame, EGSFrame *ref, VECTOR *rot);
int EGSFrameTransformPoint(VECTOR *in, EGSFrame *frame, EGSFrame *ref, VECTOR *out);
int EGSFrameTransformVector(VECTOR *in, EGSFrame *frame, EGSFrame *ref, VECTOR *out);

/* Defined in egsmath.c */
int EGSFrameNodeUpdate(EGSFrame *frame);

/* Hand-written GTE code (asm/main/egsgte.s) */
void EGSFrameUpdateHierarchy(EGSFrame *frame);

int EGSFrameTransformSegment(EGSSegment *in, EGSFrame *frame, EGSFrame *ref, EGSSegment *out);
int EGSFrameTransformLine(EGSSegment *in, EGSFrame *frame, EGSFrame *ref, EGSSegment *out);
int EGSFrameTransformRay(EGSSegment *in, EGSFrame *frame, EGSFrame *ref, EGSSegment *out);

#endif /* EGSFRAME_H */
