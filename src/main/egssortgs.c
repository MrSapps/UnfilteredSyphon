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
 * and the hand-written TMD/GMD routines (egstmdgte.c). A TU of its own: its only data is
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
/* r7K first C draft, 228/863 masked diff lines (control flow follows the original). The original
 * reaches gTerrainFog/gFogFlag/gRunFlag/gFLCount/gGameTick/dTicks/gInfraredColor* with lui/lw
 * (only gOTStart, this TU's own, through $gp). Most call-crossing values live in stack slots reloaded through t1-t3 (slot order
 * 0x90.. = declaration order below). Left: anim gets s2 (orig s1, shared with sortBuffer), the
 * sortBuffer*0x14 / camera spill schedule at entry, and reload-register (t1-t3) choices that stop
 * jump2 cross-jumping the bias stores (-72/-10). A while loop whose run test does its own
 * advance (as the original layout suggests) scores worse (274).
 * r14AI (228 -> 178): anim now gets s1 (the bias magnitude uses `v`, not `d`, so d's priority drops below
 * anim's); angle is s32 (lh into fp, no sll/sra); the wide range test is an if/else into a block-local
 * `in` (bnez; slti 0x501 in the slot; slti 0x821; beqz); 600 - a is computed before the sh clamp.
 * Left: angle (fp in orig) still outranks sumG/sumB (s6/s7), frame is 8 bytes smaller (one spill slot
 * fewer: offset spill at 0x138, orig 0x140), entry schedule of the camera spill / sortBuffer*5.
 * r15 (178 -> 108): empty asm uses of sumG/sumB lift them above angle so angle gets fp; the camera
 * view copy uses its own pointer cf (f's long live range had taken t0); `ot` loaded first; b twice-set
 * keeps the (s16)b sign-extend; cap folded into a ternary. Left: orig has one more (unreferenced)
 * stack-slot pseudo before the sortBuffer*20 spill (0x138 hole), loop-head load order of e->angle
 * (orig lw wide first), the bias/far/range/att init store order, r/g/b temp copies in the 0x40 branch. */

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
    s16 g;
    s16 b;
    s32 c;
    s32 t;
    u8 fb;

    sniffer = 0;
    ot = gOtbl[sortBuffer].org;
    fogNear = gTerrainFog & 0xFFFF;
    fogFar = fogNear + ((0x1000 - fogNear) >> (gTerrainFog >> 16));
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
        att = NULL;
        attr = anim->lightAttr;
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
            angle = *(s16 *)&e->angle;
            pos.vx = anim->frame->matrix.t[0];
            pos.vy = anim->frame->matrix.t[1];
            wide = e->angle >> 31;
            pos.vy = -pos.vy;
            pos.vz = anim->frame->matrix.t[2];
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
        if (flags & 0x10) {
            b = 0;
            r = 0;
            g = 0x3FF;
        } else if (anim->lightAttr & EGS_ANIM_LIGHT_TERRAIN) {
            c = anim->data.color;
            r = c >> 16;
            if (c == 0) {
                EGSDisplayCalculateHMDTerrainLighting(gCameraArray[0].anims, anim, (SVECTOR *)&n);
                c = ((((SVECTOR *)&n)->vx >> 4) << 16) + ((((SVECTOR *)&n)->vy >> 4) << 8) +
                    (((SVECTOR *)&n)->vz >> 4);
                anim->data.color = c;
                if (c == 0) {
                    anim->data.color = 1;
                }
                r = c >> 16;
            }
            g = (c >> 8) & 0xFF;
            b = c & 0xFF;
            __asm__("" : "=r"(b) : "0"(b)); /* b twice-set: keeps the (s16)b sign extension */
            if (sum != 0) {
                r = r + sum < 0x100 ? r + sum : 0xFF;
                g = g + sumG < 0x100 ? g + sumG : 0xFF;
                b = b + sumB < 0x100 ? b + sumB : 0xFF;
            }
            r <<= 4;
            g <<= 4;
            b <<= 4;
        } else {
            b = r;
            if (sum >= 31 && sumB < sum) {
                t = r >> 6;
                r = (t < (sum < 0x100 ? sum : 0xFF) ? (sum < 0x100 ? sum : 0xFF) : t) << 4;
                b = 0;
                g = 0;
            } else {
                g = b;
            }
        }
        if (fogOn && fogNear < z) {
            t = far - z;
            r = (s16)r * t / range;
            g = g * t / range;
            gte_SetBackColor(r, g, b * t / range);
        } else {
            gte_SetBackColor(r, g, b);
        }
        anim->flags2 &= 0x7F;
        if (att != NULL) {
            light = att->light;
            if (!run || att->node[0] == NULL) {
                goto next;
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
            fb = att->flags3;
            if (fb & 0x10) {
                bias = -72;
            } else if (fb & 0x20) {
                bias = -24;
            } else {
                v = 24;
                if (att == gabe) {
                    v = 12;
                }
                if (att->side == 1) {
                    bias = v;
                } else if (att->side == -1) {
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
