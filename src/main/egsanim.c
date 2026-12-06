#include "common.h"
#include "game.h"
#include "system.h"
#include "egsanim.h"
#include "egsdisp.h"
#include "egsdebug.h"
#include "egsmem.h"

/*
 * This TU's data is defined below in original order (docs/data_layout.md):
 * .data hmdMin, hmdMax; .sdata mMaxMasterAnims, masterAnimCount; .sbss mMasterAnimModels, mMasterAnims.
 * Keep the line count: ASSERT bakes __LINE__ into .text.
 */

/* Model header fields used for the bounding box (the GMD header, egsdisp.c's GMDHeader). */
typedef struct EGSModelHeader {
    /* 0x00 */ u32 version; /* 0x7B */
    /* 0x04 */ u16 nPrims;
    /* 0x06 */ u16 vertOffset;
    /* 0x08 */ u16 normalOffset;
    /* 0x0A */ s16 min[3];
    /* 0x10 */ s16 max[3];
} EGSModelHeader;

static s16 mMaxMasterAnims = 200; /* max number of master anims */
s16 masterAnimCount = -1;
static void **mMasterAnimModels; /* model of each master anim */
static EGSMasterAnim **mMasterAnims;
VECTOR hmdMin = { -48, -100, -32, 0 };
VECTOR hmdMax = { 48, 100, 128, 0 };

void EGSDisplayGetSectorBox(void *model, EGSMasterAnim *master);
void EGSDisplaySetupGTE(EGSFrame *frame);
s32 EGSFastCalculateZ(s32 x, s32 y, s32 z);
s32 EGSAnimInitBox(EGSMasterAnim *master, EGSModelHeader *model);

EGSMasterAnim *FindMasterAnim(void *model, EGSAnim *anim, u32 flags) {
    s32 idx;
    s32 i;
    EGSMasterAnim *master;

    idx = -1;
    if (masterAnimCount == -1) {
        InitMasters();
    }
    if ((s32)model != idx) {
        for (i = 0; i < mMaxMasterAnims; i++) {
            if (mMasterAnimModels[i] == NULL) {
                break;
            }
            if (mMasterAnimModels[i] == model) {
                idx = i;
                break;
            }
        }
    }
    if (idx == -1) {
        idx = masterAnimCount;
        master = EGSMemMalloc(sizeof(EGSMasterAnim));
        mMasterAnims[masterAnimCount] = master;
        mMasterAnimModels[masterAnimCount++] = model;
        master->flags = flags;
        master->bxv.state = -1;
        if (flags & EGS_MASTER_HMD) {
            EGSDisplayRegisterHMD(model);
        }
    }
    master = mMasterAnims[idx];
    master->model.any = NULL;
    master->detail.any = NULL;
    master->anims = NULL;
    if (anim != NULL) {
        anim->master = master;
    }
    return master;
}

s32 EGSAnimSimpleCreate(void *model, EGSFrame *frame, u32 flags, EGSAnim **out) {
    EGSMasterAnim *master;

    if (model == NULL) {
        return 1;
    }
    *out = EGSMemMalloc(0x1C); /* no light/HMD part */
    master = FindMasterAnim(model, *out, flags);
    (*out)->master = master;
    if (!(flags & EGS_MASTER_NO_BOX)) {
        EGSAnimInitBox(master, model);
    }
    master->model.any = model;
    (*out)->flags = 1;
    (*out)->lightAttr = 0x40;
    (*out)->flags2 = 0;
    (*out)->flags3 = 0;
    (*out)->frame = frame;
    (*out)->node[0] = NULL;
    (*out)->node[1] = NULL;
    (*out)->owner = 0;
    (*out)->data.any = NULL;
    return 0;
}

EGSMasterAnim *EGSAnimCreateMasterAnim(void *model, u32 flags) {
    EGSMasterAnim *master;

    if (model == NULL) {
        return NULL;
    }
    master = FindMasterAnim(model, NULL, flags);
    if (!(flags & EGS_MASTER_NO_BOX)) {
        EGSAnimInitBox(master, model);
    }
    master->model.any = model;
    return master;
}

s32 EGSAnimGetBox(EGSAnim *anim, s32 unused, EGSBox *box) {
    *box = anim->master->box;
    return 0;
}

s32 EGSAnimGetFrame(EGSAnim *anim, EGSFrame **frame) {
    if (anim == NULL) {
        return 1;
    }
    *frame = anim->frame;
    return 0;
}

s32 EGSAnimInitBox(EGSMasterAnim *master, EGSModelHeader *model) {
    if (master->flags & EGS_MASTER_MODEL_BOX) {
        master->box.min.vx = model->min[0];
        master->box.min.vy = model->min[1];
        master->box.min.vz = model->min[2];
        master->box.max.vx = model->max[0];
        master->box.max.vy = model->max[1];
        master->box.max.vz = model->max[2];
    } else if (master->flags & EGS_MASTER_NO_BOX) {
        EGSDisplayGetSectorBox(model, master);
    }
    return 0;
}

void EGSAnimShowDetailDef(EGSAnim *anim) {
    EGSMasterAnim *master;

    master = anim->master;
#line 419
    ASSERT(master->detail.any != NULL);
    anim->flags2 |= EGS_ANIM2_DETAIL;
    EGSAnimInitBox(master, master->detail.any);
}

void EGSAnimHideDetailDef(EGSAnim *anim) {
    EGSMasterAnim *master;

    master = anim->master;
    anim->flags2 &= ~EGS_ANIM2_DETAIL;
    EGSAnimInitBox(master, master->model.any);
}

s32 EGSAnimSetBox(EGSAnim *anim, s32 unused, EGSBox *box) {
    anim->master->box = *box;
    return 0;
}

void InitMasters(void) {
    s16 i;

    mMasterAnimModels = EGSMemMalloc(mMaxMasterAnims * 4);
    mMasterAnims = EGSMemMalloc(mMaxMasterAnims * 4);
    masterAnimCount = 0;
    for (i = 0; i < mMaxMasterAnims; i++) {
        mMasterAnimModels[i] = NULL;
    }
}

s32 EGSAnimGetTransformedZ(EGSAnim *anim) {
    if (anim == NULL) {
        return -1;
    }
    EGSDisplaySetupGTE(anim->frame);
    return EGSFastCalculateZ(0, 0, 0);
}

s32 EGSAnimHMDCreate(void *model, void *anims, s32 unused, u8 shaded, EGSAnim **out, s32 copies) {
    EGSAnim *anim;
    EGSAnimLight *light;
    EGSMasterAnim *master;

    anim = EGSMemMalloc(sizeof(EGSAnim));
    light = EGSMemMalloc(sizeof(EGSAnimLight));
    master = FindMasterAnim(model, anim, EGS_MASTER_HMD);
    if (!shaded) {
        master->flags |= EGS_MASTER_HMD_NOSHADE;
    }
    master->box.min = hmdMin;
    master->box.max = hmdMax;
    EGSFrameCreateWithNode(&anim->frame, NULL);
    anim->flags = 1;
    anim->lightAttr = 0x80;
    anim->side = 0x29A;
    anim->node[0] = NULL;
    anim->node[1] = NULL;
    anim->flags2 = 0;
    anim->flags3 = 0;
    anim->master = master;
    anim->owner = 0;
    anim->faceList = NULL;
    light->b = 500;
    light->g = 500;
    light->r = 500;
    light->unused0C[2] = 0;
    light->unused0C[1] = 0;
    light->unused0C[0] = 0;
    light->dla = NULL;
    anim->light = light;
    EGSAnimHMDLink(anim, model, anims, copies);
    *out = anim;
    return 0;
}

s32 EGSAnimHMDLinkModel(EGSAnim *anim, void *model) {
    s32 i;

    for (i = 0; i < mMaxMasterAnims; i++) {
        if (mMasterAnimModels[i] == NULL) {
            break;
        }
        if (mMasterAnimModels[i] == model) {
            anim->master = mMasterAnims[i];
            return 0;
        }
    }
    return 15;
}

/* gEGSMathIdentityMatrix (0x8001378C) used to be included here; it is the start
 * of egsmath.c's .rdata, assembled from a splat segment until egsmath is migrated. */
