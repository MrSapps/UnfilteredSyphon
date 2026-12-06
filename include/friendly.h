#ifndef FRIENDLY_H
#define FRIENDLY_H

#include "common.h"
#include "gobj.h"

/* FriendlyGobjGetFoundEdge kinds: friendly.c's face groups, by height relative to the character's
 * reference y; while a group has a best face, MoveInfo.edgeFlags bit (1 << kind) is set. */
#define FRIENDLY_EDGE_LEDGE 3 /* edges around the feet */
#define FRIENDLY_EDGE_LOW 4   /* below 0x50 */
#define FRIENDLY_EDGE_MID 5   /* 0x50..0xC8: climbable */
#define FRIENDLY_EDGE_JUMP 6  /* in reach of a jump */
#define FRIENDLY_EDGE_HIGH 7  /* 0xD8..0x1A0 */

/* Defined in friendly.c */
u8 FriendlyGobjGetFoundEdge(Gobj *gobj, s32 kind);
void FriendlyGobjUpdateAfterCollision(Gobj *gobj);
void FriendlyGobjUpdateBeforeCollision(Gobj *gobj);
void FriendlyInit(void);
void FriendlyRevertPlayerAndCameraFaceListsAfterUse(void);
s32 FriendlyGobjGetReferenceY(Gobj *gobj, u8 useMove);
void FriendlyPreparePlayerAndCameraFaceListsBeforeUse(u8 collect);

void CollisionInitFakeFaces(void);
void CollisionClearFakeFaces(void);
void FriendlyGobjNegateFaceListYs(Gobj *gobj);
void FriendlyGobjUnNegateFaceListYs(Gobj *gobj);
void FriendlyGobjCollectGameObjectBoxFaces(Gobj *gobj);

#endif /* FRIENDLY_H */
