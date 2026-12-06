#ifndef EGSGEOM_H
#define EGSGEOM_H

#include "egsmath.h"

/* Axis-aligned ("unrotated") box. */
typedef struct EGSBox {
    /* 0x00 */ VECTOR min;
    /* 0x10 */ VECTOR max;
} EGSBox; /* size 0x20 */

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

/* Defined in egsgeom.c */
int EGSGeometryINT_GetDistancePointToPoint(VECTOR *a, VECTOR *b, s32 *out);
int EGSGeometryINT_GetXZDistancePoint2Point(VECTOR *a, VECTOR *b, s32 *out);
int EGSGeometry_GetFuzzyXZDistancePoint2Point(VECTOR *a, VECTOR *b, s32 *out);
int EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR *a, VECTOR *b, s32 *out);
int EGSGeometryINT_GetDistancePoint2Line(VECTOR *p, EGSSegment *line, s32 *out);
int EGSGeometry_GetDistancePoint2Plane(VECTOR *p, EGSPlane *plane, s32 *out);
int EGSGeometry_GetDistancePointToPlane(VECTOR *p, VECTOR *point, VECTOR *normal, s32 *out);
int EGSGeometry_GetOrientationPoint2Plane(VECTOR *p, EGSPlane *plane, s32 *out);
int EGSGeometry_VectorReflectAboutUnitNormal(VECTOR *v, VECTOR *normal, VECTOR *out);
int EGSGeometryFIX_VectorReflect(VECTOR *v, VECTOR *normal, VECTOR *out);
int EGSGeometry_VectorRotateYXZ(VECTOR *v, VECTOR *angle, VECTOR *out);
int EGSGeometry_VectorReverseRotateYXZ(VECTOR *v, VECTOR *angle, VECTOR *out);
int EGSGeometryINT_VectorGetAngleFromXZPlane(VECTOR *v, s32 *out);
int EGSGeometryFIX_VectorGetAngleFromXZPlane(VECTOR *v, s32 *out);
int EGSGeometryINT_VectorGetAngleFromYZPlane(VECTOR *v, s32 *out);
int EGSGeometryFIX_VectorGetAngleFromYZPlane(VECTOR *v, s32 *out);
int EGSGeometry_VectorGetXZAngleFromZAxis(VECTOR *v, s32 *out);
int EGSGeometry_VectorGetXZAngleFromXAxis(VECTOR *v, s32 *out);
int EGSGeometry_VectorGetXYAngleFromXAxis(VECTOR *v, s32 *out);
int EGSGeometry_VectorGetXYAngleFromYAxis(VECTOR *v, s32 *out);
int EGSGeometry_VectorGetYZAngleFromYAxis(VECTOR *v, s32 *out);
int EGSGeometry_VectorGetYZAngleFromZAxis(VECTOR *v, s32 *out);
int EGSGeometry_RotationMatrixToAngleYXZ(MATRIX *m, VECTOR *angle);
int EGSGeometryINT_VectorToAngleYX(VECTOR *v, VECTOR *angle);
int EGSGeometry_AngleToVectorYX(VECTOR *angle, VECTOR *out);
int EGSGeometry_UnitVectorToRotationMatrix(VECTOR *v, s32 roll, MATRIX *m);
int EGSGeometry_VectorToRotationMatrix(VECTOR *v, s32 arg1, MATRIX *m);
int EGSGeometry_RayToMatrix(EGSSegment *ray, s32 arg1, MATRIX *m);
int EGSGeometry_ScalarInterpolate(s32 from, s32 to, s32 step, u8 mode, s32 *out, s32 *remain);
int EGSGeometry_VectorInterpolate(VECTOR *from, VECTOR *to, VECTOR *step, u8 mode, VECTOR *out, VECTOR *remain);
int EGSGeometry_AngleInterpolate(s32 from, s32 to, s32 step, u8 mode, s32 *out, s32 *remain);
int EGSGeometry_PointProjectOnPlane(VECTOR *p, EGSPlane *plane, VECTOR *out);
int EGSGeometry_VectorProjectOnUnitVector(VECTOR *v, VECTOR *unit, VECTOR *out);
int EGSGeometry_VectorProjectOnPlane(VECTOR *v, VECTOR *normal, VECTOR *out);
int EGSGeometryFIX_VectorProjectOnPlaneAlongY(VECTOR *v, VECTOR *normal, VECTOR *out);
int EGSGeometry_VectorAlignAlongPlane(VECTOR *v, VECTOR *normal, VECTOR *out);
int EGSGeometryFIX_PlaneGetUnitUphillGradient(VECTOR *normal, VECTOR *out);
int EGSGeometryINT_PlaneGetY(VECTOR *origin, VECTOR *e0, VECTOR *e1, VECTOR *p, s32 *y);
int EGSGeometry_FaceGetUnitNormal(EGSFace *face);
int EGSGeometry_FaceGetNonUnitNormal(EGSFace *face);
int EGSGeometryINT_PointProjectOnFacePlaneAlongY(VECTOR *p, EGSFace *face, u8 *ok, s32 *y);
int EGSGeometryINT_PointProjectOnPlaneAlongY(VECTOR *p, EGSPlane *plane, u8 *ok, s32 *y);
int EGSGeometry_TransformPoint(VECTOR *in, MATRIX *m, VECTOR *out);
int EGSGeometry_ReverseTransformPoint(VECTOR *in, MATRIX *m, VECTOR *out);
int EGSGeometry_TransformVector(VECTOR *in, MATRIX *m, VECTOR *out);
int EGSGeometry_ReverseTransformVector(VECTOR *in, MATRIX *m, VECTOR *out);
int EGSGeometry_TransformSegment(EGSSegment *in, MATRIX *m, EGSSegment *out);
int EGSGeometry_ReverseTransformSegment(EGSSegment *in, MATRIX *m, EGSSegment *out);
int EGSGeometry_TransformLine(EGSSegment *in, MATRIX *m, EGSSegment *out);
int EGSGeometry_ReverseTransformLine(EGSSegment *in, MATRIX *m, EGSSegment *out);
int EGSGeometry_TransformRay(EGSSegment *in, MATRIX *m, EGSSegment *out);
int EGSGeometry_ReverseTransformRay(EGSSegment *in, MATRIX *m, EGSSegment *out);
int EGSGeometry_IsIntersectUnrotBox2UnrotBox(EGSBox *a, EGSBox *b, s32 margin, u8 *hit);
int EGSGeometry_IsIntersectXZUnrotBox2UnrotBox(EGSBox *a, EGSBox *b, s32 margin, u8 *hit);
int EGSGeometry_IsIntersectPoint2UnrotBox(VECTOR *p, EGSBox *b, s32 margin, u8 *hit);
int EGSGeometry_IsIntersectXZPoint2UnrotBox(VECTOR *p, EGSBox *b, s32 margin, u8 *hit);
int EGSGeometry_GetBoundingBox(VECTOR *pts, s32 n, EGSBox *out);
int EGSGeometry_GetBoxPoints(EGSBox *box, SVECTOR *pts, MATRIX *m);
int EGSGeometry_IsIntersectBoundingBox2BoundingBox(VECTOR *pts0, s32 n0, VECTOR *pts1, s32 n1, s32 margin, u8 *hit);
int EGSGeometry_IsIntersectXZBoundingBox2BoundingBox(VECTOR *pts0, s32 n0, VECTOR *pts1, s32 n1, s32 margin, u8 *hit);
int EGSGeometry_IsIntersectPoint2BoundingBox(VECTOR *p, VECTOR *pts, s32 n, s32 margin, u8 *hit);
int EGSGeometry_IsIntersectXZPoint2BoundingBox(VECTOR *p, VECTOR *pts, s32 n, s32 margin, u8 *hit);
int EGSGeometry_GetIntersectRaySegment2UnrotBox(EGSSegment *ray, EGSBox *box, s32 margin, u8 *hit, VECTOR *point, VECTOR *normal);
int EGSGeometry_IsIntersectLineSegment2UnrotBox(EGSSegment *segment, EGSBox *box, s32 margin, u8 *hit);

#endif /* EGSGEOM_H */
