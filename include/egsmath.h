#ifndef EGSMATH_H
#define EGSMATH_H

#include "common.h"

/* egsgeom.c geometry types */
/* Axis-aligned ("unrotated") box. */
typedef struct EGSBox {
    /* 0x00 */ VECTOR min;
    /* 0x10 */ VECTOR max;
} EGSBox; /* size 0x20 */

/* Rotated box built by InitBxv2 from model bounds (0x48 bytes, EGSMasterAnim.bxv). */
typedef struct CobjBxv {
    /* 0x00 */ s32 mode;      /* InitBxv2: 0x80; GobjLOSLoop: 0 for doors and the like, -1 otherwise */
    /* 0x04 */ SVECTOR verts[8]; /* verts[0].pad: radius of the collision test range */
    /* 0x44 */ s32 state;     /* -1 until InitBxv ran */
} CobjBxv; /* size 0x48 */

/* Segment / line / ray: a point and a second point or direction. */
typedef struct EGSSegment {
    /* 0x00 */ VECTOR p0;
    /* 0x10 */ VECTOR p1;
} EGSSegment; /* size 0x20 */

/* Plane through a point with a (unit) normal. */
typedef struct EGSPlane {
    /* 0x00 */ VECTOR point;
    /* 0x10 */ VECTOR normal;
} EGSPlane; /* size 0x20 */

/* Triangle (type 3) or quad (type 4) face with a cached normal. */
typedef struct EGSFace {
    /* 0x00 */ s32 type;
    /* 0x04 */ VECTOR v[4];
    /* 0x44 */ VECTOR normal;
    /* 0x54 */ u8 normalIsUnit;
} EGSFace;

/* libgte / libmath */
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int rand(void);
int SquareRoot0(int a);
int SquareRoot12(int a);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
MATRIX *CompMatrixLV(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
VECTOR *ApplyTransposeMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
MATRIX *RotMatrixYXZ(SVECTOR *r, MATRIX *m);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
void GTEMath_VectorNormal(VECTOR *in, VECTOR *out);

/* egs fixed point helpers (20.12), egsgte.s */
int EGSMathFIXMul(int a, int b);
int EGSMathFIXDiv(int a, int b);

/* Defined in egsframe.c */
extern MATRIX gEGSIdentityMatrix;

/* Defined in egsmath.c */
extern const MATRIX gEGSMathIdentityMatrix;
extern MATRIX *pEGSMathIdentityMatrix;
extern const VECTOR gEGSZeroVector;
extern const VECTOR gEGSUnitVectorX;
extern const VECTOR gEGSUnitVectorY;
extern const VECTOR gEGSUnitVectorZ;
int EGSMathFIX_ValueSquareRoot(s32 value, s32 *out);
int EGSMathINT_ValueSquareRoot(s32 value, s32 *out);
int EGSMath_ValueArctan(s32 y, s32 x, s32 *out);
int EGSMath_ValueSin(s32 angle, s32 *out);
int EGSMath_ValueCos(s32 angle, s32 *out);
int EGSMath_ValueTan(s32 angle, s32 *out);
int EGSMath_ValueRandom(s32 lo, s32 hi, s32 *out);
int EGSMath_VectorFIXtoINT(VECTOR *in, VECTOR *out);
int EGSMathFIX_VectorModulus(VECTOR *v, s32 *out);
int EGSMathINT_VectorModulus(VECTOR *v, s32 *out);
int EGSMathINT_VectorScaleToLength(VECTOR *v, s32 length, VECTOR *out);
int EGSMathFIX_VectorClipToLength(VECTOR *v, s32 length, VECTOR *out);
int EGSMathINT_VectorClipToLength(VECTOR *v, s32 length, VECTOR *out);
int EGSMath_VectorScaleByPowerOf2(VECTOR *in, s32 shift, VECTOR *out);
int EGSMathFIX_VectorScaleForMultiplication(VECTOR *in, VECTOR *out);
int EGSMath_VectorHalf(VECTOR *in, VECTOR *out);
int EGSMath_VectorAdd3(VECTOR *a, VECTOR *b, VECTOR *c, VECTOR *out);
int EGSMath_VectorApplyRotationMatrix(VECTOR *in, MATRIX *m, VECTOR *out);
int EGSMath_VectorApplyReverseRotationMatrix(VECTOR *in, MATRIX *m, VECTOR *out);
int EGSMath_VectorApplyMatrix(VECTOR *in, MATRIX *m, VECTOR *out);
int EGSMath_VectorApplyReverseMatrix(VECTOR *in, MATRIX *m, VECTOR *out);
int EGSMathINT_VectorGetXZComponent(VECTOR *v, s32 *out);
int EGSMathFIX_VectorGetXZComponent(VECTOR *v, s32 *out);
int EGSMathINT_VectorGetXYComponent(VECTOR *v, s32 *out);
int EGSMathFIX_VectorGetXYComponent(VECTOR *v, s32 *out);
int EGSMathINT_VectorGetYZComponent(VECTOR *v, s32 *out);
int EGSMathFIX_VectorGetYZComponent(VECTOR *v, s32 *out);
int EGSMath_MatrixMultiply(MATRIX *a, MATRIX *b, MATRIX *out);
int EGSMath_RotationMatrixMultiply(MATRIX *a, MATRIX *b, MATRIX *out);
int EGSMath_RotationMatrixOrthonormalizeYXZ(MATRIX *in, MATRIX *out);
int EGSMath_RotationMatrixTranspose(MATRIX *in, MATRIX *out);
int EGSMath_RotationMatrixInvert(MATRIX *in, MATRIX *out);
int EGSMath_MatrixInvert(MATRIX *in, MATRIX *out);
int EGSMath_RotationMatrixCopy(MATRIX *in, MATRIX *out);
int EGSMath_MatrixCopy(MATRIX *in, MATRIX *out);
int EGSMathINT_Solve2LinearEquationsIn2Unknowns(s32 m[2][3], s32 out[4]);
int EGSMathINT_ValueGetScaleForMultiplication(s32 value, s32 *shift);
int EGSMathINT_Solve3LinearEquationsIn3Unknowns(s32 m[3][4], s32 *out);
int EGSMathINT_SolveLinear2VectorEquationForParameters(VECTOR *v, s32 *out);
int EGSMathINT_SolveLinear3VectorEquationForParameters(VECTOR *v, s32 *out);
s32 EGSMath_VectorIsEqual(VECTOR *a, VECTOR *b);
int EGSMathFIX_VectorScaleToLength(VECTOR *v, s32 length, VECTOR *out);
int EGSMath_ValueModulus(s32 value, s32 modulus, s32 *out);
int EGSMath_VectorINTtoFIX(VECTOR *in, VECTOR *out);
int EGSMath_VectorModulus(VECTOR *v, s32 *out);
int EGSMath_VectorNegate(VECTOR *in, VECTOR *out);
int EGSMath_VectorScaleDownByPowerOf2(VECTOR *in, s32 shift, VECTOR *out);

#endif /* EGSMATH_H */
