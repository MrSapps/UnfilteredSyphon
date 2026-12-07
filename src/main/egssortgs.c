#include "common.h"
#include "egsmisc.h"
#include "game.h"
#include "egsframe.h"
#include "scratch.h"
#include "egsanim.h"
#include "egsdev.h"
#include "egsdisp.h"
#include "egshmd.h"
#include "egsmath.h"
#include "egsmem.h"
#include "egsgeom.h"
#include "egsdebug.h"

/*
 * Billboard animation and the per-camera sort of the anim list (SortGs), between egsdisp.c
 * and the hand-written TMD/GMD routines (egstmdgte.s). A TU of its own: its only data is
 * gOTStart, which SortGs reaches through $gp, while egsdisp.c's small data (dTicks,
 * gGameTick, gTerrainFog, gFogFlag, ...) and the commons are reached with lui/lw.
 */

void *gOTStart = NULL; /* OT base of the camera being sorted (the GMD sort clamps to it) */

#define POLY_W(p, o) (*(s32 *)((p) + (o)))
#define POLY_SH(p, o) (*(s16 *)((p) + (o)))
void BillboardAnimate(EGSAnim *anim) {
    BillboardAnim *ba = anim->data.billboard;
    u8 *poly;
    s16 *xy;
    s32 u;
    s32 vb;
    s32 vt;

    if (ba->delay != 0 && dTicks >= ba->lastTick + ba->delay) {
        ba->lastTick = dTicks;
        poly = anim->master->model.any;
        xy = &ba->frames[(s16)ba->frame++ * 2];
        u = xy[0] * 2;
        vb = (xy[1] + 0x1F) << 8;
        vt = xy[1] << 8;
        POLY_W(poly, 0x28) = vb + u + 0x1F;
        POLY_W(poly, 0x44) = vt + u;
        POLY_W(poly, 0x20) = (POLY_SH(poly, 0x22) << 16) + vb + u;
        POLY_W(poly, 0x24) = (POLY_SH(poly, 0x26) << 16) + vt + u;
        POLY_W(poly, 0x3C) = (POLY_SH(poly, 0x3E) << 16) + vt + u + 0x1F;
        POLY_W(poly, 0x40) = (POLY_SH(poly, 0x42) << 16) + vb + u + 0x1F;
        if ((s16)ba->frame == ba->numFrames) {
            ba->frame = 0;
        }
    }
}

s32 FuzzyXZDistancePoint2Point(VECTOR *a, VECTOR *b) {
    s32 dx;
    s32 dz;
    s32 sum;
    s32 diff;
    s32 half;
    s32 quarter;

    dx = a->vx - b->vx;
    if (dx < 0) {
        dx = b->vx - a->vx;
    }
    dz = a->vz - b->vz;
    sum = dx + dz;
    if (dz < 0) {
        dz = b->vz - a->vz;
        sum = dx + dz;
    }
    diff = dx - dz;
    half = sum >> 1;
    quarter = sum >> 2;
    if (diff < 0) {
        diff = dz - dx;
    }
    if (diff < half) {
        sum -= quarter;
    } else if (half + quarter >= diff) {
        sum -= sum >> 3;
    }
    return sum;
}

#ifdef NON_MATCHING
/* Sorts a camera's models into its OT: for each shown model, the GTE back colour comes from the
 * flashlights in range (gFLArray), the terrain fog and the infrared/sniffer view, then the model is
 * animated and sorted (HMDs through DoSortHMD).
 * Not matching yet (the INCLUDE_ASM below is the build source): 0xd4c bytes against 0xd7c, about
 * 100 differing lines once the t1/t2/t3 reload-register names and frame offsets are ignored (reload
 * hands t1..t3 out in rotation, so every earlier extra or missing reload renames all later ones).
 * Matching now: the prologue (separate fogShift), the initialiser stores (attr before att), the
 * loop-head stores (pos.vz before the pos.vy negation, so a possibly aliasing load sits between
 * the two pos.vy stores), the a1 copy of att (`holder`, used only for flags3/side), the reload of
 * `anims` at the loop test (the early-out is `anims = anims->next; continue;`, so a label sits
 * before the test), the r/R copies (s32 r, s16 R: the clamp and c >> 16 go through r) and the
 * b ternary (its arm is not the compared expression, so fold makes no MIN_EXPR and the arm is
 * narrowed to 16 bits: a sign-extended compare and a second, unextended add).
 * Still different:
 * - one stack slot: the original has an unreferenced slot at 0x138 before the sortBuffer * 20
 *   spill (loop.c's pseudo), so one more pseudo was spilled and then all its references went
 *   away in reload (reload1.c: the store into the previous insn, or delete_output_reload);
 * - the 0x40 branch: g gets a copy (andi into a3, g in a0) and an unextended compare; R's compare
 *   and arm are cse'd into one add, while the original computes it twice;
 * - the else branch is MAX(MIN(sum, 0xFF), R >> 6) << 4 as an unfolded COND_EXPR in the original
 *   (the compare is distributed over it, R >> 6 sits in a SAVE_EXPR and is recomputed for the
 *   value, MIN << 4 becomes sum << 4 : 4080), but every C spelling of MIN(sum, 0xFF) tried here
 *   folds to MIN_EXPR;
 * - the base light level gets a1 in the original (v1 here), the frame load at the loop head is
 *   scheduled before the e->angle load, and srav/andi swap at the wide test (reorg then fills
 *   the delay slots differently);
 * - because of the reload rotation, cross-jumping merges the continue's anims->next with the one
 *   at `next`, which the original keeps apart.
 * The empty asm uses of sumG/sumB reproduce the original's register priorities (angle in $fp). */

/* GTE far (back) colour: RBK, GBK, BBK */
#define gte_SetBackColor(r, g, b) \
    __asm__ volatile("ctc2 %0, $13\n\tctc2 %1, $14\n\tctc2 %2, $15" : : "r"(r), "r"(g), "r"(b))

void SortGs(EGSCamera *camera, EGSListNode *anims, s32 sortBuffer) {
    VECTOR pos;
    MATRIX rot;
    MATRIX view;
    VECTOR dir;
    VECTOR side;
    VECTOR n;
    EGSMasterAnim *model;
    u32 mflags;
    u32 *ot;
    s32 index;
    s32 fogNear;
    s32 fogShift;
    s32 fogFar;
    s32 fogRange;
    s32 fogOn;
    EGSAnim *gabe;
    u8 run;
    s32 flags;
    u8 sniffer;
    u8 boost;
    s16 bias;
    s32 far;
    s32 range;
    u8 attr;
    s32 dist;
    EGSAnim *att;
    EGSAnim *anim;
    EGSFrame *f;
    EGSFrame *cf;
    FLEntry *e;
    EGSAnimLight *light;
    void *tmd;
    s32 z;
    s32 d;
    s32 a;
    s32 sh;
    s32 v;
    s32 i;
    u8 wide;
    s32 angle;
    s32 sum;
    s32 sumG;
    s32 sumB;
    s32 lev;
    s32 r;
    s16 R;
    s16 g;
    s16 b;
    s32 c;
    s32 t;
    u8 fb;

    sniffer = 0;
    ot = gOtbl[sortBuffer].org;
    fogNear = gTerrainFog & 0xFFFF;
    fogShift = gTerrainFog >> 16;
    fogFar = fogNear + ((0x1000 - fogNear) >> fogShift);
    fogRange = fogFar - fogNear;
    flags = camera->flags;
    index = camera->index;
    fogOn = gFogFlag;
    gabe = gPointSourceArray[0].anim;
    run = gRunFlag;
    if (flags & 0x10) {
        sniffer = gInfraredColor == gInfraredColorSniffer;
    }
    boost = 0;
    if (index == 0 && !(flags & 0x10)) {
        boost = gCameraArray[3].flags & 1;
    }
    if ((u32)gGameTick < 9) {
        return;
    }
    gOTStart = ot;
    if (camera->anims != NULL) {
        cf = gCameraArray[0].frame;
        view.m[0][0] = cf->matrix.m[0][0];
        view.m[0][1] = -cf->matrix.m[0][1];
        view.m[0][2] = cf->matrix.m[0][2];
        view.m[1][0] = -cf->matrix.m[1][0];
        view.m[1][1] = cf->matrix.m[1][1];
        view.m[1][2] = -cf->matrix.m[1][2];
        view.m[2][0] = cf->matrix.m[2][0];
        view.m[2][1] = -cf->matrix.m[2][1];
        view.m[2][2] = cf->matrix.m[2][2];
        view.t[0] = cf->matrix.t[0];
        view.t[1] = -cf->matrix.t[1];
        view.t[2] = cf->matrix.t[2];
        dir.vx = view.m[0][0];
        dir.vy = view.m[1][0];
        dir.vz = view.m[2][0];
        dir.vx = -dir.vx;
        dir.vy = -dir.vy;
        dir.vz = -dir.vz;
        dir.vy = 0;
        GTEMath_VectorNormal(&dir, &dir);
        side.vy = 0x1000;
        side.vx = -dir.vz;
        side.vz = dir.vx;
        GTEMath_VectorNormal(&side, &n);
        EGSGeometry_UnitVectorToRotationMatrix(&n, 0, &rot);
    }
    while (anims != NULL) {
        anim = anims->data;
        model = anim->master;
        mflags = model->flags;
        if (!(mflags & (EGS_MASTER_HMD_NOSHADE | EGS_MASTER_MODEL_BOX)) || (anim->flags & EGS_ANIM_HIDDEN)) {
            goto next;
        }
        sum = 0;
        sumG = 0;
        sumB = 0;
        bias = 0;
        far = fogFar;
        range = fogRange;
        attr = anim->lightAttr;
        att = NULL;
        if ((mflags & EGS_MASTER_HMD) && (anim->flags2 & EGS_ANIM2_NO_CULL)) {
            dist = 20000;
        } else if (mflags & EGS_MASTER_ATTACHED) {
            dist = 2000;
            att = anim->data.holder;
            if (att != NULL) {
                dist = 4500;
            } else if (model->detail.any != NULL) {
                f = anim->frame;
                if (f->node == NULL) {
                    f->matrix.m[0][0] = rot.m[0][0];
                    anim->frame->matrix.m[0][1] = -rot.m[0][1];
                    anim->frame->matrix.m[0][2] = rot.m[0][2];
                    anim->frame->matrix.m[1][0] = -rot.m[1][0];
                    anim->frame->matrix.m[1][1] = rot.m[1][1];
                    anim->frame->matrix.m[1][2] = -rot.m[1][2];
                    anim->frame->matrix.m[2][0] = rot.m[2][0];
                    anim->frame->matrix.m[2][1] = -rot.m[2][1];
                    anim->frame->matrix.m[2][2] = rot.m[2][2];
                } else {
                    EGSFrameSetRotationMatrix(f, NULL, &rot);
                }
            }
        } else {
            dist = 4500;
        }
        for (i = 0; i < gFLCount; i++) {
            s32 in;

            e = &gFLArray[i];
            wide = e->angle >> 31;
            angle = *(s16 *)&e->angle;
            pos.vx = anim->frame->matrix.t[0];
            pos.vy = anim->frame->matrix.t[1];
            pos.vz = anim->frame->matrix.t[2];
            pos.vy = -pos.vy;
            d = FuzzyXZDistancePoint2Point(&pos, (VECTOR *)e);
            if (wide) {
                in = d < 0x501;
            } else {
                in = d < 0x821;
            }
            if (in) {
                pos.vx -= e->x;
                pos.vy -= e->y;
                pos.vz -= e->z;
                a = ratan2(pos.vz, pos.vx) - angle;
                if (a < 0) {
                    a += 0x1000;
                }
                if (a > 0x800) {
                    a = 0x1000 - a;
                }
                if (a < 600) {
                    sh = d >> 9;
                    v = 600 - a;
                    if (sh < 2) {
                        sh = 2;
                    }
                    v >>= sh;
                    if (!wide) {
                        sum += v;
                        sumG += v;
                        sumB += v;
                    } else {
                        sum = v >> 2;
                        sumG += v >> 4;
                        sumB += v >> 4;
                    }
                }
            }
        }
        __asm__("" : : "r"(sumG), "r"(sumB)); /* raise sumG/sumB alloc priority above angle (fp) */
        if (anim->lightAttr & EGS_ANIM_LIGHT_FAR_FOG) {
            far += far >> 1;
            range = far - fogNear;
        }
        EGSDisplayTMDSetupGTE(anim->frame);
        if (anim->flags2 & EGS_ANIM2_FAR_VISIBLE) {
            z = EGSDisplayTMDOnScreen(dist, 0x400);
        } else {
            z = EGSDisplayTMDOnScreen(dist, index ? 0x8C : 0x190);
        }
        if (!(anim->flags2 & EGS_ANIM2_NO_CULL)) {
            if (z == 0 || (fogOn && far < z)) {
                goto next;
            }
        }
        if (anim->lightAttr & EGS_ANIM_LIGHT_FIXED) {
            lev = (anim->lightAttr & EGS_ANIM_LIGHT_LEVEL) << 8;
        } else {
            lev = 0xC00;
        }
        lev += sum * 16;
        r = 0xFFF;
        if (lev < 0x1000) {
            r = lev;
        }
        R = r;
        if (flags & 0x10) {
            b = 0;
            R = 0;
            g = 0x3FF;
        } else if (anim->lightAttr & EGS_ANIM_LIGHT_TERRAIN) {
            c = anim->data.color;
            if (c == 0) {
                EGSDisplayCalculateHMDTerrainLighting(gCameraArray[0].anims, anim, (SVECTOR *)&n);
                c = ((((SVECTOR *)&n)->vx >> 4) << 16) + ((((SVECTOR *)&n)->vy >> 4) << 8) +
                    (((SVECTOR *)&n)->vz >> 4);
                anim->data.color = c;
                if (c == 0) {
                    anim->data.color = 1;
                }
            }
            r = c >> 16;
            R = r;
            g = (c >> 8) & 0xFF;
            b = c & 0xFF;
            if (sum != 0) {
                R = r + sum < 0x100 ? sum + r : 0xFF;
                g = g + sumG < 0x100 ? sumG + g : 0xFF;
                b = b + sumB < 0x100 ? sumB + b : 0xFF;
            }
            R <<= 4;
            g <<= 4;
            b <<= 4;
        } else {
            b = R;
            if (sum >= 31 && sumB < sum) {
                t = R >> 6;
                R = (t < (sum < 0x100 ? sum : 0xFF) ? (sum < 0x100 ? sum : 0xFF) : t) << 4;
                b = 0;
                g = 0;
            } else {
                g = b;
            }
        }
        if (fogOn && fogNear < z) {
            t = far - z;
            R = R * t / range;
            g = g * t / range;
            gte_SetBackColor(R, g, b * t / range);
        } else {
            gte_SetBackColor(R, g, b);
        }
        anim->flags2 &= 0x7F;
        if (att != NULL) {
            EGSAnim *holder = att;

            light = att->light;
            if (!run || att->node[0] == NULL) {
                anims = anims->next;
                continue;
            }
            if (((flags & 0x10) || (gCameraArray[3].flags & 1)) && att == gabe) {
                goto next;
            }
            anim->flags2 = (anim->flags2 & 0xF) | (att->flags2 & 0xF0) | 0x80;
            if (att->lightAttr & EGS_ANIM_LIGHT_TRANSLUCENT) {
                attr |= 0x20;
            }
            if (!(flags & 0x10)) {
                gte_SetBackColor(light->r, light->g, light->b);
            }
            fb = holder->flags3;
            if (fb & 0x10) {
                bias = -72;
            } else if (fb & 0x20) {
                bias = -24;
            } else {
                v = 24;
                if (att == gabe) {
                    v = 12;
                }
                if (holder->side == 1) {
                    bias = v;
                } else if (holder->side == -1) {
                    bias = -v;
                }
                if (z < 60 && bias < 0) {
                    bias = 0;
                }
            }
        } else if (anim->side == 1) {
            bias = gabe->side * 12;
        } else {
            bias = -10;
        }
        gOtbl[sortBuffer].org = ot + bias;
        if (mflags & EGS_MASTER_BILLBOARD) {
            BillboardAnimate(anim);
        } else if (!(mflags & EGS_MASTER_ATTACHED)) {
            anim->side = 0;
        } else if (anim->flags & EGS_ANIM_UPDATE_FRAMES) {
            EGSFrameUpdateHierarchy(anim->frame);
        }
        if (mflags & EGS_MASTER_HMD) {
            EGSDisplayAnimateHMD(anim);
            DoSortHMD(model->model.hmd, camera->flags << 16, gOtbl[sortBuffer].org, anim);
        } else {
            if (anim->flags2 & 4) {
                tmd = model->detail.any;
            } else {
                tmd = model->model.any;
            }
            if ((mflags & EGS_MASTER_ATTACHED) && att == NULL && model->detail.any != NULL) {
                t = dTicks & 0xF;
                if (t >= 8) {
                    c = 0xFFF - (15 - t) * 250;
                } else {
                    c = 0xFFF - t * 250;
                }
                if (!(flags & 0x10)) {
                    gte_SetBackColor(c, c, c);
                }
                tmd = model->detail.any;
            }
            if (boost) {
                gte_SetBackColor(300, 300, 300);
            }
            if (sniffer) {
                attr |= 0x20;
            }
            EGSDisplaySortGMD(tmd, anim->flags2, gOtbl[sortBuffer].org, attr);
        }
        if (bias != 0) {
            gOtbl[sortBuffer].org = ot;
        }
    next:
        anims = anims->next;
    }
}
#else
INCLUDE_ASM("asm/main/nonmatchings/egssortgs", SortGs);
#endif
