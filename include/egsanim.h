#ifndef EGSANIM_H
#define EGSANIM_H

#include "common.h"
#include "egsframe.h"
#include "egsmisc.h"

/*
 * EGS anims: a model instance placed in the world (GameObjectRuntime.anim, terrain
 * sectors, the camera, ...). Every anim of the same model shares one master anim
 * (bounding box, model data, flags).
 */

/* Per-anim lighting of an HMD (EGSAnim.light, 0x14 bytes, EGSAnimHMDCreate). */
typedef struct EGSAnimLight {
    /* 0x00 */ void *dla; /* directional light set (gDLA_*), NULL for none */
    /* 0x04 */ s16 r, g, b; /* ambient (GTE back colour) at the object, 0..0xFFF */
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ s16 unk0C[3]; /* zeroed on create, otherwise unused */
    /* 0x12 */ s16 fog; /* percent fogged out at the last sort (100: not drawn) */
} EGSAnimLight; /* size 0x14 */

/* Model data of a master anim; the format follows EGSMasterAnim.flags. */
typedef union EGSModelPtr {
    void *any;
    struct EGSHMDModel *hmd; /* EGS_MASTER_HMD */
    struct EGSSectorModel *sector; /* terrain sector part (EGS_MASTER_NO_BOX) */
    s32 addr; /* terrain sectors: bit 31 cleared while the sector is not displayed */
} EGSModelPtr;

/* Shared part of all anims of one model (EGSAnimCreateMasterAnim, 0x78 bytes). */
typedef struct EGSMasterAnim {
    /* 0x00 */ EGSBox box; /* model space; box.max.pad: light colour of a flashing model */
    /* 0x20 */ EGSModelPtr model;
    /* 0x24 */ EGSModelPtr detail; /* alternate model: detail (EGSAnimShowDetailDef), low detail HMD
                              * for distant objects, x-ray model, blinking pickup */
    /* 0x28 */ u32 flags; /* EGS_MASTER_* */
    /* 0x2C */ void *anims; /* HMD animation data (EGSAnimHMDLink) */
    /* collision box (gtegeo.c's LOSBox), set up by InitBxv */
    /* 0x30 */ s32 bxvId; /* 0 for see-through-proof objects, -1 otherwise */
    /* 0x34 */ u8 unk34[6];
    /* 0x3A */ s16 radius; /* collision test range */
    /* 0x3C */ u8 unk3C[0x38];
    /* 0x74 */ s32 bxvState; /* -1 until InitBxv ran */
} EGSMasterAnim; /* size 0x78 */

/* EGSMasterAnim.flags */
#define EGS_MASTER_ATTACHED 0x10000  /* weapon models: drawn with the anim they are attached to */
#define EGS_MASTER_SECTOR_O 0x20000  /* terrain sectors (SetupTerrain, from the file name): name starts with O */
#define EGS_MASTER_SECTOR_8 0x100000 /* ... with 8 */
#define EGS_MASTER_SECTOR_9 0x200000 /* ... with 9 */
#define EGS_MASTER_HMD 0x400000      /* model is an HMD; registered with the display */
#define EGS_MASTER_NO_BOX 0x1000000  /* no box from the model (terrain sectors: EGSDisplayGetSectorBox) */
#define EGS_MASTER_HMD_NOSHADE 0x2000000 /* HMD: only drawn in the sniffer view; else: drawn by SortGs */
#define EGS_MASTER_MODEL_BOX 0x4000000   /* box comes from the model header */
#define EGS_MASTER_BILLBOARD 0x10000000  /* texture animated billboard (EGSDisplayInitBillboardAnimation) */

/* EGSAnim.data, by model kind */
typedef union EGSAnimData {
    void *any;
    EGSFrame **frames; /* HMDs: one frame per bone */
    struct BillboardAnim *billboard; /* EGS_MASTER_BILLBOARD */
    struct EGSAnim *holder; /* EGS_MASTER_ATTACHED: the anim it is attached to */
    s32 color; /* EGS_ANIM_LIGHT_TERRAIN: cached terrain light 0x00RRGGBB, 0: recompute */
} EGSAnimData;

/* An anim (0x2C bytes; 0x1C for EGSAnimSimpleCreate's). */
typedef struct EGSAnim {
    /* 0x00 */ EGSListNode *node[2]; /* in the anims list of the camera with that id (only 0 is
                                      * used), NULL while not displayed */
    /* 0x08 */ u8 flags; /* EGS_ANIM_* */
    /* 0x09 */ u8 lightAttr; /* EGS_ANIM_LIGHT_* */
    /* 0x0A */ u8 flags2; /* EGS_ANIM2_* */
    /* 0x0B */ u8 flags3; /* EGS_ANIM3_* */
    /* 0x0C */ EGSFrame *frame;
    /* 0x10 */ EGSMasterAnim *master;
    /* 0x14 */ s16 owner; /* EGS_ANIM_OWNER_GOBJ | gameObjectsInfo index */
    /* 0x16 */ s16 side; /* 1/-1: in front of/behind the player, sorted with an OT bias */
    /* 0x18 */ EGSAnimData data;
    /* 0x1C */ EGSAnimLight *light; /* HMDs */
    /* 0x20 */ EGSListNode *haList; /* running hierarchical animations (HAnimation) */
    /* 0x24 */ SVECTOR *rot; /* per-bone rotations */
    /* 0x28 */ struct EGSFaceNode *faceList; /* collision faces gathered this frame */
} EGSAnim; /* size 0x2C */

/* EGSAnim.flags */
#define EGS_ANIM_SKIP_FRAME 0x04 /* not drawn this frame (first frame of a new pose) */
#define EGS_ANIM_HIDDEN 0x08
#define EGS_ANIM_UNPOSED 0x10 /* HMD without a running animation yet: not drawn */
#define EGS_ANIM_UPDATE_FRAMES 0x20 /* frame hierarchy needs updating before the sort */
#define EGS_ANIM_DRAWN 0x40 /* sorted this frame */
#define EGS_ANIM_FORCE_UPDATE 0x80 /* EGSDisplayForceUpdate: update the hierarchy at the next sort */

/* EGSAnim.lightAttr */
#define EGS_ANIM_LIGHT_LEVEL 0x0F /* EGS_ANIM_LIGHT_FIXED brightness, in 0x100 steps */
#define EGS_ANIM_LIGHT_FIXED 0x10
#define EGS_ANIM_LIGHT_TRANSLUCENT 0x20 /* drawn semi-transparent this frame (sniffer view, the
                                        * player right in front of the camera) */
#define EGS_ANIM_LIGHT_TERRAIN 0x40 /* lit by the terrain under it (data: cached colour) */
#define EGS_ANIM_LIGHT_FAR_FOG 0x80 /* fogged out 1.5 times further away */

/* EGSAnim.flags2 */
#define EGS_ANIM2_DETAIL 0x04 /* drawing master->detail (EGSAnimShowDetailDef) */
#define EGS_ANIM2_GUN_FLASH 0x10 /* EGSAnimGunFlash: lit by the flash, a point source */
#define EGS_ANIM2_FAR_VISIBLE 0x20 /* bigger on-screen test range */
#define EGS_ANIM2_NO_CULL 0x40 /* drawn however far away */
#define EGS_ANIM2_ATTACHED_LIT 0x80 /* lit by the anim it is attached to this frame */

/* EGSAnim.flags3 */
#define EGS_ANIM3_NEAR_BIAS 0x01
#define EGS_ANIM3_BEHIND 0x10 /* OT bias -72 */
#define EGS_ANIM3_BEHIND_NEAR 0x20 /* OT bias -24 */
#define EGS_ANIM3_CLOSE 0x80

/* EGSAnim.owner */
#define EGS_ANIM_OWNER_GOBJ 0x2000

/* Defined in egsanim.c */
extern s16 masterAnimCount;
EGSMasterAnim *FindMasterAnim(void *model, EGSAnim *anim, u32 flags);
s32 EGSAnimGetBox(EGSAnim *anim, s32 unused, EGSBox *box);
s32 EGSAnimGetFrame(EGSAnim *anim, EGSFrame **frame);
s32 EGSAnimSetBox(EGSAnim *anim, s32 unused, EGSBox *box);
void InitMasters(void);
s32 EGSAnimGetTransformedZ(EGSAnim *anim);
EGSMasterAnim *EGSAnimCreateMasterAnim(void *model, u32 flags);
s32 EGSAnimHMDCreate(void *model, void *anims, s32 unused, u8 shaded, EGSAnim **out, s32 copies);
s32 EGSAnimHMDLinkModel(EGSAnim *anim, void *model);
void EGSAnimHideDetailDef(EGSAnim *anim);
void EGSAnimShowDetailDef(EGSAnim *anim);
s32 EGSAnimSimpleCreate(void *model, EGSFrame *frame, u32 flags, EGSAnim **out);

#endif /* EGSANIM_H */
