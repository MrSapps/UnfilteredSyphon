#ifndef COLLISION_H
#define COLLISION_H

#include "common.h"
#include "gobj.h"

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

/* Entry of a EGSAnim.faceList (0x2C bytes). */
typedef struct CollisionFaceNode {
    /* 0x00 */ struct CollisionFaceNode *prev;
    /* 0x04 */ struct CollisionFaceNode *next;
    /* 0x08 */ CollisionFace face;
} CollisionFaceNode; /* size 0x2C */

/* Collision boxes of game objects (friendly.c builds their faces, gtegeo.c fills them in): the
 * vertices are [box][x][y][z], the faces [box][axis][side]. */
#define COLL_BOX_MAX 15
extern SVECTOR mCollisionBoxVertices[COLL_BOX_MAX][2][2][2];
extern CollisionFaceNode mCollisionBoxFaces[COLL_BOX_MAX][3][2];
extern u8 mCollisionBoxFaceFlags[COLL_BOX_MAX][3][2];

/* A face a detector touched (0x88 bytes): recorded by CollisionDetectorCollideFaces, then
 * resolved by the friction solver (cobj.c's CollisionPhysicsGobj_DetectorMotion). */
typedef struct CollisionContact {
    /* 0x00 */ s32 count; /* vertices */
    /* 0x04 */ VECTOR verts[4];
    /* 0x44 */ VECTOR normal;
    /* 0x54 */ u8 kind; /* 1: terrain */
    /* 0x55 */ u8 pad55[3];
    /* 0x58 */ VECTOR motion; /* relative motion along the contact planes */
    /* 0x68 */ VECTOR push;   /* share of the motion this contact stops */
    /* 0x78 */ s32 weight;    /* 0x1000: all of it */
    /* 0x7C */ s32 staticCoef;
    /* 0x80 */ s32 kineticCoef;
    /* 0x84 */ s32 coef; /* friction coefficient in use */
} CollisionContact; /* size 0x88 */

#define COLL_CONTACT_MAX 15

/* CollisionDetectorCreate request (0x3C bytes). */
typedef struct CollisionDetectorParams {
    /* 0x00 */ EGSFrame *frame;
    /* 0x04 */ VECTOR offset; /* in frame space */
    /* 0x14 */ s32 radius;
    /* 0x18 */ s32 minY; /* never read; 0x80000001/0x7FFFFFFF in all callers */
    /* 0x1C */ s32 maxY;
    /* 0x20 */ s32 floorMinNormalY; /* contacts whose normal.vy is in [min, max] are floors */
    /* 0x24 */ s32 floorMaxNormalY;
    /* 0x28 */ s32 wallStatic; /* friction coefficients, 0x1000: 1.0 */
    /* 0x2C */ s32 wallKinetic;
    /* 0x30 */ s32 floorStatic;
    /* 0x34 */ s32 floorKinetic;
    /* 0x38 */ CollisionContact **contacts; /* COLL_CONTACT_MAX entries */
} CollisionDetectorParams;

/* A collision sphere (0x178 bytes) attached to an object's frame or bone, swept over the
 * object's face list; objects keep lists of them for pushing/grabbing. */
typedef struct CollisionDetector {
    /* 0x000 */ EGSFrame *frame;
    /* 0x004 */ VECTOR offset; /* in frame space */
    /* 0x014 */ s32 radius;
    /* 0x018 */ s32 height; /* the sphere is swept this far up (object height for the hold detector) */
    /* 0x01C */ s32 minY;   /* CollisionDetectorParams.minY... */
    /* 0x020 */ s32 maxY;
    /* 0x024 */ s32 floorMinNormalY;
    /* 0x028 */ s32 floorMaxNormalY;
    /* 0x02C */ s32 wallStatic;
    /* 0x030 */ s32 wallKinetic;
    /* 0x034 */ s32 floorStatic;
    /* 0x038 */ s32 floorKinetic;
    /* 0x03C */ MovementBasicInfo translation; /* relative to the object position */
    /* 0x0BC */ MovementBasicInfo rotation;
    /* 0x13C */ VECTOR worldPos; /* swept from here... */
    /* 0x14C */ VECTOR move;     /* ...by this (<< 12), clipped by the faces it hits */
    /* 0x15C */ VECTOR response; /* correction the faces it hit add to the object delta */
    /* 0x16C */ s32 contactCount;
    /* 0x170 */ CollisionContact **contacts;
    /* 0x174 */ struct CollisionDetector *next;
} CollisionDetector; /* size 0x178 */

/* Grab request (CollisionInfo.grab): pulls the object towards a bone-relative target. */
typedef struct CollisionGrab {
    /* 0x00 */ s32 bone;      /* -1: the model frame */
    /* 0x04 */ VECTOR offset; /* bone space, added to the target every tick */
    /* 0x14 */ s32 duration;  /* ticks, < 0: until released */
    /* 0x18 */ u8 keepTarget; /* keep the preset target on the first tick */
    /* 0x19 */ u8 pad19[3];
    /* 0x1C */ VECTOR target;
    /* 0x2C */ s32 ticks;
} CollisionGrab; /* size 0x30 */

/* Edge grab request (0x48 bytes, tables in the player code): a grab whose target is put on
 * CharacterMovement.ledge. */
typedef struct CollisionEdgeGrab {
    /* 0x00 */ CollisionGrab grab;
    /* 0x30 */ s32 side; /* target offsets: along the edge, */
    /* 0x34 */ s32 up;   /* up, */
    /* 0x38 */ s32 out;  /* and away from it */
    /* 0x3C */ s32 unused3C; /* 0 in every table, never read */
    /* 0x40 */ u8 isEdge; /* 1: aim at the ledge (else grab.target is used as is) */
    /* 0x41 */ u8 pad41[3];
    /* 0x44 */ s32 face; /* COLL_EDGE_FACE_* */
} CollisionEdgeGrab; /* size 0x48 */

/* CollisionEdgeGrab.face */
#define COLL_EDGE_FACE_KEEP 0
#define COLL_EDGE_FACE_EDGE 1  /* turn against the ledge normal (face the wall) */
#define COLL_EDGE_FACE_AWAY 2  /* turn along it */

/* One flag per axis of the character frame (CollisionInfo.noCarry) */
typedef struct CollisionAxes {
    /* 0x00 */ s8 x; /* right */
    /* 0x01 */ s8 y; /* up */
    /* 0x02 */ s8 z; /* forward */
    /* 0x03 */ u8 pad;
} CollisionAxes;

/* Per-object collision state (MoveInfo.coll, 0x40 bytes). */
typedef struct CollisionInfo {
    /* 0x00 */ s32 mode; /* COLL_MODE_* */
    /* 0x04 */ s32 prevMode; /* restored when the grab ends */
    /* 0x08 */ CollisionGrab *grab;
    /* 0x0C */ VECTOR drive; /* CAS hip motion, character relative: x right, z forward (<< 12) */
    /* 0x1C */ CollisionAxes noCarry; /* 0 adds the support detector's own motion on that axis ({1, 1, 1} while jumping) */
    /* 0x20 */ CollisionDetector *support; /* detector the object currently moves with */
    /* 0x24 */ CollisionDetector *push;    /* lowest of pushList (physics mode) */
    /* 0x28 */ CollisionDetector *hold;      /* detector attached to the hips (CAS) */
    /* 0x2C */ CollisionDetector *holdSaved; /* hold while detached */
    /* 0x30 */ CollisionDetector *modelDet;  /* detector following the model frame */
    /* 0x34 */ CollisionDetector *pushList;
    /* 0x38 */ CollisionFace *ground; /* face under the object (friendly.c) */
    /* 0x3C */ u8 sliding; /* the friction solver used kinetic friction last tick */
    /* 0x3D */ u8 pad3D[3];
} CollisionInfo; /* size 0x40 */

/* CollisionInfo.mode */
#define COLL_MODE_GRAB 1    /* pulled by CollisionInfo.grab */
#define COLL_MODE_PHYSICS 3 /* detectors against the face list */

/* A moving sphere tested against one face. */
typedef struct CollisionProbe {
    /* 0x00 */ VECTOR pos;
    /* 0x10 */ s32 radius;
    /* 0x14 */ VECTOR move;
    /* 0x24 */ CollisionFace *poly;
    /* 0x28 */ s32 frontTolerance; /* hits faces up to this far (<< 12) beyond the sphere... */
    /* 0x2C */ s32 backTolerance;  /* ...and with the center this far behind them */
    /* 0x30 */ s32 edgeTolerance;  /* contact may be this far outside the face's edges (<< 12) */
    /* 0x34 */ s32 slideLimit;     /* approach speed up to which the sphere is pushed out and slides */
    /* 0x38 */ u8 hit;
    /* 0x3C */ s32 dist;      /* signed distance of pos from the plane, << 12 */
    /* 0x40 */ s32 planeDist; /* -(move . normal) */
    /* 0x44 */ VECTOR contact;
    /* 0x54 */ VECTOR response;       /* correction of the move: moveCorrection + depenetration */
    /* 0x64 */ VECTOR moveCorrection; /* cancels the move into the face */
    /* 0x74 */ VECTOR depenetration;  /* pushes the sphere out of the face */
} CollisionProbe;

/* Defined in collision.c */
void CollisionGobjBasicUpdate_Human(Gobj *obj);
void CollisionGobjBasicUpdate_NonHuman(Gobj *obj);
void CollisionGobjSetPushDetector(Gobj *obj, s32 which);
s32 CollisionGobjInit(Gobj *obj, s32 *mode);
s32 CollisionDetectorCreate(CollisionDetector **out, CollisionDetectorParams *params, Gobj *ref);
s32 CollisionDetectorAddToList(CollisionDetector *det, s32 pos, CollisionDetector **list);
s32 CollisionGobjSetPushDetectorList(Gobj *obj, CollisionDetector *list);
s32 CollisionGetRelativeMotion(Gobj *a, Gobj *b, VECTOR *rel, VECTOR *out);
s32 CollisionGobjGetDriveMotion(Gobj *obj, CollisionDetector *det, VECTOR *vel, VECTOR *out);
s32 CollisionSolveContactPlanes(VECTOR *v, VECTOR *rest, VECTOR *axis, s32 *lenOut, CollisionContact **hits,
                                s32 *count);
void CollisionProjectOnContacts(VECTOR *v, CollisionContact **hit, s32 planes, VECTOR *axis, VECTOR *out, s32 *len);
s32 CollisionGobjBasicInit(Gobj *obj, s32 height, s32 restitution, s32 friction, s32 angularRestitution, s32 angularFriction);
void CollisionGobjReleaseModeGrabCAS(s16 id, s32 action); /* CAS callback; action unused */
s32 CollisionGobjSetModeEdgeGrab(Gobj *obj, CollisionEdgeGrab *eg);
s32 CollisionGobjUpdate(Gobj *obj);
s32 CollisionInit(void);

/* Defined in cobj.c */
s32 CollisionPhysicsGobj_DetectorMotion(Gobj *obj, Gobj *other, CollisionDetector *det, CollisionContact **hits,
                                        s32 count, u8 *sliding);

void CollisionProbeTestPlane(CollisionProbe *p);
void CollisionProbeGetResponse(CollisionProbe *p);
s32 CollisionGobjUpdateDetectorPositions(Gobj *obj);
s32 CollisionGobjUpdateHoldDetector(Gobj *obj, u8 attach);
void CollisionDetectorCollideFaces(Gobj *obj, CollisionDetector *det, s32 slideLimit, CollisionContact **contacts, s32 *count);
s32 CollisionGobjUpdateFallFlags(Gobj *obj);
void CollisionGobjApplyAngularFriction(Gobj *obj);
s32 CollisionDetectorInitParams(CollisionDetector *det, CollisionDetectorParams *params, Gobj *ref);
s32 CollisionDetectorRemoveFromList(CollisionDetector *det, CollisionDetector **list);
s32 CollisionGobjSetModeGrab(Gobj *obj, CollisionGrab *grab);
s32 CollisionGobjSetMode(Gobj *obj, s32 *mode);
u8 CollisionGobjGetInfo(Gobj *obj, CollisionInfo **out);

#endif /* COLLISION_H */
