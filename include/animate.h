#ifndef ANIMATE_H
#define ANIMATE_H

#include "common.h"

/* Per-object animation request slot */
typedef struct AnimSlot {
    /* 0x00 */ u8 paused; /* AnimateProcess argument when the pose was last applied */
    /* 0x01 */ u8 active;
    /* 0x04 */ GameObjectRuntime *gobj;
    /* 0x08 */ u8 mode;
    /* 0x0C */ s32 aimRequest;
    /* 0x10 */ u8 aimArg;
    /* 0x14 */ s32 aimTarget; /* AIM_TARGET_* */
    /* 0x18 */ VECTOR aimPoint;
    /* 0x28 */ s32 aimType;
    /* 0x2C */ u8 aimTwoHanded;
    /* 0x30 */ VECTOR aimAngle;
    /* 0x40 */ u8 recoil;
    /* 0x44 */ s32 recoilTime;
    /* 0x48 */ u8 hit;
    /* 0x4C */ s32 hitTime;
    /* 0x50 */ VECTOR hitDir;
} AnimSlot; /* size 0x60 */

/* Defined in animate.c */
void AnimateInit(void);
void AnimateGobj(GameObjectRuntime *gobj, u8 active, u8 mode);
void AnimateGobjElectrocute(GameObjectRuntime *gobj);
void AnimateGobjRequestAim(GameObjectRuntime *gobj, VECTOR *target, u8 arg, u8 mode);
void AnimateGobjRequestHit(GameObjectRuntime *gobj, VECTOR *dir, u8 mode);
void AnimateGobjRequestShotRecoil(GameObjectRuntime *gobj, u8 mode);
void AnimateProcess(u8 paused);

void iAnimateAimTrack(struct AnimSlot *slot);
void iAnimateAimPose(struct AnimSlot *slot);
u8 iAnimateSlotSetAimType(struct AnimSlot *slot);

#endif /* ANIMATE_H */
