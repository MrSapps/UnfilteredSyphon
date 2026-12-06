#ifndef PSYQ_H
#define PSYQ_H

/*
 * The Psy-Q library types the game uses (libgte.h, libgpu.h, libgs.h, libcd.h layouts
 * and names). The SDK headers themselves are not included: their prototypes would
 * change argument promotion at call sites. Included from common.h.
 */

/* libgte */
typedef struct {
    s16 m[3][3];
    s32 t[3];
} MATRIX; /* size 0x20 */

typedef struct {
    s32 vx, vy, vz, pad;
} VECTOR;

typedef struct {
    s16 vx, vy, vz, pad;
} SVECTOR;

typedef struct {
    u8 r, g, b, cd;
} CVECTOR;

/* libgpu */
typedef struct {
    s16 x, y, w, h;
} RECT;

/* Head of a GPU primitive */
typedef struct {
    u32 addr : 24;
    u32 len : 8;
    u8 r0, g0, b0, code;
} P_TAG;

/* Drawing environment primitives */
typedef struct {
    u32 tag;
    u32 code[2];
} DR_MODE;

typedef struct {
    u32 tag;
    u32 code[2];
} DR_AREA;

typedef struct {
    u32 tag;
    u32 code[1];
} DR_TPAGE;

/* libgs */
typedef struct _GsCOORDINATE2 {
    /* 0x00 */ u32 flg;
    /* 0x04 */ MATRIX coord;
    /* 0x24 */ MATRIX workm;
    /* 0x44 */ void *param; /* GsCOORD2PARAM */
    /* 0x48 */ struct _GsCOORDINATE2 *super;
    /* 0x4C */ struct _GsCOORDINATE2 *sub;
} GsCOORDINATE2; /* size 0x50 */

typedef struct {
    u32 length;
    void *org; /* GsOT_TAG */
    u32 offset;
    u32 point;
    void *tag;
} GsOT; /* size 0x14 */

typedef struct {
    /* 0x00 */ u32 pmode;
    /* 0x04 */ s16 px, py;
    /* 0x08 */ u16 pw, ph;
    /* 0x0C */ u32 *pixel;
    /* 0x10 */ s16 cx, cy;
    /* 0x14 */ u16 cw, ch;
    /* 0x18 */ u32 *clut;
} GsIMAGE; /* size 0x1C */

/* Filled rectangle (GsSortBoxFill) */
typedef struct {
    /* 0x00 */ u32 attribute;
    /* 0x04 */ s16 x, y;
    /* 0x08 */ u16 w, h;
    /* 0x0C */ u8 r, g, b;
} GsBOXF;

/* libgs: the libgs drawing offset (GsSetOffset), the screen centre */
typedef struct {
    s16 offx, offy;
} _GsPOSITION;
extern _GsPOSITION POSITION;

/* libcd */
typedef struct {
    u8 minute; /* BCD */
    u8 second;
    u8 sector;
    u8 track;
} CdlLOC;

typedef struct {
    /* 0x00 */ CdlLOC pos;
    /* 0x04 */ u32 size;
    /* 0x08 */ char name[16];
} CdlFILE; /* size 0x18 */

#endif /* PSYQ_H */
