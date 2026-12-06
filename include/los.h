#ifndef LOS_H
#define LOS_H

#include "common.h"
#include "gobj.h"
#include "cobj.h"

/* Line of sight request (_LOSPoint2Point and friends; 0x34 bytes). The outputs are optional. */
typedef struct LOSRequest {
    /* 0x00 */ VECTOR *from;
    /* 0x04 */ VECTOR *to;
    /* 0x08 */ Gobj *fromObj; /* never hit; _LOSGobj*: the line starts at its head */
    /* 0x0C */ Gobj *toObj;   /* the line ends at it; _LOSGobj2Gobj: at its head; -1: none */
    /* 0x10 */ VECTOR *dir;   /* _LOS*AlongDirection */
    /* 0x14 */ VECTOR *angles; /* _LOS*AlongAngleDirectionYXZ */
    /* 0x18 */ s32 distance;  /* along dir / angles */
    /* 0x1C */ u8 *noHit;     /* out: nothing in the way */
    /* 0x20 */ VECTOR *hitPos;
    /* 0x24 */ VECTOR *hitNormal;
    /* 0x28 */ CobjInfo *hitInfo;
    /* 0x2C */ u8 *windowHit; /* out: a window is in the way */
    /* 0x30 */ CobjInfo *windowInfo;
} LOSRequest;

/* Defined in los.c */
void LOSGetGobjLOSTestPoint(Gobj *gobj, VECTOR *out);
u8 _LOSPoint2Point(LOSRequest *req);
u8 _LOSPointAlongDirection(LOSRequest *req);
u8 _LOSPointAlongAngleDirectionYXZ(LOSRequest *req);
u8 _LOSGobj2Gobj(LOSRequest *req);
u8 _LOSGobj2Point(LOSRequest *req);
u8 _LOSGobjAlongDirection(LOSRequest *req);
u8 _LOSGobjAlongAngleDirectionYXZ(LOSRequest *req);
u8 _LOSPoint2PointCollide(LOSRequest *req);

/* Defined in losgte.s */
u32 LOSCalculateZ(s32 x, s32 y, s32 z);
s32 LOSOnScreen(s32 a, s32 b);
void LOSSetupGTE(MATRIX *mtx);
void LOSSetupGTEBoth(MATRIX *m, MATRIX *rev);
void LOSVectorNormal(VECTOR *in, VECTOR *out);

/* Defined in cobj.c; declared here, as cobj.c must not see it before its definition (common order). */
extern LOSHit *losBlocker; /* what stopped the last line of sight, NULL: nothing */

#endif /* LOS_H */
