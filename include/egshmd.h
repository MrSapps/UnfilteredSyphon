#ifndef EGSHMD_H
#define EGSHMD_H

#include "common.h"
#include "egsdisp.h"

struct EGSAnim;
struct EGSFrame;

/* One bone of an HMD model (size bytes, they follow each other). */
typedef struct HMDBlock {
    /* 0x00 */ s32 size; /* bytes */
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 numVerts;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s16 m[9]; /* column-major rotation */
    /* 0x22 */ s16 t[3];
    /* 0x28 */ u8 unk28[0x10];
    /* 0x38 */ s16 parent; /* bone index, -1: the anim's frame */
    /* 0x3A */ s16 unk3A;
    /* 0x3C */ struct EGSFrame *frame; /* of the last instance linked (EGSAnimHMDLink) */
} HMDBlock;

/* One instance's bones of a shared HMD (0x3C bytes): bone frames, rotations and the
 * damage decal ids registered on it. */
typedef struct HMDCacheEntry {
    /* 0x00 */ struct EGSAnim *owner; /* NULL when free */
    /* 0x04 */ struct EGSFrame **frames; /* one per bone */
    /* 0x08 */ SVECTOR *rot; /* one per bone */
    /* 0x0C */ s32 numDamage;
    /* 0x10 */ u32 damage[11]; /* sorted damage ids (EGSDisplayRegisterHMDDamage), max 10 */
} HMDCacheEntry; /* size 0x3C */

typedef struct HMDCacheList {
    /* 0x00 */ s32 count;
    /* 0x04 */ HMDCacheEntry *entries;
} HMDCacheList;

/* An HMD model as loaded (EGSMasterAnim.model with EGS_MASTER_HMD). */
typedef struct EGSHMDModel {
    /* 0x00 */ u32 flags; /* bit 0: small model (EGSDisplaySortSmallHMD) */
    /* 0x04 */ s32 numBlocks; /* bones */
    /* 0x08 */ s32 primOffset; /* in words, from words[]: the first HMDBlock */
    /* 0x0C */ u8 unk0C[4];
    /* 0x10 */ HMDCacheList *cache; /* instances, NULL: one private set per anim */
    /* 0x14 */ s32 coordOffset; /* bytes from the start: bone coordinates */
    /* 0x18 */ u8 unk18[0xC];
    /* 0x24 */ s32 words[1];
} EGSHMDModel;

/* Infrared image slots (0x44 bytes): packets of up to 6 models drawn into a private area. */
typedef struct EGSImage {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ u8 *start;
    /* 0x08 */ u8 *end;
    /* 0x0C */ u8 *packets;
    /* 0x10 */ u8 *marks[6]; /* packet start per model */
    /* 0x28 */ s32 depths[6];
    /* 0x40 */ s32 levels; /* models in the image */
} EGSImage;

#define EGS_IMAGE_MAX 5

/* Defined in egshmd.c */
extern EGSImage gImages[EGS_IMAGE_MAX];
extern s32 gImagePtr;
extern s32 gInfraredColor;
extern s32 gInfraredColorSniffer;
s32 EGSDisplayCalculateHMDTerrainLighting(EGSListNode *node, EGSAnim *anim, SVECTOR *out);
EGSAnim *EGSDisplayGetHMDSector(EGSAnim *anim);
void EGSDisplayHAInterpolate(EGSAnim *anim, HAnimation *ha, s32 steps);
void EGSDisplayHADoneCallback(void (*callback)());
extern u32 gImageColors[6]; /* GPU code + colour word of each infrared image layer */
void EGSDisplayRegisterSnifferAnim(void *anim);
s32 HMDInitOT(void);
void InitImages(void);
s32 DoSortHMD(EGSHMDModel *hmd, s32 arg1, s32 arg2, EGSAnim *anim);
void EGSDisplayAnimateHMD(EGSAnim *anim);
void EGSDisplayHAnimate(EGSAnim *anim, HAnimation *ha, u8 apply);
void EGSDisplayInfraredOff(EGSCamera *camera);
void EGSDisplayInfraredOn(EGSCamera *camera, s32 mode);
void EGSDisplayRegisterInfraredModel(void *model);
void SortHMDs(EGSCamera *camera, EGSListNode *anims, s16 sortBuffer);
extern u8 gDLA_npc_gun_flash[0xB4];

/* Defined in egshmdgte.s */
void EGSDisplayPointColor(EGSSectorModel *sector, EGSPointSource *acc);
void EGSDisplaySetGTEAmbient(s32 r, s32 g, s32 b);
s32 EGSDisplaySortHMD(EGSHMDModel *hmd, s32 arg1, s32 arg2, EGSAnim *anim);
s32 EGSDisplaySortSmallHMD(EGSHMDModel *hmd, s32 arg1, s32 arg2, EGSAnim *anim);
void EGSRotMatYXZ(SVECTOR *rot, MATRIX *mat);

#endif /* EGSHMD_H */
