#include "common.h"
#include "egsmisc.h"
#include "game.h"
#include "egsframe.h"
#include "egsanim.h"
#include "egsdisp.h"
#include "egshmd.h"

/*
 * Hand-written GTE routines for TMD/GMD models, between SortGs (egssortgs.c) and egshmd.c.
 * They reach gOTStart/gPacketAreaEnd/gPacketAreaFull with lui/lw, so they were not
 * assembled with egssortgs.c (where gOTStart is $gp data).
 */


/*
 * EGSDisplayTMDSetupGTE / TMDOnScreen / SortGMD are hand-written GTE asm, so no C compiles to them;
 * the C below (NON_MATCHING) says what they do and the INCLUDE_ASM stays the real source.
 * Their asm is unlike cc1 output: trapping add/sub/addi, $t8/$t9 as plain temps, SetupGTE saves
 * s0-s7/fp at 0($sp) (no outgoing arg area) and, being a leaf, no $ra; OnScreen uses no stack;
 * SortGMD saves $ra although it calls nothing, keeps `ot` at 0x60($sp), returns 0 in $v0
 * (declared void here) and fetches the next primitive's vertices while rtpt runs.
 * Arguments come in $a0-$a3 as usual.
 */
#ifdef NON_MATCHING
/* GTE register access in the style of libgte's inline_c.h (cop2 commands as .word, two nops first) */
#define GTE_MTC2(reg, v) __asm__ volatile("mtc2 %0, $" #reg : : "r"(v))
#define GTE_MFC2(reg) ({ s32 _v; __asm__ volatile("mfc2 %0, $" #reg "\n\tnop" : "=r"(_v)); _v; })
#define GTE_CFC2(reg) ({ s32 _v; __asm__ volatile("cfc2 %0, $" #reg "\n\tnop" : "=r"(_v)); _v; })
#define GTE_LWC2(reg, p) __asm__ volatile("lwc2 $" #reg ", 0(%0)" : : "r"(p))
#define GTE_SWC2(reg, p) __asm__ volatile("swc2 $" #reg ", 0(%0)" : : "r"(p) : "memory")
#define GTE_CMD(op) __asm__ volatile("nop\n\tnop\n\t.word " #op)
#define gte_rtps() GTE_CMD(0x4A180001)  /* perspective transform of V0 */
#define gte_rtpt() GTE_CMD(0x4A280030)  /* perspective transform of V0-V2 */
#define gte_nclip() GTE_CMD(0x4B400006) /* MAC0 = winding of SXY0-2 (>= 0: front facing) */
#define gte_ncdt() GTE_CMD(0x4AF80416)  /* light normals V0-V2 with RGBC (depth cue by IR0) */


/* Loads the GTE for drawing a model placed by `frame`: light matrix GsLIGHTWSMATRIX * frame,
 * rotation GsWSMATRIX * frame, translation GsWSMATRIX * frame.t + GsWSMATRIX.t. */
void EGSDisplayTMDSetupGTE(EGSFrame *frame) {
    MATRIX m;
    SVECTOR pos;

    MulMatrix0(&GsLIGHTWSMATRIX, &frame->matrix, &m);
    SetLightMatrix(&m);
    MulMatrix0(&GsWSMATRIX, &frame->matrix, &m);
    /* frame.t goes through the GTE IR registers (lwc2), which keep only its low 16 bits */
    pos.vx = frame->matrix.t[0];
    pos.vy = frame->matrix.t[1];
    pos.vz = frame->matrix.t[2];
    m.t[0] = GsWSMATRIX.t[0] +
             ((GsWSMATRIX.m[0][0] * pos.vx + GsWSMATRIX.m[0][1] * pos.vy + GsWSMATRIX.m[0][2] * pos.vz) >> 12);
    m.t[1] = GsWSMATRIX.t[1] +
             ((GsWSMATRIX.m[1][0] * pos.vx + GsWSMATRIX.m[1][1] * pos.vy + GsWSMATRIX.m[1][2] * pos.vz) >> 12);
    m.t[2] = GsWSMATRIX.t[2] +
             ((GsWSMATRIX.m[2][0] * pos.vx + GsWSMATRIX.m[2][1] * pos.vy + GsWSMATRIX.m[2][2] * pos.vz) >> 12);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* Visibility test of the model origin with the matrices EGSDisplayTMDSetupGTE loaded: 0 if it is
 * behind the camera, deeper than maxDepth or at least halfWidth off the screen centre in x;
 * otherwise its depth * 3 / 4 (> 0). */
s32 EGSDisplayTMDOnScreen(s32 maxDepth, s32 halfWidth) {
    s32 z;
    s32 sx;

    GTE_MTC2(0, 0); /* V0 = (0, 0, 0) */
    GTE_MTC2(1, 0);
    gte_rtps();
    z = GTE_MFC2(19); /* SZ3 */
    if (z <= 0 || z - maxDepth > 0) {
        return 0;
    }
    sx = (s16)GTE_MFC2(14); /* SXY2 */
    if (sx < 0) {
        sx = -sx;
    }
    if (sx - halfWidth >= 0) {
        return 0;
    }
    return (u32)(z + z + z) >> 2;
}
#else
INCLUDE_ASM("asm/main/nonmatchings/egstmdgte", EGSDisplayTMDSetupGTE);

INCLUDE_ASM("asm/main/nonmatchings/egstmdgte", EGSDisplayTMDOnScreen);
#endif

#ifdef NON_MATCHING
/* One triangle of a GMD model (see EGSDisplaySortGMD). */
typedef struct GMDPrim {
    /* 0x00 */ u32 tex0; /* uv0 (bits 0-15), tpage (16-23), CLUT row - 480 (24-30), 31: semi-transparent */
    /* 0x04 */ u32 tex1; /* uv1 (0-15), uv2 (16-31) */
    /* 0x08 */ u32 verts; /* vertex indices (0-7, 8-15, 16-23), lighting type (24-30); bit 31 of
                           * the first primitive: the model has packed vertices */
    /* 0x0C */ u32 normals; /* normal indices (0-7, 8-15, 16-23) */
} GMDPrim;

/* GMD model header, the fields EGSDisplaySortGMD reads. */
typedef struct GMDHeader {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ u16 nPrims;
    /* 0x06 */ u16 vertOffset; /* vertex table, from the header */
    /* 0x08 */ u16 normalOffset; /* normal table, from the header */
    /* 0x0A */ u8 unk0A[0xE];
    /* 0x18 */ GMDPrim prims[1];
} GMDHeader;

/* The packet it builds: a libgpu POLY_GT3. */
typedef struct GMDPoly {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 rgb0; /* code 0x34 (0x36 semi-transparent) in the top byte */
    /* 0x08 */ u32 xy0;
    /* 0x0C */ u32 uv0Clut;
    /* 0x10 */ u32 rgb1;
    /* 0x14 */ u32 xy1;
    /* 0x18 */ u32 uv1Tpage;
    /* 0x1C */ u32 rgb2;
    /* 0x20 */ u32 xy2;
    /* 0x24 */ u32 uv2;
} GMDPoly; /* size 0x28 */

/* Scratchpad words the original keeps its loop limits in. */
#define GMD_PACKET_LIMIT (*(u8 **)0x1F800010)
#define GMD_OT_START (*(u32 **)0x1F800014)

#define GMD_INDEX(w, n) (((w) >> ((n) * 8)) & 0xFF)

/* Packed vertex word: x bits 0-9, y 10-19, z 20-31 (all signed) -> GTE VXY / VZ registers rxy, rz. */
#define GMD_LOAD_PACKED_VERTEX(rxy, rz, w)                                                           \
    do {                                                                                         \
        GTE_MTC2(rxy, (((s32)((w) << 22) >> 22) & 0xFFFF) | (((s32)((w) << 12) >> 22) << 16)); \
        GTE_MTC2(rz, (s32)(w) >> 20);                                                     \
    } while (0)

/* Normal word: x = (s8)bits 0-7 << 6, y = (s8)bits 8-15 << 6, z = bits 10-23 as a signed value
 * (so its low six bits are y's top six, as the original decodes it) -> GTE VXY / VZ registers rxy, rz. */
#define GMD_LOAD_NORMAL(rxy, rz, w)                                                    \
    do {                                                                           \
        GTE_MTC2(rxy, ((((s8)(w)) << 6) & 0xFFFF) | (((s8)((w) >> 8)) << 22));   \
        GTE_MTC2(rz, (s32)((w) << 8) >> 18);                                \
    } while (0)

/*
 * Sorts a GMD model (a compact TMD-like list of textured triangles) into `ot` as gouraud textured
 * POLY_GT3s, with the GTE matrices of EGSDisplayTMDSetupGTE. The lighting type of a triangle
 * (verts bits 24-30) decides: 0 = unlit (dropped unless flags & 0x10), 1 = lit but dropped when
 * flags & 0x80, others lit. attr < 0 draws every triangle unlit, attr & 0x20 makes them all
 * semi-transparent. Lit triangles go through ncdt from their vertex normals, the GTE back colour
 * (set by the caller with gte_SetBackColor) acting as ambient; the base colour is white, or green
 * when the back colour's red is 0. Unlit triangles get the base colour itself. The CLUT is at
 * (768, 480 + row); texture pages left of x page 6 are moved 6 pages right. Back faces are culled;
 * the OT entry is the average depth / 4, clamped to gOTStart. Stops with gPacketAreaFull = 1 when
 * the packet area runs out.
 */
void EGSDisplaySortGMD(void *tmd, u8 flags, u32 *ot, s8 attr) {
    GMDHeader *gmd = tmd;
    GMDPrim *prim = gmd->prims;
    u8 *verts = (u8 *)gmd + gmd->vertOffset;
    u8 *normals = (u8 *)gmd + gmd->normalOffset;
    GMDPoly *pkt = (GMDPoly *)GsOUT_PACKET_P;
    s32 count = gmd->nPrims;
    s32 shift; /* log2 of the vertex/normal stride: 3 = SVECTOR, 2 = packed word */
    s32 type;
    s32 unlit;
    u32 color;
    u32 z;
    u32 w;
    u32 tpage;
    u32 *slot;

    GMD_PACKET_LIMIT = gPacketAreaEnd - 0x1E;
    GMD_OT_START = gOTStart;
    shift = ((s32)prim->verts < 0) ? 2 : 3;
    do {
        if (shift == 3) {
            GTE_LWC2(0, verts + (GMD_INDEX(prim->verts, 0) << 3));
            GTE_LWC2(1, verts + (GMD_INDEX(prim->verts, 0) << 3) + 4);
            GTE_LWC2(2, verts + (GMD_INDEX(prim->verts, 1) << 3));
            GTE_LWC2(3, verts + (GMD_INDEX(prim->verts, 1) << 3) + 4);
            GTE_LWC2(4, verts + (GMD_INDEX(prim->verts, 2) << 3));
            GTE_LWC2(5, verts + (GMD_INDEX(prim->verts, 2) << 3) + 4);
        } else {
            w = *(u32 *)(verts + (GMD_INDEX(prim->verts, 0) << 2));
            GMD_LOAD_PACKED_VERTEX(0, 1, w);
            w = *(u32 *)(verts + (GMD_INDEX(prim->verts, 1) << 2));
            GMD_LOAD_PACKED_VERTEX(2, 3, w);
            w = *(u32 *)(verts + (GMD_INDEX(prim->verts, 2) << 2));
            GMD_LOAD_PACKED_VERTEX(4, 5, w);
        }
        gte_rtpt();
        unlit = attr < 0;
        color = (GTE_CFC2(13) != 0) ? 0x34FFFFFF : 0x3400FF00; /* RBK */
        z = (GTE_MFC2(16) + GTE_MFC2(17) + GTE_MFC2(18)) >> 2; /* SZ1 + SZ2 + SZ3 */
        gte_nclip();
        type = (prim->verts >> 24) & 0x7F;
        if (type == 1 && (flags & 0x80)) {
            goto next;
        }
        if (type == 0) {
            if (!(flags & 0x10)) {
                goto next;
            }
            unlit = 1;
        }
        if (GTE_MFC2(24) < 0) { /* MAC0: back facing */
            goto next;
        }
        GTE_SWC2(13, &pkt->xy1);
        GTE_SWC2(14, &pkt->xy2);
        GTE_SWC2(12, &pkt->xy0);
        if ((attr & 0x20) || (s32)prim->tex0 < 0) {
            color |= 0x02000000;
        }
        if (unlit) {
            GTE_MTC2(20, color); /* RGB0-2 */
            GTE_MTC2(21, color);
            GTE_MTC2(22, color);
        } else {
            w = *(u32 *)(normals + (GMD_INDEX(prim->normals, 0) << shift));
            GMD_LOAD_NORMAL(0, 1, w);
            w = *(u32 *)(normals + (GMD_INDEX(prim->normals, 1) << shift));
            GMD_LOAD_NORMAL(2, 3, w);
            w = *(u32 *)(normals + (GMD_INDEX(prim->normals, 2) << shift));
            GMD_LOAD_NORMAL(4, 5, w);
            GTE_MTC2(6, color); /* RGBC */
            GTE_MTC2(8, 0);     /* IR0: no depth cueing */
            gte_ncdt();
        }
        pkt->uv0Clut = (prim->tex0 & 0xFFFF) | ((((prim->tex0 >> 24) & 0x7F) + 480) << 22) | (0x30 << 16);
        tpage = (prim->tex1 & 0xFFFF) | (prim->tex0 & 0xFF0000);
        if ((s32)((tpage >> 16) & 0xF) - 6 < 0) {
            tpage += 6 << 16;
        }
        pkt->uv1Tpage = tpage;
        pkt->uv2 = prim->tex1 >> 16;
        slot = (u32 *)((u8 *)ot + (z & 0xFFFC));
        if (slot < GMD_OT_START) {
            slot = GMD_OT_START;
        }
        pkt->tag = *slot;
        ((u8 *)&pkt->tag)[3] = 9; /* length in words */
        *slot = (u32)pkt;
        ((u8 *)slot)[3] = 0;
        GTE_SWC2(20, &pkt->rgb0);
        GTE_SWC2(21, &pkt->rgb1);
        GTE_SWC2(22, &pkt->rgb2);
        pkt++;
        if (GMD_PACKET_LIMIT < (u8 *)pkt) {
            gPacketAreaFull = 1;
            break;
        }
    next:
        prim++;
    } while (--count > 0);
    GsOUT_PACKET_P = (u8 *)pkt;
}
#else
INCLUDE_ASM("asm/main/nonmatchings/egstmdgte", EGSDisplaySortGMD);
#endif
