#include "common.h"
#include "gameobj.h"
#include "gobj.h"
#include "game.h"
#include "system.h"
#include "egsmisc.h"
#include "scratch.h"
#include "friendly.h"
#include "camera.h"
#include "gamecam.h"
#include "interface.h"
#include "level.h"
#include "path.h"
#include "terrain.h"

/* Script camera position slot (mGameCam.slots), 0x14 bytes. */
typedef struct GameCamSlot {
    /* 0x00 */ s32 mode; /* -1 when free */
    /* 0x04 */ VECTOR32 pos;
} GameCamSlot;

/* Camera shake (GameCameraShakeStart), 0x44 bytes, five slots. */
typedef struct GameCamShake {
    /* 0x00 */ u8 active;
    /* 0x04 */ s32 magnitude; /* <0: until stopped */
    /* 0x08 */ s32 rate;
    /* 0x0C */ VECTOR32 axis;
    /* 0x1C */ EGSFrame *frame; /* source: points at ownFrame, or a caller's frame */
    /* 0x20 */ EGSFrame ownFrame;
    /* 0x44 */
} GameCamShake;

#define GAMECAM_SHAKE_MAX 5
#define GAMECAM_SLOT_MAX 4

/* Per-mode settings (mGameCamModeInfo), 0x3C bytes. */
typedef struct GameCamModeInfo {
    /* 0x00 */ s32 view; /* index into mGameCamViews */
    /* 0x04 */ EGSFrame *leadFrame;
    /* 0x08 */ EGSFrame *watchFrame;
    /* 0x0C */ u32 scriptType; /* GAMECAM_SCRIPT_* (scripted and death modes) */
    /* 0x10 */ Gobj *primary;  /* scripted mode */
    /* 0x14 */ Gobj *target;   /* scripted mode */
    /* 0x18 */ VECTOR32 lead;
    /* 0x28 */ VECTOR32 watch;
    /* 0x38 */ u8 cut;
} GameCamModeInfo;

/* Camera view parameters (mGameCamViews), 0x9C bytes. */
typedef struct GameCamView {
    /* 0x00 */ VECTOR32 lead;   /* lead frame offset */
    /* 0x10 */ VECTOR32 watch;  /* watch frame offset */
    /* 0x20 */ VECTOR32 offset; /* CAMERA_MOVE_LEAD_OFFSET goal */
    /* 0x30 */ VECTOR32 angle;  /* CAMERA_MOVE_VIEW_ANGLE goal */
    /* 0x40 */ s32 distance;
    /* 0x44 */ s32 fov;       /* <0: keep */
    /* 0x48 */ s32 yawMaxVel; /* CAMERA_MOVE_ANGLE max velocity, y */
    /* 0x4C */ CameraSpringParams spring;
    /* 0x7C */ VECTOR32 angleMin; /* CAMERA_MOVE_ANGLE range */
    /* 0x8C */ VECTOR32 angleMax;
} GameCamView;

/* Game camera state (mGameCam), 0x258 bytes. */
typedef struct GameCamState {
    /* 0x000 */ Gobj *primary;
    /* 0x004 */ Gobj *target;
    /* 0x008 */ s32 unused008;
    /* 0x00C */ EGSFrame *fixedFrame; /* frame the fixed/interaction modes look from */
    /* 0x010 */ EGSFrame unusedFrame;
    /* 0x034 */ EGSFrame posFrame; /* placed at the fixed/scripted camera position */
    /* 0x058 */ s32 mode;          /* GAMECAM_MODE_* */
    /* 0x05C */ s32 scriptType;    /* GAMECAM_SCRIPT_* of the current mode */
    /* 0x060 */ s32 action;        /* GAMECAM_ACTION_* */
    /* 0x064 */ u32 modeMask;      /* bit per active mode */
    /* 0x068 */ s32 joystickMode;
    /* 0x06C */ u32 joystickMask; /* bit per requested joystick mode */
    /* 0x070 */ GameCamView *views;
    /* 0x074 */ GameCamModeInfo *modes;
    /* 0x078 */ s32 *modeSlots;     /* per mode: its modes[] entry */
    /* 0x07C */ s32 *modeJoystick;  /* per mode: joystick mask bit */
    /* 0x080 */ s32 *joystickModes; /* per joystick mask bit: GameSysJoystickSetMode mode */
    /* 0x084 */ u8 collision;
    /* 0x085 */ u8 collided; /* the eye was pushed out of something this frame */
    /* 0x086 */ u8 cut;
    /* 0x088 */ VECTOR32 leadOffset; /* CAMERA_MOVE_LEAD_OFFSET in world space */
    /* 0x098 */ GameObjectAnim *scrimAnim;
    /* 0x09C */ s32 scrimRate; /* <0: scrolling at -rate */
    /* 0x0A0 */ s8 scrimOn;    /* -1: no scrim */
    /* 0x0A4 */ EGSListNode *shakeList;
    /* 0x0A8 */ GameCamShake shakes[GAMECAM_SHAKE_MAX];
    /* 0x1FC */ s8 shakeSign[3]; /* +-1 per axis, flipped every frame */
    /* 0x200 */ s32 transitionTime;
    /* 0x204 */ EGSListNode *slotList;
    /* 0x208 */ GameCamSlot slots[GAMECAM_SLOT_MAX];
} GameCamState; /* size 0x258 */

/* PsyQ RECT */
typedef struct GameCamRect {
    s16 x, y, w, h;
} GameCamRect;

/* Scrim VRAM-scroll primitive: a DR_MOVE behind egsdisp's poly header (0x20 bytes). */
typedef struct GameCamPMI {
    /* 0x00 */ EGSListNode *node; /* in the display's poly list */
    /* 0x04 */ u32 otIndex;
    /* 0x08 */ u8 move[0x18]; /* DR_MOVE */
} GameCamPMI;

#define GAMECAM_PMI_COUNT 13

/* Random XA pick list (sound.c's XARandTable with room for 32 tracks). */
typedef struct GameCamXATable {
    /* 0x00 */ u32 used;
    /* 0x04 */ s16 tracks[32]; /* -1 terminated */
} GameCamXATable;

/* Level data header (gLevData), as far as this file goes. */
typedef struct GameCamLevData {
    /* 0x00 */ u8 unk00[0x54];
    /* 0x54 */ s16 scrimSrcX; /* VRAM of the scrim texture, 0: no scrolling */
    /* 0x56 */ s16 scrimSrcY;
    /* 0x58 */ s16 scrimDstX; /* VRAM scratch column for the scroll */
    /* 0x5A */ s16 scrimDstY;
} GameCamLevData;

typedef struct GameCamSVec {
    s16 vx, vy, vz, pad;
} GameCamSVec;

/* A collision polygon (friendly.c's CollisionFace, collision.c's CollPoly). */
typedef struct GameCamPoly {
    /* 0x00 */ s32 count; /* vertices */
    /* 0x04 */ u8 *flags;
    /* 0x08 */ GameCamSVec *normal;
    /* 0x0C */ s16 normalStore[3];
    /* 0x12 */ u16 info; /* bits 4-13: gameObjectsInfo index + 1, 0 for none */
    /* 0x14 */ GameCamSVec *verts[4];
} GameCamPoly;

/* Collision face list node (gCameraAnim/GameObjectAnim face lists, friendly.c's FakeFace). */
typedef struct GameCamFace {
    /* 0x00 */ struct GameCamFace *prev;
    /* 0x04 */ struct GameCamFace *next;
    /* 0x08 */ GameCamPoly poly;
} GameCamFace;

/* A sphere moving against one polygon (collision.c's CollisionProbe). */
typedef struct GameCamProbe {
    /* 0x00 */ VECTOR32 pos;
    /* 0x10 */ s32 radius;
    /* 0x14 */ VECTOR32 vel; /* 20.12 */
    /* 0x24 */ GameCamPoly *poly;
    /* 0x28 */ s32 frontTolerance;
    /* 0x2C */ s32 backTolerance;
    /* 0x30 */ s32 edgeTolerance;
    /* 0x34 */ s32 slideLimit; /* approach at or below this slides, faster stops */
    /* 0x38 */ u8 hit;
    /* 0x39 */ u8 pad39[3];
    /* 0x3C */ s32 dist;     /* signed distance of pos from the poly, << 12 */
    /* 0x40 */ s32 approach; /* -(vel . normal) */
    /* 0x44 */ VECTOR32 contact;
    /* 0x54 */ VECTOR32 correction; /* velocity change the hit causes */
    /* 0x64 */ VECTOR32 correctionNormal;
    /* 0x74 */ VECTOR32 correctionSlide;
} GameCamProbe;

/* A polygon flattened onto its dominant plane (x/z hold the two kept axes). */
typedef struct GameCamPoly2D {
    /* 0x00 */ s32 count;
    /* 0x04 */ VECTOR32 v[5];
} GameCamPoly2D;

/* Axis-aligned box. */
typedef struct GameCamBox {
    VECTOR32 min;
    VECTOR32 max;
} GameCamBox;

/* Level path (LevelGetPathInfo): count points of 8 bytes. */
typedef struct GameCamPath {
    /* 0x0 */ s32 count;
    /* 0x4 */ GameCamSVec *points;
} GameCamPath;

/* PathHandleOneWay results. */
typedef struct GameCamPathState {
    u8 done;
    u8 reachedEnd;
} GameCamPathState;

/* Object types the script camera handles */
#define GOBJ_TYPE_CAMERA 8        /* script camera: eye moves along its path */
#define GOBJ_TYPE_CAMERA_TARGET 9 /* what a script camera watches (its refId) */
#define GOBJ_TYPE_SCRIPT_XA 0x5D  /* pathStart holds the XA track to play */

/* GameSysJoystickSetMode mode when no camera mode asks for one */
#define GAMECAM_JOYSTICK_MODE_DEFAULT 5

#define CAM ((Camera *)gCamera)

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define abs(x) __builtin_abs(x)
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define FIX12(x) ((x) >= 0 ? (x) >> 12 : -(-(x) >> 12))
/* folds to MAX_EXPR (not distributed into enclosing arithmetic like MAX's COND_EXPR) */
#define MAX2(a, b) ((a) > (b) ? (a) : (b))

/* A move's goal, or its current value (only .vx when the move is scalar). */
#define GAMECAM_MOVE_GOAL(m, out)     \
    if ((m).type == CAMERA_VALUE_SCALAR) { \
        (out).vx = (m).goal.vx;       \
    } else {                          \
        (out) = (m).goal;             \
    }
#define GAMECAM_MOVE_CURRENT(m, out)        \
    if ((m).type == CAMERA_VALUE_SCALAR) {  \
        (out).vx = (m).current.value.vx;    \
    } else {                                \
        (out) = (m).current.value;          \
    }

/* externals */
s32 GameSysJoystickSetMode(s32 mode);
void SysExeTickQueueTimer(void (*fn)(), s32 ticks, void *arg);
void EGSFrameSetPosition(EGSFrame *frame, s32 arg1, VECTOR32 *pos);
void EGSDisplayDeletePoly(void *display, void *poly);
void EGSDisplayAddPoly(void *display, void *poly);
extern GameCamLevData *gLevData;
extern GameCamPMI mPMI[GAMECAM_PMI_COUNT];
extern GameCamRect mPMIRect[GAMECAM_PMI_COUNT];
void SetDrawMove(void *p, GameCamRect *rect, int x, int y);
void LevelGetModel(char *name, void *model);
void EGSFrameCreate(EGSFrame **frame);
void EGSAnimSimpleCreate(void *model, EGSFrame *frame, s32 flags, void *anim);
void FixupEMDGameObject(void *model, void *anim);
s32 FriendlyGobjGetReferenceY(Gobj *gobj, u8 useMove);
void EGSGeometry_VectorRotateYXZ(VECTOR32 *in, VECTOR32 *angle, VECTOR32 *out);
u8 EGSListFind(EGSListNode **list, s32 arg1, void *data);
int EGSMathFIXMul(int a, int b);
int EGSMathFIXDiv(int a, int b);
void EGSGeometryINT_VectorGetAngleFromXZPlane(VECTOR32 *dir, VECTOR32 *angle);
void EGSGeometryFIX_VectorGetAngleFromXZPlane(VECTOR32 *v, s32 *out);
void EGSGeometry_AngleToVectorYX(VECTOR32 *angle, VECTOR32 *out);
void RotMatrixYXZ(GameCamSVec *rot, GOBJ_MATRIX *m);
int rcos(int a);
int rand(void);
int rsin(int a);
int SquareRoot0(int a);
void *memset(void *p, int c, int n);
void EGSCameraSetProjectionAngle(void *camera, s32 angle);
void EGSFrameSetOrientation(EGSFrame *frame, s32 arg1, VECTOR32 *dir, s32 arg3);
void EGSMath_VectorModulus(VECTOR32 *v, s32 *out);
void GTEMath_VectorNormal(VECTOR32 *in, VECTOR32 *out);
void FriendlyPreparePlayerAndCameraFaceListsBeforeUse(u8 collect);
/* The camera's anim block (egsdisp.c); its face list sits where GameObjectAnim keeps one. */
extern GameObjectAnim gCameraAnim;
extern s32 gCASJoystickGobjID;

/* this file */
s32 GameCameraApplyMode(s32 mode, u8 on, s32 cut);
u8 GameCameraUpdateModeMask(s32 mode, u8 on, u8 *cut, s32 *top);
s32 GameCameraUpdateJoystickMode(s32 mode, u8 on);
void GameCameraActivate();
u8 GameCameraSlotUpdate(u8 *on, s32 mode, VECTOR32 *pos, GameCamSlot *slot);
void GameCameraSetMode(s32 mode, s32 scriptType, Gobj *primary, Gobj *target, VECTOR32 *lead, VECTOR32 *watch, GameCamSlot *slot, u8 on, u8 cut);
void GameCameraModeSetDefaultDistance(s32 mode, s32 distance);
void GameCameraModeSetDefaultPitchAngle(s32 mode, s32 pitch);
EGSListNode *GameCameraSlotFind(s32 mode, VECTOR32 *pos, GameCamSlot *slot);
void iScrimRemoveVRAMScroll(void);
u8 GameCameraSlotAdd(s32 mode, VECTOR32 *pos, GameCamSlot *slot);
u8 GameCameraSlotRemove(s32 mode, VECTOR32 *pos, GameCamSlot *slot);
s32 GameCameraSetModeDefault(u8 on, Gobj *primary, u8 cut);
void GameCameraModeGetDefaultLeadOffset(s32 mode, VECTOR32 *out);
void GameCameraModeGetDefaultWatchOffset(s32 mode, VECTOR32 *out);
void GameCamProbeHitPlane(GameCamProbe *probe);
u8 GameCamPointInPoly(VECTOR32 *pos, GameCamPoly *poly, s32 tolerance);
void GameCamProbeRespond(GameCamProbe *probe);
u8 GameCamCollide(VECTOR32 *cur, VECTOR32 *d, VECTOR32 *dir, VECTOR32 *pos);
u8 GameCameraModeInit(Camera *cam);
s32 GameCameraModePreUpdate(Camera *cam);
s32 GameCameraModeUpdate(Camera *cam);
void GameCameraCut(void);
s32 GameCameraUpdateAngle(void);
void GameCameraUpdateStub(void);
void GameCameraUpdateLeadOffset(void);
s32 GameCameraUpdatePosition(s32 unused);
s32 GameCameraUpdateWatch(VECTOR32 *out);
s32 GameCameraUpdateCollision(void);
void GameCameraApplyShakes(void);
void GameCameraScrimUpdate(void);
void GameCameraRequestCut(void);

/* .rdata */
static const VECTOR32 mGameCamOnes = { 1, 1, 1, 0 }; /* starts every game TU's .rdata */
static const VECTOR32 mGameCamZero = { 0, 0, 0, 0 };

/* .bss (tentative definitions are emitted in declaration order, so before gCamera) */
static GameCamSlot mDeathCamSlot; /* death camera position slot */
static Camera mGameCamera; /* the game camera */
static GameCamState mGameCam;

/* .sdata (gCamera points at the main camera in this file's .bss, so the camera and
 * gCamera are gamecam.c's; the unreferenced rest up to player.c's .sdata is taken as
 * this file's too) */
void **gCamera = (void **)&mGameCamera;
static GameCamRect mGameCameraRect = { 0, 0, 0x180, 0xF0 }; /* display region of the game camera */
GameCamRect gMainCameraRect = { 0, 0, 0x200, 0xF0 };
GameCamRect gSniperCameraRect = { 0xA0, 0x50, 0xC0, 0x50 };
s32 gMainCamera = 0;
s32 gSniperCamera[2] = { 0, 0 };
static u8 mGameCamUnusedByte = 0;
u8 gPlayInitFlag = 0;
static s16 mGameCamUnusedShort = 0;
static s32 mGameCamUnusedWord = 0;

/* .sbss */
static s32 mScriptCamActive; /* a script camera shot is running (the 4 bytes after it are psylink's 8-alignment) */

/* .data */
static GameCamView mGameCamViews[GAMECAM_MODE_COUNT] = {
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0x13, 0, 0, 0, 0x62,
    0, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0x13, 0, 0, 0, 0x62,
    0, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0x13, 0, 0, 0, 0x62,
    0, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0x13, 0, 0, 0, 0x62,
    0, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0x13, 0, 0, 0, 0x62,
    0x800, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0x13, 0, 0, 0, 0x1EE,
    0, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x3249, 0x3249, 0x3249,
    0, 0x100, 0x100, 0x100, 0, -0x355, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0, 0, 0, 0, 0x62,
    0x800, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0, 0, 0, 0, 0x62,
    0x800, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0x13, 0, 0, 0, 0x62,
    0, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0x13, 0, 0, 0, 0x62,
    0, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0, 0, 0, 0, 0x62,
    0, 0, 0, 0, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x6492, 0x6492,
    0, 0x800, 0x800, 0x800, 0, -0x355, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0, 0, 0, 0, 0x48, 0, 0, 0, 0, 0, 0, 0x62,
    0, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0x13, 0, 0, 0, 0x38E,
    0, 0, 0, 0xB0, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x6492, 0x6492,
    0, 0x555, 0x555, 0x555, 0, -0x2E3, 0x80000001, 0x80000001, 0, 0x38E, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0, 0, 0, 0, 0x48, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x355, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0x33B, 0x18E000, -1, -1, -1, 0, 0x20000, 0x20000, 0x20000,
    0, 0x800, 0x800, 0x800, 0, -0x355, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0x33B, 0x18E000, -1, -1, -1, 0, 0x20000, 0x20000, 0x20000,
    0, 0x800, 0x800, 0x800, 0, -0x355, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -1, 0x18E000, -1, -1, -1, 0, 0x20000, 0x20000, 0x20000,
    0, 0x800, 0x800, 0x800, 0, -0x355, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0x13, 0x80, 0, 0, 0x200,
    0, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x6492, 0x6492,
    0, 0x555, 0x555, 0x555, 0, -0x355, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0, 0, 0, 0, 0x48, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x355, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x6492, 0x6492,
    0, 0x555, 0x555, 0x555, 0, -0x355, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
    0, 0x48, 0, 0, 0, 0x48, 0, 0, 0, 0, 0, 0, 0x128,
    0, 0, 0, 0x160, 0x33B, 0x18E000, -1, -1, -1, 0, 0x6492, 0x3249, 0x6492,
    0, 0x555, 0x100, 0x555, 0, -0x355, 0x80000001, 0x80000001, 0, 0x355, 0x7FFFFFFF, 0x7FFFFFFF, 0,
};
static GameCamModeInfo mGameCamModeInfo[GAMECAM_MODE_COUNT] = {
    { 0 },
    { 1 },
    { 2 },
    { 3 },
    { 4 },
    { 5 },
    { 6 },
    { 7 },
    { 8 },
    { 9 },
    { 10 },
    { 11 },
    { 12 },
    { 13 },
    { 14 },
    { 15 },
    { 16 },
    { 17 },
    { 18 },
    { 19 },
    { 20 },
};
static s32 mGameCamModeSlots[GAMECAM_MODE_COUNT] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
    11, 12, 13, 14, 15, 16, 0x11, 0x12, 0x13, 0x14,
};
static s32 mGameCamModeJoystickBits[GAMECAM_MODE_COUNT] = {
    0, 1, 2, 3, 12, 13, 4, 5, 6, 7, 8,
    9, 10, 11, 14, 15, 16, 0x11, 0x12, 0x13, 0x14,
};
static s32 mGameCamJoystickModes[GAMECAM_MODE_COUNT] = {
    0, 1, 1, 0, 0, 0, 1, 1, 0, 1, 7,
    1, 4, 3, 2, 2, 2, 2, 7, 5, 5,
};
static CameraModeFuncs mGameCamCameraMode = {
    GameCameraModeInit,
    GameCameraModePreUpdate,
    GameCameraModeUpdate,
    {
        /* active, type, springMode, moveIndex, moveField, frameIndex, frameField */
        { 1, CAMERA_VALUE_VECTOR, CAMERA_SPRING_XZ_Y, -1, -1, -1, -1 },   /* CAMERA_MOVE_POS */
        { 1, CAMERA_VALUE_VECTOR, CAMERA_SPRING_AXES, -1, -1, -1, -1 },   /* CAMERA_MOVE_LEAD_OFFSET */
        { 1, CAMERA_VALUE_VECTOR, CAMERA_SPRING_VECTOR, -1, -1, -1, -1 }, /* CAMERA_MOVE_WATCH */
        { 1, CAMERA_VALUE_VECTOR, CAMERA_SPRING_XZ_Y, -1, -1, -1, -1 },   /* CAMERA_MOVE_EYE */
        { 0, CAMERA_VALUE_ANGLE, CAMERA_SPRING_AXES, -1, -1, -1, -1 },    /* CAMERA_MOVE_SPARE */
        { 1, CAMERA_VALUE_SCALAR, -1, -1, -1, -1, -1 },                   /* CAMERA_MOVE_DISTANCE */
        { 1, CAMERA_VALUE_ANGLE, CAMERA_SPRING_AXES, -1, -1, -1, -1 },    /* CAMERA_MOVE_ANGLE */
        { 1, CAMERA_VALUE_ANGLE, CAMERA_SPRING_AXES, -1, -1, CAMERA_FRAME_WATCH, CAMERA_FRAME_FIELD_FRAME }, /* CAMERA_MOVE_VIEW_ANGLE */
        { 1, CAMERA_VALUE_SCALAR, -1, -1, -1, -1, -1 },                   /* CAMERA_MOVE_FOV */
    },
};
static CameraModeParams mGameCamModeParams = {
    0x160, /* distance */
    0x33B, /* fov */
    {
        /* maxVel, maxAccel, gain */
        { { -1, -1, -1 }, { 0x6492, 0x3249, 0x6492 }, { 0x555, 0x100, 0x555 } },
        { { 0x30000, 0x8000, 0x30000 }, { -0xC924, -0x3249, -0xC924 }, { 0x1000, 0x1000, 0x1000 } },
        { { -1, -1, -1 }, { 0x6492, 0x6492, 0x6492 }, { 0x555, 0x555, 0x555 } },
        { { -1, -1, -1 }, { 0x6492, 0x3249, 0x6492 }, { 0x555, 0x100, 0x555 } },
        { { -0xB000, -0xB000, -0xB000 }, { -0xB60B, -0xB60B, -0xB60B }, { 0x1000, 0x1000, 0x1000 } },
        { { -0x20000 }, { -0x20000 }, { 0x1000 } },
        { { -0xB000, -0xB000, -0xB000 }, { -0xB60B, -0xB60B, -0xB60B }, { 0x1000, 0x1000, 0x1000 } },
        { { -0xB000, -0xB000, -0xB000 }, { -0xB60B, -0xB60B, -0xB60B }, { 0x1000, 0x1000, 0x1000 } },
        { { 0x2D82D }, { 0x5B05B }, { 0x800 } },
    },
};
static s32 mGameCamDistanceModes[GAMECAM_MODE_COUNT] = { /* modes with a default distance, -1 terminated */
    0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11,
    14, 15, 16, 0x11, -1, 0, 0, 0, 0, 0,
};
static s32 mGameCamPitchModes[GAMECAM_MODE_COUNT] = { /* modes with a default pitch, -1 terminated */
    0, 1, 2, 3, 4, 6, 7, 9, 11, 14, 15,
    -1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
GameCamXATable mQuipDeaths = { 0, { 0xBD, 0xBE, 0xBF, 0xC0, -1 } }; /* player death quips */

/* Cheap |(x, z)| (octagonal approximation). */
static inline s32 iApproxLength(s32 x, s32 z) {
    s32 ax = abs(x);
    s32 az = abs(z);
    s32 sum = ax + az;
    s32 diff = ax - az;
    s32 half = sum >> 1;
    s32 quarter = sum >> 2;

    if (diff < 0) {
        diff = az - ax;
    }
    if (diff < half) {
        sum -= quarter;
    } else if (diff <= half + quarter) {
        sum -= sum >> 3;
    }
    return sum;
}

static inline void iDotXZ(VECTOR32 *a, VECTOR32 *b, s32 *out) {
    *out = a->vx * b->vx + a->vz * b->vz;
}

static inline void iDot3(VECTOR32 *a, VECTOR32 *b, s32 *out) {
    *out = a->vx * b->vx + a->vy * b->vy + a->vz * b->vz;
}

static inline void iFixDiv(s32 a, s32 b, s32 *out) {
    *out = EGSMathFIXDiv(a, b);
}

/* Camera-relative move: v is (side, up, forward) in the camera's XZ heading. */
void GameCameraRelativeToWorld(VECTOR32 *v, VECTOR32 *out, Camera *cam) {
    VECTOR32 angle;
    VECTOR32 side;
    VECTOR32 fwd;
    VECTOR32 x;
    GOBJ_MATRIX m;
    s32 *ps;
    s32 *pf;
    s32 up;

    if (mGameCam.cut == 0) {
        m.m[0][0] = CAM->display->frame->m[0][0];
        m.m[0][1] = -CAM->display->frame->m[0][1];
        m.m[0][2] = CAM->display->frame->m[0][2];
        m.m[1][0] = -CAM->display->frame->m[1][0];
        m.m[1][1] = CAM->display->frame->m[1][1];
        m.m[1][2] = -CAM->display->frame->m[1][2];
        m.m[2][0] = CAM->display->frame->m[2][0];
        m.m[2][1] = -CAM->display->frame->m[2][1];
        m.m[2][2] = CAM->display->frame->m[2][2];
        x.vx = m.m[0][0];
        x.vy = m.m[1][0];
        x.vz = m.m[2][0];
        fwd.vx = -x.vz;
        fwd.vy = 0;
        fwd.vz = x.vx;
    } else {
        GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_ANGLE], angle);
        EGSGeometry_AngleToVectorYX(&angle, &fwd);
    }
    if (fwd.vy != 0) {
        fwd.vy = 0;
        GTEMath_VectorNormal(&fwd, &fwd);
    }
    side.vx = fwd.vz;
    side.vy = 0;
    side.vz = -fwd.vx;
    ps = &side.vx;
    ps[0] = EGSMathFIXMul(side.vx, v->vx);
    ps[1] = EGSMathFIXMul(side.vy, v->vx);
    ps[2] = EGSMathFIXMul(side.vz, v->vx);
    up = v->vy;
    pf = &fwd.vx;
    pf[0] = EGSMathFIXMul(fwd.vx, v->vz);
    pf[1] = EGSMathFIXMul(fwd.vy, v->vz);
    pf[2] = EGSMathFIXMul(fwd.vz, v->vz);
    out->vx = 0;
    out->vy = 0;
    out->vz = 0;
    out->vx += side.vx;
    out->vy += side.vy;
    out->vz += side.vz;
    out->vy += up;
    out->vx += fwd.vx;
    out->vy += fwd.vy;
    out->vz += fwd.vz;
}

/* CAMERA_MOVE_LEAD_OFFSET (camera-relative) into world space: mGameCam.leadOffset. */
void GameCameraUpdateLeadOffset(void) {
    VECTOR32 v;
    Camera *cam = CAM;

    GAMECAM_MOVE_CURRENT(cam->move[CAMERA_MOVE_LEAD_OFFSET], v);
    GameCameraRelativeToWorld(&v, &mGameCam.leadOffset, cam);
}


static inline void iVecSet(VECTOR32 *out, s32 x, s32 y, s32 z) {
    out->vx = x;
    out->vy = y;
    out->vz = z;
}

/* Switches the camera to a mode: its view (offsets, distance, fov, angle limits and
 * springs), lead/watch frames and, for scripted modes, the script placement. */
#ifdef NON_MATCHING
static const VECTOR32 mGameCamMaskY = { 0, 1, 0, 0 };
/* the eye springs at 3/4 the gain across (x/z) outside the look/aim/sniper views */
static const VECTOR32 mGameCamGainScale = { 0xC00, 0x1000, 0xC00, 0 };

/* The lead frame's facing direction (column 2), y up. */
static inline void iLeadFacing(GameCamModeInfo *info, VECTOR32 *out) {
    out->vx = info->leadFrame->m[0][2];
    out->vy = info->leadFrame->m[1][2];
    out->vz = info->leadFrame->m[2][2];
    out->vy = -out->vy;
}

/* The gobj's display frame, if it has one. */
#define GOBJ_FRAME(gobj, out)                     \
    if ((gobj) != NULL && (gobj)->anim != NULL) { \
        (out) = (gobj)->anim->frame;              \
    }

/* Scales a positive gain component by a 20.12 factor. */
#define GAIN_SCALE(g, s)        \
    if ((g) > 0) {              \
        (g) = FIX12((g) * (s)); \
    }

s32 GameCameraApplyMode(s32 mode, u8 on, s32 cut) {
    s32 oldMode = mGameCam.mode;
    GameCamModeInfo *info = &mGameCam.modes[mode];
    GameCamView *view = &mGameCam.views[info->view];
    VECTOR32 yawMaxVel = mGameCamZero;
    VECTOR32 mask = mGameCamZero;
    s32 distance = view->distance; /* the fixed script placements zero it for this call */
    VECTOR32 angleMaxAccel;
    VECTOR32 goal;
    VECTOR32 vec;
    VECTOR32 ones; /* also the current angle in the look modes */
    VECTOR32 dir;
    VECTOR32 lead;
    VECTOR32 *gainScale;
    VECTOR32 watch; /* the watch point's gain, max acceleration and max velocity: the x values */

    mask.vx = 1;
    mask.vy = 1;
    mask.vz = 1;
    mGameCam.scriptType = GAMECAM_SCRIPT_NONE;

    /* the view's yaw/pitch range */
    CAM->access.vec = view->angleMax;
    CAM->access.mask = mask;
    CAM->access.apply = 1;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_MAX);
    CAM->access.vec = view->angleMin;
    CAM->access.mask = mask;
    CAM->access.apply = 1;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_MIN);

    /* a position slot overrides the mode's lead position (and moves posFrame there) */
    if (mGameCam.slotList != NULL) {
        mGameCam.modes[mode].lead = ((GameCamSlot *)mGameCam.slotList->data)->pos;
        if (mGameCam.posFrame.pos.pad == 0) { /* pad: the real EGSFrame's hierarchy node */
            mGameCam.posFrame.pos.vx = mGameCam.modes[mode].lead.vx;
            mGameCam.posFrame.pos.vy = -mGameCam.modes[mode].lead.vy;
            mGameCam.posFrame.pos.vz = mGameCam.modes[mode].lead.vz;
        } else {
            EGSFrameSetPosition(&mGameCam.posFrame, 0, &mGameCam.modes[mode].lead);
        }
    }

    angleMaxAccel.vx = -1;
    angleMaxAccel.vy = -1;
    angleMaxAccel.vz = -1;
    switch (mode) {
    case GAMECAM_MODE_FIXED:
    case GAMECAM_MODE_INTERACTION:
        /* look from the fixed frame at the primary */
        info->leadFrame = mGameCam.fixedFrame;
        GOBJ_FRAME(mGameCam.primary, info->watchFrame);
        if (mode == GAMECAM_MODE_FIXED) {
            angleMaxAccel.vx = 0xB60B;
            angleMaxAccel.vy = 0xB60B;
            angleMaxAccel.vz = -1;
        }
        break;

    case GAMECAM_MODE_TARGET:
    case GAMECAM_MODE_SCRIPTED:
        /* follow the primary, watch the target */
        GOBJ_FRAME(mGameCam.primary, info->leadFrame);
        GOBJ_FRAME(mGameCam.target, info->watchFrame);
        angleMaxAccel.vx = 0xB60B;
        angleMaxAccel.vy = 0xB60B;
        angleMaxAccel.vz = -1;
        break;

    case GAMECAM_MODE_LOOK:
    case GAMECAM_MODE_AIM:
    case GAMECAM_MODE_SNIPER:
    case GAMECAM_MODE_GRENADE:
        /* from the primary, no watch frame: pitch from the view, yaw along its facing */
        GOBJ_FRAME(mGameCam.primary, info->leadFrame);
        info->watchFrame = NULL;
        mask.vx = 1;
        mask.vy = 0;
        mask.vz = 0;
        if (mode == GAMECAM_MODE_GRENADE) {
            goal.vx = view->angle.vx;
        } else {
            mask.vx = 1;
            mask.vy = 0;
            mask.vz = 0;
            GAMECAM_MOVE_CURRENT(CAM->move[CAMERA_MOVE_ANGLE], ones);
            /* the view's pitch only if the current one is close to it */
            if (ABS(view->angle.vx - ones.vx) <= 0x140) {
                goal.vx = view->angle.vx;
            } else {
                goal.vx = ones.vx;
            }
            iLeadFacing(info, &dir);
            lead.vy = ratan2(dir.vx, dir.vz);
            EGSGeometryFIX_VectorGetAngleFromXZPlane(&dir, &lead.vx);
            lead.vz = 0;
            goal.vy = lead.vy;
        }
        CAM->access.vec = goal;
        CAM->access.mask = mask;
        CAM->access.apply = 1;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_GOAL);
        break;

    case GAMECAM_MODE_DEATH:
        /* the placement GameCameraSetMode stored for the mode */
        mGameCam.scriptType = mGameCam.modes[mode].scriptType;
        mGameCam.primary = mGameCam.modes[mode].primary;
        mGameCam.target = mGameCam.modes[mode].target;
        lead = mGameCam.modes[mode].lead;
        goal = mGameCam.modes[mode].watch;
        mGameCam.cut = mGameCam.modes[mode].cut;
        switch (mGameCam.modes[mode].scriptType) {
        case GAMECAM_SCRIPT_FOLLOW:
            /* follow the primary, yaw/pitch along the watch direction */
            mGameCam.target = NULL;
            GOBJ_FRAME(mGameCam.primary, info->leadFrame);
            info->watchFrame = NULL;
            vec.vx = 1;
            vec.vy = 1;
            vec.vz = 0;
            CAM->access.vec = goal;
            CAM->access.mask = vec;
            CAM->access.apply = 1;
            CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET_DIRECTION, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_GOAL);
            break;
        case GAMECAM_SCRIPT_FIXED:
            /* look from lead at the primary */
            mGameCam.target = NULL;
            info->leadFrame = &mGameCam.posFrame;
            GOBJ_FRAME(mGameCam.primary, info->watchFrame);
            EGSFrameSetPosition(&mGameCam.posFrame, 0, &lead);
            view->distance = 0;
            break;
        case GAMECAM_SCRIPT_HOLD:
            /* stand at lead, looking along the watch direction */
            mGameCam.primary = NULL;
            mGameCam.target = NULL;
            info->leadFrame = &mGameCam.posFrame;
            info->watchFrame = NULL;
            EGSFrameSetPosition(&mGameCam.posFrame, 0, &lead);
            vec.vx = 1;
            vec.vy = 1;
            vec.vz = 0;
            CAM->access.vec = goal;
            CAM->access.mask = vec;
            CAM->access.apply = 1;
            CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET_DIRECTION, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_GOAL);
            view->distance = 0;
            break;
        case GAMECAM_SCRIPT_ORBIT:
            mGameCam.target = NULL;
            GOBJ_FRAME(mGameCam.primary, info->leadFrame);
            info->watchFrame = NULL;
            break;
        }
        break;

    case GAMECAM_MODE_FIXED_DIRECTION:
        /* keep the camera's current yaw */
        vec = mGameCamMaskY;
        CameraAccessFrameInfo(CAM, CAMERA_ACCESS_GET, CAMERA_FRAME_SELF, CAMERA_FRAME_FIELD_ANGLE);
        goal = CAM->access.vec;
        CAM->access.vec = goal;
        CAM->access.mask = vec;
        CAM->access.apply = 1;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_GOAL);
        /* fall through */
    default:
        /* follow and watch the primary */
        GOBJ_FRAME(mGameCam.primary, info->leadFrame);
        info->watchFrame = info->leadFrame;
        if (mode == GAMECAM_MODE_HANG || mode == GAMECAM_MODE_ELEVATOR) {
            /* pitch from the view */
            mask.vx = 1;
            mask.vy = 0;
            mask.vz = 0;
            CAM->access.vec = view->angle;
            CAM->access.mask = mask;
            CAM->access.apply = 1;
            CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_GOAL);
            if (mode == GAMECAM_MODE_HANG) {
                angleMaxAccel.vx = -1;
                angleMaxAccel.vy = 0x38E38;
                angleMaxAccel.vz = -1;
            }
        } else {
            angleMaxAccel.vx = 0xB60B;
            angleMaxAccel.vy = -1;
            angleMaxAccel.vz = -1;
        }
        break;

    case GAMECAM_MODE_SNAP_TO_WALL:
        break;
    }

    mask.vx = 1;
    mask.vy = 1;
    mask.vz = 0;
    CAM->access.vec = angleMaxAccel;
    CAM->access.mask = mask;
    CAM->access.apply = 1;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_MAX_ACCEL);

    mGameCam.mode = mode;
    CameraSetLeadFrame(CAM, info->leadFrame, &view->lead);
    CameraSetWatchFrame(CAM, info->watchFrame, &view->watch);

    /* the view's goals; coming out of a script camera they apply at once */
    mask.vx = 1;
    mask.vy = 1;
    mask.vz = 1;
    CAM->access.vec = view->offset;
    CAM->access.mask = mask;
    CAM->access.apply = 1;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_LEAD_OFFSET, CAMERA_MOVE_FIELD_GOAL);
    if (oldMode == GAMECAM_MODE_SCRIPTED) {
        CAM->access.vec = view->offset;
        CAM->access.mask = mask;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_LEAD_OFFSET, CAMERA_MOVE_FIELD_CURRENT);
    }
    mask.vx = 1;
    mask.vy = 1;
    mask.vz = 1;
    CAM->access.vec = view->angle;
    CAM->access.mask = mask;
    CAM->access.apply = 1;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_VIEW_ANGLE, CAMERA_MOVE_FIELD_GOAL);
    if (oldMode == GAMECAM_MODE_SCRIPTED) {
        CAM->access.vec = view->angle;
        CAM->access.mask = mask;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_VIEW_ANGLE, CAMERA_MOVE_FIELD_CURRENT);
    }
    CAM->access.vec.vx = view->distance;
    CAM->access.apply = 1;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_DISTANCE, CAMERA_MOVE_FIELD_GOAL);
    if (oldMode == GAMECAM_MODE_SCRIPTED) {
        CAM->access.vec.vx = view->distance;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_DISTANCE, CAMERA_MOVE_FIELD_CURRENT);
    }
    if (view->fov >= 0) {
        CAM->access.vec.vx = view->fov;
        CAM->access.apply = 1;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_GOAL);
    }

    /* yaw speed limit */
    yawMaxVel.vy = view->yawMaxVel;
    mask.vx = 0;
    mask.vy = 1;
    mask.vz = 0;
    CAM->access.vec = yawMaxVel;
    CAM->access.mask = mask;
    CAM->access.apply = 1;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_MAX_VEL);

    /* springs: position and eye per axis (the eye's gain scaled), the watch point with
     * the x values on every axis */
    mask.vx = 1;
    mask.vy = 1;
    mask.vz = 1;
    goal = mGameCamGainScale;
    if (mode == GAMECAM_MODE_AIM || mode == GAMECAM_MODE_SNIPER || mode == GAMECAM_MODE_LOOK) {
        gainScale = NULL;
    } else {
        gainScale = &goal;
    }
    iVecSet(&watch, view->spring.gain.vx, view->spring.maxAccel.vx, view->spring.maxVel.vx);

    if (&view->spring.gain != NULL) {
        CAM->access.vec = view->spring.gain;
        CAM->access.mask = mask;
        CAM->access.apply = 1;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_POS, CAMERA_MOVE_FIELD_GAIN);
        vec = view->spring.gain;
        if (gainScale != NULL) {
            GAIN_SCALE(vec.vx, gainScale->vx);
            GAIN_SCALE(vec.vy, gainScale->vy);
            GAIN_SCALE(vec.vz, gainScale->vz);
        }
        CAM->access.vec = vec;
        CAM->access.mask = mask;
        CAM->access.apply = 1;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_EYE, CAMERA_MOVE_FIELD_GAIN);
    }
    ones = mGameCamOnes;
    vec.vx = watch.vx;
    vec.vy = watch.vx;
    vec.vz = watch.vx;
    CAM->access.vec = vec;
    CAM->access.mask = ones;
    CAM->access.apply = 1;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_WATCH, CAMERA_MOVE_FIELD_GAIN);

    if (&view->spring.maxAccel != NULL) {
        CAM->access.vec = view->spring.maxAccel;
        CAM->access.mask = mask;
        CAM->access.apply = 1;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_POS, CAMERA_MOVE_FIELD_MAX_ACCEL);
        CAM->access.vec = view->spring.maxAccel;
        CAM->access.mask = mask;
        CAM->access.apply = 1;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_EYE, CAMERA_MOVE_FIELD_MAX_ACCEL);
    }
    ones = mGameCamOnes;
    vec.vx = watch.vy;
    vec.vy = watch.vy;
    vec.vz = watch.vy;
    CAM->access.vec = vec;
    CAM->access.mask = ones;
    CAM->access.apply = 1;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_WATCH, CAMERA_MOVE_FIELD_MAX_ACCEL);

    if (&view->spring.maxVel != NULL) {
        CAM->access.vec = view->spring.maxVel;
        CAM->access.mask = mask;
        CAM->access.apply = 1;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_POS, CAMERA_MOVE_FIELD_MAX_VEL);
        CAM->access.vec = view->spring.maxVel;
        CAM->access.mask = mask;
        CAM->access.apply = 1;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_EYE, CAMERA_MOVE_FIELD_MAX_VEL);
    }
    ones = mGameCamOnes;
    vec.vx = watch.vz;
    vec.vy = watch.vz;
    vec.vz = watch.vz;
    CAM->access.vec = vec;
    CAM->access.mask = ones;
    CAM->access.apply = 1;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_WATCH, CAMERA_MOVE_FIELD_MAX_VEL);

    if ((u8)cut == 1) {
        GameCameraRequestCut();
    }
    view->distance = distance;
    return 1;
}
#else
INCLUDE_ASM("asm/main/nonmatchings/gamecam", GameCameraApplyMode);
#endif

/* Turns a mode on or off; returns 1 with the highest active mode's slot in *top when
 * mode is (or was) the one that counts. */
u8 GameCameraUpdateModeMask(s32 mode, u8 on, u8 *cut, s32 *top) {
    s32 i;

    if (!on) {
        if (!(mGameCam.modeMask & (1 << mode))) {
            return 0;
        }
        mGameCam.modeMask &= ~(1 << mode);
    } else {
        mGameCam.modeMask |= 1 << mode;
    }
    for (i = GAMECAM_MODE_COUNT - 1; i >= 0; i--) {
        if (mGameCam.modeMask & (1 << i)) {
            if (mode < i) {
                return 0;
            }
            *top = mGameCam.modeSlots[i];
            return 1;
        }
    }
    return 0;
}

/* Turns a mode's joystick request on or off and applies the highest one requested. */
s32 GameCameraUpdateJoystickMode(s32 mode, u8 on) {
    s32 bit = mGameCam.modeJoystick[mode];
    s32 i;

    if (!on) {
        if (!(mGameCam.joystickMask & (1 << bit))) {
            return 0;
        }
        mGameCam.joystickMask &= ~(1 << bit);
    } else {
        mGameCam.joystickMask |= 1 << bit;
    }
    for (i = GAMECAM_MODE_COUNT - 1; i >= 0; i--) {
        if (mGameCam.joystickMask & (1 << i)) {
            GameSysJoystickSetMode(mGameCam.joystickModes[i]);
            mGameCam.joystickMode = mGameCam.joystickModes[i];
            return 1;
        }
    }
    GameSysJoystickSetMode(GAMECAM_JOYSTICK_MODE_DEFAULT);
    mGameCam.joystickMode = GAMECAM_JOYSTICK_MODE_DEFAULT;
    return 1;
}

s32 GameCameraGetMode(void) {
    return mGameCam.mode;
}

u8 GameCameraCheckMode(s32 mode) {
    return mGameCam.mode == mode;
}

s32 GameCameraGetAction(void) {
    return mGameCam.action;
}

s32 GameCameraCheckAction(s32 action) {
    return mGameCam.action == action;
}

void GameCameraSetAction(s32 action) {
    mGameCam.action = action;
}

s32 GameCameraCheckJoystickMode(s32 mode) {
    return mGameCam.joystickMode == mode;
}

s32 GameCameraSetModeDefault(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_DEFAULT;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeFixedDirection(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_FIXED_DIRECTION;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeFollowAndWatch(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_FOLLOW_AND_WATCH;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeGetBehind(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_GET_BEHIND;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeSnapToWall(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_SNAP_TO_WALL;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeHang(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_HANG;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeWaist(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_WAIST;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeHead(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_HEAD;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeStrafe(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_STRAFE;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeTarget(u8 on, Gobj *primary, Gobj *target, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_TARGET;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        if (target != NULL) {
            mGameCam.target = target;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeFirstPerson(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_FIRST_PERSON;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeRail(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_RAIL;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeElevator(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_ELEVATOR;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeFixed(u8 on, Gobj *primary, VECTOR32 *pos, GameCamSlot *slot, u8 cutRequest) {
    u8 cut;
    s32 top;
    s32 mode = GAMECAM_MODE_FIXED;

    cut = cutRequest;
    if (GameCameraSlotUpdate(&on, mode, pos, slot)) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        if (pos != NULL) {
            EGSFrameSetPosition(&mGameCam.posFrame, 0, pos);
        } else {
            VECTOR32 v;

            v.vx = CAM->display->frame->pos.vx;
            v.vy = CAM->display->frame->pos.vy;
            v.vz = CAM->display->frame->pos.vz;
            v.vy = -v.vy;
            EGSFrameSetPosition(&mGameCam.posFrame, 0, &v);
        }
        mGameCam.fixedFrame = &mGameCam.posFrame;
        if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
            GameCameraApplyMode(top, on, cut);
        }
        GameCameraUpdateJoystickMode(mode, on);
    }
    return 1;
}

s32 GameCameraSetModeLook(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_LOOK;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeAim(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_AIM;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeSniper(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_SNIPER;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

s32 GameCameraSetModeGrenade(u8 on, Gobj *primary, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_GRENADE;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
    return 1;
}

void GameCameraSetModeInteraction(u8 on, Gobj *primary, VECTOR32 *pos, GameCamSlot *slot, u8 cutRequest) {
    u8 cut;
    s32 top;
    s32 mode = GAMECAM_MODE_INTERACTION;

    cut = cutRequest;
    if (GameCameraSlotUpdate(&on, mode, pos, slot)) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        if (pos != NULL) {
            EGSFrameSetPosition(&mGameCam.posFrame, 0, pos);
        } else {
            VECTOR32 v;

            v.vx = CAM->display->frame->pos.vx;
            v.vy = CAM->display->frame->pos.vy;
            v.vz = CAM->display->frame->pos.vz;
            v.vy = -v.vy;
            EGSFrameSetPosition(&mGameCam.posFrame, 0, &v);
        }
        mGameCam.fixedFrame = &mGameCam.posFrame;
        if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
            GameCameraApplyMode(top, on, cut);
        }
        GameCameraUpdateJoystickMode(mode, on);
    }
}

void GameCameraSetModeScripted(u8 on, Gobj *primary, Gobj *target, u8 cutRequest) {
    u8 cut = cutRequest;
    s32 top;
    s32 mode = GAMECAM_MODE_SCRIPTED;

    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        if (primary != NULL) {
            mGameCam.primary = primary;
        }
        if (target != NULL) {
            mGameCam.target = target;
        }
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
}

void GameCameraModeSetScript(s32 idx, s32 scriptType, Gobj *primary, Gobj *target, VECTOR32 *lead, VECTOR32 *watch, u8 cut) {
    mGameCam.modes[idx].scriptType = scriptType;
    if (primary) {
        mGameCam.modes[idx].primary = primary;
    }
    if (target) {
        mGameCam.modes[idx].target = target;
    }
    if (lead != NULL) {
        mGameCam.modes[idx].lead = *lead;
    }
    if (watch != NULL) {
        mGameCam.modes[idx].watch = *watch;
    }
    mGameCam.modes[idx].cut = cut;
}

void GameCameraSetMode(s32 mode, s32 scriptType, Gobj *primary, Gobj *target, VECTOR32 *lead, VECTOR32 *watch, GameCamSlot *slot, u8 on, u8 cut) {
    s32 top;

    if (scriptType == GAMECAM_SCRIPT_FIXED && !GameCameraSlotUpdate(&on, mode, lead, slot)) {
        return;
    }
    GameCameraModeSetScript(mGameCam.modeSlots[mode], scriptType, primary, target, lead, watch, cut);
    if (GameCameraUpdateModeMask(mode, on, &cut, &top) == 1) {
        GameCameraApplyMode(top, on, cut);
    }
    GameCameraUpdateJoystickMode(mode, on);
}

void GameCameraSetModeDeath(u8 on, s32 scriptType, Gobj *primary, Gobj *target, VECTOR32 *lead, VECTOR32 *watch, GameCamSlot *slot, u8 cut) {
    GameCameraSetMode(GAMECAM_MODE_DEATH, scriptType, primary, target, lead, watch, slot, on, cut);
}

void GameCameraResetModeToDefault(u8 cut) {
    s32 i;

    for (i = GAMECAM_MODE_DEFAULT + 1; i < GAMECAM_MODE_COUNT; i++) {
        GameCameraSetMode(i, GAMECAM_SCRIPT_NONE, NULL, NULL, NULL, NULL, NULL, 0, cut);
    }
    EGSListFlush(&mGameCam.slotList);
    GameCameraSetMode(GAMECAM_MODE_DEFAULT, GAMECAM_SCRIPT_NONE, NULL, NULL, NULL, NULL, NULL, 1, cut);
    mGameCam.action = GAMECAM_ACTION_NONE;
}

/* Camera mode hooks (mGameCamCameraMode) */
u8 GameCameraModeInit(Camera *cam) {
    return 1;
}

/* A frame's position, y up. */
static inline void iFramePos(EGSFrame *frame, VECTOR32 *out) {
    out->vx = frame->pos.vx;
    out->vy = frame->pos.vy;
    out->vz = frame->pos.vz;
    out->vy = -out->vy;
}


/* Height of a frame above ground. */
static inline s32 iFrameHeight(EGSFrame *frame, s32 ground, VECTOR32 *pos) {
    iFramePos(frame, pos);
    return pos->vy - ground;
}

/* Re-reads the default lead/watch offsets for the camera's primary and target, lifting them for short objects. */
void GameCameraUpdateLeadAndWatchOffsets(void) {
    VECTOR32 pos;
    VECTOR32 offset;
    EGSFrame *frames[2];
    Gobj *gobj;
    EGSFrame *frame;
    s32 i;
    s32 height;

    frames[0] = NULL;
    frames[1] = NULL;
    CameraAccessFrameInfo(CAM, CAMERA_ACCESS_GET, CAMERA_FRAME_LEAD, CAMERA_FRAME_FIELD_FRAME);
    frames[0] = CAM->access.frame;
    CameraAccessFrameInfo(CAM, CAMERA_ACCESS_GET, CAMERA_FRAME_WATCH, CAMERA_FRAME_FIELD_FRAME);
    gobj = NULL;
    frames[1] = CAM->access.frame;
    for (i = 0; i < 2; i++) {
        switch (i) {
        case 0:
            gobj = mGameCam.primary;
            break;
        case 1:
            gobj = mGameCam.target;
            break;
        }
        if (gobj == NULL) {
            continue;
        }
        frame = gobj->anim->frame;
        if (frame != frames[0] && frame != frames[1]) {
            continue;
        }
        if (gobj->move == NULL || (u8)(gobj->npcState - 1) >= 2) {
            continue;
        }
        if (frame == frames[0]) {
            GameCameraModeGetDefaultLeadOffset(mGameCam.mode, &offset);
        } else {
            GameCameraModeGetDefaultWatchOffset(mGameCam.mode, &offset);
        }
        if (!GameCameraCheckMode(GAMECAM_MODE_LOOK) && !GameCameraCheckMode(GAMECAM_MODE_AIM) && !GameCameraCheckMode(GAMECAM_MODE_SNIPER) &&
            !GameCameraCheckMode(GAMECAM_MODE_FIRST_PERSON) &&
            !(gobj != NULL && gobj->move != NULL && gobj->move->coll != NULL && *(s32 *)gobj->move->coll == 1) &&
            gobj->move->unk100[8]) {
            if (gobj == NULL || gobj->move == NULL || gobj->move->coll == NULL) {
                height = iFrameHeight(frame, gobj->move->unk12C, &pos);
                if (height < 0xEA) {
                    offset.vy = offset.vy - (height - 0x69);
                }
            } else {
                iFramePos(frame, &pos);
                height = pos.vy - FriendlyGobjGetReferenceY(gobj, 1);
                if (i == 0 && mGameCam.mode == GAMECAM_MODE_DEATH && mGameCam.scriptType != GAMECAM_SCRIPT_ORBIT) {
                    offset.vy -= 0x20;
                } else if (height < 0xEA) {
                    offset.vy = offset.vy - (height - 0x69);
                }
            }
        }
        if (frame == frames[0]) {
            CAM->lead.offset = offset;
        } else {
            CAM->watch.offset = offset;
        }
    }
}

/* Leftover of a removed computation; the frame keeps an outgoing-argument area. */
void GameCameraApplyPitch(VECTOR32 *pos) {
    u8 args[0x10];
    VECTOR32 in;
    VECTOR32 out;
    u8 unused[0x48];

    in = *pos;
    GAMECAM_MOVE_CURRENT(CAM->move[CAMERA_MOVE_VIEW_ANGLE], out);
    pos->vx = out.vx;
}

/* Camera angle: aims along the lead->watch line, easing toward it within a dead zone
 * scaled by the fov. The fov fetch copies a whole vector into one word (as the
 * original does, spilling over the saved registers above it). 'up' doubles as the
 * delta in the pitch arms (keeps it in v1, as the original allocates it). */
s32 GameCameraUpdateAngle(void) {
    VECTOR32 dir;
    VECTOR32 angle;
    VECTOR32 scale;
    EGSFrame *frames[2];
    VECTOR32 at;
    VECTOR32 from;
    VECTOR32 eye;
    VECTOR32 cur;
    VECTOR32 diff;
    s32 fov;
    s32 lim;
    s32 down;
    s32 up;

    angle = mGameCamZero;
    scale = mGameCamZero;
    CameraAccessFrameInfo(CAM, CAMERA_ACCESS_GET, CAMERA_FRAME_LEAD, CAMERA_FRAME_FIELD_FRAME);
    frames[0] = CAM->access.frame;
    CameraAccessFrameInfo(CAM, CAMERA_ACCESS_GET, CAMERA_FRAME_WATCH, CAMERA_FRAME_FIELD_FRAME);
    frames[1] = CAM->access.frame;
    if (frames[1] != NULL) {
        if ((GameCameraCheckMode(GAMECAM_MODE_DEFAULT) || GameCameraCheckMode(GAMECAM_MODE_FIXED_DIRECTION) || GameCameraCheckMode(GAMECAM_MODE_FOLLOW_AND_WATCH) ||
             GameCameraCheckMode(GAMECAM_MODE_GET_BEHIND) || GameCameraCheckMode(GAMECAM_MODE_STRAFE)) &&
            mGameCam.action == GAMECAM_ACTION_GET_BEHIND) {
            goto aim_lead;
        }
        if ((u32)mGameCam.mode <= GAMECAM_MODE_FIXED_DIRECTION || mGameCam.mode == GAMECAM_MODE_STRAFE || mGameCam.scriptType == GAMECAM_SCRIPT_HOLD ||
            mGameCam.scriptType == GAMECAM_SCRIPT_FOLLOW) {
            GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_ANGLE], angle);
            scale.vx = 1;
            scale.vy = 1;
            scale.vz = 0;
            GameCameraApplyPitch(&angle);
        } else if (frames[0] == frames[1] || mGameCam.mode == GAMECAM_MODE_SNAP_TO_WALL) {
            if (mGameCam.mode == GAMECAM_MODE_FOLLOW_AND_WATCH) {
                at.vx = CAM->display->frame->pos.vx;
                at.vy = CAM->display->frame->pos.vy;
                at.vz = CAM->display->frame->pos.vz;
                at.vy = -at.vy;
                CameraAccessFrameInfo(CAM, CAMERA_ACCESS_GET, CAMERA_FRAME_LEAD, CAMERA_FRAME_FIELD_POS);
                from = CAM->access.vec;
                from.vx += mGameCam.leadOffset.vx;
                from.vy += mGameCam.leadOffset.vy;
                from.vz += mGameCam.leadOffset.vz;
                dir.vx = from.vx - at.vx;
                dir.vy = from.vy - at.vy;
                dir.vz = from.vz - at.vz;
            } else {
            aim_lead:
                CameraAccessFrameInfo(CAM, CAMERA_ACCESS_GET, CAMERA_FRAME_LEAD, CAMERA_FRAME_FIELD_ORIENTATION);
                dir = CAM->access.vec;
            }
            angle.vy = ratan2(dir.vx, dir.vz);
            EGSGeometryINT_VectorGetAngleFromXZPlane(&dir, &angle);
            angle.vz = 0;
            scale.vx = 1;
            scale.vy = 1;
            scale.vz = 0;
            GameCameraApplyPitch(&angle);
        } else {
            CameraAccessFrameInfo(CAM, CAMERA_ACCESS_GET, CAMERA_FRAME_WATCH, CAMERA_FRAME_FIELD_POS);
            at = CAM->access.vec;
            if (!mGameCam.cut) {
                GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_EYE], eye);
            } else {
                CameraAccessFrameInfo(CAM, CAMERA_ACCESS_GET, CAMERA_FRAME_LEAD, CAMERA_FRAME_FIELD_POS);
                eye = CAM->access.vec;
            }
            dir.vx = at.vx - eye.vx;
            dir.vz = at.vz - eye.vz;
            dir.vy = at.vy - eye.vy;
            angle.vy = ratan2(dir.vx, dir.vz);
            EGSGeometryINT_VectorGetAngleFromXZPlane(&dir, &angle);
            angle.vz = 0;
            GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_ANGLE], cur);
            diff.vx = angle.vx - cur.vx;
            if (diff.vx > 0x800) {
                diff.vx -= 0x1000;
            } else if (diff.vx < -0x800) {
                diff.vx += 0x1000;
            }
            diff.vy = angle.vy - cur.vy;
            if (diff.vy > 0x800) {
                diff.vy -= 0x1000;
            } else if (diff.vy < -0x800) {
                diff.vy += 0x1000;
            }
            diff.vz = angle.vz - cur.vz;
            if (diff.vz > 0x800) {
                diff.vz -= 0x1000;
            } else if (diff.vz < -0x800) {
                diff.vz += 0x1000;
            }
            if (CAM->move[CAMERA_MOVE_FOV].type == CAMERA_VALUE_SCALAR) {
                fov = CAM->move[CAMERA_MOVE_FOV].goal.vx;
            } else {
                *(VECTOR32 *)&fov = CAM->move[CAMERA_MOVE_FOV].goal;
            }
            if (mGameCam.mode == GAMECAM_MODE_FIXED || mGameCam.mode == GAMECAM_MODE_SCRIPTED) {
                lim = 0;
            } else if (mGameCam.mode == GAMECAM_MODE_DEATH) {
                lim = fov * 7 / 50;
            } else if (mGameCam.mode != GAMECAM_MODE_TARGET) {
                lim = 0;
            } else {
                lim = fov * 3 / 8;
            }
            if (diff.vy >= lim) {
                angle.vy = cur.vy + (diff.vy - lim);
            } else if (diff.vy <= -lim) {
                angle.vy = cur.vy + (diff.vy + lim);
            } else {
                angle.vy = cur.vy;
            }
            if (mGameCam.mode == GAMECAM_MODE_SCRIPTED || mGameCam.mode == GAMECAM_MODE_DEATH) {
                up = 0;
                down = 0;
            } else {
                s32 neg = -fov;

                up = neg * 3 / 64;
                down = neg / 8;
            }
            if (diff.vx >= up) {
                up = diff.vx - up;
                angle.vx = cur.vx + up;
            } else if (diff.vx <= down) {
                up = diff.vx - down;
                angle.vx = cur.vx + up;
            } else {
                angle.vx = cur.vx;
            }
            scale.vx = 1;
            scale.vy = 1;
            scale.vz = 0;
        }
        CAM->access.vec = angle;
    } else if (mGameCam.scriptType == GAMECAM_SCRIPT_HOLD) {
        GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_ANGLE], angle);
        scale.vx = 1;
        scale.vy = 1;
        scale.vz = 0;
        CAM->access.vec = angle;
    } else if (mGameCam.scriptType == GAMECAM_SCRIPT_ORBIT) {
        GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_ANGLE], angle);
        angle.vy += 0x22;
        GAMECAM_MOVE_CURRENT(CAM->move[CAMERA_MOVE_VIEW_ANGLE], cur);
        scale.vx = 1;
        scale.vy = 1;
        scale.vz = 0;
        angle.vx = cur.vx;
        CAM->access.vec = angle;
    } else {
        return 1;
    }
    CAM->access.mask = scale;
    CAM->access.apply = 0;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_GOAL);
    return 1;
}

/* As GameCameraApplyPitch: only the copy of a zero vector is left. */
void GameCameraUpdateStub(void) {
    u8 args[0x10];
    VECTOR32 v;
    u8 unused[0x50];

    v = mGameCamZero;
}

/* The view direction (third matrix column) for a camera angle. */
static inline void iAngleDir(VECTOR32 *angle, VECTOR32 *dir) {
    GOBJ_MATRIX m;
    GameCamSVec rot;

    rot.vx = -angle->vx;
    rot.vy = angle->vy;
    rot.vz = -angle->vz;
    RotMatrixYXZ(&rot, &m);
    m.m[0][1] = -m.m[0][1];
    m.m[1][2] = -m.m[1][2];
    m.m[1][0] = -m.m[1][0];
    m.m[2][1] = -m.m[2][1];
    dir->vx = m.m[0][2];
    dir->vy = m.m[1][2];
    dir->vz = m.m[2][2];
}

/* As in GameCameraModeUpdate, the distance fetch writes a whole vector over a single word. */
s32 GameCameraUpdatePosition(s32 unused) {
    VECTOR32 cur;
    VECTOR32 angle;
    VECTOR32 dir;
    VECTOR32 off;
    VECTOR32 eye;
    VECTOR32 scale;

    scale = mGameCamZero;
    GAMECAM_MOVE_CURRENT(CAM->move[CAMERA_MOVE_ANGLE], angle);
    iAngleDir(&angle, &dir);
    {
    s32 dist;

    if (CAM->move[CAMERA_MOVE_DISTANCE].type == CAMERA_VALUE_SCALAR) {
        dist = CAM->move[CAMERA_MOVE_DISTANCE].current.value.vx;
    } else {
        *(VECTOR32 *)&dist = CAM->move[CAMERA_MOVE_DISTANCE].current.value;
    }
    off.vx = EGSMathFIXMul(dir.vx, dist);
    off.vy = EGSMathFIXMul(dir.vy, dist);
    off.vz = EGSMathFIXMul(dir.vz, dist);
    }
    CameraAccessFrameInfo(CAM, CAMERA_ACCESS_GET, CAMERA_FRAME_LEAD, CAMERA_FRAME_FIELD_POS);
    cur = CAM->access.vec;
    cur.vx += mGameCam.leadOffset.vx;
    cur.vy += mGameCam.leadOffset.vy;
    cur.vz += mGameCam.leadOffset.vz;
    eye.vx = cur.vx - off.vx;
    eye.vy = cur.vy - off.vy;
    eye.vz = cur.vz - off.vz;
    if (mGameCam.mode == GAMECAM_MODE_HANG) {
        VECTOR32 p;
        VECTOR32 delta;
        s32 len;

        GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_POS], p);
        delta.vx = p.vx - eye.vx;
        delta.vy = p.vy - eye.vy;
        delta.vz = p.vz - eye.vz;
        EGSMath_VectorModulus(&delta, &len);
        if (len > 16) {
            GTEMath_VectorNormal(&delta, &delta);
            delta.vx = EGSMathFIXMul(delta.vx, 16);
            delta.vy = EGSMathFIXMul(delta.vy, 16);
            delta.vz = EGSMathFIXMul(delta.vz, 16);
            eye.vx += delta.vx;
            eye.vy += delta.vy;
            eye.vz += delta.vz;
        } else {
            eye = p;
        }
    }
    scale.vx = 1;
    scale.vy = 1;
    scale.vz = 1;
    CAM->access.vec = eye;
    CAM->access.mask = scale;
    CAM->access.apply = 0;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_POS, CAMERA_MOVE_FIELD_GOAL);
    return 1;
}

/* Aims the watch point (CAMERA_MOVE_WATCH) 0x2C0 ahead of the camera position. */
s32 GameCameraUpdateWatch(VECTOR32 *out) {
    VECTOR32 pos;
    VECTOR32 angle;
    VECTOR32 off;
    VECTOR32 scale;

    scale = mGameCamOnes;
    GAMECAM_MOVE_CURRENT(CAM->move[CAMERA_MOVE_ANGLE], angle);
    off.vx = 0;
    off.vy = 0;
    off.vz = 0x2C0;
    EGSGeometry_VectorRotateYXZ(&off, &angle, &off);
    GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_POS], pos);
    out->vx = pos.vx + off.vx;
    out->vy = pos.vy + off.vy;
    out->vz = pos.vz + off.vz;
    CAM->access.vec = *out;
    CAM->access.mask = scale;
    CAM->access.apply = 0;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_WATCH, CAMERA_MOVE_FIELD_GOAL);
    return 1;
}


/* Cut: snaps every camera parameter straight to its target. The scalar fetches copy a
 * whole vector into one word, as in GameCameraModeUpdate. */
void GameCameraCut(void) {
    VECTOR32 pos;
    VECTOR32 leadOffset;
    VECTOR32 angle;
    VECTOR32 viewAngle;
    VECTOR32 watch;
    VECTOR32 eye;
    VECTOR32 ones;
    s32 dist;
    s32 fov;

    if (CAM->move[CAMERA_MOVE_DISTANCE].type == CAMERA_VALUE_SCALAR) {
        dist = CAM->move[CAMERA_MOVE_DISTANCE].goal.vx;
    } else {
        *(VECTOR32 *)&dist = CAM->move[CAMERA_MOVE_DISTANCE].goal;
    }
    CAM->access.vec.vx = dist;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_DISTANCE, CAMERA_MOVE_FIELD_CURRENT);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_VIEW_ANGLE], viewAngle);
    CAM->access.vec = viewAngle;
    CAM->access.mask = ones;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_VIEW_ANGLE, CAMERA_MOVE_FIELD_CURRENT);
    GameCameraUpdateAngle();
    GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_ANGLE], angle);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    CAM->access.vec = angle;
    CAM->access.mask = ones;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_ANGLE, CAMERA_MOVE_FIELD_CURRENT);
    GameCameraUpdateStub();
    GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_LEAD_OFFSET], leadOffset);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    CAM->access.vec = leadOffset;
    CAM->access.mask = ones;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_LEAD_OFFSET, CAMERA_MOVE_FIELD_CURRENT);
    GameCameraUpdateLeadOffset();
    GameCameraUpdatePosition(0);
    GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_POS], pos);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    CAM->access.vec = pos;
    CAM->access.mask = ones;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_POS, CAMERA_MOVE_FIELD_CURRENT);
    GameCameraUpdateWatch(&watch);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    CAM->access.vec = watch;
    CAM->access.mask = ones;
    CAM->access.apply = 0;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_WATCH, CAMERA_MOVE_FIELD_GOAL);
    CAM->access.vec = watch;
    CAM->access.mask = ones;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_WATCH, CAMERA_MOVE_FIELD_CURRENT);
    SCRATCH_CALL0(GameCameraUpdateCollision);
    GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_EYE], eye);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    CAM->access.vec = eye;
    CAM->access.mask = ones;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_EYE, CAMERA_MOVE_FIELD_CURRENT);
    if (CAM->move[CAMERA_MOVE_FOV].type == CAMERA_VALUE_SCALAR) {
        fov = CAM->move[CAMERA_MOVE_FOV].goal.vx;
    } else {
        *(VECTOR32 *)&fov = CAM->move[CAMERA_MOVE_FOV].goal;
    }
    CAM->access.vec.vx = fov;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_CURRENT);
}

/* Every frame before the moves spring: sets this frame's goals (all at once on a cut). */
s32 GameCameraModePreUpdate(Camera *cam) {
    VECTOR32 pos;

    if (mGameCam.cut == 1) {
        GameCameraCut();
    } else {
        GameCameraUpdateAngle();
        GameCameraUpdateStub();
        GameCameraUpdateLeadOffset();
        GameCameraUpdatePosition(0);
        GameCameraUpdateWatch(&pos);
        SCRATCH_CALL0(GameCameraUpdateCollision);
    }
    if (mGameCam.action == GAMECAM_ACTION_AIM ||
        (mGameCam.collided && !GameCameraCheckMode(GAMECAM_MODE_LOOK) && !GameCameraCheckMode(GAMECAM_MODE_AIM) &&
         !GameCameraCheckMode(GAMECAM_MODE_SNIPER) && !GameCameraCheckMode(GAMECAM_MODE_FIRST_PERSON))) {
        VECTOR32 lo = { -1, 0, -1, 0 };
        VECTOR32 hi = { 1, 0, 1, 0 };

        CAM->access.vec = lo;
        CAM->access.mask = hi;
        CAM->access.apply = 0;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_POS, CAMERA_MOVE_FIELD_MAX_ACCEL);
        CAM->access.vec = lo;
        CAM->access.mask = hi;
        CAM->access.apply = 0;
        CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_EYE, CAMERA_MOVE_FIELD_MAX_ACCEL);
    }
    if (mGameCam.transitionTime != 0 && mGameCam.transitionTime > 0) {
        mGameCam.transitionTime--;
    }
    mGameCam.cut = 0;
    return 1;
}


/* Shake strength left at a distance from its source (none past 0xF00). */
#define SHAKE_FADE(dist) ((dist) + 0x100 <= 0x1000 ? 0xF00 - (dist) : 0)
/* Halves toward zero. */
#define SHAKE_HALF(x) ((x) >= 0 ? (x) >> 1 : -(-(x) >> 1))
/* out = sign of x (-1, 0, 1) */
#define SHAKE_SIGN(out, x) \
    {                       \
        s32 p_ = (x);       \
        s32 r_;             \
        if (p_ > 0) {       \
            r_ = 1;         \
        } else {            \
            r_ = p_ >> 31;  \
        }                   \
        out = r_;           \
    }

/* The distance block (|camera - shake source| per axis) is hand-written asm: the original
 * hoists the frame->pos.vz reloads above the abs(d.vy) branch and loads pos.vz at the block
 * top, neither of which cc1 2.7.2's sched1/sched2 produce from any C ordering. Outputs:
 * a.vx (t0), a.vy (a3), a.vz; the first swap and the rest stay C. */
/* Applies the active camera shakes to the display frame: each shake jitters along the
 * camera's right and side axes, fading with distance from its source frame, and the
 * total drives the pad's rumble. */
void GameCameraApplyShakes(void) {
    VECTOR32 pos;
    VECTOR32 offset;
    VECTOR32 right;
    VECTOR32 side;
    VECTOR32 alongRight;
    VECTOR32 alongSide;
    VECTOR32 amp;
    VECTOR32 base;
    VECTOR32 total;
    EGSListNode *node;
    EGSListNode *next;
    GameCamShake *shake;
    s32 len;
    u8 any;
    s32 v;
    s32 r;

    offset = mGameCamZero;
    pos.vx = CAM->display->frame->pos.vx;
    pos.vy = CAM->display->frame->pos.vy;
    pos.vz = CAM->display->frame->pos.vz;
    pos.vy = -pos.vy;
    any = 0;
    node = mGameCam.shakeList;
    if (node != NULL) {
        any = 1;
        do {
            shake = node->data;
            next = node->next;
            if (shake->magnitude == 0) {
                shake->axis.vx = EGSMathFIXMul(shake->axis.vx, 0xD99);
                shake->axis.vy = EGSMathFIXMul(shake->axis.vy, 0xD99);
                shake->axis.vz = EGSMathFIXMul(shake->axis.vz, 0xD99);
            }
            {
                GOBJ_MATRIX m;

                m.m[0][0] = CAM->display->frame->m[0][0];
                m.m[0][1] = -CAM->display->frame->m[0][1];
                m.m[0][2] = CAM->display->frame->m[0][2];
                m.m[1][0] = -CAM->display->frame->m[1][0];
                m.m[1][1] = CAM->display->frame->m[1][1];
                m.m[1][2] = -CAM->display->frame->m[1][2];
                m.m[2][0] = CAM->display->frame->m[2][0];
                m.m[2][1] = -CAM->display->frame->m[2][1];
                m.m[2][2] = CAM->display->frame->m[2][2];
                right.vx = m.m[0][0];
                right.vy = m.m[1][0];
                right.vz = m.m[2][0];
                side.vx = -m.m[2][0];
                side.vy = 0;
                side.vz = m.m[0][0];
            }
            amp.vx = mGameCam.shakeSign[0] * shake->axis.vx * (rand() % 4096) / 4096;
            amp.vy = mGameCam.shakeSign[1] * shake->axis.vy;
            amp.vz = mGameCam.shakeSign[2] * shake->axis.vz * (rand() % 4096) / 4096;
            base = amp;
            if (shake->frame != NULL) {
                VECTOR32 src;
                VECTOR32 unused;
                VECTOR32 d;
                VECTOR32 a;
                s32 t;
                s32 dist;

                register EGSFrame *fv __asm__("$2");
                register s32 ax __asm__("$8");
                register s32 ay __asm__("$7");
                s32 az;

                fv = shake->frame;
                __asm__ volatile(
                    ".set	noreorder\n\t"
                    "lw $5,0x14($2)\n\t"
                    "lw $2,0x10($29)\n\t"
                    "lw $6,0x18($29)\n\t"
                    "sw $5,0xA0($29)\n\t"
                    "lw $3,0x1C(%5)\n\t"
                    "subu $5,$5,$2\n\t"
                    "lw $4,0x18($3)\n\t"
                    "lw $3,0x14($29)\n\t"
                    "bgez $5,1f\n\t"
                    "addu $8,$5,$0\n\t"
                    "negu $8,$8\n"
                    "1:\n\t"
                    "sw $8,0xD0($29)\n\t"
                    "sw $4,0xA4($29)\n\t"
                    "negu $4,$4\n\t"
                    "lw $2,0x1C(%5)\n\t"
                    "subu $3,$4,$3\n\t"
                    "lw $2,0x1C($2)\n\t"
                    "bgez $3,2f\n\t"
                    "addu $7,$3,$0\n\t"
                    "negu $7,$7\n"
                    "2:\n\t"
                    "sw $7,0xD4($29)\n\t"
                    "sw $4,0xA4($29)\n\t"
                    "sw $5,0xC0($29)\n\t"
                    "sw $3,0xC4($29)\n\t"
                    "sw $2,0xA8($29)\n\t"
                    "subu $2,$2,$6\n\t"
                    "bgez $2,3f\n\t"
                    "addu %2,$2,$0\n\t"
                    "negu %2,%2\n"
                    "3:\n\t"
                    "sw $2,0xC8($29)\n\t"
                    ".set	reorder"
                    : "=&r"(ax), "=&r"(ay), "=&r"(az), "=r"(fv)
                    : "3"(fv), "r"(shake)
                    : "memory", "$4", "$5", "$6");
                a.vz = az;
                if (ax < ay) {
                    a.vx = ay;
                    a.vy = ax;
                }
                if (a.vx < a.vz) {
                    t = a.vx;
                    a.vx = a.vz;
                    a.vz = t;
                }
                dist = a.vx + ((a.vy + a.vz) >> 2);
                amp.vx = EGSMathFIXMul(amp.vx, SHAKE_FADE(dist));
                amp.vy = EGSMathFIXMul(amp.vy, SHAKE_FADE(dist));
                amp.vz = EGSMathFIXMul(amp.vz, SHAKE_FADE(dist));
            }
            alongRight.vx = EGSMathFIXMul(right.vx, amp.vx);
            alongRight.vy = EGSMathFIXMul(right.vy, amp.vx);
            alongRight.vz = EGSMathFIXMul(right.vz, amp.vx);
            alongRight.vx = SHAKE_HALF(alongRight.vx);
            alongRight.vy = SHAKE_HALF(alongRight.vy);
            alongRight.vz = SHAKE_HALF(alongRight.vz);
            if (alongRight.vx == 0 && base.vx > 0) {
                SHAKE_SIGN(alongRight.vx, right.vx * base.vx);
            }
            if (alongRight.vz == 0 && base.vx < 0) {
                SHAKE_SIGN(alongRight.vz, right.vz * base.vx);
            }
            alongSide.vx = EGSMathFIXMul(side.vx, amp.vz);
            alongSide.vy = EGSMathFIXMul(side.vy, amp.vz);
            alongSide.vz = EGSMathFIXMul(side.vz, amp.vz);
            alongSide.vx = SHAKE_HALF(alongSide.vx);
            alongSide.vy = SHAKE_HALF(alongSide.vy);
            alongSide.vz = SHAKE_HALF(alongSide.vz);
            if (alongSide.vx == 0 && base.vz < 0) {
                SHAKE_SIGN(alongSide.vx, right.vx * base.vz);
            }
            if (alongSide.vz == 0 && base.vz > 0) {
                SHAKE_SIGN(alongSide.vz, right.vz * base.vz);
            }
            total.vx = alongRight.vx + alongSide.vx;
            total.vy = alongRight.vy + alongSide.vy;
            total.vz = alongRight.vz + alongSide.vz;
            total.vy = SHAKE_HALF(amp.vy);
            if (total.vy == 0 && base.vy > 0) {
                total.vy = 1;
            }
            offset.vx += total.vx;
            offset.vy += total.vy;
            offset.vz += total.vz;
            if (shake->magnitude > 0) {
                shake->magnitude--;
            }
            if (shake->magnitude == 0 && shake->axis.vx == 0 && shake->axis.vy == 0 &&
                shake->axis.vz == 0) {
                shake->active = 0;
                EGSListRemove(&mGameCam.shakeList, node);
            }
            node = next;
        } while (node != NULL);
    }
    pos.vx += offset.vx;
    pos.vy += offset.vy;
    pos.vz += offset.vz;
    if (CAM->display->frame->pos.pad == 0) {
        CAM->display->frame->pos.vx = pos.vx;
        CAM->display->frame->pos.vy = -pos.vy;
        CAM->display->frame->pos.vz = pos.vz;
    } else {
        EGSFrameSetPosition(CAM->display->frame, 0, &pos);
    }
    if (any) {
        offset.vx = (offset.vx << 11) + (offset.vx << 9) + (offset.vx << 8);
        offset.vy = (offset.vy << 11) + (offset.vy << 9) + (offset.vy << 8);
        offset.vz = (offset.vz << 11) + (offset.vz << 9) + (offset.vz << 8);
        EGSMath_VectorModulus(&offset, &len);
        r = SquareRoot0(len);
        len = r;
        {
            u8 inRange = r < 0x100;

            if (!inRange || r >= 0x39) {
                v = inRange ? r : 0xFF;
            } else {
                v = 0x38;
            }
        }
        len = v;
        EGSDeviceControllerVibrate(1, (u8)v, 2);
    }
    mGameCam.shakeSign[0] = -mGameCam.shakeSign[0];
    mGameCam.shakeSign[1] = -mGameCam.shakeSign[1];
    mGameCam.shakeSign[2] = -mGameCam.shakeSign[2];
}

/* The fov fetch copies a whole vector into a single word (as the original does,
 * spilling over the saved registers above it); only the first word is used. */
s32 GameCameraModeUpdate(Camera *cam) {
    VECTOR32 pos;
    VECTOR32 eye;
    VECTOR32 at;
    VECTOR32 watch;
    VECTOR32 dir;
    s32 fov;
    EGSFrame *frame;

    if (cam->move[CAMERA_MOVE_FOV].type == CAMERA_VALUE_SCALAR) {
        fov = cam->move[CAMERA_MOVE_FOV].current.value.vx;
    } else {
        *(VECTOR32 *)&fov = cam->move[CAMERA_MOVE_FOV].current.value;
    }
    EGSCameraSetProjectionAngle(cam->display, fov);
    frame = cam->display->frame;
    GAMECAM_MOVE_CURRENT(cam->move[CAMERA_MOVE_POS], pos);
    GAMECAM_MOVE_CURRENT(cam->move[CAMERA_MOVE_EYE], eye);
    at = eye;
    EGSFrameSetPosition(frame, 0, &at);
    GAMECAM_MOVE_CURRENT(cam->move[CAMERA_MOVE_WATCH], watch);
    dir.vx = watch.vx - pos.vx;
    dir.vy = watch.vy - pos.vy;
    dir.vz = watch.vz - pos.vz;
    EGSFrameSetOrientation(frame, 0, &dir, 0);
    GameCameraApplyShakes();
    GameCameraScrimUpdate();
    return 1;
}

void GameCameraInit(void) {
    VECTOR32 pos = { 0, 0x180, 0, 0 };
    VECTOR32 angle = { 0, 0x800, 0, 0 };
    s32 i;
    s32 j;
    s32 k;
    s32 none;
    Camera *cam;

    mScriptCamActive = 0;
    CameraInit(CAM, NULL, &pos, &angle, rcos(0x19D) * 192 / rsin(0x19D), &mGameCameraRect, 0, 2400, &mGameCamCameraMode,
               &mGameCamModeParams, 0, 0);
    memset(&mGameCam, 0, sizeof(GameCamState));
    mGameCam.mode = GAMECAM_MODE_NONE;
    mGameCam.joystickMode = GAMECAM_JOYSTICK_MODE_DEFAULT;
    mGameCam.views = mGameCamViews;
    mGameCam.modes = mGameCamModeInfo;
    mGameCam.modeSlots = mGameCamModeSlots;
    mGameCam.modeJoystick = mGameCamModeJoystickBits;
    mGameCam.joystickModes = mGameCamJoystickModes;
    mGameCam.scriptType = GAMECAM_SCRIPT_NONE;
    mGameCam.action = GAMECAM_ACTION_NONE;
    mGameCam.modeMask = 0;
    mGameCam.joystickMask = 0;
    mGameCam.collision = 1;
    mGameCam.collided = 0;
    mGameCam.cut = 1;
    for (i = 0; i < GAMECAM_MODE_COUNT; i++) {
        mGameCam.modes[i].leadFrame = 0;
        mGameCam.modes[i].watchFrame = 0;
        mGameCam.modes[i].scriptType = 0;
        mGameCam.modes[i].primary = 0;
        mGameCam.modes[i].target = 0;
        mGameCam.modes[i].lead.vx = 0;
        mGameCam.modes[i].lead.vy = 0;
        mGameCam.modes[i].lead.vz = 0;
        mGameCam.modes[i].watch.vx = 0;
        mGameCam.modes[i].watch.vy = 0;
        mGameCam.modes[i].watch.vz = 0;
        mGameCam.modes[i].cut = 0;
    }
    mGameCam.scrimAnim = NULL;
    for (j = (GAMECAM_SHAKE_MAX - 1) * sizeof(GameCamShake); j >= 0; j -= sizeof(GameCamShake)) { /* byte offsets, as the original */
        ((GameCamShake *)((u8 *)mGameCam.shakes + j))->active = 0;
    }
    mGameCam.shakeList = NULL;
    mGameCam.shakeSign[0] = 1;
    mGameCam.shakeSign[1] = 1;
    mGameCam.shakeSign[2] = 1;
    mGameCam.transitionTime = 0;
    none = -1;
    for (k = (GAMECAM_SLOT_MAX - 1) * sizeof(GameCamSlot); k >= 0; k -= sizeof(GameCamSlot)) {
        ((GameCamSlot *)((u8 *)mGameCam.slots + k))->mode = none;
    }
    mGameCam.slotList = NULL;
    cam = CAM;
    cam->access.apply = 1;
    cam->access.vec.vx = 181;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_MIN);
    cam = CAM;
    cam->access.apply = 1;
    cam->access.vec.vx = 827;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_MAX);
}

void GameCameraActivate(on, primary)
    u8 on;
    Gobj *primary;
{
    if (on) {
        if (!primary) {
            if (!mGameCam.primary) {
                return;
            }
        } else {
            mGameCam.primary = primary;
        }
        if (mGameCam.mode == -1) {
            GameCameraSetModeDefault(1, primary, 1);
        }
    }
    CameraActivate(CAM, on);
}

void GameCameraDisplay(u8 on) {
    CameraDisplay(CAM, on);
}

void GameCameraActivateAndDisplay(u8 on) {
    GameCameraActivate(on);
    GameCameraDisplay(on);
}

void GameCameraRequestCut(void) {
    mGameCam.cut = 1;
}

void GameCameraRequestCutToBehind(void) {
    mGameCam.cut = 1;
    mGameCam.action = GAMECAM_ACTION_GET_BEHIND;
}

void GameCameraRequestGetBehind(void) {
    mGameCam.action = GAMECAM_ACTION_GET_BEHIND;
}

s32 GameCameraSetCollision(u8 on) {
    mGameCam.collision = on;
    return 1;
}

s32 GameCameraToggleCollision(void) {
    mGameCam.collision = mGameCam.collision != 1;
    return 1;
}

/* t = radius << 12 as its own statement loads radius before b's mflo; the q.vx store through a
 * pointer (a scalar store) slips into the next call's delay slot. */
void GameCamProbeHitPlane(GameCamProbe *probe) {
    VECTOR32 n;
    VECTOR32 v;
    VECTOR32 d;
    VECTOR32 m;
    VECTOR32 q;
    s32 a;
    s32 b;
    s32 c;
    s32 t;

    probe->hit = 0;
    n.vx = probe->poly->normal->vx;
    n.vy = probe->poly->normal->vy;
    n.vz = probe->poly->normal->vz;
    v.vx = FIX12(probe->vel.vx);
    v.vy = FIX12(probe->vel.vy);
    v.vz = FIX12(probe->vel.vz);
    iDot3(&v, &n, &a);
    a = -a;
    if (a < -0x54C0) {
        return;
    }
    d.vx = probe->pos.vx - probe->poly->verts[0]->vx;
    d.vy = probe->pos.vy - probe->poly->verts[0]->vy;
    d.vz = probe->pos.vz - probe->poly->verts[0]->vz;
    iDot3(&d, &n, &b);
    d.vx <<= 12;
    d.vy <<= 12;
    d.vz <<= 12;
    t = probe->radius << 12;
    if (b - a - t > probe->frontTolerance || b < -probe->backTolerance) {
        return;
    }
    probe->hit = 1;
    probe->dist = b;
    probe->approach = a;
    if (probe->slideLimit >= a) {
        m.vx = EGSMathFIXMul(n.vx, a - b);
        m.vy = EGSMathFIXMul(n.vy, a - b);
        m.vz = EGSMathFIXMul(n.vz, a - b);
        q.vx = probe->vel.vx + m.vx;
        q.vy = probe->vel.vy + m.vy;
        q.vz = probe->vel.vz + m.vz;
    } else {
        iFixDiv(b, a, &c);
        {
            s32 *qp = &q.vx;
            *qp = EGSMathFIXMul(probe->vel.vx, c);
        }
        q.vy = EGSMathFIXMul(probe->vel.vy, c);
        q.vz = EGSMathFIXMul(probe->vel.vz, c);
    }
    probe->contact.vx = d.vx + q.vx;
    probe->contact.vy = d.vy + q.vy;
    probe->contact.vz = d.vz + q.vz;
}

u8 GameCamPointInPoly2D(VECTOR32 *pos, GameCamPoly2D *outline, s32 radius) {
    VECTOR32 normal;
    VECTOR32 rel;
    s32 dot;
    s32 i;
    s32 next;
    s32 len;

    radius = FIX12(radius);
    for (i = 0; i < outline->count; i++) {
        next = i + 1;
        if (next == outline->count) {
            next = 0;
        }
        normal.vx = outline->v[i].vz - outline->v[next].vz;
        normal.vz = outline->v[next].vx - outline->v[i].vx;
        len = iApproxLength(normal.vx, normal.vz) > 1 ? iApproxLength(normal.vx, normal.vz) : 1;
        rel.vx = pos->vx - outline->v[i].vx;
        rel.vz = pos->vz - outline->v[i].vz;
        iDotXZ(&rel, &normal, &dot);
        if (radius * len < dot) {
            return 0;
        }
    }
    return 1;
}

u8 GameCamPointInPoly(VECTOR32 *pos, GameCamPoly *poly, s32 radius) {
    VECTOR32 p;
    GameCamPoly2D o;
    s32 ax;
    s32 ay;
    s32 az;
    s32 m;
    s32 i;

    ax = abs(poly->normal->vx);
    ay = abs(poly->normal->vy);
    az = abs(poly->normal->vz);
    m = MAX(ax, MAX(ay, az));
    o.count = poly->count;
    if (m == ax) {
        if (poly->normal->vx < 0) {
            p.vx = FIX12(pos->vy);
            p.vz = FIX12(pos->vz);
            o.v[0].vx = 0;
            o.v[0].vz = 0;
            for (i = 1; i < poly->count; i++) {
                o.v[i].vx = poly->verts[i]->vy - poly->verts[0]->vy;
                o.v[i].vz = poly->verts[i]->vz - poly->verts[0]->vz;
            }
        } else {
            p.vx = -FIX12(pos->vy);
            p.vz = FIX12(pos->vz);
            o.v[0].vx = 0;
            o.v[0].vz = 0;
            for (i = 1; i < poly->count; i++) {
                o.v[i].vx = poly->verts[0]->vy - poly->verts[i]->vy;
                o.v[i].vz = poly->verts[i]->vz - poly->verts[0]->vz;
            }
        }
    } else if (m == ay) {
        if (poly->normal->vy >= 0) {
            p.vx = FIX12(pos->vx);
            p.vz = FIX12(pos->vz);
            o.v[0].vx = 0;
            o.v[0].vz = 0;
            for (i = 1; i < poly->count; i++) {
                o.v[i].vx = poly->verts[i]->vx - poly->verts[0]->vx;
                o.v[i].vz = poly->verts[i]->vz - poly->verts[0]->vz;
            }
        } else {
            p.vx = -FIX12(pos->vx);
            p.vz = FIX12(pos->vz);
            o.v[0].vx = 0;
            o.v[0].vz = 0;
            for (i = 1; i < poly->count; i++) {
                o.v[i].vx = poly->verts[0]->vx - poly->verts[i]->vx;
                o.v[i].vz = poly->verts[i]->vz - poly->verts[0]->vz;
            }
        }
    } else if (poly->normal->vz < 0) {
        p.vx = FIX12(pos->vx);
        p.vz = FIX12(pos->vy);
        o.v[0].vx = 0;
        o.v[0].vz = 0;
        for (i = 1; i < poly->count; i++) {
            o.v[i].vx = poly->verts[i]->vx - poly->verts[0]->vx;
            o.v[i].vz = poly->verts[i]->vy - poly->verts[0]->vy;
        }
    } else {
        p.vx = -FIX12(pos->vx);
        p.vz = FIX12(pos->vy);
        o.v[0].vx = 0;
        o.v[0].vz = 0;
        for (i = 1; i < poly->count; i++) {
            o.v[i].vx = poly->verts[0]->vx - poly->verts[i]->vx;
            o.v[i].vz = poly->verts[i]->vy - poly->verts[0]->vy;
        }
    }
    return GameCamPointInPoly2D(&p, &o, radius);
}

static inline void iTrackStop(GameCamProbe *probe, s32 dist, s32 d, s32 r) {
    VECTOR32 q;
    VECTOR32 p;

    {
        s32 *pp = &p.vx;
        *pp = EGSMathFIXDiv(probe->vel.vx, dist);
    }
    p.vy = EGSMathFIXDiv(probe->vel.vy, dist);
    p.vz = EGSMathFIXDiv(probe->vel.vz, dist);
    d = d - r;
    q.vx = EGSMathFIXMul(p.vx, d);
    q.vy = EGSMathFIXMul(p.vy, d);
    q.vz = EGSMathFIXMul(p.vz, d);
    probe->correction.vx = q.vx - probe->vel.vx;
    probe->correction.vy = q.vy - probe->vel.vy;
    probe->correction.vz = q.vz - probe->vel.vz;
    probe->correctionNormal = probe->correction;
    probe->correctionSlide.vx = 0;
    probe->correctionSlide.vy = 0;
    probe->correctionSlide.vz = 0;
}

/* r0/r copy (r0 in a1 for the then-branch, the copy r in s3 for the inline): make_regs_eqv keeps
 * a user copy made in the first block as canonical when it lives past it. A separate e for
 * dist - d keeps d set once, so sched1 boosts its load (birthing insn) after the plane load. */
void GameCamProbeRespond(GameCamProbe *probe) {
    VECTOR32 n;
    s32 r0 = probe->radius << 12;
    s32 r = r0;
    s32 e;
    s32 dist = probe->approach;
    GameCamSVec *normal = probe->poly->normal;
    s32 d = probe->dist;

    if (probe->slideLimit >= dist) {
        n.vx = normal->vx;
        n.vy = normal->vy;
        n.vz = normal->vz;
        e = dist - d;
        e += r;
        probe->correction.vx = EGSMathFIXMul(n.vx, e);
        probe->correction.vy = EGSMathFIXMul(n.vy, e);
        probe->correction.vz = EGSMathFIXMul(n.vz, e);
        probe->correctionNormal.vx = EGSMathFIXMul(n.vx, dist);
        probe->correctionNormal.vy = EGSMathFIXMul(n.vy, dist);
        probe->correctionNormal.vz = EGSMathFIXMul(n.vz, dist);
        probe->correctionSlide.vx = probe->correction.vx - probe->correctionNormal.vx;
        probe->correctionSlide.vy = probe->correction.vy - probe->correctionNormal.vy;
        probe->correctionSlide.vz = probe->correction.vz - probe->correctionNormal.vz;
    } else {
        iTrackStop(probe, dist, d, r);
    }
}

void GameCamProbePoly(GameCamProbe *probe) {
    GameCamProbeHitPlane(probe);
    if (probe->hit) {
        probe->hit = GameCamPointInPoly(&probe->contact, probe->poly, probe->edgeTolerance);
        if (probe->hit) {
            GameCamProbeRespond(probe);
        }
    }
}

void GameCamSweepBox(VECTOR32 *pos, s32 radius, s32 yLow, s32 yHigh, VECTOR32 *delta, s32 rxz, s32 ry, GameCamBox *box) {
    box->min.vx = pos->vx + FIX12(delta->vx <= 0 ? delta->vx - rxz : -rxz) - radius;
    box->min.vy = yLow + FIX12(delta->vy <= 0 ? delta->vy - ry : -ry);
    box->min.vz = pos->vz + FIX12(delta->vz <= 0 ? delta->vz - rxz : -rxz) - radius;
    box->max.vx = pos->vx + FIX12(MAX(delta->vx, 0) + rxz) + radius;
    box->max.vy = yHigh + FIX12(MAX(delta->vy, 0) + ry);
    box->max.vz = pos->vz + FIX12(MAX(delta->vz, 0) + rxz) + radius;
}

u8 GameCamBoxTouchesPoly(GameCamBox *box, GameCamPoly *poly) {
    GameCamSVec *a = poly->verts[0];
    GameCamSVec *b = poly->verts[1];
    GameCamSVec *c = poly->verts[2];
    GameCamSVec *d;

    if (poly->count == 3) {
        if (a->vy < box->min.vy && b->vy < box->min.vy && c->vy < box->min.vy) {
            return 0;
        }
        if (box->max.vy < a->vy && box->max.vy < b->vy && box->max.vy < c->vy) {
            return 0;
        }
        if (a->vx < box->min.vx && b->vx < box->min.vx && c->vx < box->min.vx) {
            return 0;
        }
        if (box->max.vx < a->vx && box->max.vx < b->vx && box->max.vx < c->vx) {
            return 0;
        }
        if (a->vz < box->min.vz && b->vz < box->min.vz && c->vz < box->min.vz) {
            return 0;
        }
        if (box->max.vz < a->vz && box->max.vz < b->vz && box->max.vz < c->vz) {
            return 0;
        }
    } else if (poly->count == 4) {
        d = poly->verts[3];
        if (a->vy < box->min.vy && b->vy < box->min.vy && c->vy < box->min.vy && d->vy < box->min.vy) {
            return 0;
        }
        if (box->max.vy < a->vy && box->max.vy < b->vy && box->max.vy < c->vy && box->max.vy < d->vy) {
            return 0;
        }
        if (a->vx < box->min.vx && b->vx < box->min.vx && c->vx < box->min.vx && d->vx < box->min.vx) {
            return 0;
        }
        if (box->max.vx < a->vx && box->max.vx < b->vx && box->max.vx < c->vx && box->max.vx < d->vx) {
            return 0;
        }
        if (a->vz < box->min.vz && b->vz < box->min.vz && c->vz < box->min.vz && d->vz < box->min.vz) {
            return 0;
        }
        if (box->max.vz < a->vz && box->max.vz < b->vz && box->max.vz < c->vz && box->max.vz < d->vz) {
            return 0;
        }
    } else {
        return 0;
    }
    return 1;
}


/* Rough length of a face edge (vertex j - vertex i): the largest axis plus a quarter of the other two. */
static inline s32 iEdgeLength(GameCamPoly *poly, s32 i, s32 j, VECTOR32 *d, VECTOR32 *a) {
    s32 t;

    d->vx = poly->verts[j]->vx - poly->verts[i]->vx;
    d->vy = poly->verts[j]->vy - poly->verts[i]->vy;
    a->vx = abs(d->vx);
    d->vz = poly->verts[j]->vz - poly->verts[i]->vz;
    a->vy = abs(d->vy);
    a->vz = abs(d->vz);
    if (a->vx < a->vy) {
        t = a->vx;
        a->vx = a->vy;
        a->vy = t;
    }
    if (a->vx < a->vz) {
        t = a->vx;
        a->vx = a->vz;
        a->vz = t;
    }
    return a->vx + ((a->vy + a->vz) >> 2);
}

#define FACE_GOBJ(poly) ((u32)((poly)->info << 18) >> 22)

static inline void iDotSV(GameCamSVec *a, VECTOR32 *b, s32 *out) {
    *out = a->vx * b->vx + a->vy * b->vy + a->vz * b->vz;
}

/* Moves a sphere from cur by d against the collision faces (static, then the player's),
 * leaving the result in pos; a second pass pushes pos out of whatever it still touches.
 * Returns whether anything was hit. */
u8 GameCamCollide(VECTOR32 *cur, VECTOR32 *d, VECTOR32 *dir, VECTOR32 *pos) {
    VECTOR32 ndir;
    GameCamProbe probe;
    GameCamBox box;
    VECTOR32 push;
    s32 dot;
    u8 hit;
    u32 pass;
    u32 list;
    s32 count;
    GameCamFace *face;
    s32 r;

    hit = 0;
    GTEMath_VectorNormal(d, &ndir);
    pass = 0;
    do {
        count = 0;
        push.vx = 0;
        push.vy = 0;
        push.vz = 0;
        if (pass == 0) {
            probe.pos = *cur;
            probe.radius = 0;
            probe.vel.vx = d->vx << 12;
            probe.vel.vy = d->vy << 12;
            probe.vel.vz = d->vz << 12;
            probe.frontTolerance = 0;
            probe.backTolerance = 0;
            probe.edgeTolerance = 0x10000;
            probe.slideLimit = 0;
            pos->vx = cur->vx + d->vx;
            pos->vy = cur->vy + d->vy;
            pos->vz = cur->vz + d->vz;
            r = MAX(abs(probe.frontTolerance), MAX(abs(probe.backTolerance), abs(probe.edgeTolerance)));
            GameCamSweepBox(&probe.pos, probe.radius, probe.pos.vy - probe.radius, probe.pos.vy + probe.radius,
                          &probe.vel, r, r, &box);
        } else {
            probe.pos = *pos;
            probe.radius = 0x50;
            probe.frontTolerance = 0x8000;
            probe.backTolerance = 0x20000;
            probe.edgeTolerance = 0x10000;
            probe.vel.vx = 0;
            probe.vel.vy = 0;
            probe.vel.vz = 0;
            probe.slideLimit = 0;
            r = MAX(abs(probe.frontTolerance), MAX(abs(probe.backTolerance), abs(probe.edgeTolerance)));
            GameCamSweepBox(&probe.pos, probe.radius, probe.pos.vy - probe.radius, probe.pos.vy + probe.radius, &probe.vel,
                          r, r, &box);
        }
        for (list = 0; list < 2; list++) {
            if (pass == 1 && list == pass && !GameCameraCheckMode(GAMECAM_MODE_LOOK) && !GameCameraCheckMode(GAMECAM_MODE_AIM) &&
                !GameCameraCheckMode(GAMECAM_MODE_SNIPER) && !GameCameraCheckMode(GAMECAM_MODE_FIRST_PERSON)) {
                continue;
            }
            if (list == 0) {
                face = gCameraAnim.faceList;
            } else {
                face = NULL;
                if (mGameCam.primary != NULL && mGameCam.primary->id == gCASJoystickGobjID) {
                    face = mGameCam.primary->anim->faceList;
                }
            }
            if ((u32)face < 0x80000000) {
                continue;
            }
            for (; face != NULL; face = face->next) {
                s32 idx;

                probe.poly = &face->poly;
                idx = FACE_GOBJ(&face->poly) - 1;
                if (!(idx < 0 || (u32)(gameObjectsInfo[idx].runtime->npcState - 1) >= 2 ||
                      (mGameCam.mode == GAMECAM_MODE_DEATH && mGameCam.scriptType == GAMECAM_SCRIPT_FIXED))) {
                    continue;
                }
                if (!GameCamBoxTouchesPoly(&box, probe.poly)) {
                    continue;
                }
                if (pass == 1) {
                    iDotSV(probe.poly->normal, dir, &dot);
                    dot = FIX12(dot);
                    probe.radius = FIX12((0x1000 - MAX2(dot, -0x1000)) * 0x48);
                    iDotSV(probe.poly->normal, &ndir, &dot);
                    dot = FIX12(dot);
                    dot = -dot;
                    probe.backTolerance = FIX12((MAX2(dot, -0x1000) + 0x199) * 0xE8B) << 5;
                }
                GameCamProbePoly(&probe);
                if (probe.hit == 1) {
                    VECTOR32 edge;
                    VECTOR32 a;
                    s32 i;
                    GameCamPoly *poly;

                    for (i = 0; i < (poly = probe.poly)->count; i++) {
                        s32 next;
                        s32 t;

                        /* the empty loop's LOOP_END stops cse_around_loop sharing the exit test's count */
                        do {
                        } while (0);
                        next = i == poly->count - 1 ? 0 : i + 1;
                        t = iEdgeLength(poly, i, next, &edge, &a);
                        if (t > 0 && t < 0x18) {
                            probe.hit = 0;
                            break;
                        }
                    }
                }
                if (probe.hit) {
                    hit = 1;
                    if (pass == 0) {
                        probe.vel.vx += probe.correction.vx;
                        probe.vel.vy += probe.correction.vy;
                        probe.vel.vz += probe.correction.vz;
                    } else {
                        count++;
                    }
                    probe.correction.vx = FIX12(probe.correction.vx);
                    probe.correction.vy = FIX12(probe.correction.vy);
                    probe.correction.vz = FIX12(probe.correction.vz);
                    push.vx += probe.correction.vx;
                    push.vy += probe.correction.vy;
                    push.vz += probe.correction.vz;
                }
            }
        }
        if (pass == 1 && count != 0) {
            push.vx /= count;
            push.vy /= count;
            push.vz /= count;
        }
        pos->vx += push.vx;
        pos->vy += push.vy;
        pos->vz += push.vz;
        pass++;
    } while (pass < 2);
    return hit;
}

/* The rotation is iAngleDir (its locals share the inline slot area with scale);
 * frame/which are assigned per arm so gCamera loads once in the shared call tail. */
s32 GameCameraUpdateCollision(void) {
    VECTOR32 cur;
    VECTOR32 pos;
    VECTOR32 d;
    VECTOR32 dir;
    VECTOR32 angle;

    GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_POS], pos);
    mGameCam.collided = 0;
    if (mGameCam.collision && mGameCam.mode != GAMECAM_MODE_FIRST_PERSON && mGameCam.mode != GAMECAM_MODE_FIXED && mGameCam.mode != GAMECAM_MODE_SCRIPTED &&
        mGameCam.scriptType != GAMECAM_SCRIPT_HOLD) {
        s32 which;
        s32 op;

        if (mGameCam.mode == GAMECAM_MODE_FIXED || mGameCam.mode == GAMECAM_MODE_INTERACTION || mGameCam.scriptType == GAMECAM_SCRIPT_FIXED) {
            op = CAMERA_ACCESS_GET;
            which = CAMERA_FRAME_WATCH;
        } else {
            op = CAMERA_ACCESS_GET;
            which = CAMERA_FRAME_LEAD;
        }
        CameraAccessFrameInfo(CAM, op, which, CAMERA_FRAME_FIELD_POS);
        cur = CAM->access.vec;
        d.vx = pos.vx - cur.vx;
        d.vy = pos.vy - cur.vy;
        d.vz = pos.vz - cur.vz;
        GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_ANGLE], angle);
        iAngleDir(&angle, &dir);
        if (GameCamCollide(&cur, &d, &dir, &pos)) {
            mGameCam.collided = 1;
        }
    }
    {
        VECTOR32 scale;

        scale.vx = 1;
        scale.vy = 1;
        scale.vz = 1;
        CAM->access.vec = pos;
        CAM->access.mask = scale;
    }
    CAM->access.apply = 0;
    CameraAccessMoveInfo(CAM, CAMERA_ACCESS_SET, CAMERA_MOVE_EYE, CAMERA_MOVE_FIELD_GOAL);
    return 1;
}

void GameCameraModeGetDefaultLeadOffset(s32 mode, VECTOR32 *out) {
    *out = mGameCam.views[mGameCam.modes[mode].view].lead;
}

void GameCameraModeGetDefaultWatchOffset(s32 mode, VECTOR32 *out) {
    *out = mGameCam.views[mGameCam.modes[mode].view].watch;
}

void GameCameraModeGetDefaultDistance(s32 mode, s32 *out) {
    *out = mGameCam.views[mGameCam.modes[mode].view].distance;
}

void GameCameraCurrentModeGetDefaultDistance(s32 *out) {
    *out = mGameCam.views[mGameCam.modes[mGameCam.mode].view].distance;
}

void GameCameraModeSetDefaultDistance(s32 mode, s32 distance) {
}

void GameCameraModeSetDefaultPitchAngle(s32 mode, s32 pitch) {
}

void GameCameraSetDefaultDistance(s32 distance) {
    s32 i;

    for (i = 0; i < GAMECAM_MODE_COUNT; i++) {
        if (mGameCamDistanceModes[i] == -1) {
            break;
        }
        GameCameraModeSetDefaultDistance(mGameCamDistanceModes[i], distance);
    }
}

void GameCameraSetDefaultPitchAngle(s32 pitch) {
    s32 i;

    for (i = 0; i < GAMECAM_MODE_COUNT; i++) {
        if (mGameCamPitchModes[i] == -1) {
            break;
        }
        GameCameraModeSetDefaultPitchAngle(mGameCamPitchModes[i], pitch);
    }
}

Gobj *GameCameraGetPrimaryGobj(void) {
    return mGameCam.primary;
}

void GameCameraShakeStart(GameCamShake *shake, s32 magnitude, s32 rate, VECTOR32 *axis, EGSFrame *frame, VECTOR32 *pos) {
    s32 i;
    GameCamShake *s;
    GameCamShake *use;

    if (magnitude == 0 || rate == 0 || axis == NULL || (magnitude < 0 && shake == NULL)) {
        return;
    }
    if (shake != NULL) {
        use = shake;
    } else {
        use = NULL;
        for (i = 0, s = mGameCam.shakes; i < GAMECAM_SHAKE_MAX; i++, s++) {
            if (!s->active) {
                use = s;
                break;
            }
            if (use == NULL || s->magnitude < use->magnitude) {
                use = s;
            }
        }
    }
    use->active = 1;
    use->magnitude = magnitude;
    use->rate = rate;
    use->axis = *axis;
    if (frame != NULL) {
        use->frame = frame;
    } else if (pos != NULL) {
        use->frame = &use->ownFrame;
        if (use->ownFrame.pos.pad == 0) {
            use->ownFrame.pos.vx = pos->vx;
            use->frame->pos.vy = -pos->vy;
            use->frame->pos.vz = pos->vz;
        } else {
            EGSFrameSetPosition(&use->ownFrame, 0, pos);
        }
    } else {
        use->frame = NULL;
    }
    if (!EGSListFind(&mGameCam.shakeList, 0, use)) {
        mGameCam.shakeList = EGSListAdd(&mGameCam.shakeList, use);
    }
}

void GameCameraShakeModifyMagnitude(GameCamShake *shake, VECTOR32 *axis) {
    shake->axis = *axis;
}

void GameCameraShakeStop(GameCamShake *shake) {
    shake->magnitude = 0;
}

s32 GameCameraGetTransitionTime(void) {
    return mGameCam.transitionTime;
}

void GameCameraSetTransitionTime(s32 ticks) {
    mGameCam.transitionTime = ticks;
}

/* Fixed-position slots (fixed, interaction and scripted modes), one per mode/position. */
EGSListNode *GameCameraSlotFind(s32 mode, VECTOR32 *pos, GameCamSlot *slot) {
    EGSListNode *node = mGameCam.slotList;
    GameCamSlot *s;

    if (pos == NULL && slot == NULL) {
        return NULL;
    }
    for (; node != NULL; node = node->next) {
        s = node->data;
        if (s == slot) {
            return node;
        }
        if (slot == NULL && s->mode == mode && s->pos.vx == pos->vx && s->pos.vy == pos->vy &&
            s->pos.vz == pos->vz) {
            return node;
        }
    }
    return node;
}

u8 GameCameraSlotUpdate(u8 *on, s32 mode, VECTOR32 *pos, GameCamSlot *slot) {
    EGSListNode *node;

    if ((*on && GameCameraSlotAdd(mode, pos, slot)) || (!*on && GameCameraSlotRemove(mode, pos, slot))) {
        if (!*on) {
            for (node = mGameCam.slotList; node != NULL; node = node->next) {
                if (((GameCamSlot *)node->data)->mode == mode) {
                    *on = 1;
                    break;
                }
            }
        }
        return 1;
    }
    return 0;
}

u8 GameCameraSlotAdd(s32 mode, VECTOR32 *pos, GameCamSlot *slot) {
    GameCamSlot *use = NULL;
    GameCamSlot *s;
    s32 i;
    s32 free;

    if (pos != NULL) {
        if (slot != NULL) {
            use = slot;
        } else {
            i = 0;
            free = -1;
            s = mGameCam.slots;
            for (; i < GAMECAM_SLOT_MAX; i++, s++) {
                if (s->mode == free) {
                    use = s;
                    break;
                }
            }
        }
        if (use != NULL && GameCameraSlotFind(mode, pos, slot) == NULL) {
            use->mode = mode;
            use->pos = *pos;
            mGameCam.slotList = EGSListAdd(&mGameCam.slotList, use);
            return 1;
        }
    }
    return 0;
}

u8 GameCameraSlotRemove(s32 mode, VECTOR32 *pos, GameCamSlot *slot) {
    EGSListNode *node = GameCameraSlotFind(mode, pos, slot);

    if (node == NULL) {
        return 0;
    }
    EGSListRemove(&mGameCam.slotList, node);
    ((GameCamSlot *)node->data)->mode = -1;
    return 1;
}


s32 LevelGetPathInfo(s32 id, s32 *start, GameCamPath **path);
s32 EGSFrameTransformVector(VECTOR32 *in, EGSFrame *frame, EGSFrame *ref, VECTOR32 *out);
void ApplyMatrixLV(GOBJ_MATRIX *m, VECTOR32 *in, VECTOR32 *out);
s32 PathGetNumPoints(Gobj *obj);
void PathGetPoint(Gobj *obj, s32 index, VECTOR32 *out);
void EGSGeometryINT_GetDistancePointToPoint(VECTOR32 *a, VECTOR32 *b, s32 *dist);
void GameSysRequestMove(Gobj *gobj);
void SysSoundQueueXA(s32 level, s32 probe);
void PathSetupEX(Gobj *gobj, s32 arg1);
extern void (*gGameCamScriptEndCallback)(void);
void GameCameraSetModeScripted(u8 on, Gobj *primary, Gobj *target, u8 cut);
void EGSFrameSetMatrix(EGSFrame *frame, s32 arg1, GOBJ_MATRIX *m);

void SysSoundPlayRandXA(void *table);

/* Moves the last point of a path to pos. */
static inline void iSetPathEnd(GameCamPath *path, VECTOR32 *pos) {
    s32 last;

    if (path != NULL) {
        last = path->count - 1;
        if (last >= 0) {
            path->points[last].vx = pos->vx;
            path->points[last].vy = pos->vy;
            path->points[last].vz = pos->vz;
        }
    }
}

/* The camera rotation matrix for an angle (RotMatrixYXZ with the signs flipped into
 * the camera's handedness). */
static inline void iAngleMatrix(VECTOR32 *angle, GOBJ_MATRIX *m) {
    GameCamSVec svec;

    svec.vx = -angle->vx;
    svec.vy = angle->vy;
    svec.vz = -angle->vz;
    RotMatrixYXZ(&svec, m);
    m->m[0][1] = -m->m[0][1];
    m->m[1][0] = -m->m[1][0];
    m->m[1][2] = -m->m[1][2];
    m->m[2][1] = -m->m[2][1];
}

/* Points a script camera's path (and its linked watch object's path) at the player's default
 * view: the path ends where the default camera would be. */
void GameCamScriptAimAtPlayerView(Gobj *cam) {
    VECTOR32 eye;
    VECTOR32 watch;
    VECTOR32 pos;
    VECTOR32 lead;
    VECTOR32 rot;
    VECTOR32 angle;
    VECTOR32 offset;
    VECTOR32 back;
    VECTOR32 base;
    GOBJ_MATRIX m;
    s32 start;
    GameCamPath *path;
    GameCamView *view;
    Gobj *player = gameObjectsInfo[gCASJoystickGobjID].runtime;
    EGSFrame *frame;
    s32 ref;
    Gobj *obj;

    if (player != NULL) {
        frame = player->anim->frame;
        view = mGameCam.views;
        pos.vx = frame->pos.vx;
        pos.vy = frame->pos.vy;
        pos.vz = frame->pos.vz;
        pos.vy = -pos.vy;
        EGSFrameTransformVector(&view->lead, frame, NULL, &lead);
        rot = player->move->rot;
        angle = view->angle;
        angle.vy += rot.vy;
        iAngleMatrix(&angle, &m);
        ApplyMatrixLV(&m, &view->offset, &offset);
        back.vx = 0;
        back.vy = 0;
        back.vz = -view->distance;
        ApplyMatrixLV(&m, &back, &back);
        base.vx = pos.vx + lead.vx;
        base.vy = pos.vy + lead.vy;
        base.vz = pos.vz + lead.vz;
        watch.vx = base.vx + offset.vx;
        watch.vy = base.vy + offset.vy;
        watch.vz = base.vz + offset.vz;
        eye.vx = watch.vx + back.vx;
        eye.vy = watch.vy + back.vy;
        eye.vz = watch.vz + back.vz;
        {
            VECTOR32 d;
            VECTOR32 dir;

            d.vx = eye.vx - base.vx;
            d.vy = eye.vy - base.vy;
            d.vz = eye.vz - base.vz;
            dir.vx = watch.vx - eye.vx;
            dir.vy = watch.vy - eye.vy;
            dir.vz = watch.vz - eye.vz;
            GTEMath_VectorNormal(&dir, &dir);
            GameCamCollide(&base, &d, &dir, &eye);
        }
        path = NULL;
        LevelGetPathInfo(cam->id, &start, &path);
        iSetPathEnd(path, &eye);
        ref = gameObjectsInfo[cam->id].refId;
        if (ref != -1) {
            obj = gameObjectsInfo[ref].runtime;
            if (obj != NULL && obj->move != NULL) {
                LevelGetPathInfo(obj->id, &start, &path);
                iSetPathEnd(path, &watch);
            }
        }
    }
}

/* The path segment a mover is on: prev is the point it left, cur the one it heads for. */
static inline void iPathSegment(Gobj *obj, s32 *prev, s32 *cur) {
    MoveInfo *move;

    if (obj != NULL && (move = obj->move) != NULL) {
        *cur = move->unk174;
        if (move->unk17C == 0) {
            *prev = *cur - 1 >= 0 ? *cur - 1 : 0;
        } else {
            *prev = *cur + 1 < PathGetNumPoints(obj) - 1 ? *cur + 1 : PathGetNumPoints(obj) - 1;
        }
    } else {
        *cur = 0;
        *prev = 0;
    }
}

/* An object's frame position, y up. */
static inline void iGobjPos(Gobj *obj, VECTOR32 *out) {
    out->vx = obj->anim->frame->pos.vx;
    out->vy = obj->anim->frame->pos.vy;
    out->vz = obj->anim->frame->pos.vz;
    out->vy = -out->vy;
}

/* Moves watch along its path in step with eye along its own (same segment, same fraction). */
void GameCamScriptSyncWatchPath(Gobj *eye, Gobj *watch) {
    VECTOR32 a;
    VECTOR32 b;
    VECTOR32 pos;
    VECTOR32 delta;
    VECTOR32 diff;
    VECTOR32 target;
    s32 prev;
    s32 cur;
    s32 dist;
    s32 length;

    iPathSegment(eye, &prev, &cur);
    PathGetPoint(eye, prev, &a);
    PathGetPoint(eye, cur, &b);
    iGobjPos(eye, &pos);
    pos.vx += eye->move->pendingMove.vx;
    pos.vy += eye->move->pendingMove.vy;
    pos.vz += eye->move->pendingMove.vz;
    EGSGeometryINT_GetDistancePointToPoint(&a, &pos, &dist);
    EGSGeometryINT_GetDistancePointToPoint(&a, &b, &length);
    PathGetPoint(watch, prev, &a);
    PathGetPoint(watch, cur, &b);
    if (length != 0) {
        diff.vx = b.vx - a.vx;
        delta.vx = diff.vx * dist;
        diff.vy = b.vy - a.vy;
        delta.vy = diff.vy * dist;
        diff.vz = b.vz - a.vz;
        delta.vz = diff.vz * dist;
        delta.vx /= length;
        delta.vy /= length;
        delta.vz /= length;
    } else {
        delta.vx = 0;
        delta.vy = 0;
        delta.vz = 0;
    }
    target.vx = a.vx + delta.vx;
    target.vy = a.vy + delta.vy;
    target.vz = a.vz + delta.vz;
    iGobjPos(watch, &pos);
    watch->move->pendingMove.vx = target.vx - pos.vx;
    watch->move->pendingMove.vy = target.vy - pos.vy;
    watch->move->pendingMove.vz = target.vz - pos.vz;
    GameSysRequestMove(watch);
}

void GameCamCheckScriptCamDoneCallback(void (*done)()) {
    if (mScriptCamActive != 0 || gInterfaceCurrentMode == 0 || gInterfaceCurrentMode == 9) {
        SysExeTickQueueTimer(GameCamCheckScriptCamDoneCallback, 1, done);
        return;
    }
    if (done != NULL) {
        done();
    }
}

#define GAMECAM_NEAR(a, b) ((a) - (b) >= -3 && (a) - (b) <= 3)

/* Object messages CAMERAObjDispatch handles */
#define GAMECAM_MSG_INIT 2     /* object set-up */
#define GAMECAM_MSG_TICK 10    /* re-posted to itself every frame while the shot runs */
#define GAMECAM_MSG_TRIGGER 18 /* start the shot */
#define GAMECAM_MSG_STOP 19

/* Script camera object: TRIGGER starts a scripted shot, TICK steps it along its path, STOP
 * ends it, INIT sets the object up. ref holds TRIGGER's first refId and is reused by TICK (one
 * pseudo: the v1 conflict from TRIGGER pushes it to a0 in TICK); the inner lookup is its own r2. */
void CAMERAObjDispatch(SysMsg *msg) {
    GameCamPathState path;
    Gobj *gobj = gameObjectsInfo[msg->to].runtime;
    Gobj *target;
    Gobj *player;
    GameObjectInfo *info;
    s32 ref;
    s32 xa;
    u8 behind;

    if (gobj == NULL) {
        return;
    }
    switch (msg->id) {
    case GAMECAM_MSG_TRIGGER:
        if (GOBJ_TYPE(gobj->id) != GOBJ_TYPE_CAMERA || gobj->healthInfo->health <= 0) {
            break;
        }
        mScriptCamActive = 1;
        GameSysSetLetterBoxMode(2);
        ref = gameObjectsInfo[gobj->id].refId;
        if (ref == -1) {
            target = gobj;
        } else {
            xa = -1;
            target = gameObjectsInfo[ref].runtime;
            if (GOBJ_TYPE(gobj->id) == GOBJ_TYPE_SCRIPT_XA) {
                xa = gameObjectsInfo[ref].pathStart;
                target = gobj;
            } else {
                s32 r2 = gameObjectsInfo[target->id].refId;
                if (r2 != -1 && GOBJ_TYPE(r2) == GOBJ_TYPE_SCRIPT_XA) {
                    xa = gameObjectsInfo[r2].pathStart;
                }
            }
            if (xa != -1) {
                SysSoundQueueXA(gSysInfo.level, xa);
                if (gSysInfo.level == 0 || gSysInfo.level == 7) {
                    CASRequestAction(gPlayerOffset, 0x5B);
                } else {
                    CASRequestAction(gPlayerOffset, 0x61);
                }
            }
        }
        GameCameraSetModeScripted(1, gobj, target, 1);
    case GAMECAM_MSG_TICK: {
        VECTOR32 eye;
        VECTOR32 eyeTarget;
        VECTOR32 watch;
        VECTOR32 watchTarget;

        path.done = 1;
        path.reachedEnd = 0;
        FriendlyPreparePlayerAndCameraFaceListsBeforeUse(0);
        SCRATCH_CALL1(GameCamScriptAimAtPlayerView, gobj);
        FriendlyRevertPlayerAndCameraFaceListsAfterUse();
        if (gobj->healthInfo->health <= 0) {
            behind = 1;
        } else {
            if (gobj != NULL && gobj->move != NULL) {
                PathHandleOneWay(gobj, 0, 1, &path.done, &path.reachedEnd);
            }
            ref = gameObjectsInfo[gobj->id].refId;
            if (ref != -1) {
                target = gameObjectsInfo[ref].runtime;
                if (target != NULL && target->move != NULL) {
                    GameCamScriptSyncWatchPath(gobj, target);
                }
            }
            behind = 0;
        }
        GAMECAM_MOVE_CURRENT(CAM->move[CAMERA_MOVE_EYE], eye);
        GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_EYE], eyeTarget);
        GAMECAM_MOVE_CURRENT(CAM->move[CAMERA_MOVE_WATCH], watch);
        GAMECAM_MOVE_GOAL(CAM->move[CAMERA_MOVE_WATCH], watchTarget);
        if (path.done && GAMECAM_NEAR(eye.vx, eyeTarget.vx) && GAMECAM_NEAR(eye.vy, eyeTarget.vy) &&
            GAMECAM_NEAR(eye.vz, eyeTarget.vz) && GAMECAM_NEAR(watch.vx, watchTarget.vx) &&
            GAMECAM_NEAR(watch.vy, watchTarget.vy) && GAMECAM_NEAR(watch.vz, watchTarget.vz) &&
            !SysSoundIsXAPlaying()) {
            gobj->healthInfo->health = 0;
        }
        if (gobj->healthInfo->health > 0) {
            SysPostMessage(GAMECAM_MSG_TICK, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        } else {
            player = gameObjectsInfo[gCASJoystickGobjID].runtime;
            GameCameraSetModeScripted(0, player, player, behind);
            GameCameraRequestGetBehind();
            GameSysSetLetterBoxMode(0);
            mScriptCamActive = 0;
            if (gGameCamScriptEndCallback != NULL) {
                gGameCamScriptEndCallback();
            }
        }
        break;
    }
    case GAMECAM_MSG_STOP:
        gobj->healthInfo->health = 0;
        break;
    case GAMECAM_MSG_INIT:
        if (GOBJ_TYPE(gobj->id) == GOBJ_TYPE_CAMERA || GOBJ_TYPE(gobj->id) == GOBJ_TYPE_CAMERA_TARGET) {
            gobj->npcState = 0;
            gobj->healthInfo->health = 10;
            gobj->flags23 |= 2;
            gobj->anim = EGSMemMalloc(0x1C);
            gobj->anim->model = NULL;
            EGSFrameCreate(&gobj->anim->frame);
            *(s32 *)&gameObjectsInfo[gobj->id].flags24 = 0;
            EGSFrameSetMatrix(gobj->anim->frame, 0, &gameObjectsInfo[gobj->id].matrix);
            PathSetupEX(gobj, 1);
        }
        break;
    }
}

/* An object's facing direction (frame column 2), y up. */
static inline void iGobjFacing(Gobj *obj, VECTOR32 *out) {
    out->vx = obj->anim->frame->m[0][2];
    out->vy = obj->anim->frame->m[1][2];
    out->vz = obj->anim->frame->m[2][2];
    out->vy = -out->vy;
}

/* Player death animation callback: picks a death camera view and plays a quip. */
void GameCamDeathViewCASAnimCB(s16 id, u32 anim) {
    VECTOR32 pos;
    VECTOR32 dir;
    VECTOR32 eye;
    VECTOR32 look;
    VECTOR32 side;
    Gobj *gobj = gameObjectsInfo[id].runtime;
    s32 script;
    u8 cut;

    if (id != gPlayerOffset) {
        return;
    }
    GameSysSetLetterBoxMode(1);
    pos = gobj->move->pos;
    iGobjFacing(gobj, &dir);
    if (anim == 0x11 && (rand() & 1)) {
        dir.vx = -dir.vx;
        dir.vy = dir.vy;
        dir.vz = -dir.vz;
    }
    iVecSet(&side, dir.vz / 2, 0, -dir.vx / 2);
    if (rand() & 1) {
        iVecSet(&dir, dir.vx + side.vx, dir.vy + side.vy, dir.vz + side.vz);
    } else {
        iVecSet(&dir, dir.vx - side.vx, dir.vy - side.vy, dir.vz - side.vz);
    }
    GTEMath_VectorNormal(&dir, &dir);
    switch (anim) {
    case 0xF:
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x4C:
    case 0x50:
    case 0x5F:
        if ((rand() & 1) || anim == 0x5F) {
            script = GAMECAM_SCRIPT_FIXED;
            cut = 1;
            if (anim == 0x5F) {
                eye.vx = EGSMathFIXMul(dir.vx, 0);
                eye.vy = EGSMathFIXMul(dir.vy, 0);
                eye.vz = EGSMathFIXMul(dir.vz, 0);
            } else {
                eye.vx = EGSMathFIXMul(dir.vx, 0x140);
                eye.vy = EGSMathFIXMul(dir.vy, 0x140);
                eye.vz = EGSMathFIXMul(dir.vz, 0x140);
            }
            eye.vx += pos.vx;
            eye.vy += pos.vy;
            eye.vz += pos.vz;
            if (anim == 0x5F) {
                eye.vy += 0x270;
            }
            look.vx = pos.vx - eye.vx;
            look.vy = pos.vy - eye.vy;
            look.vz = pos.vz - eye.vz;
        } else {
            script = GAMECAM_SCRIPT_ORBIT;
            cut = 0;
        }
        break;
    case 0x14:
        cut = 0;
        script = mGameCam.mode != GAMECAM_MODE_DEATH ? GAMECAM_SCRIPT_ORBIT : GAMECAM_SCRIPT_NONE;
        break;
    case 0x13:
        script = GAMECAM_SCRIPT_ORBIT;
        cut = 0;
        break;
    default:
        script = GAMECAM_SCRIPT_NONE;
        cut = 0;
        break;
    }
    if (script != GAMECAM_SCRIPT_NONE) {
        GameCameraSetModeDeath(1, script, gobj, NULL, &eye, &look, &mDeathCamSlot, cut);
    }
    if (anim == 0x5F) {
        GameCameraSetCollision(0);
    }
    if (SysSoundIsXAPlaying() && gStartedEOLFade) {
        SysStopXA();
    }
    SysSoundPlayRandXA(&mQuipDeaths);
}

/* Loads the scrim model and sets up the VRAM moves that scroll its texture. */
void GameCameraScrimInit(void) {
    s16 *model;
    EGSFrame *frame;
    s16 *scrim;
    s32 i;
    GameCamPMI *pmi;

    LevelGetModel("SCRIM.EMD", &model);
    if ((scrim = model) != NULL) {
        EGSFrameCreate(&frame);
        EGSAnimSimpleCreate(model, frame, 0x01100000, &mGameCam.scrimAnim);
        FixupEMDGameObject(model, mGameCam.scrimAnim);
        scrim[1] = 0xF0;
        GSAddAnim(mGameCam.scrimAnim);
        mGameCam.scrimOn = 1;
    } else {
        mGameCam.scrimOn = -1;
    }
    if (gLevData->scrimSrcX != 0) {
        GameCamRect src;
        GameCamRect dst;

        src.x = gLevData->scrimSrcX;
        src.y = gLevData->scrimSrcY;
        dst.x = gLevData->scrimDstX;
        dst.y = gLevData->scrimDstY;
        mPMIRect[0].x = src.x;
        mPMIRect[0].y = src.y;
        mPMIRect[0].w = 1;
        mPMIRect[0].h = 0x40;
        mPMIRect[1].x = src.x + 0x3F;
        mPMIRect[1].y = src.y + 0x40;
        mPMIRect[1].w = 1;
        mPMIRect[1].h = 0x40;
        mPMIRect[2].x = src.x;
        mPMIRect[2].y = src.y + 0x40;
        mPMIRect[2].w = 1;
        mPMIRect[2].h = 0x40;
        mPMIRect[3].x = src.x;
        mPMIRect[3].y = src.y + 0x80;
        mPMIRect[3].w = 1;
        mPMIRect[3].h = 0x40;
        mPMIRect[4].x = src.x + 0x3F;
        mPMIRect[4].y = src.y + 0xC0;
        mPMIRect[4].w = 1;
        mPMIRect[4].h = 0x40;
        mPMIRect[5].x = src.x;
        mPMIRect[5].y = src.y + 0xC0;
        mPMIRect[5].w = 1;
        mPMIRect[5].h = 0x40;
        for (i = 0; i < 6; i++) {
            SetDrawMove(&mPMI[i].move, &mPMIRect[i], dst.x + i, dst.y);
            pmi = &mPMI[i];
            pmi->otIndex = 1;
            pmi->node = NULL;
        }
        mPMIRect[6].x = src.x + 1;
        mPMIRect[6].y = src.y;
        mPMIRect[6].w = 0x3F;
        mPMIRect[6].h = 0x100;
        SetDrawMove(&mPMI[6].move, &mPMIRect[6], src.x, src.y);
        mPMI[6].otIndex = 1;
        mPMI[6].node = NULL;
        for (i = 7; i < 13; i++) {
            mPMIRect[i].x = dst.x - (7 - i);
            mPMIRect[i].y = dst.y;
            mPMIRect[i].w = 1;
            mPMIRect[i].h = 0x40;
        }
        SetDrawMove(&mPMI[7].move, &mPMIRect[7], src.x + 0x3F, src.y + 0x40);
        mPMI[7].otIndex = 1;
        mPMI[7].node = NULL;
        SetDrawMove(&mPMI[8].move, &mPMIRect[8], src.x + 0x3E, src.y + 0x40);
        mPMI[8].otIndex = 1;
        mPMI[8].node = NULL;
        SetDrawMove(&mPMI[9].move, &mPMIRect[9], src.x + 0x3F, src.y);
        mPMI[9].otIndex = 1;
        mPMI[9].node = NULL;
        SetDrawMove(&mPMI[10].move, &mPMIRect[10], src.x + 0x3F, src.y + 0xC0);
        mPMI[10].otIndex = 1;
        mPMI[10].node = NULL;
        SetDrawMove(&mPMI[11].move, &mPMIRect[11], src.x + 0x3E, src.y + 0xC0);
        mPMI[11].otIndex = 1;
        mPMI[11].node = NULL;
        SetDrawMove(&mPMI[12].move, &mPMIRect[12], src.x + 0x3F, src.y + 0x80);
        mPMI[12].otIndex = 1;
        mPMI[12].node = NULL;
    }
    mGameCam.scrimRate = 0;
}

void iScrimRemoveVRAMScroll(void) {
    EGSCamera *display;
    s32 i;

    CameraGetDisplay(CAM, &display);
    for (i = 0; i < GAMECAM_PMI_COUNT; i++) {
        EGSDisplayDeletePoly(display, &mPMI[i]);
    }
}

void GameCameraSetScrimOnFlag(u8 on) {
    if (mGameCam.scrimOn != -1) {
        mGameCam.scrimOn = on;
        if (on) {
            GSAddAnim(mGameCam.scrimAnim);
            if (gLevData->scrimSrcX) {
                mGameCam.scrimRate = -1;
            }
        } else {
            GSDeleteAnim(mGameCam.scrimAnim);
            if (mGameCam.scrimRate > 0) {
                iScrimRemoveVRAMScroll();
            }
            mGameCam.scrimRate = 0;
        }
    }
}

void GameCameraSetScrimScrollRate(s32 rate) {
    if (mGameCam.scrimRate > 0 || rate == 0) {
        iScrimRemoveVRAMScroll();
    }
    mGameCam.scrimRate = -rate;
}

/* Keeps the scrim just in front of the camera and runs its VRAM scroll. */
void GameCameraScrimUpdate(void) {
    VECTOR32 pos;
    VECTOR32 dir;
    EGSCamera *display;
    s32 i;
    s32 rate;

    if ((u8)(mGameCam.scrimOn + 1) >= 2) {
        pos.vx = CAM->display->frame->pos.vx;
        pos.vy = CAM->display->frame->pos.vy;
        pos.vz = CAM->display->frame->pos.vz;
        pos.vy = -pos.vy;
        dir.vx = CAM->display->frame->m[0][2];
        dir.vy = CAM->display->frame->m[1][2];
        dir.vz = CAM->display->frame->m[2][2];
        dir.vy = -dir.vy;
        dir.vx = EGSMathFIXMul(dir.vx, 32);
        dir.vy = EGSMathFIXMul(dir.vy, 32);
        dir.vz = EGSMathFIXMul(dir.vz, 32);
        pos.vx += dir.vx;
        pos.vy += dir.vy;
        pos.vz += dir.vz;
        EGSFrameSetPosition(mGameCam.scrimAnim->frame, 0, &pos);
    }
    if (mGameCam.scrimRate != 0) {
        CameraGetDisplay(CAM, &display);
        rate = mGameCam.scrimRate;
        if ((u32)gExeTick % (u32)(rate < 0 ? -rate : rate) == 0 && rate < 0) {
            for (i = 0; i < GAMECAM_PMI_COUNT; i++) {
                EGSDisplayAddPoly(display, &mPMI[i]);
            }
            mGameCam.scrimRate = mGameCam.scrimRate >= 0 ? mGameCam.scrimRate : -mGameCam.scrimRate;
        } else if (mGameCam.scrimRate > 0) {
            for (i = 0; i < GAMECAM_PMI_COUNT; i++) {
                EGSDisplayDeletePoly(display, &mPMI[i]);
            }
            mGameCam.scrimRate = -mGameCam.scrimRate;
        }
    }
}


INCLUDE_RODATA("asm/main/nonmatchings/gamecam", jtbl_GameCameraApplyMode);
