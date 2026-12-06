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
    /* 0x0A */ s16 unused0A; /* never accessed */
    /* 0x0C */ s16 unused0C[3]; /* zeroed on create, never read */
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
/* One triangle of a GMD model (see EGSDisplaySortGMD). */
typedef struct GMDPrim {
    /* 0x00 */ u32 tex0; /* uv0 (bits 0-15), tpage (16-23), CLUT row - 480 (24-30), 31: semi-transparent */
    /* 0x04 */ u32 tex1; /* uv1 (0-15), uv2 (16-31) */
    /* 0x08 */ u32 verts; /* vertex indices (0-7, 8-15, 16-23), lighting type (24-30); bit 31 of
                           * the first primitive: the model has packed vertices */
    /* 0x0C */ u32 normals; /* normal indices (0-7, 8-15, 16-23) */
} GMDPrim;

/* GMD model header (EGSDisplaySortGMD; EGSAnimInitBox reads the box). */
typedef struct GMDHeader {
    /* 0x00 */ u32 version; /* 0x7B in the files, never checked */
    /* 0x04 */ u16 nPrims;
    /* 0x06 */ u16 vertOffset; /* vertex table, from the header */
    /* 0x08 */ u16 normalOffset; /* normal table, from the header */
    /* 0x0A */ s16 min[3]; /* bounding box */
    /* 0x10 */ s16 max[3];
    /* 0x16 */ u16 pad16;
    /* 0x18 */ GMDPrim prims[1];
} GMDHeader;

typedef struct EGSMasterAnim {
    /* 0x00 */ EGSBox box; /* model space; box.max.pad: light colour of a flashing model */
    /* 0x20 */ EGSModelPtr model;
    /* 0x24 */ EGSModelPtr detail; /* alternate model: detail (EGSAnimShowDetailDef), low detail HMD
                              * for distant objects, x-ray model, blinking pickup */
    /* 0x28 */ u32 flags; /* EGS_MASTER_* */
    /* 0x2C */ void *anims; /* HMD animation data (EGSAnimHMDLink) */
    /* 0x30 */ CobjBxv bxv; /* collision box, set up by InitBxv */
} EGSMasterAnim; /* size 0x78 */

/* EGSMasterAnim.flags */
#define EGS_MASTER_BXV_WIDE 0x8000  /* InitBxv: collision test range from the full box size, not half */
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

/* A collision face (0x24 bytes): a terrain polygon, a side of a game object collision box
 * (gtegeo.c) or a temporary face (friendly.c). */
typedef struct CollisionFace {
    /* 0x00 */ s32 count;          /* vertices: 3 or 4 */
    /* 0x04 */ u8 *edgeFlags;      /* box/temporary faces: their edge flag byte (2 bits per edge) */
    /* 0x08 */ SVECTOR *normal;    /* box/temporary faces: &normalBuf */
    /* 0x0C */ SVECTOR normalBuf;  /* vy is the slope: 0x1000 flat floor, 0 wall, < 0 ceiling;
                                    * pad holds the COLL_FACE_* info bits */
    /* 0x14 */ SVECTOR *verts[4];
} CollisionFace; /* size 0x24 */

/* CollisionFace.normalBuf.pad */
#define COLL_FACE_IGNORE 0x1    /* skipped by the collision probes */
#define COLL_FACE_NEAR 0x2      /* CollisionDetectorCollideFaces: inside the swept box */
#define COLL_FACE_HIGH 0x4      /* ... reaches the upper probe (walls and ceilings) */
#define COLL_FACE_LOW 0x8       /* ... reaches the lower probe (floors) */
#define COLL_FACE_OWNER_SHIFT 4 /* bits 4-13: gameObjectsInfo index + 1 of a box face's owner, 0: none */
#define COLL_FACE_OWNER_MASK 0x3FF

/* Entry of an EGSAnim.faceList (0x2C bytes; pool gFaceList, or a game object box face). */
typedef struct CollisionFaceNode {
    /* 0x00 */ struct CollisionFaceNode *prev;
    /* 0x04 */ struct CollisionFaceNode *next;
    /* 0x08 */ CollisionFace face;
} CollisionFaceNode; /* size 0x2C */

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
    /* 0x14 */ s16 owner; /* EGS_ANIM_OWNER_GOBJ | gameObjectsInfo index, 0 for none */
    /* 0x16 */ s16 side; /* characters: 1/-1 in front of/behind the player (LOSGetSortOrder), sorted
                          * with an OT bias; other models: 1 once collided with (GobjCollideLoop);
                          * weapon.c's weapon anims: their pickup data (PickupSetDataIDs) */
    /* 0x18 */ EGSAnimData data;
    /* 0x1C */ EGSAnimLight *light; /* HMDs */
    /* 0x20 */ EGSListNode *haList; /* running hierarchical animations (HAnimation) */
    /* 0x24 */ SVECTOR *rot; /* per-bone rotations */
    /* 0x28 */ struct CollisionFaceNode *faceList; /* collision faces gathered this frame */
} EGSAnim; /* size 0x2C */

/* The head of an EGSAnim: all an EGSAnimSimpleCreate anim has (0x1C bytes). */
typedef struct EGSSimpleAnim {
    /* 0x00 */ EGSListNode *node[2];
    /* 0x08 */ u8 flags;
    /* 0x09 */ u8 lightAttr;
    /* 0x0A */ u8 flags2;
    /* 0x0B */ u8 flags3;
    /* 0x0C */ EGSFrame *frame;
    /* 0x10 */ EGSMasterAnim *master;
    /* 0x14 */ s16 owner;
    /* 0x16 */ s16 side;
    /* 0x18 */ EGSAnimData data;
} EGSSimpleAnim; /* size 0x1C */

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
#define EGS_ANIM2_HAS_DETAIL 0x08 /* master->detail is set (x-ray / destroyed model) */
#define EGS_ANIM2_GUN_FLASH 0x10 /* EGSAnimGunFlash: lit by the flash, a point source */
#define EGS_ANIM2_FAR_VISIBLE 0x20 /* bigger on-screen test range */
#define EGS_ANIM2_NO_CULL 0x40 /* drawn however far away */
#define EGS_ANIM2_ATTACHED_LIT 0x80 /* lit by the anim it is attached to this frame */

/* EGSAnim.flags3 */
#define EGS_ANIM3_NEAR_BIAS 0x01 /* player (CAS flags 0x100002): OT bias kept at 24 */
#define EGS_ANIM3_SOLID 0x02     /* CobjAddCollisionBoxGobj solid: registered as a collision box */
#define EGS_ANIM3_BULLETS 0x04   /* CobjAddCollisionBoxGobj bullets: blocks and pushes */
#define EGS_ANIM3_COLLISION_BOX (EGS_ANIM3_SOLID | EGS_ANIM3_BULLETS)
#define EGS_ANIM3_BEHIND 0x10 /* OT bias -72 */
#define EGS_ANIM3_BEHIND_NEAR 0x20 /* OT bias -24; NPCs: a dead body in sight */
#define EGS_ANIM3_IN_SIGHT 0x40 /* NPCs: not hidden by anything right in front of the camera (npc.c LOS check) */
#define EGS_ANIM3_ON_TRIANGLE 0x80 /* friendly.c: standing on a triangle face (player OT bias 18) */

/* EGSAnim.owner */
#define EGS_ANIM_OWNER_GOBJ 0x2000
#define EGS_ANIM_OWNER_INDEX 0x3FF /* gameObjectsInfo index of an EGS_ANIM_OWNER_GOBJ anim */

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

s32 EGSAnimInitBox(EGSMasterAnim *master, GMDHeader *model);

#endif /* EGSANIM_H */
