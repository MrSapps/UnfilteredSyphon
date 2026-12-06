#ifndef MOVEMENT_H
#define MOVEMENT_H

#include "common.h"
#include "gobj.h"

/* MovementGobjReset request. */
typedef struct MovementResetInfo {
    /* 0x0 */ u32 type; /* 0: matrix, 1: position + rotation matrix, 2: position + YXZ angles, 3: teleport */
    /* 0x4 */ VECTOR *pos;
    /* 0x8 */ VECTOR *dir;
    /* 0xC */ s32 roll; /* type 3: EGSFrameSetOrientation roll around dir */
} MovementResetInfo;

/* A face edge found around a character (FriendlyGobjGetFoundEdge). */
typedef struct CharacterEdge {
    /* 0x00 */ VECTOR pt;     /* first end */
    /* 0x10 */ VECTOR dir;    /* to the other end */
    /* 0x20 */ VECTOR normal; /* horizontal, out of the face */
} CharacterEdge;

/* Character (CAS driven) movement state (MoveInfo.charMove, 0x128 bytes; movement.c). */
typedef struct CharacterMovement {
    /* 0x000 */ s32 turnSpeedStill;
    /* 0x004 */ s32 turnSpeedMoving;
    /* 0x008 */ VECTOR input; /* joystick direction, character relative */
    /* 0x018 */ VECTOR vel;
    /* 0x028 */ s32 speed;
    /* 0x02C */ VECTOR faceDir; /* turned towards (edge grabs, first person) */
    /* 0x03C */ s32 type; /* CHARMOVE_*: 5, 8, 9 standing still; 6, 7 moving */
    /* 0x040 */ s32 prevType;
    /* 0x044 */ u8 edgeDirty; /* edge0/edge1 changed, recompute the ground edge */
    /* 0x045 */ u8 pad45[3];
    /* 0x048 */ VECTOR edge0; /* ground edge (or point) being stood on */
    /* 0x058 */ VECTOR edge1;
    /* 0x068 */ s32 edgeLen; /* << 12 */
    /* 0x06C */ VECTOR edgeDir;
    /* 0x07C */ CharacterEdge foundEdge; /* the last edge FriendlyGobjGetFoundEdge returned */
    /* 0x0AC */ s32 pushZ; /* extra push along the facing, consumed by CollisionGobjBasicUpdate_Human */
    /* 0x0B0 */ s32 pushY;
    /* 0x0B4 */ s32 aimTick[3];    /* animate.c: gSystemTick of the last spine / head / arm update */
    /* 0x0C0 */ VECTOR aimAngle[4]; /* animate.c: smoothed spine, head, upper-arm and forearm angles */
    /* 0x100 */ s32 groundY; /* height of the last ground stood on, 0x80000001: none */
    /* 0x104 */ u8 drawShadow; /* shadowMatrix is valid */
    /* 0x105 */ u8 pad105[3];
    /* 0x108 */ MATRIX shadowMatrix; /* shadow projection onto the ground plane */
} CharacterMovement; /* size 0x128 */

/* Defined in movement.c */
s32 MovementGobjGetPosition(Gobj *gobj, VECTOR *out);
s32 MovementGobjUpdateMovement(Gobj *gobj, u8 translation, u8 rotation);
s32 MovementGobjUpdateVelocity(Gobj *gobj, u8 translation, u8 rotation);
s32 MovementAddGobj(Gobj *gobj);
s32 MovementBasicInfoReset(MovementBasicInfo *info, VECTOR *pos);
s32 MovementBasicInfoUpdate(MovementBasicInfo *info, VECTOR *pos);
s32 MovementBasicInfoUpdateCurrent(MovementBasicInfo *info);
void MovementGobjCrouchCAS(s16 id, s32 action);
s32 MovementGobjInit(Gobj *gobj, VECTOR *from, VECTOR *pos, VECTOR *dir, u8 addToList);
s32 MovementGobjInitCAS(Gobj *gobj, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6);
void MovementGobjJumpCAS(s16 id);
s32 MovementGobjLookAtPoint(Gobj *gobj, VECTOR *point, s32 roll);
void MovementGobjMoveCAS(s16 id, s32 arg1);
s32 MovementGobjRegisterCharacterMovement(Gobj *gobj, VECTOR *vel, s32 type);
void MovementGobjTeleport(Gobj *gobj, VECTOR *pos, VECTOR *dir, s32 roll);
void MovementGobjTeleport_ByXZLookAtPoint(Gobj *gobj, VECTOR *pos, VECTOR *lookAt, s32 arg3);
s32 MovementGobjUpdatePosition(Gobj *gobj, u8 translation, u8 rotation);
s32 MovementRemoveGobj(Gobj *gobj);
s32 MovementUpdateAfterDisplay(void);
s32 MovementUpdateBeforeDisplay(void);
void SYSMovementInit(void);

s32 MovementGobjLookAtFrame(Gobj *gobj, EGSFrame *target, s32 roll);
s32 MovementCharacterUpdateBounds(Gobj *gobj);
s32 MovementCharacterRelative(s16 id, s32 arg1);
s32 MovementWorldRelative(s16 id, s32 arg1);
void MovementCharacterTurn(Gobj *gobj, VECTOR *out);
void MovementGobjUpdateBounds(Gobj *gobj);
s32 MovementCharacterEdgeActions(Gobj *gobj);
void iMovementUpdate7(void);
void iMovementUpdate1(void);
void iMovementUpdate1_2(void);
void iMovementUpdate3(void);
void iMovementUpdate4(void);
void MovementGobjBank(Gobj *gobj);

void MovementGobjReset(Gobj *gobj, MovementResetInfo *info);

#endif /* MOVEMENT_H */
