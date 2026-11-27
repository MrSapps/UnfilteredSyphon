#include "common.h"
#include "gameobj.h"
#include "gobj.h"
#include "game.h"
#include "scratch.h"
#include "friendly.h"
#include "gamecam.h"
#include "interface.h"
#include "level.h"
#include "path.h"
#include "terrain.h"

/* gamecam.c's data is defined in C (docs/data_migration.md) */



/* Not system.h: its EGSListAdd prototype returns void (egsmisc.c returns the new head). */
typedef struct EGSListNode {
    /* 0x00 */ void *data;
    /* 0x04 */ struct EGSListNode *prev;
    /* 0x08 */ struct EGSListNode *next;
} EGSListNode;

EGSListNode *EGSListAdd(EGSListNode **list, void *data);
void EGSListRemove(EGSListNode **list, EGSListNode *node);
void EGSListFlush(EGSListNode **list);
extern void **gCamera;

/* Script camera position slot (D_80113B2C.slots), 0x14 bytes. */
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
    /* 0x1C */ EGSFrame *frame; /* points at ownFrame, or a caller's frame */
    /* 0x20 */ EGSFrame ownFrame;
    /* 0x44 */
} GameCamShake;

/* Per-mode settings (D_80113BA0), 0x3C bytes. */
typedef struct GameCamModeInfo {
    /* 0x00 */ s32 view; /* index into D_80113B9C */
    /* 0x04 */ EGSFrame *leadFrame;
    /* 0x08 */ EGSFrame *watchFrame;
    /* 0x0C */ u32 scriptType; /* scripted mode: 1, 2, 3 or 9 */
    /* 0x10 */ Gobj *primary;  /* scripted mode */
    /* 0x14 */ Gobj *target;   /* scripted mode */
    /* 0x18 */ VECTOR32 lead;
    /* 0x28 */ VECTOR32 watch;
    /* 0x38 */ u8 cut;
} GameCamModeInfo;

/* Camera view parameters (D_80113B9C), 0x9C bytes. */
typedef struct GameCamView {
    /* 0x00 */ VECTOR32 lead;
    /* 0x10 */ VECTOR32 watch;
    /* 0x20 */ VECTOR32 offset; /* watch point from lead, rotated by angle */
    /* 0x30 */ VECTOR32 angle;
    /* 0x40 */ s32 distance;
    /* 0x44 */ s32 pitch;
    /* 0x48 */ s32 roll;
    /* 0x4C */ VECTOR32 range[3]; /* move-info slots 4, 5, 6 */
    /* 0x7C */ VECTOR32 unk7C;
    /* 0x8C */ VECTOR32 unk8C;
} GameCamView;

/* Game camera state, 0x80113B2C. */
typedef struct GameCamState {
    /* 0x000 */ Gobj *primary;
    /* 0x004 */ Gobj *target;
    /* 0x008 */ s32 unk008;
    /* 0x00C */ EGSFrame *fixedFrame; /* frame the fixed/interaction modes look from */
    /* 0x010 */ EGSFrame frame10;
    /* 0x034 */ EGSFrame frame34;
    /* 0x058 */ s32 mode;
    /* 0x05C */ s32 unk05C;
    /* 0x060 */ s32 action;
    /* 0x064 */ u32 modeMask;   /* bit per active mode */
    /* 0x068 */ s32 joystickMode;
    /* 0x06C */ u32 joystickMask; /* bit per requested joystick mode */
    /* 0x070 */ GameCamView *views;
    /* 0x074 */ GameCamModeInfo *modes;
    /* 0x078 */ s32 *modeData;  /* per mode */
    /* 0x07C */ s32 *modeJoystick; /* per mode: joystick mask bit */
    /* 0x080 */ s32 *joystickModes; /* per joystick mask bit */
    /* 0x084 */ u8 collision;
    /* 0x085 */ u8 unk085;
    /* 0x086 */ u8 cut;
    /* 0x088 */ s32 unk088;
    /* 0x08C */ s32 unk08C;
    /* 0x090 */ s32 unk090;
    /* 0x094 */ s32 unk094;
    /* 0x098 */ void *scrimAnim;
    /* 0x09C */ s32 scrimRate; /* <0: scrolling at -rate */
    /* 0x0A0 */ s8 scrimOn;    /* -1: no scrim */
    /* 0x0A4 */ EGSListNode *shakeList;
    /* 0x0A8 */ GameCamShake shakes[5];
    /* 0x1FC */ s8 shakeSign[3]; /* +-1 per axis, flipped every frame */
    /* 0x200 */ s32 transitionTime;
    /* 0x204 */ EGSListNode *slotList;
    /* 0x208 */ GameCamSlot slots[4];
} GameCamState;

extern GameCamState D_80113B2C; /* .bss, laid out below func_8001AF98 */

void GameSysJoystickSetMode(s32 mode);
s32 func_8001B000(s32 mode, u8 on, u8 flag);
u8 func_8001C2F4(s32 mode, u8 on, u8 *flag, s32 *data);
s32 func_8001C3AC(s32 mode, u8 on);
void CameraDisplay(void *camera, u8 on);
void CameraActivate(void *camera, u8 on);
void SysExeTickQueueTimer(void (*fn)(), s32 ticks, void *arg);
void GameCameraActivate();
u8 func_80022318(u8 *on, s32 mode, VECTOR32 *pos, GameCamSlot *slot);
void EGSFrameSetPosition(EGSFrame *frame, s32 arg1, VECTOR32 *pos);
void GameCameraSetMode(s32 mode, s32 arg1, s32 arg2, s32 arg3, VECTOR32 *lead, VECTOR32 *watch, GameCamSlot *slot, u8 on, u8 flag);
static s32 D_800FE4F8[21]; /* modes with a default distance, -1 terminated */
static s32 D_800FE54C[21]; /* modes with a default pitch, -1 terminated */
void GameCameraModeSetDefaultDistance(s32 mode, s32 distance);
void GameCameraModeSetDefaultPitchAngle(s32 mode, s32 pitch);
void CameraGetDisplay(void *camera, void **display);
void EGSDisplayDeletePoly(void *display, void *poly);
extern void *gLevData;
/* PsyQ RECT */
typedef struct GameCamRect {
    s16 x, y, w, h;
} GameCamRect;

/* Scrim VRAM-scroll primitive: a DR_MOVE with display bookkeeping in front (0x20 bytes). */
typedef struct GameCamPMI {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u8 move[0x18]; /* DR_MOVE */
} GameCamPMI;

extern GameCamPMI mPMI[13];
extern GameCamRect mPMIRect[13];
void SetDrawMove(void *p, GameCamRect *rect, int x, int y);
void LevelGetModel(char *name, void *model);
void EGSFrameCreate(EGSFrame **frame);
void EGSAnimSimpleCreate(void *model, EGSFrame *frame, s32 flags, void *anim);
void FixupEMDGameObject(void *model, void *anim);
EGSListNode *func_8002227C(s32 mode, VECTOR32 *pos, GameCamSlot *slot);
void iScrimRemoveVRAMScroll(void);
u8 func_80022414(s32 mode, VECTOR32 *pos, GameCamSlot *slot);
u8 func_800224F8(s32 mode, VECTOR32 *pos, GameCamSlot *slot);
s32 GameCameraSetModeDefault(u8 on, Gobj *primary, u8 arg2);
void GameCameraModeGetDefaultLeadOffset(s32 mode, VECTOR32 *out);
void GameCameraModeGetDefaultWatchOffset(s32 mode, VECTOR32 *out);
s32 FriendlyGobjGetReferenceY(Gobj *gobj, u8 useMove);

/* What gCamera points at, as far as this file goes. */
/* Animated camera parameter: mode 0 means only value.vx is meaningful. */
typedef struct GameCamParam {
    /* 0x00 */ s32 mode;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ VECTOR32 value;
    /* 0x18 */ u8 unk18[0x20];
    /* 0x38 */ VECTOR32 target;
} GameCamParam; /* 0x48 */

/* The game camera (what gCamera points at), as far as this file goes. */
typedef struct GameCamCamera {
    /* 0x000 */ void **display;
    /* 0x004 */ u8 unk004[0x108];
    /* 0x10C */ VECTOR32 leadOffset;
    /* 0x11C */ u8 unk11C[0x7C];
    /* 0x198 */ VECTOR32 watchOffset;
    /* 0x1A8 */ u8 unk1A8[0xC];
    /* 0x1B4 */ GameCamParam pos;
    /* 0x1FC */ u8 unk1FC[0xFC];
    /* 0x2F8 */ GameCamParam unk2F8;
    /* 0x340 */ u8 unk340[0xFC];
    /* 0x43C */ GameCamParam watch;
    /* 0x484 */ u8 unk484[0xFC];
    /* 0x580 */ GameCamParam eye;
    /* 0x5C8 */ u8 unk5C8[0x240];
    /* 0x808 */ GameCamParam dist;
    /* 0x850 */ u8 unk850[0xFC];
    /* 0x94C */ GameCamParam angle;
    /* 0x994 */ u8 unk994[0xFC];
    /* 0xA90 */ GameCamParam unkA90;
    /* 0xAD8 */ u8 unkAD8[0xFC];
    /* 0xBD4 */ GameCamParam fov;
    /* 0xC1C */ u8 unkC1C[0xF8];
    /* 0xD14 */ EGSFrame *accessFrame; /* CameraAccessFrameInfo result */
    /* 0xD18 */ u8 unkD18[4];
    /* 0xD1C */ VECTOR32 unkD1C;
    /* 0xD2C */ s32 unkD2C;
    /* 0xD30 */ VECTOR32 unkD30;
    /* 0xD40 */ u8 unkD40;
} GameCamCamera;

#define CAM ((GameCamCamera *)gCamera)

extern const VECTOR32 D_800101E4; /* {1, 1, 1} */
extern const VECTOR32 D_800101F4; /* zero */
void EGSGeometry_VectorRotateYXZ(VECTOR32 *in, VECTOR32 *angle, VECTOR32 *out);
void CameraAccessMoveInfo(void *camera, s32 arg1, s32 arg2, s32 arg3);
u8 EGSListFind(EGSListNode **list, s32 arg1, void *data);

typedef struct GameCamSVec {
    s16 vx, vy, vz, pad;
} GameCamSVec;

/* Interpolated camera parameter (func_8001FF08 and friends). */
typedef struct GameCamPlane {
    /* 0x00 */ s32 count;    /* vertices */
    /* 0x04 */ u8 unk04[4];
    /* 0x08 */ GameCamSVec *normal;
    /* 0x0C */ u8 unk0C[6];
    /* 0x12 */ u16 flags; /* bits 4-13: gameObjectsInfo index + 1, 0 for none */
    /* 0x14 */ GameCamSVec *verts[5];
} GameCamPlane;

/* Collision face list node (D_80128990, GameObjectAnim.faceList). */
typedef struct GameCamFace {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ struct GameCamFace *next;
    /* 0x08 */ GameCamPlane plane;
} GameCamFace;

typedef struct GameCamTrack {
    /* 0x00 */ VECTOR32 pos;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ VECTOR32 vel;
    /* 0x24 */ GameCamPlane *plane;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ u8 moving;
    /* 0x39 */ u8 pad39[3];
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ VECTOR32 unk44;
    /* 0x54 */ VECTOR32 unk54;
    /* 0x64 */ VECTOR32 unk64;
    /* 0x74 */ VECTOR32 unk74;
} GameCamTrack;

void func_8001FF08(GameCamTrack *track);
u8 func_800203F0(VECTOR32 *pos, GameCamPlane *plane, s32 radius);
void func_80020978(GameCamTrack *track);

extern s32 gExeTick;
int EGSMathFIXMul(int a, int b);
void EGSDisplayAddPoly(void *display, void *poly);

/* Scrim animation (GSAddAnim); its frame is at 0xC. */
typedef struct GameCamAnim {
    /* 0x0 */ u8 unk0[0xC];
    /* 0xC */ EGSFrame *frame;
} GameCamAnim;

#define ABS(x) ((x) < 0 ? -(x) : (x))

void func_8001E76C(void);
s32 func_8001D91C(void);
void EGSGeometryINT_VectorGetAngleFromXZPlane(VECTOR32 *dir, VECTOR32 *angle);
void func_8001E1DC(void);
void func_8001AF98(void);
s32 func_8001E218(s32 arg0);
s32 func_8001E5D8(VECTOR32 *out);
s32 func_80021BA4(void);

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define FIX12(x) ((x) >= 0 ? (x) >> 12 : -(-(x) >> 12))
/* folds to MAX_EXPR (not distributed into enclosing arithmetic like MAX's COND_EXPR) */
#define MAX2(a, b) ((a) > (b) ? (a) : (b))

/* Axis-aligned box. */
typedef struct GameCamBox {
    VECTOR32 min;
    VECTOR32 max;
} GameCamBox;

void RotMatrixYXZ(GameCamSVec *rot, GOBJ_MATRIX *m);
void CameraAccessFrameInfo(void *camera, s32 arg1, s32 arg2, s32 arg3);
u8 func_80021230(VECTOR32 *cur, VECTOR32 *d, VECTOR32 *dir, VECTOR32 *pos);

extern GameCamSlot D_80112DD0;
extern u8 D_80112DE4[0xD48]; /* the main camera (camera.c's Camera) */
s32 func_8001D568(void);
s32 func_8001ECC8(void);
s32 func_8001F864(GameCamCamera *cam);

/* .sdata (gCamera points at the main camera in this file's .bss, so the camera
 * and gCamera are gamecam.c's; the unreferenced rest up to player.c's .sdata is
 * taken as this file's too) */
void **gCamera = (void **)&D_80112DE4;
static GameCamRect D_8010F714 = { 0, 0, 0x180, 0xF0 }; /* main camera clip */
GameCamRect gMainCameraRect = { 0, 0, 0x200, 0xF0 };
GameCamRect gSniperCameraRect = { 0xA0, 0x50, 0xC0, 0x50 };
s32 gMainCamera = 0;
s32 gSniperCamera[2] = { 0, 0 };
static u8 D_8010F738 = 0;
u8 gPlayInitFlag = 0;
static s16 D_8010F73A = 0;
static s32 D_8010F73C = 0;

/* .sbss */
static s32 D_8010FF78; /* the 4 bytes after it are psylink's 8-alignment */

/* .data */
static GameCamView D_800FCF84[21] = {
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
static GameCamModeInfo D_800FDC50[21] = {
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
static s32 D_800FE13C[21] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
    11, 12, 13, 14, 15, 16, 0x11, 0x12, 0x13, 0x14,
};
static s32 D_800FE190[21] = {
    0, 1, 2, 3, 12, 13, 4, 5, 6, 7, 8,
    9, 10, 11, 14, 15, 16, 0x11, 0x12, 0x13, 0x14,
};
static s32 D_800FE1E4[21] = {
    0, 1, 1, 0, 0, 0, 1, 1, 0, 1, 7,
    1, 4, 3, 2, 2, 2, 2, 7, 5, 5,
};
static s32 D_800FE238[66] = { /* CameraModeFuncs: hooks, then 9 move setups */
    (s32)func_8001D568, (s32)func_8001ECC8, (s32)func_8001F864, 1, 1, 1, -1,
    -1, -1, -1, 1, 1, 2, -1,
    -1, -1, -1, 1, 1, 0, -1,
    -1, -1, -1, 1, 1, 1, -1,
    -1, -1, -1, 0, 2, 2, -1,
    -1, -1, -1, 1, 0, -1, -1,
    -1, -1, -1, 1, 2, 2, -1,
    -1, -1, -1, 1, 2, 2, -1,
    -1, 2, 0, 1, 0, -1, -1,
    -1, -1, -1,
};
static s32 D_800FE340[110] = { /* CameraModeParams */
    0x160, 0x33B, -1, -1, -1, 0, 0x6492, 0x3249,
    0x6492, 0, 0x555, 0x100, 0x555, 0, 0x30000, 0x8000,
    0x30000, 0, -0xC924, -0x3249, -0xC924, 0, 0x1000, 0x1000,
    0x1000, 0, -1, -1, -1, 0, 0x6492, 0x6492,
    0x6492, 0, 0x555, 0x555, 0x555, 0, -1, -1,
    -1, 0, 0x6492, 0x3249, 0x6492, 0, 0x555, 0x100,
    0x555, 0, -0xB000, -0xB000, -0xB000, 0, -0xB60B, -0xB60B,
    -0xB60B, 0, 0x1000, 0x1000, 0x1000, 0, -0x20000, 0,
    0, 0, -0x20000, 0, 0, 0, 0x1000, 0,
    0, 0, -0xB000, -0xB000, -0xB000, 0, -0xB60B, -0xB60B,
    -0xB60B, 0, 0x1000, 0x1000, 0x1000, 0, -0xB000, -0xB000,
    -0xB000, 0, -0xB60B, -0xB60B, -0xB60B, 0, 0x1000, 0x1000,
    0x1000, 0, 0x2D82D, 0, 0, 0, 0x5B05B, 0,
    0, 0, 0x800, 0, 0, 0,
};
static s32 D_800FE4F8[21] = { /* modes with a default distance, -1 terminated */
    0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11,
    14, 15, 16, 0x11, -1, 0, 0, 0, 0, 0,
};
static s32 D_800FE54C[21] = { /* modes with a default pitch, -1 terminated */
    0, 1, 2, 3, 4, 6, 7, 9, 11, 14, 15,
    -1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
u8 mQuipDeaths[68] = { /* XA quip table */
    0x00, 0x00, 0x00, 0x00, 0xBD, 0x00, 0xBE, 0x00, 0xBF, 0x00, 0xC0, 0x00, 0xFF, 0xFF, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
int rcos(int a);
int rsin(int a);
void *memset(void *p, int c, int n);
void CameraInit(void *camera, s32 arg1, VECTOR32 *pos, VECTOR32 *angle, s32 proj, void *arg5, s32 arg6, s32 arg7, void *arg8, void *arg9, s32 arg10, s32 arg11);

int EGSMathFIXDiv(int a, int b);

#define abs(x) __builtin_abs(x)

/* Convex outline in the xz plane (camera bounds). */
typedef struct GameCamOutline {
    /* 0x00 */ s32 count;
    /* 0x04 */ VECTOR32 v[1];
} GameCamOutline;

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

typedef struct GameCamOutline5 {
    /* 0x00 */ s32 count;
    /* 0x04 */ VECTOR32 v[5];
} GameCamOutline5;

void EGSCameraSetProjectionAngle(void *camera, s32 angle);
void EGSFrameSetOrientation(EGSFrame *frame, s32 arg1, VECTOR32 *dir, s32 arg3);
void func_8001EF10(void);
void func_80023D70(void);

void EGSMath_VectorModulus(VECTOR32 *v, s32 *out);
void GTEMath_VectorNormal(VECTOR32 *in, VECTOR32 *out);

INCLUDE_RODATA("asm/main/nonmatchings/gamecam", D_800101E4);

INCLUDE_RODATA("asm/main/nonmatchings/gamecam", D_800101F4);

void CameraSetLeadFrame(void *camera, EGSFrame *frame, VECTOR32 *offset);
void CameraSetWatchFrame(void *camera, EGSFrame *frame, VECTOR32 *offset);
void EGSGeometryFIX_VectorGetAngleFromXZPlane(VECTOR32 *v, s32 *out);
void GameCameraRequestCut(void);

/* camera.c's .text used to end with the next two functions, but they use the game
 * camera state (D_80113B2C) and gCamera, which are this file's: they start gamecam.c */
#define CAM_FRAME ((EGSFrame *)*CAM->display)
void EGSGeometry_AngleToVectorYX(VECTOR32 *angle, VECTOR32 *out);

/* Camera-relative move: v is (side, up, forward) in the camera's XZ heading. */
void func_8001ACA0(VECTOR32 *v, VECTOR32 *out, GameCamCamera *cam) {
    VECTOR32 angle;
    VECTOR32 side;
    VECTOR32 fwd;
    VECTOR32 x;
    GOBJ_MATRIX m;
    s32 *ps;
    s32 *pf;
    s32 up;

    if (D_80113B2C.cut == 0) {
        m.m[0][0] = CAM_FRAME->m[0][0];
        m.m[0][1] = -CAM_FRAME->m[0][1];
        m.m[0][2] = CAM_FRAME->m[0][2];
        m.m[1][0] = -CAM_FRAME->m[1][0];
        m.m[1][1] = CAM_FRAME->m[1][1];
        m.m[1][2] = -CAM_FRAME->m[1][2];
        m.m[2][0] = CAM_FRAME->m[2][0];
        m.m[2][1] = -CAM_FRAME->m[2][1];
        m.m[2][2] = CAM_FRAME->m[2][2];
        x.vx = m.m[0][0];
        x.vy = m.m[1][0];
        x.vz = m.m[2][0];
        fwd.vx = -x.vz;
        fwd.vy = 0;
        fwd.vz = x.vx;
    } else {
        if (CAM->angle.mode == 0) {
            angle.vx = CAM->angle.target.vx;
        } else {
            angle = CAM->angle.target;
        }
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

void func_8001AF98(void) {
    VECTOR32 v;
    GameCamCamera *cam = CAM;

    if (cam->unk2F8.mode == 0) {
        v.vx = cam->unk2F8.value.vx;
    } else {
        v = cam->unk2F8.value;
    }
    func_8001ACA0(&v, (VECTOR32 *)&D_80113B2C.unk088, cam);
}

/* .bss: one block (separate statics would be 16-aligned by aspsx 2.77 and maspsx), with
 * the labels the asm functions use inside the game camera state */
#ifdef _PSYQ
__asm__("\t.bss\nD_80112DD0:\t.space\t20\nD_80112DE4:\t.space\t3400\n"
        "D_80113B2C:\t.space\t4\nD_80113B30:\t.space\t8\nD_80113B38:\t.space\t40\n"
        "D_80113B60:\t.space\t20\nD_80113B74:\t.space\t4\nD_80113B78:\t.space\t4\n"
        "D_80113B7C:\t.space\t4\nD_80113B80:\t.space\t4\nD_80113B84:\t.space\t4\n"
        "D_80113B88:\t.space\t4\nD_80113B8C:\t.space\t16\nD_80113B9C:\t.space\t4\n"
        "D_80113BA0:\t.space\t16\nD_80113BB0:\t.space\t1\nD_80113BB1:\t.space\t1\n"
        "D_80113BB2:\t.space\t2\nD_80113BB4:\t.space\t4\nD_80113BB8:\t.space\t4\n"
        "D_80113BBC:\t.space\t8\nD_80113BC4:\t.space\t4\nD_80113BC8:\t.space\t4\n"
        "D_80113BCC:\t.space\t4\nD_80113BD0:\t.space\t344\nD_80113D28:\t.space\t1\n"
        "D_80113D29:\t.space\t1\nD_80113D2A:\t.space\t6\nD_80113D30:\t.space\t84\n\t.text");
#else
static u8 D_80112DD0_bss[0xFB4];
__asm__(".set D_80112DD0, D_80112DD0_bss\n"
        ".set D_80112DE4, D_80112DD0_bss+0x14\n"
        ".set D_80113B2C, D_80112DD0_bss+0xD5C\n"
        ".set D_80113B30, D_80112DD0_bss+0xD60\n"
        ".set D_80113B38, D_80112DD0_bss+0xD68\n"
        ".set D_80113B60, D_80112DD0_bss+0xD90\n"
        ".set D_80113B74, D_80112DD0_bss+0xDA4\n"
        ".set D_80113B78, D_80112DD0_bss+0xDA8\n"
        ".set D_80113B7C, D_80112DD0_bss+0xDAC\n"
        ".set D_80113B80, D_80112DD0_bss+0xDB0\n"
        ".set D_80113B84, D_80112DD0_bss+0xDB4\n"
        ".set D_80113B88, D_80112DD0_bss+0xDB8\n"
        ".set D_80113B8C, D_80112DD0_bss+0xDBC\n"
        ".set D_80113B9C, D_80112DD0_bss+0xDCC\n"
        ".set D_80113BA0, D_80112DD0_bss+0xDD0\n"
        ".set D_80113BB0, D_80112DD0_bss+0xDE0\n"
        ".set D_80113BB1, D_80112DD0_bss+0xDE1\n"
        ".set D_80113BB2, D_80112DD0_bss+0xDE2\n"
        ".set D_80113BB4, D_80112DD0_bss+0xDE4\n"
        ".set D_80113BB8, D_80112DD0_bss+0xDE8\n"
        ".set D_80113BBC, D_80112DD0_bss+0xDEC\n"
        ".set D_80113BC4, D_80112DD0_bss+0xDF4\n"
        ".set D_80113BC8, D_80112DD0_bss+0xDF8\n"
        ".set D_80113BCC, D_80112DD0_bss+0xDFC\n"
        ".set D_80113BD0, D_80112DD0_bss+0xE00\n"
        ".set D_80113D28, D_80112DD0_bss+0xF58\n"
        ".set D_80113D29, D_80112DD0_bss+0xF59\n"
        ".set D_80113D2A, D_80112DD0_bss+0xF5A\n"
        ".set D_80113D30, D_80112DD0_bss+0xF60\n");
#endif

#ifdef NON_MATCHING
/* regalloc: the original spills the three range radii to the stack and keeps 1 in s2; prologue scheduling */
/* r8R (prologue): combine folds the a2 SI copy into the QI `flag` copy, leaving a NOTE that ends sched.c's
 * unscheduled leading param-copy run after the a0 copy; the QI copy is then birthing-boosted next to the first
 * `a2 = 6`. `s32 flag` + `(u8)flag == 1` keeps `move s7,a2` at the top (orig: mid-prologue, after s5's la).
 * `li a1,1` floats to the top because the unused `on` copy is deleted (no a1 anti-dependence).
 * r14AI (99 -> 9): range block now matches: the radii go through block-local temps into a stack array
 * (scalar stores, so all three loads come first), the D40 stores use two constant-1 pseudos set before
 * the range[2] / range[1] tests (`u8 one`, then the dead param `on` reused), and the D_800101E4 copies go
 * through an inline (la per copy). Left: prologue only. sched1: `li a1,1` (prio 1) is ready from T-17 and
 * loses every tie until the block top; `s32 flag` + a separate one2 keeps `move s7,a2` in the leading
 * param run but scores 13 (on's dead copy note then no longer ends the run after the a0 copy).
 * r15AN: block 0 runs through both calls. Ours: the li a1/a2/a3 args (prio 1, no deps) fill load
 * stalls in LUID order and the D40 const (`li s0,1`, n_sets 1) is birthing-boosted next to its sb.
 * The original fills the same stalls with li a1 (right before the sb), li s0, li a2 (top), so its
 * li s0 is NOT boosted (pseudo set twice) and li a1 outranks li a2 (prio >= the sb's 5, or a later
 * LUID). Named `u8 c1` for the two top D40 stores (single or double set): no change (9);
 * reusing `on` there: 222.
 * r16 (strict 9+8 -> 7+2): a lone `__asm__ volatile("");` after `scale.vz = 1;` (or after CAM->unkD40's
 * first call group, idx 10) fixes the D1C/D30 stores and sched of the first block; clobber-only asm
 * ("$5"/"$6"/"$7") behaves identically (volatile). Left: prologue `sw s7; addu s7,a2` placement (orig
 * after s5's la) and the li a1 / li a2 order around both CameraAccessMoveInfo calls (swapped vs orig).
 * Sweep of up to 3 barriers over the 18 statements and up to 2 barrier/clobber kinds found nothing better. */
/* Loads a camera mode's view: lead/watch frames, offsets, limits and ranges. */
static inline VECTOR32 iOnes(void) { return D_800101E4; }
s32 func_8001B000(s32 mode, u8 on, u8 flag) {
    static const VECTOR32 up = { 0, 1, 0 };
    static const VECTOR32 rangeScale = { 0xC00, 0x1000, 0xC00 };
    GameCamModeInfo *info;
    GameCamView *view;
    VECTOR32 roll;
    VECTOR32 scale;
    VECTOR32 limit;
    VECTOR32 angle;
    VECTOR32 scale2;
    VECTOR32 cur;
    VECTOR32 dir;
    VECTOR32 vec;
    VECTOR32 *factor;
    s32 distance;
    s32 prevMode;
    s32 r6;
    s32 r5;
    s32 r4;

    prevMode = D_80113B2C.mode;
    info = &D_80113B2C.modes[mode];
    view = &D_80113B2C.views[info->view];
    roll = D_800101F4;
    scale = D_800101F4;
    distance = view->distance;
    scale.vx = 1;
    scale.vy = 1;
    scale.vz = 1;
    D_80113B2C.unk05C = 0;
    CAM->unkD1C = view->unk8C;
    CAM->unkD30 = scale;
    CAM->unkD40 = 1;
    CameraAccessMoveInfo(gCamera, 1, 6, 3);
    CAM->unkD1C = view->unk7C;
    CAM->unkD30 = scale;
    CAM->unkD40 = 1;
    CameraAccessMoveInfo(gCamera, 1, 6, 2);
    if (D_80113B2C.slotList != NULL) {
        D_80113B2C.modes[mode].lead = ((GameCamSlot *)D_80113B2C.slotList->data)->pos;
        if (D_80113B2C.frame34.pos.pad == 0) { /* frame not linked */
            D_80113B2C.frame34.pos.vx = D_80113B2C.modes[mode].lead.vx;
            D_80113B2C.frame34.pos.vy = -D_80113B2C.modes[mode].lead.vy;
            D_80113B2C.frame34.pos.vz = D_80113B2C.modes[mode].lead.vz;
        } else {
            EGSFrameSetPosition(&D_80113B2C.frame34, 0, &D_80113B2C.modes[mode].lead);
        }
    }
    limit.vx = -1;
    limit.vy = -1;
    limit.vz = -1;
    switch (mode) {
    case 13:
    case 18:
        info->leadFrame = D_80113B2C.fixedFrame;
        if (D_80113B2C.primary != NULL && D_80113B2C.primary->anim != NULL) {
            info->watchFrame = D_80113B2C.primary->anim->frame;
        }
        if (mode == 13) {
            limit.vx = 0xB60B;
            limit.vy = 0xB60B;
            limit.vz = -1;
        }
        break;
    case 9:
    case 19:
        if (D_80113B2C.primary != NULL && D_80113B2C.primary->anim != NULL) {
            info->leadFrame = D_80113B2C.primary->anim->frame;
        }
        if (D_80113B2C.target != NULL && D_80113B2C.target->anim != NULL) {
            info->watchFrame = D_80113B2C.target->anim->frame;
        }
        limit.vx = 0xB60B;
        limit.vy = 0xB60B;
        limit.vz = -1;
        break;
    case 14:
    case 15:
    case 16:
    case 17:
        if (D_80113B2C.primary != NULL && D_80113B2C.primary->anim != NULL) {
            info->leadFrame = D_80113B2C.primary->anim->frame;
        }
        info->watchFrame = NULL;
        scale.vx = 1;
        scale.vy = 0;
        scale.vz = 0;
        if (mode == 17) {
            angle.vx = view->angle.vx;
        } else {
            s32 d;

            scale.vx = 1;
            scale.vy = 0;
            scale.vz = 0;
            if (CAM->angle.mode == 0) {
                cur.vx = CAM->angle.value.vx;
            } else {
                cur = CAM->angle.value;
            }
            d = view->angle.vx - cur.vx;
            if (d >= 0 ? d <= 0x140 : cur.vx - view->angle.vx <= 0x140) {
                angle.vx = view->angle.vx;
            } else {
                angle.vx = cur.vx;
            }
            dir.vx = info->leadFrame->m[0][2];
            dir.vy = info->leadFrame->m[1][2];
            dir.vz = info->leadFrame->m[2][2];
            dir.vy = -dir.vy;
            vec.vy = ratan2(dir.vx, dir.vz);
            EGSGeometryFIX_VectorGetAngleFromXZPlane(&dir, &vec.vx);
            vec.vz = 0;
            angle.vy = vec.vy;
        }
        CAM->unkD1C = angle;
        CAM->unkD30 = scale;
        CAM->unkD40 = 1;
        CameraAccessMoveInfo(gCamera, 1, 6, 1);
        break;
    case 20:
        D_80113B2C.unk05C = D_80113B2C.modes[mode].scriptType;
        D_80113B2C.primary = D_80113B2C.modes[mode].primary;
        D_80113B2C.target = D_80113B2C.modes[mode].target;
        vec = D_80113B2C.modes[mode].lead;
        angle = D_80113B2C.modes[mode].watch;
        D_80113B2C.cut = D_80113B2C.modes[mode].cut;
        switch (D_80113B2C.modes[mode].scriptType) {
        case 1:
            D_80113B2C.target = NULL;
            if (D_80113B2C.primary != NULL && D_80113B2C.primary->anim != NULL) {
                info->leadFrame = D_80113B2C.primary->anim->frame;
            }
            info->watchFrame = NULL;
            scale2.vx = 1;
            scale2.vy = 1;
            scale2.vz = 0;
            CAM->unkD1C = angle;
            CAM->unkD30 = scale2;
            CAM->unkD40 = 1;
            CameraAccessMoveInfo(gCamera, 2, 6, 1);
            break;
        case 2:
            D_80113B2C.target = NULL;
            info->leadFrame = &D_80113B2C.frame34;
            if (D_80113B2C.primary != NULL && D_80113B2C.primary->anim != NULL) {
                info->watchFrame = D_80113B2C.primary->anim->frame;
            }
            EGSFrameSetPosition(&D_80113B2C.frame34, 0, &vec);
            view->distance = 0;
            break;
        case 3:
            D_80113B2C.primary = NULL;
            D_80113B2C.target = NULL;
            info->leadFrame = &D_80113B2C.frame34;
            info->watchFrame = NULL;
            EGSFrameSetPosition(&D_80113B2C.frame34, 0, &vec);
            scale2.vx = 1;
            scale2.vy = 1;
            scale2.vz = 0;
            CAM->unkD1C = angle;
            CAM->unkD30 = scale2;
            CAM->unkD40 = 1;
            CameraAccessMoveInfo(gCamera, 2, 6, 1);
            view->distance = 0;
            break;
        case 9:
            D_80113B2C.target = NULL;
            if (D_80113B2C.primary != NULL && D_80113B2C.primary->anim != NULL) {
                info->leadFrame = D_80113B2C.primary->anim->frame;
            }
            info->watchFrame = NULL;
            break;
        }
        break;
    case 4:
        break;
    case 1:
        scale2 = up;
        CameraAccessFrameInfo(gCamera, 0, 0, 4);
        angle = CAM->unkD1C;
        CAM->unkD1C = angle;
        CAM->unkD30 = scale2;
        CAM->unkD40 = 1;
        CameraAccessMoveInfo(gCamera, 1, 6, 1);
        /* fallthrough */
    default:
        if (D_80113B2C.primary != NULL && D_80113B2C.primary->anim != NULL) {
            info->leadFrame = D_80113B2C.primary->anim->frame;
        }
        info->watchFrame = info->leadFrame;
        if (mode == 5 || mode == 12) {
            scale.vx = 1;
            scale.vy = 0;
            scale.vz = 0;
            CAM->unkD1C = view->angle;
            CAM->unkD30 = scale;
            CAM->unkD40 = 1;
            CameraAccessMoveInfo(gCamera, 1, 6, 1);
            if (mode == 5) {
                limit.vx = -1;
                limit.vy = 0x38E38;
                limit.vz = -1;
            }
        } else {
            limit.vx = 0xB60B;
            limit.vy = -1;
            limit.vz = -1;
        }
        break;
    }
    scale.vx = 1;
    scale.vy = 1;
    scale.vz = 0;
    CAM->unkD1C = limit;
    CAM->unkD30 = scale;
    CAM->unkD40 = 1;
    CameraAccessMoveInfo(gCamera, 1, 6, 5);
    D_80113B2C.mode = mode;
    CameraSetLeadFrame(gCamera, info->leadFrame, &view->lead);
    CameraSetWatchFrame(gCamera, info->watchFrame, &view->watch);
    scale.vx = 1;
    scale.vy = 1;
    scale.vz = 1;
    CAM->unkD1C = view->offset;
    CAM->unkD30 = scale;
    CAM->unkD40 = 1;
    CameraAccessMoveInfo(gCamera, 1, 1, 1);
    if (prevMode == 19) {
        CAM->unkD1C = view->offset;
        CAM->unkD30 = scale;
        CameraAccessMoveInfo(gCamera, 1, 1, 0);
    }
    scale.vx = 1;
    scale.vy = 1;
    scale.vz = 1;
    CAM->unkD1C = view->angle;
    CAM->unkD30 = scale;
    CAM->unkD40 = 1;
    CameraAccessMoveInfo(gCamera, 1, 7, 1);
    if (prevMode == 19) {
        CAM->unkD1C = view->angle;
        CAM->unkD30 = scale;
        CameraAccessMoveInfo(gCamera, 1, 7, 0);
    }
    CAM->unkD1C.vx = view->distance;
    CAM->unkD40 = 1;
    CameraAccessMoveInfo(gCamera, 1, 5, 1);
    if (prevMode == 19) {
        CAM->unkD1C.vx = view->distance;
        CameraAccessMoveInfo(gCamera, 1, 5, 0);
    }
    if (view->pitch >= 0) {
        CAM->unkD1C.vx = view->pitch;
        CAM->unkD40 = 1;
        CameraAccessMoveInfo(gCamera, 1, 8, 1);
    }
    roll.vy = view->roll;
    scale.vx = 0;
    scale.vy = 1;
    scale.vz = 0;
    CAM->unkD1C = roll;
    CAM->unkD30 = scale;
    CAM->unkD40 = 1;
    CameraAccessMoveInfo(gCamera, 1, 6, 4);
    scale.vx = 1;
    scale.vy = 1;
    scale.vz = 1;
    angle = rangeScale;
    if (mode == 15 || mode == 16 || mode == 14) {
        factor = NULL;
    } else {
        factor = &angle;
    }
    {
        s32 rr[3];
        u8 one;

        {
            s32 a = view->range[2].vx;
            s32 b = view->range[1].vx;
            s32 c = view->range[0].vx;

            rr[0] = a;
            rr[1] = b;
            rr[2] = c;
        }
        one = 1;
        if (&view->range[2] != NULL) {
            CAM->unkD1C = view->range[2];
            CAM->unkD30 = scale;
            CAM->unkD40 = one;
            CameraAccessMoveInfo(gCamera, 1, 0, 6);
            scale2 = view->range[2];
            if (factor != NULL) {
                if (scale2.vx > 0) {
                    scale2.vx = FIX12(scale2.vx * factor->vx);
                }
                if (scale2.vy > 0) {
                    scale2.vy = FIX12(scale2.vy * factor->vy);
                }
                if (scale2.vz > 0) {
                    scale2.vz = FIX12(scale2.vz * factor->vz);
                }
            }
            CAM->unkD1C = scale2;
            CAM->unkD30 = scale;
            CAM->unkD40 = one;
            CameraAccessMoveInfo(gCamera, 1, 3, 6);
        }
        cur = iOnes();
        scale2.vx = rr[0];
        scale2.vy = rr[0];
        scale2.vz = rr[0];
        CAM->unkD1C = scale2;
        CAM->unkD30 = cur;
        CAM->unkD40 = one;
        CameraAccessMoveInfo(gCamera, 1, 2, 6);
        on = 1;
        if (&view->range[1] != NULL) {
            CAM->unkD1C = view->range[1];
            CAM->unkD30 = scale;
            CAM->unkD40 = on;
            CameraAccessMoveInfo(gCamera, 1, 0, 5);
            CAM->unkD1C = view->range[1];
            CAM->unkD30 = scale;
            CAM->unkD40 = on;
            CameraAccessMoveInfo(gCamera, 1, 3, 5);
        }
        cur = iOnes();
        scale2.vx = rr[1];
        scale2.vy = rr[1];
        scale2.vz = rr[1];
        CAM->unkD1C = scale2;
        CAM->unkD30 = cur;
        CAM->unkD40 = on;
        CameraAccessMoveInfo(gCamera, 1, 2, 5);
        if (&view->range[0] != NULL) {
            CAM->unkD1C = view->range[0];
            CAM->unkD30 = scale;
            CAM->unkD40 = on;
            CameraAccessMoveInfo(gCamera, 1, 0, 4);
            CAM->unkD1C = view->range[0];
            CAM->unkD30 = scale;
            CAM->unkD40 = on;
            CameraAccessMoveInfo(gCamera, 1, 3, 4);
        }
        cur = iOnes();
        scale2.vx = rr[2];
        scale2.vy = rr[2];
        scale2.vz = rr[2];
        CAM->unkD1C = scale2;
        CAM->unkD30 = cur;
        CAM->unkD40 = on;
        CameraAccessMoveInfo(gCamera, 1, 2, 4);
    }
    if (flag == 1) {
        GameCameraRequestCut();
    }
    view->distance = distance;
    return 1;
}
#else
INCLUDE_ASM("asm/main/nonmatchings/gamecam", func_8001B000);
#endif

u8 func_8001C2F4(s32 mode, u8 on, u8 *flag, s32 *data) {
    s32 i;

    if (!on) {
        if (!(D_80113B2C.modeMask & (1 << mode))) {
            return 0;
        }
        D_80113B2C.modeMask &= ~(1 << mode);
    } else {
        D_80113B2C.modeMask |= 1 << mode;
    }
    for (i = 20; i >= 0; i--) {
        if (D_80113B2C.modeMask & (1 << i)) {
            if (mode < i) {
                return 0;
            }
            *data = D_80113B2C.modeData[i];
            return 1;
        }
    }
    return 0;
}

s32 func_8001C3AC(s32 mode, u8 on) {
    s32 bit = D_80113B2C.modeJoystick[mode];
    s32 i;

    if (!on) {
        if (!(D_80113B2C.joystickMask & (1 << bit))) {
            return 0;
        }
        D_80113B2C.joystickMask &= ~(1 << bit);
    } else {
        D_80113B2C.joystickMask |= 1 << bit;
    }
    for (i = 20; i >= 0; i--) {
        if (D_80113B2C.joystickMask & (1 << i)) {
            GameSysJoystickSetMode(D_80113B2C.joystickModes[i]);
            D_80113B2C.joystickMode = D_80113B2C.joystickModes[i];
            return 1;
        }
    }
    GameSysJoystickSetMode(5);
    D_80113B2C.joystickMode = 5;
    return 1;
}

s32 GameCameraGetMode(void) {
    return D_80113B2C.mode;
}

u8 GameCameraCheckMode(s32 mode) {
    return D_80113B2C.mode == mode;
}

s32 GameCameraGetAction(void) {
    return D_80113B2C.action;
}

s32 GameCameraCheckAction(s32 action) {
    return D_80113B2C.action == action;
}

void GameCameraSetAction(s32 action) {
    D_80113B2C.action = action;
}

s32 GameCameraCheckJoystickMode(s32 mode) {
    return D_80113B2C.joystickMode == mode;
}

s32 GameCameraSetModeDefault(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 0;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeFixedDirection(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 1;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeFollowAndWatch(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 2;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeGetBehind(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 3;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeSnapToWall(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 4;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeHang(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 5;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeWaist(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 6;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeHead(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 7;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeStrafe(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 8;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeTarget(u8 on, Gobj *primary, Gobj *target, u8 arg3) {
    u8 flag = arg3;
    s32 data;
    s32 mode = 9;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        if (target != NULL) {
            D_80113B2C.target = target;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeFirstPerson(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 10;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeRail(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 11;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeElevator(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 12;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeFixed(u8 on, Gobj *primary, VECTOR32 *pos, GameCamSlot *slot, u8 arg4) {
    u8 flag;
    s32 data;
    s32 mode = 13;

    flag = arg4;
    if (func_80022318(&on, mode, pos, slot)) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        if (pos != NULL) {
            EGSFrameSetPosition(&D_80113B2C.frame34, 0, pos);
        } else {
            VECTOR32 v;

            v.vx = (*(EGSFrame **)*gCamera)->pos.vx;
            v.vy = (*(EGSFrame **)*gCamera)->pos.vy;
            v.vz = (*(EGSFrame **)*gCamera)->pos.vz;
            v.vy = -v.vy;
            EGSFrameSetPosition(&D_80113B2C.frame34, 0, &v);
        }
        D_80113B2C.fixedFrame = &D_80113B2C.frame34;
        if (func_8001C2F4(mode, on, &flag, &data) == 1) {
            func_8001B000(data, on, flag);
        }
        func_8001C3AC(mode, on);
    }
    return 1;
}

s32 GameCameraSetModeLook(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 14;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeAim(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 15;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeSniper(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 16;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

s32 GameCameraSetModeGrenade(u8 on, Gobj *primary, u8 arg2) {
    u8 flag = arg2;
    s32 data;
    s32 mode = 17;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
    return 1;
}

void GameCameraSetModeInteraction(u8 on, Gobj *primary, VECTOR32 *pos, GameCamSlot *slot, u8 arg4) {
    u8 flag;
    s32 data;
    s32 mode = 18;

    flag = arg4;
    if (func_80022318(&on, mode, pos, slot)) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        if (pos != NULL) {
            EGSFrameSetPosition(&D_80113B2C.frame34, 0, pos);
        } else {
            VECTOR32 v;

            v.vx = (*(EGSFrame **)*gCamera)->pos.vx;
            v.vy = (*(EGSFrame **)*gCamera)->pos.vy;
            v.vz = (*(EGSFrame **)*gCamera)->pos.vz;
            v.vy = -v.vy;
            EGSFrameSetPosition(&D_80113B2C.frame34, 0, &v);
        }
        D_80113B2C.fixedFrame = &D_80113B2C.frame34;
        if (func_8001C2F4(mode, on, &flag, &data) == 1) {
            func_8001B000(data, on, flag);
        }
        func_8001C3AC(mode, on);
    }
}

void GameCameraSetModeScripted(u8 on, Gobj *primary, Gobj *target, u8 arg3) {
    u8 flag = arg3;
    s32 data;
    s32 mode = 19;

    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        if (primary != NULL) {
            D_80113B2C.primary = primary;
        }
        if (target != NULL) {
            D_80113B2C.target = target;
        }
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
}

void func_8001D26C(s32 idx, s32 arg1, s32 arg2, s32 arg3, VECTOR32 *lead, VECTOR32 *watch, u8 arg6) {
    D_80113B2C.modes[idx].scriptType = arg1;
    if (arg2) {
        D_80113B2C.modes[idx].primary = (Gobj *)arg2;
    }
    if (arg3) {
        D_80113B2C.modes[idx].target = (Gobj *)arg3;
    }
    if (lead != NULL) {
        D_80113B2C.modes[idx].lead = *lead;
    }
    if (watch != NULL) {
        D_80113B2C.modes[idx].watch = *watch;
    }
    D_80113B2C.modes[idx].cut = arg6;
}

void GameCameraSetMode(s32 mode, s32 arg1, s32 arg2, s32 arg3, VECTOR32 *lead, VECTOR32 *watch, GameCamSlot *slot, u8 on, u8 flag) {
    s32 data;

    if (arg1 == 2 && !func_80022318(&on, mode, lead, slot)) {
        return;
    }
    func_8001D26C(D_80113B2C.modeData[mode], arg1, arg2, arg3, lead, watch, flag);
    if (func_8001C2F4(mode, on, &flag, &data) == 1) {
        func_8001B000(data, on, flag);
    }
    func_8001C3AC(mode, on);
}

void GameCameraSetModeDeath(u8 on, s32 arg1, s32 arg2, s32 arg3, VECTOR32 *lead, VECTOR32 *watch, GameCamSlot *slot, u8 flag) {
    GameCameraSetMode(20, arg1, arg2, arg3, lead, watch, slot, on, flag);
}

void GameCameraResetModeToDefault(u8 flag) {
    s32 i;

    for (i = 1; i < 21; i++) {
        GameCameraSetMode(i, 0, 0, 0, NULL, NULL, NULL, 0, flag);
    }
    EGSListFlush(&D_80113B2C.slotList);
    GameCameraSetMode(0, 0, 0, 0, NULL, NULL, NULL, 1, flag);
    D_80113B2C.action = 0;
}

s32 func_8001D568(void) {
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
    CameraAccessFrameInfo(gCamera, 0, 1, 0);
    frames[0] = CAM->accessFrame;
    CameraAccessFrameInfo(gCamera, 0, 2, 0);
    gobj = NULL;
    frames[1] = CAM->accessFrame;
    for (i = 0; i < 2; i++) {
        switch (i) {
        case 0:
            gobj = D_80113B2C.primary;
            break;
        case 1:
            gobj = D_80113B2C.target;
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
            GameCameraModeGetDefaultLeadOffset(D_80113B2C.mode, &offset);
        } else {
            GameCameraModeGetDefaultWatchOffset(D_80113B2C.mode, &offset);
        }
        if (!GameCameraCheckMode(0xE) && !GameCameraCheckMode(0xF) && !GameCameraCheckMode(0x10) &&
            !GameCameraCheckMode(0xA) &&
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
                if (i == 0 && D_80113B2C.mode == 0x14 && D_80113B2C.unk05C != 9) {
                    offset.vy -= 0x20;
                } else if (height < 0xEA) {
                    offset.vy = offset.vy - (height - 0x69);
                }
            }
        }
        if (frame == frames[0]) {
            CAM->leadOffset = offset;
        } else {
            CAM->watchOffset = offset;
        }
    }
}

/* Leftover of a removed computation; the frame keeps an outgoing-argument area. */
void func_8001D89C(VECTOR32 *pos) {
    u8 args[0x10];
    VECTOR32 in;
    VECTOR32 out;
    u8 unused[0x48];

    in = *pos;
    if (((GameCamCamera *)gCamera)->unkA90.mode == 0) {
        out.vx = ((GameCamCamera *)gCamera)->unkA90.value.vx;
    } else {
        out = ((GameCamCamera *)gCamera)->unkA90.value;
    }
    pos->vx = out.vx;
}

/* Camera angle: aims along the lead->watch line, easing toward it within a dead zone
 * scaled by the fov. The fov fetch copies a whole vector into one word (as the
 * original does, spilling over the saved registers above it). 'up' doubles as the
 * delta in the pitch arms (keeps it in v1, as the original allocates it). */
s32 func_8001D91C(void) {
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

    angle = D_800101F4;
    scale = D_800101F4;
    CameraAccessFrameInfo(gCamera, 0, 1, 0);
    frames[0] = CAM->accessFrame;
    CameraAccessFrameInfo(gCamera, 0, 2, 0);
    frames[1] = CAM->accessFrame;
    if (frames[1] != NULL) {
        if ((GameCameraCheckMode(0) || GameCameraCheckMode(1) || GameCameraCheckMode(2) ||
             GameCameraCheckMode(3) || GameCameraCheckMode(8)) &&
            D_80113B2C.action == 5) {
            goto aim_lead;
        }
        if ((u32)D_80113B2C.mode < 2 || D_80113B2C.mode == 8 || D_80113B2C.unk05C == 3 ||
            D_80113B2C.unk05C == 1) {
            if (CAM->angle.mode == 0) {
                angle.vx = CAM->angle.target.vx;
            } else {
                angle = CAM->angle.target;
            }
            scale.vx = 1;
            scale.vy = 1;
            scale.vz = 0;
            func_8001D89C(&angle);
        } else if (frames[0] == frames[1] || D_80113B2C.mode == 4) {
            if (D_80113B2C.mode == 2) {
                at.vx = (*(EGSFrame **)CAM->display)->pos.vx;
                at.vy = (*(EGSFrame **)CAM->display)->pos.vy;
                at.vz = (*(EGSFrame **)CAM->display)->pos.vz;
                at.vy = -at.vy;
                CameraAccessFrameInfo(gCamera, 0, 1, 1);
                from = CAM->unkD1C;
                from.vx += D_80113B2C.unk088;
                from.vy += D_80113B2C.unk08C;
                from.vz += D_80113B2C.unk090;
                dir.vx = from.vx - at.vx;
                dir.vy = from.vy - at.vy;
                dir.vz = from.vz - at.vz;
            } else {
            aim_lead:
                CameraAccessFrameInfo(gCamera, 0, 1, 7);
                dir = CAM->unkD1C;
            }
            angle.vy = ratan2(dir.vx, dir.vz);
            EGSGeometryINT_VectorGetAngleFromXZPlane(&dir, &angle);
            angle.vz = 0;
            scale.vx = 1;
            scale.vy = 1;
            scale.vz = 0;
            func_8001D89C(&angle);
        } else {
            CameraAccessFrameInfo(gCamera, 0, 2, 1);
            at = CAM->unkD1C;
            if (!D_80113B2C.cut) {
                if (CAM->eye.mode == 0) {
                    eye.vx = CAM->eye.target.vx;
                } else {
                    eye = CAM->eye.target;
                }
            } else {
                CameraAccessFrameInfo(gCamera, 0, 1, 1);
                eye = CAM->unkD1C;
            }
            dir.vx = at.vx - eye.vx;
            dir.vz = at.vz - eye.vz;
            dir.vy = at.vy - eye.vy;
            angle.vy = ratan2(dir.vx, dir.vz);
            EGSGeometryINT_VectorGetAngleFromXZPlane(&dir, &angle);
            angle.vz = 0;
            if (CAM->angle.mode == 0) {
                cur.vx = CAM->angle.target.vx;
            } else {
                cur = CAM->angle.target;
            }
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
            if (CAM->fov.mode == 0) {
                fov = CAM->fov.target.vx;
            } else {
                *(VECTOR32 *)&fov = CAM->fov.target;
            }
            if (D_80113B2C.mode == 13 || D_80113B2C.mode == 19) {
                lim = 0;
            } else if (D_80113B2C.mode == 20) {
                lim = fov * 7 / 50;
            } else if (D_80113B2C.mode != 9) {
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
            if (D_80113B2C.mode == 19 || D_80113B2C.mode == 20) {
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
        CAM->unkD1C = angle;
    } else if (D_80113B2C.unk05C == 3) {
        if (CAM->angle.mode == 0) {
            angle.vx = CAM->angle.target.vx;
        } else {
            angle = CAM->angle.target;
        }
        scale.vx = 1;
        scale.vy = 1;
        scale.vz = 0;
        CAM->unkD1C = angle;
    } else if (D_80113B2C.unk05C == 9) {
        if (CAM->angle.mode == 0) {
            angle.vx = CAM->angle.target.vx;
        } else {
            angle = CAM->angle.target;
        }
        angle.vy += 0x22;
        if (CAM->unkA90.mode == 0) {
            cur.vx = CAM->unkA90.value.vx;
        } else {
            cur = CAM->unkA90.value;
        }
        scale.vx = 1;
        scale.vy = 1;
        scale.vz = 0;
        angle.vx = cur.vx;
        CAM->unkD1C = angle;
    } else {
        return 1;
    }
    CAM->unkD30 = scale;
    CAM->unkD40 = 0;
    CameraAccessMoveInfo(gCamera, 1, 6, 1);
    return 1;
}

/* As func_8001D89C: only the copy of a zero vector is left. */
void func_8001E1DC(void) {
    u8 args[0x10];
    VECTOR32 v;
    u8 unused[0x50];

    v = D_800101F4;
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

/* As in func_8001F864, the distance fetch writes a whole vector over a single word. */
s32 func_8001E218(s32 arg0) {
    VECTOR32 cur;
    VECTOR32 angle;
    VECTOR32 dir;
    VECTOR32 off;
    VECTOR32 eye;
    VECTOR32 scale;

    scale = D_800101F4;
    if (CAM->angle.mode == 0) {
        angle.vx = CAM->angle.value.vx;
    } else {
        angle = CAM->angle.value;
    }
    iAngleDir(&angle, &dir);
    {
    s32 dist;

    if (CAM->dist.mode == 0) {
        dist = CAM->dist.value.vx;
    } else {
        *(VECTOR32 *)&dist = CAM->dist.value;
    }
    off.vx = EGSMathFIXMul(dir.vx, dist);
    off.vy = EGSMathFIXMul(dir.vy, dist);
    off.vz = EGSMathFIXMul(dir.vz, dist);
    }
    CameraAccessFrameInfo(gCamera, 0, 1, 1);
    cur = CAM->unkD1C;
    cur.vx += D_80113B2C.unk088;
    cur.vy += D_80113B2C.unk08C;
    cur.vz += D_80113B2C.unk090;
    eye.vx = cur.vx - off.vx;
    eye.vy = cur.vy - off.vy;
    eye.vz = cur.vz - off.vz;
    if (D_80113B2C.mode == 5) {
        VECTOR32 p;
        VECTOR32 delta;
        s32 len;

        if (CAM->pos.mode == 0) {
            p.vx = CAM->pos.target.vx;
        } else {
            p = CAM->pos.target;
        }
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
    CAM->unkD1C = eye;
    CAM->unkD30 = scale;
    CAM->unkD40 = 0;
    CameraAccessMoveInfo(gCamera, 1, 0, 1);
    return 1;
}

s32 func_8001E5D8(VECTOR32 *out) {
    VECTOR32 pos;
    VECTOR32 angle;
    VECTOR32 off;
    VECTOR32 scale;

    scale = D_800101E4;
    if (CAM->angle.mode == 0) {
        angle.vx = CAM->angle.value.vx;
    } else {
        angle = CAM->angle.value;
    }
    off.vx = 0;
    off.vy = 0;
    off.vz = 0x2C0;
    EGSGeometry_VectorRotateYXZ(&off, &angle, &off);
    if (CAM->pos.mode == 0) {
        pos.vx = CAM->pos.target.vx;
    } else {
        pos = CAM->pos.target;
    }
    out->vx = pos.vx + off.vx;
    out->vy = pos.vy + off.vy;
    out->vz = pos.vz + off.vz;
    CAM->unkD1C = *out;
    CAM->unkD30 = scale;
    CAM->unkD40 = 0;
    CameraAccessMoveInfo(gCamera, 1, 2, 1);
    return 1;
}

/* Fetches an animated parameter's target (only .vx when the parameter is scalar). */
#define GAMECAM_PARAM_TARGET(param, out) \
    if ((param).mode == 0) {            \
        (out).vx = (param).target.vx;   \
    } else {                            \
        (out) = (param).target;         \
    }

/* Cut: snaps every camera parameter straight to its target. The scalar fetches copy a
 * whole vector into one word, as in func_8001F864. */
void func_8001E76C(void) {
    VECTOR32 pos;
    VECTOR32 unk2F8;
    VECTOR32 angle;
    VECTOR32 unkA90;
    VECTOR32 watch;
    VECTOR32 eye;
    VECTOR32 ones;
    s32 dist;
    s32 fov;

    if (CAM->dist.mode == 0) {
        dist = CAM->dist.target.vx;
    } else {
        *(VECTOR32 *)&dist = CAM->dist.target;
    }
    CAM->unkD1C.vx = dist;
    CameraAccessMoveInfo(gCamera, 1, 5, 0);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    GAMECAM_PARAM_TARGET(CAM->unkA90, unkA90);
    CAM->unkD1C = unkA90;
    CAM->unkD30 = ones;
    CameraAccessMoveInfo(gCamera, 1, 7, 0);
    func_8001D91C();
    GAMECAM_PARAM_TARGET(CAM->angle, angle);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    CAM->unkD1C = angle;
    CAM->unkD30 = ones;
    CameraAccessMoveInfo(gCamera, 1, 6, 0);
    func_8001E1DC();
    GAMECAM_PARAM_TARGET(CAM->unk2F8, unk2F8);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    CAM->unkD1C = unk2F8;
    CAM->unkD30 = ones;
    CameraAccessMoveInfo(gCamera, 1, 1, 0);
    func_8001AF98();
    func_8001E218(0);
    GAMECAM_PARAM_TARGET(CAM->pos, pos);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    CAM->unkD1C = pos;
    CAM->unkD30 = ones;
    CameraAccessMoveInfo(gCamera, 1, 0, 0);
    func_8001E5D8(&watch);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    CAM->unkD1C = watch;
    CAM->unkD30 = ones;
    CAM->unkD40 = 0;
    CameraAccessMoveInfo(gCamera, 1, 2, 1);
    CAM->unkD1C = watch;
    CAM->unkD30 = ones;
    CameraAccessMoveInfo(gCamera, 1, 2, 0);
    SCRATCH_CALL0(func_80021BA4);
    GAMECAM_PARAM_TARGET(CAM->eye, eye);
    ones.vx = 1;
    ones.vy = 1;
    ones.vz = 1;
    CAM->unkD1C = eye;
    CAM->unkD30 = ones;
    CameraAccessMoveInfo(gCamera, 1, 3, 0);
    if (CAM->fov.mode == 0) {
        fov = CAM->fov.target.vx;
    } else {
        *(VECTOR32 *)&fov = CAM->fov.target;
    }
    CAM->unkD1C.vx = fov;
    CameraAccessMoveInfo(gCamera, 1, 8, 0);
}

s32 func_8001ECC8(void) {
    VECTOR32 pos;

    if (D_80113B2C.cut == 1) {
        func_8001E76C();
    } else {
        func_8001D91C();
        func_8001E1DC();
        func_8001AF98();
        func_8001E218(0);
        func_8001E5D8(&pos);
        SCRATCH_CALL0(func_80021BA4);
    }
    if (D_80113B2C.action == 7 ||
        (D_80113B2C.unk085 && !GameCameraCheckMode(14) && !GameCameraCheckMode(15) &&
         !GameCameraCheckMode(16) && !GameCameraCheckMode(10))) {
        VECTOR32 lo = { -1, 0, -1, 0 };
        VECTOR32 hi = { 1, 0, 1, 0 };

        CAM->unkD1C = lo;
        CAM->unkD30 = hi;
        CAM->unkD40 = 0;
        CameraAccessMoveInfo(gCamera, 1, 0, 5);
        CAM->unkD1C = lo;
        CAM->unkD30 = hi;
        CAM->unkD40 = 0;
        CameraAccessMoveInfo(gCamera, 1, 3, 5);
    }
    if (D_80113B2C.transitionTime != 0 && D_80113B2C.transitionTime > 0) {
        D_80113B2C.transitionTime--;
    }
    D_80113B2C.cut = 0;
    return 1;
}

int rand(void);
int SquareRoot0(int a);
s32 EGSDeviceControllerVibrate(s32 cmd, s32 value, s32 ticks);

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

#ifdef NON_MATCHING
/* r6H: rumble tail matches with a block-local `u8 inRange` (28 left, all in the src/d/a block below).
 * The original keeps BOTH src.vy stores (raw, then negated), so a frame->pos.vz load sat between
 * them in the source (GET_POS order: vx, vy, vz, vy = -vy); flow kills the raw store otherwise.
 * GET_POS order + `s32 *pa = &a.vx` gives 25 but the d/a store order still differs.
 * scheduling/regalloc in the distance-fade block (d.vx kept live in a1). The original's d.vx/
 * d.vy and the negated src.vy stores sit in the block after abs(d.vy), and src.vz is loaded
 * before that abs, so the source order there differs. The 0x38 rumble case is laid out last:
 * `if (!inRange || r >= 0x39) { v = inRange ? r : 0xFF; } else { v = 0x38; }` fixes the
 * layout (inRange is then computed into v0 and copied to a0, the original sets a0 directly).
 * r4G: abs is __builtin_abs (one abssi2 insn), so src/d/a is a single sched block. The
 * shake->frame reloads (in-struct, varying address) depend on every in-struct stack store;
 * in the original they pass the d.vx/d.vy stores, so those were probably scalar stores
 * (`s32 *pd = &d.vx; pd[0] = ...`): d/a via pointers gives 25-27, order still differs.
 * r7M: GET order (src.vx/vy/vz loads, then src.vy = -src.vy) + iEdgeLength order (d.vx, d.vy, a.vx,
 * d.vz, a.vy, a.vz) with `s32 *pa = &a.vx` = 25; orig keeps d.vz live past abs (abs into a new reg,
 * d.vz stored after) and loads pos.vz first.
 * r8R: in the original frame->pos.vy is loaded BEFORE the a.vx store (so a.vx = abs(d.vx) follows the src.vy
 * load in source) and the d.vx/d.vy stores sink below the pos.vz frame reload (scalar `s32 *pd = &d.vx`):
 * src.vx, pd[0], src.vy, a.vx, src.vz, src.vy = -src.vy, pd[1], a.vy, pd[2], a.vz = 27 (4 imm) with both
 * src.vy stores kept. Left: orig loads pos.vx/pos.vz at the block start and pos.vy right after f->pos.vy.
 * r9X: `pd[1]`/`pd[2]` through one pointer are still MEM_IN_STRUCT (only pd[0] was scalar); one pointer per field
 * (*px/*py/*pz) makes all three d stores scalar so they sink like the original's: natural order = 21 (d tail now
 * matches incl. d.vz kept past abs), but the raw src.vy store is dead again (-2). Keeping it needs a frame load
 * between src.vy and its negation; best such order (SX SY DX SZ AX DZ AZ NY DY AY) = 23.
 * r10AA (21 -> 4): d.vy written as `-src.vy - pos.vy` BEFORE `src.vy = -src.vy` puts the *py store between the
 * raw and negated src.vy stores, so flow's consecutive-store kill (last_mem_set) spares the raw one. All 2160
 * statement orders (one pointer per d field) bottom out at 4: left are the vz frame reload, which the original
 * hoists above the a.vy store (needs a.vy stored as a scalar `*qy`, but that reshuffles the block: >= 19), and
 * the pos.vz load at the block top (its pseudo is birthing-boosted in sched1; `t = pos.vz; t = src.vz - t;`
 * removes the boost but it still lands after the reload chain: 8).
 * r14AI: sched1 trace: the pos.vz load is alone in the ready list at T-13 (the vz frame reload waits on
 * the in-struct a.vy store), so even unboosted it is placed there; both issues are one: the reload must not
 * depend on the a.vy store. Twice-set `dist = pos.vz` unboosts it but dist then takes s0 (14).
 * r15AN: sched true_dependence exempts only in-struct-varying vs scalar-fixed pairs, so the reload
 * (in-struct varying) can pass a.vy only if a.vy is a scalar store or follows SZ in source. Swept
 * `*qy = abs(*py)` (scalar a.vy) over 358 of the 1440 orders with SX<SY<SZ: all >= 24 (the *px store
 * floats to the top and a.vz's abs goes in place); SZ before AY with in-struct a.vy: 26-28. */
/* Applies the active camera shakes to the display frame: each shake jitters along the
 * camera's right and side axes, fading with distance from its source frame, and the
 * total drives the pad's rumble. */
void func_8001EF10(void) {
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

    offset = D_800101F4;
    pos.vx = (*(EGSFrame **)CAM->display)->pos.vx;
    pos.vy = (*(EGSFrame **)CAM->display)->pos.vy;
    pos.vz = (*(EGSFrame **)CAM->display)->pos.vz;
    pos.vy = -pos.vy;
    any = 0;
    node = D_80113B2C.shakeList;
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

                m.m[0][0] = (*(EGSFrame **)CAM->display)->m[0][0];
                m.m[0][1] = -(*(EGSFrame **)CAM->display)->m[0][1];
                m.m[0][2] = (*(EGSFrame **)CAM->display)->m[0][2];
                m.m[1][0] = -(*(EGSFrame **)CAM->display)->m[1][0];
                m.m[1][1] = (*(EGSFrame **)CAM->display)->m[1][1];
                m.m[1][2] = -(*(EGSFrame **)CAM->display)->m[1][2];
                m.m[2][0] = (*(EGSFrame **)CAM->display)->m[2][0];
                m.m[2][1] = -(*(EGSFrame **)CAM->display)->m[2][1];
                m.m[2][2] = (*(EGSFrame **)CAM->display)->m[2][2];
                right.vx = m.m[0][0];
                right.vy = m.m[1][0];
                right.vz = m.m[2][0];
                side.vx = -m.m[2][0];
                side.vy = 0;
                side.vz = m.m[0][0];
            }
            amp.vx = D_80113B2C.shakeSign[0] * shake->axis.vx * (rand() % 4096) / 4096;
            amp.vy = D_80113B2C.shakeSign[1] * shake->axis.vy;
            amp.vz = D_80113B2C.shakeSign[2] * shake->axis.vz * (rand() % 4096) / 4096;
            base = amp;
            if (shake->frame != NULL) {
                VECTOR32 src;
                VECTOR32 unused;
                VECTOR32 d;
                VECTOR32 a;
                s32 t;
                s32 dist;

                s32 *px = &d.vx;
                s32 *py = &d.vy;
                s32 *pz = &d.vz;

                src.vx = shake->frame->pos.vx;
                src.vy = shake->frame->pos.vy;
                *px = src.vx - pos.vx;
                a.vx = abs(*px);
                *py = -src.vy - pos.vy;
                a.vy = abs(*py);
                src.vz = shake->frame->pos.vz;
                src.vy = -src.vy;
                *pz = src.vz - pos.vz;
                a.vz = abs(*pz);
                if (a.vx < a.vy) {
                    t = a.vx;
                    a.vx = a.vy;
                    a.vy = t;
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
                EGSListRemove(&D_80113B2C.shakeList, node);
            }
            node = next;
        } while (node != NULL);
    }
    pos.vx += offset.vx;
    pos.vy += offset.vy;
    pos.vz += offset.vz;
    if ((*(EGSFrame **)CAM->display)->pos.pad == 0) {
        (*(EGSFrame **)CAM->display)->pos.vx = pos.vx;
        (*(EGSFrame **)CAM->display)->pos.vy = -pos.vy;
        (*(EGSFrame **)CAM->display)->pos.vz = pos.vz;
    } else {
        EGSFrameSetPosition(*(EGSFrame **)CAM->display, 0, &pos);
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
    D_80113B2C.shakeSign[0] = -D_80113B2C.shakeSign[0];
    D_80113B2C.shakeSign[1] = -D_80113B2C.shakeSign[1];
    D_80113B2C.shakeSign[2] = -D_80113B2C.shakeSign[2];
}
#else
INCLUDE_ASM("asm/main/nonmatchings/gamecam", func_8001EF10);
#endif

/* The fov fetch copies a whole vector into a single word (as the original does,
 * spilling over the saved registers above it); only the first word is used. */
s32 func_8001F864(GameCamCamera *cam) {
    VECTOR32 pos;
    VECTOR32 eye;
    VECTOR32 at;
    VECTOR32 watch;
    VECTOR32 dir;
    s32 fov;
    EGSFrame *frame;

    if (cam->fov.mode == 0) {
        fov = cam->fov.value.vx;
    } else {
        *(VECTOR32 *)&fov = cam->fov.value;
    }
    EGSCameraSetProjectionAngle(cam->display, fov);
    frame = *(EGSFrame **)cam->display;
    if (cam->pos.mode == 0) {
        pos.vx = cam->pos.value.vx;
    } else {
        pos = cam->pos.value;
    }
    if (cam->eye.mode == 0) {
        eye.vx = cam->eye.value.vx;
    } else {
        eye = cam->eye.value;
    }
    at = eye;
    EGSFrameSetPosition(frame, 0, &at);
    if (cam->watch.mode == 0) {
        watch.vx = cam->watch.value.vx;
    } else {
        watch = cam->watch.value;
    }
    dir.vx = watch.vx - pos.vx;
    dir.vy = watch.vy - pos.vy;
    dir.vz = watch.vz - pos.vz;
    EGSFrameSetOrientation(frame, 0, &dir, 0);
    func_8001EF10();
    func_80023D70();
    return 1;
}

void GameCameraInit(void) {
    VECTOR32 pos = { 0, 0x180, 0, 0 };
    VECTOR32 angle = { 0, 0x800, 0, 0 };
    s32 i;
    s32 j;
    s32 k;
    s32 none;
    GameCamCamera *cam;

    D_8010FF78 = 0;
    CameraInit(gCamera, 0, &pos, &angle, rcos(0x19D) * 192 / rsin(0x19D), &D_8010F714, 0, 2400, &D_800FE238,
               &D_800FE340, 0, 0);
    memset(&D_80113B2C, 0, sizeof(GameCamState));
    D_80113B2C.mode = -1;
    D_80113B2C.joystickMode = 5;
    D_80113B2C.views = D_800FCF84;
    D_80113B2C.modes = D_800FDC50;
    D_80113B2C.modeData = D_800FE13C;
    D_80113B2C.modeJoystick = D_800FE190;
    D_80113B2C.joystickModes = D_800FE1E4;
    D_80113B2C.unk05C = 0;
    D_80113B2C.action = 0;
    D_80113B2C.modeMask = 0;
    D_80113B2C.joystickMask = 0;
    D_80113B2C.collision = 1;
    D_80113B2C.unk085 = 0;
    D_80113B2C.cut = 1;
    for (i = 0; i < 21; i++) {
        D_80113B2C.modes[i].leadFrame = 0;
        D_80113B2C.modes[i].watchFrame = 0;
        D_80113B2C.modes[i].scriptType = 0;
        D_80113B2C.modes[i].primary = 0;
        D_80113B2C.modes[i].target = 0;
        D_80113B2C.modes[i].lead.vx = 0;
        D_80113B2C.modes[i].lead.vy = 0;
        D_80113B2C.modes[i].lead.vz = 0;
        D_80113B2C.modes[i].watch.vx = 0;
        D_80113B2C.modes[i].watch.vy = 0;
        D_80113B2C.modes[i].watch.vz = 0;
        D_80113B2C.modes[i].cut = 0;
    }
    D_80113B2C.scrimAnim = NULL;
    for (j = 4 * sizeof(GameCamShake); j >= 0; j -= sizeof(GameCamShake)) {
        ((GameCamShake *)((u8 *)D_80113B2C.shakes + j))->active = 0;
    }
    D_80113B2C.shakeList = NULL;
    D_80113B2C.shakeSign[0] = 1;
    D_80113B2C.shakeSign[1] = 1;
    D_80113B2C.shakeSign[2] = 1;
    D_80113B2C.transitionTime = 0;
    none = -1;
    for (k = 3 * sizeof(GameCamSlot); k >= 0; k -= sizeof(GameCamSlot)) {
        ((GameCamSlot *)((u8 *)D_80113B2C.slots + k))->mode = none;
    }
    D_80113B2C.slotList = NULL;
    cam = CAM;
    cam->unkD40 = 1;
    cam->unkD1C.vx = 181;
    CameraAccessMoveInfo(gCamera, 1, 8, 2);
    cam = CAM;
    cam->unkD40 = 1;
    cam->unkD1C.vx = 827;
    CameraAccessMoveInfo(gCamera, 1, 8, 3);
}

void GameCameraActivate(on, primary)
    u8 on;
    Gobj *primary;
{
    if (on) {
        if (!primary) {
            if (!D_80113B2C.primary) {
                return;
            }
        } else {
            D_80113B2C.primary = primary;
        }
        if (D_80113B2C.mode == -1) {
            GameCameraSetModeDefault(1, primary, 1);
        }
    }
    CameraActivate(gCamera, on);
}

void GameCameraDisplay(u8 on) {
    CameraDisplay(gCamera, on);
}

void GameCameraActivateAndDisplay(u8 on) {
    GameCameraActivate(on);
    GameCameraDisplay(on);
}

void GameCameraRequestCut(void) {
    D_80113B2C.cut = 1;
}

void GameCameraRequestCutToBehind(void) {
    D_80113B2C.cut = 1;
    D_80113B2C.action = 5;
}

void GameCameraRequestGetBehind(void) {
    D_80113B2C.action = 5;
}

s32 GameCameraSetCollision(u8 on) {
    D_80113B2C.collision = on;
    return 1;
}

s32 GameCameraToggleCollision(void) {
    D_80113B2C.collision = D_80113B2C.collision != 1;
    return 1;
}

/* t = unk10 << 12 as its own statement loads unk10 before b's mflo; the q.vx store through a
 * pointer (a scalar store) slips into the next call's delay slot. */
void func_8001FF08(GameCamTrack *track) {
    VECTOR32 n;
    VECTOR32 v;
    VECTOR32 d;
    VECTOR32 m;
    VECTOR32 q;
    s32 a;
    s32 b;
    s32 c;
    s32 t;

    track->moving = 0;
    n.vx = track->plane->normal->vx;
    n.vy = track->plane->normal->vy;
    n.vz = track->plane->normal->vz;
    v.vx = FIX12(track->vel.vx);
    v.vy = FIX12(track->vel.vy);
    v.vz = FIX12(track->vel.vz);
    iDot3(&v, &n, &a);
    a = -a;
    if (a < -0x54C0) {
        return;
    }
    d.vx = track->pos.vx - track->plane->verts[0]->vx;
    d.vy = track->pos.vy - track->plane->verts[0]->vy;
    d.vz = track->pos.vz - track->plane->verts[0]->vz;
    iDot3(&d, &n, &b);
    d.vx <<= 12;
    d.vy <<= 12;
    d.vz <<= 12;
    t = track->unk10 << 12;
    if (b - a - t > track->unk28 || b < -track->unk2C) {
        return;
    }
    track->moving = 1;
    track->unk3C = b;
    track->unk40 = a;
    if (track->unk34 >= a) {
        m.vx = EGSMathFIXMul(n.vx, a - b);
        m.vy = EGSMathFIXMul(n.vy, a - b);
        m.vz = EGSMathFIXMul(n.vz, a - b);
        q.vx = track->vel.vx + m.vx;
        q.vy = track->vel.vy + m.vy;
        q.vz = track->vel.vz + m.vz;
    } else {
        iFixDiv(b, a, &c);
        {
            s32 *qp = &q.vx;
            *qp = EGSMathFIXMul(track->vel.vx, c);
        }
        q.vy = EGSMathFIXMul(track->vel.vy, c);
        q.vz = EGSMathFIXMul(track->vel.vz, c);
    }
    track->unk44.vx = d.vx + q.vx;
    track->unk44.vy = d.vy + q.vy;
    track->unk44.vz = d.vz + q.vz;
}

u8 func_80020230(VECTOR32 *pos, GameCamOutline *outline, s32 radius) {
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

u8 func_800203F0(VECTOR32 *pos, GameCamPlane *plane, s32 radius) {
    VECTOR32 p;
    GameCamOutline5 o;
    s32 ax;
    s32 ay;
    s32 az;
    s32 m;
    s32 i;

    ax = abs(plane->normal->vx);
    ay = abs(plane->normal->vy);
    az = abs(plane->normal->vz);
    m = MAX(ax, MAX(ay, az));
    o.count = plane->count;
    if (m == ax) {
        if (plane->normal->vx < 0) {
            p.vx = FIX12(pos->vy);
            p.vz = FIX12(pos->vz);
            o.v[0].vx = 0;
            o.v[0].vz = 0;
            for (i = 1; i < plane->count; i++) {
                o.v[i].vx = plane->verts[i]->vy - plane->verts[0]->vy;
                o.v[i].vz = plane->verts[i]->vz - plane->verts[0]->vz;
            }
        } else {
            p.vx = -FIX12(pos->vy);
            p.vz = FIX12(pos->vz);
            o.v[0].vx = 0;
            o.v[0].vz = 0;
            for (i = 1; i < plane->count; i++) {
                o.v[i].vx = plane->verts[0]->vy - plane->verts[i]->vy;
                o.v[i].vz = plane->verts[i]->vz - plane->verts[0]->vz;
            }
        }
    } else if (m == ay) {
        if (plane->normal->vy >= 0) {
            p.vx = FIX12(pos->vx);
            p.vz = FIX12(pos->vz);
            o.v[0].vx = 0;
            o.v[0].vz = 0;
            for (i = 1; i < plane->count; i++) {
                o.v[i].vx = plane->verts[i]->vx - plane->verts[0]->vx;
                o.v[i].vz = plane->verts[i]->vz - plane->verts[0]->vz;
            }
        } else {
            p.vx = -FIX12(pos->vx);
            p.vz = FIX12(pos->vz);
            o.v[0].vx = 0;
            o.v[0].vz = 0;
            for (i = 1; i < plane->count; i++) {
                o.v[i].vx = plane->verts[0]->vx - plane->verts[i]->vx;
                o.v[i].vz = plane->verts[i]->vz - plane->verts[0]->vz;
            }
        }
    } else if (plane->normal->vz < 0) {
        p.vx = FIX12(pos->vx);
        p.vz = FIX12(pos->vy);
        o.v[0].vx = 0;
        o.v[0].vz = 0;
        for (i = 1; i < plane->count; i++) {
            o.v[i].vx = plane->verts[i]->vx - plane->verts[0]->vx;
            o.v[i].vz = plane->verts[i]->vy - plane->verts[0]->vy;
        }
    } else {
        p.vx = -FIX12(pos->vx);
        p.vz = FIX12(pos->vy);
        o.v[0].vx = 0;
        o.v[0].vz = 0;
        for (i = 1; i < plane->count; i++) {
            o.v[i].vx = plane->verts[0]->vx - plane->verts[i]->vx;
            o.v[i].vz = plane->verts[i]->vy - plane->verts[0]->vy;
        }
    }
    return func_80020230(&p, (GameCamOutline *)&o, radius);
}

static inline void iTrackStop(GameCamTrack *track, s32 dist, s32 d, s32 r) {
    VECTOR32 q;
    VECTOR32 p;

    {
        s32 *pp = &p.vx;
        *pp = EGSMathFIXDiv(track->vel.vx, dist);
    }
    p.vy = EGSMathFIXDiv(track->vel.vy, dist);
    p.vz = EGSMathFIXDiv(track->vel.vz, dist);
    d = d - r;
    q.vx = EGSMathFIXMul(p.vx, d);
    q.vy = EGSMathFIXMul(p.vy, d);
    q.vz = EGSMathFIXMul(p.vz, d);
    track->unk54.vx = q.vx - track->vel.vx;
    track->unk54.vy = q.vy - track->vel.vy;
    track->unk54.vz = q.vz - track->vel.vz;
    track->unk64 = track->unk54;
    track->unk74.vx = 0;
    track->unk74.vy = 0;
    track->unk74.vz = 0;
}

/* r0/r copy (r0 in a1 for the then-branch, the copy r in s3 for the inline): make_regs_eqv keeps
 * a user copy made in the first block as canonical when it lives past it. A separate e for
 * dist - d keeps d set once, so sched1 boosts its load (birthing insn) after the plane load. */
void func_80020978(GameCamTrack *track) {
    VECTOR32 n;
    s32 r0 = track->unk10 << 12;
    s32 r = r0;
    s32 e;
    s32 dist = track->unk40;
    GameCamSVec *normal = track->plane->normal;
    s32 d = track->unk3C;

    if (track->unk34 >= dist) {
        n.vx = normal->vx;
        n.vy = normal->vy;
        n.vz = normal->vz;
        e = dist - d;
        e += r;
        track->unk54.vx = EGSMathFIXMul(n.vx, e);
        track->unk54.vy = EGSMathFIXMul(n.vy, e);
        track->unk54.vz = EGSMathFIXMul(n.vz, e);
        track->unk64.vx = EGSMathFIXMul(n.vx, dist);
        track->unk64.vy = EGSMathFIXMul(n.vy, dist);
        track->unk64.vz = EGSMathFIXMul(n.vz, dist);
        track->unk74.vx = track->unk54.vx - track->unk64.vx;
        track->unk74.vy = track->unk54.vy - track->unk64.vy;
        track->unk74.vz = track->unk54.vz - track->unk64.vz;
    } else {
        iTrackStop(track, dist, d, r);
    }
}

void func_80020B58(GameCamTrack *track) {
    func_8001FF08(track);
    if (track->moving) {
        track->moving = func_800203F0(&track->unk44, track->plane, track->unk30);
        if (track->moving) {
            func_80020978(track);
        }
    }
}

void func_80020BB8(VECTOR32 *pos, s32 radius, s32 yLow, s32 yHigh, VECTOR32 *delta, s32 rxz, s32 ry, GameCamBox *box) {
    box->min.vx = pos->vx + FIX12(delta->vx <= 0 ? delta->vx - rxz : -rxz) - radius;
    box->min.vy = yLow + FIX12(delta->vy <= 0 ? delta->vy - ry : -ry);
    box->min.vz = pos->vz + FIX12(delta->vz <= 0 ? delta->vz - rxz : -rxz) - radius;
    box->max.vx = pos->vx + FIX12(MAX(delta->vx, 0) + rxz) + radius;
    box->max.vy = yHigh + FIX12(MAX(delta->vy, 0) + ry);
    box->max.vz = pos->vz + FIX12(MAX(delta->vz, 0) + rxz) + radius;
}

u8 func_80020E90(GameCamBox *box, GameCamPlane *plane) {
    GameCamSVec *a = plane->verts[0];
    GameCamSVec *b = plane->verts[1];
    GameCamSVec *c = plane->verts[2];
    GameCamSVec *d;

    if (plane->count == 3) {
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
    } else if (plane->count == 4) {
        d = plane->verts[3];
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

extern GameCamFace *D_80128990; /* static collision faces */
u8 func_80020E90(GameCamBox *box, GameCamPlane *plane);

/* Rough length of a face edge (vertex j - vertex i): the largest axis plus a quarter of the other two. */
static inline s32 iEdgeLength(GameCamPlane *plane, s32 i, s32 j, VECTOR32 *d, VECTOR32 *a) {
    s32 t;

    d->vx = plane->verts[j]->vx - plane->verts[i]->vx;
    d->vy = plane->verts[j]->vy - plane->verts[i]->vy;
    a->vx = abs(d->vx);
    d->vz = plane->verts[j]->vz - plane->verts[i]->vz;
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

#define FACE_GOBJ(plane) ((u32)((plane)->flags << 18) >> 22)
extern s32 gCASJoystickGobjID;

static inline void iDotSV(GameCamSVec *a, VECTOR32 *b, s32 *out) {
    *out = a->vx * b->vx + a->vy * b->vy + a->vz * b->vz;
}

/* Moves a sphere from cur by d against the collision faces (static, then the player's),
 * leaving the result in pos; a second pass pushes pos out of whatever it still touches.
 * Returns whether anything was hit. */
u8 func_80021230(VECTOR32 *cur, VECTOR32 *d, VECTOR32 *dir, VECTOR32 *pos) {
    VECTOR32 ndir;
    GameCamTrack track;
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
            track.pos = *cur;
            track.unk10 = 0;
            track.vel.vx = d->vx << 12;
            track.vel.vy = d->vy << 12;
            track.vel.vz = d->vz << 12;
            track.unk28 = 0;
            track.unk2C = 0;
            track.unk30 = 0x10000;
            track.unk34 = 0;
            pos->vx = cur->vx + d->vx;
            pos->vy = cur->vy + d->vy;
            pos->vz = cur->vz + d->vz;
            r = MAX(abs(track.unk28), MAX(abs(track.unk2C), abs(track.unk30)));
            func_80020BB8(&track.pos, track.unk10, track.pos.vy - track.unk10, track.pos.vy + track.unk10,
                          &track.vel, r, r, &box);
        } else {
            track.pos = *pos;
            track.unk10 = 0x50;
            track.unk28 = 0x8000;
            track.unk2C = 0x20000;
            track.unk30 = 0x10000;
            track.vel.vx = 0;
            track.vel.vy = 0;
            track.vel.vz = 0;
            track.unk34 = 0;
            r = MAX(abs(track.unk28), MAX(abs(track.unk2C), abs(track.unk30)));
            func_80020BB8(&track.pos, track.unk10, track.pos.vy - track.unk10, track.pos.vy + track.unk10, &track.vel,
                          r, r, &box);
        }
        for (list = 0; list < 2; list++) {
            if (pass == 1 && list == pass && !GameCameraCheckMode(0xE) && !GameCameraCheckMode(0xF) &&
                !GameCameraCheckMode(0x10) && !GameCameraCheckMode(0xA)) {
                continue;
            }
            if (list == 0) {
                face = D_80128990;
            } else {
                face = NULL;
                if (D_80113B2C.primary != NULL && D_80113B2C.primary->id == gCASJoystickGobjID) {
                    face = D_80113B2C.primary->anim->faceList;
                }
            }
            if ((u32)face < 0x80000000) {
                continue;
            }
            for (; face != NULL; face = face->next) {
                s32 idx;

                track.plane = &face->plane;
                idx = FACE_GOBJ(&face->plane) - 1;
                if (!(idx < 0 || (u32)(gameObjectsInfo[idx].runtime->npcState - 1) >= 2 ||
                      (D_80113B2C.mode == 0x14 && D_80113B2C.unk05C == 2))) {
                    continue;
                }
                if (!func_80020E90(&box, track.plane)) {
                    continue;
                }
                if (pass == 1) {
                    iDotSV(track.plane->normal, dir, &dot);
                    dot = FIX12(dot);
                    track.unk10 = FIX12((0x1000 - MAX2(dot, -0x1000)) * 0x48);
                    iDotSV(track.plane->normal, &ndir, &dot);
                    dot = FIX12(dot);
                    dot = -dot;
                    track.unk2C = FIX12((MAX2(dot, -0x1000) + 0x199) * 0xE8B) << 5;
                }
                func_80020B58(&track);
                if (track.moving == 1) {
                    VECTOR32 edge;
                    VECTOR32 a;
                    s32 i;
                    GameCamPlane *plane;

                    for (i = 0; i < (plane = track.plane)->count; i++) {
                        s32 next;
                        s32 t;

                        /* the empty loop's LOOP_END stops cse_around_loop sharing the exit test's count */
                        do {
                        } while (0);
                        next = i == plane->count - 1 ? 0 : i + 1;
                        t = iEdgeLength(plane, i, next, &edge, &a);
                        if (t > 0 && t < 0x18) {
                            track.moving = 0;
                            break;
                        }
                    }
                }
                if (track.moving) {
                    hit = 1;
                    if (pass == 0) {
                        track.vel.vx += track.unk54.vx;
                        track.vel.vy += track.unk54.vy;
                        track.vel.vz += track.unk54.vz;
                    } else {
                        count++;
                    }
                    track.unk54.vx = FIX12(track.unk54.vx);
                    track.unk54.vy = FIX12(track.unk54.vy);
                    track.unk54.vz = FIX12(track.unk54.vz);
                    push.vx += track.unk54.vx;
                    push.vy += track.unk54.vy;
                    push.vz += track.unk54.vz;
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
s32 func_80021BA4(void) {
    VECTOR32 cur;
    VECTOR32 pos;
    VECTOR32 d;
    VECTOR32 dir;
    VECTOR32 angle;

    if (CAM->pos.mode == 0) {
        pos.vx = CAM->pos.target.vx;
    } else {
        pos = CAM->pos.target;
    }
    D_80113B2C.unk085 = 0;
    if (D_80113B2C.collision && D_80113B2C.mode != 10 && D_80113B2C.mode != 13 && D_80113B2C.mode != 19 &&
        D_80113B2C.unk05C != 3) {
        s32 which;
        s32 frame;

        if (D_80113B2C.mode == 13 || D_80113B2C.mode == 18 || D_80113B2C.unk05C == 2) {
            frame = 0;
            which = 2;
        } else {
            frame = 0;
            which = 1;
        }
        CameraAccessFrameInfo(gCamera, frame, which, 1);
        cur = CAM->unkD1C;
        d.vx = pos.vx - cur.vx;
        d.vy = pos.vy - cur.vy;
        d.vz = pos.vz - cur.vz;
        if (CAM->angle.mode == 0) {
            angle.vx = CAM->angle.target.vx;
        } else {
            angle = CAM->angle.target;
        }
        iAngleDir(&angle, &dir);
        if (func_80021230(&cur, &d, &dir, &pos)) {
            D_80113B2C.unk085 = 1;
        }
    }
    {
        VECTOR32 scale;

        scale.vx = 1;
        scale.vy = 1;
        scale.vz = 1;
        CAM->unkD1C = pos;
        CAM->unkD30 = scale;
    }
    CAM->unkD40 = 0;
    CameraAccessMoveInfo(gCamera, 1, 3, 1);
    return 1;
}

void GameCameraModeGetDefaultLeadOffset(s32 mode, VECTOR32 *out) {
    *out = D_80113B2C.views[D_80113B2C.modes[mode].view].lead;
}

void GameCameraModeGetDefaultWatchOffset(s32 mode, VECTOR32 *out) {
    *out = D_80113B2C.views[D_80113B2C.modes[mode].view].watch;
}

void GameCameraModeGetDefaultDistance(s32 mode, s32 *out) {
    *out = D_80113B2C.views[D_80113B2C.modes[mode].view].distance;
}

void GameCameraCurrentModeGetDefaultDistance(s32 *out) {
    *out = D_80113B2C.views[D_80113B2C.modes[D_80113B2C.mode].view].distance;
}

void GameCameraModeSetDefaultDistance(s32 mode, s32 distance) {
}

void GameCameraModeSetDefaultPitchAngle(s32 mode, s32 pitch) {
}

void GameCameraSetDefaultDistance(s32 distance) {
    s32 i;

    for (i = 0; i < 21; i++) {
        if (D_800FE4F8[i] == -1) {
            break;
        }
        GameCameraModeSetDefaultDistance(D_800FE4F8[i], distance);
    }
}

void GameCameraSetDefaultPitchAngle(s32 pitch) {
    s32 i;

    for (i = 0; i < 21; i++) {
        if (D_800FE54C[i] == -1) {
            break;
        }
        GameCameraModeSetDefaultPitchAngle(D_800FE54C[i], pitch);
    }
}

Gobj *GameCameraGetPrimaryGobj(void) {
    return D_80113B2C.primary;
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
        for (i = 0, s = D_80113B2C.shakes; i < 5; i++, s++) {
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
    if (!EGSListFind(&D_80113B2C.shakeList, 0, use)) {
        D_80113B2C.shakeList = EGSListAdd(&D_80113B2C.shakeList, use);
    }
}

void GameCameraShakeModifyMagnitude(GameCamShake *shake, VECTOR32 *axis) {
    shake->axis = *axis;
}

void GameCameraShakeStop(GameCamShake *shake) {
    shake->magnitude = 0;
}

s32 GameCameraGetTransitionTime(void) {
    return D_80113B2C.transitionTime;
}

void GameCameraSetTransitionTime(s32 ticks) {
    D_80113B2C.transitionTime = ticks;
}

EGSListNode *func_8002227C(s32 mode, VECTOR32 *pos, GameCamSlot *slot) {
    EGSListNode *node = D_80113B2C.slotList;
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

u8 func_80022318(u8 *on, s32 mode, VECTOR32 *pos, GameCamSlot *slot) {
    EGSListNode *node;

    if ((*on && func_80022414(mode, pos, slot)) || (!*on && func_800224F8(mode, pos, slot))) {
        if (!*on) {
            for (node = D_80113B2C.slotList; node != NULL; node = node->next) {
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

u8 func_80022414(s32 mode, VECTOR32 *pos, GameCamSlot *slot) {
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
            s = D_80113B2C.slots;
            for (; i < 4; i++, s++) {
                if (s->mode == free) {
                    use = s;
                    break;
                }
            }
        }
        if (use != NULL && func_8002227C(mode, pos, slot) == NULL) {
            use->mode = mode;
            use->pos = *pos;
            D_80113B2C.slotList = EGSListAdd(&D_80113B2C.slotList, use);
            return 1;
        }
    }
    return 0;
}

u8 func_800224F8(s32 mode, VECTOR32 *pos, GameCamSlot *slot) {
    EGSListNode *node = func_8002227C(mode, pos, slot);

    if (node == NULL) {
        return 0;
    }
    EGSListRemove(&D_80113B2C.slotList, node);
    ((GameCamSlot *)node->data)->mode = -1;
    return 1;
}

/* Level path (LevelGetPathInfo): count points of 8 bytes. */
typedef struct GameCamPath {
    /* 0x0 */ s32 count;
    /* 0x4 */ GameCamSVec *points;
} GameCamPath;

s32 LevelGetPathInfo(s32 id, s32 *start, GameCamPath **path);
s32 EGSFrameTransformVector(VECTOR32 *in, EGSFrame *frame, EGSFrame *ref, VECTOR32 *out);
void ApplyMatrixLV(GOBJ_MATRIX *m, VECTOR32 *in, VECTOR32 *out);
s32 PathGetNumPoints(Gobj *obj);
void PathGetPoint(Gobj *obj, s32 index, VECTOR32 *out);
void EGSGeometryINT_GetDistancePointToPoint(VECTOR32 *a, VECTOR32 *b, s32 *dist);
void GameSysRequestMove(Gobj *gobj);
/* From system.h (not included here, see EGSListAdd above). */
typedef struct SysMsg {
    /* 0x00 */ u16 id;
    /* 0x02 */ u16 priority;
    /* 0x04 */ s32 from;
    /* 0x08 */ s32 to;
    /* 0x0C */ s32 data[4];
} SysMsg;
typedef struct GameCamSysInfo {
    /* 0x00 */ s16 level;
    /* 0x02 */ u8 unk02[0xE];
} GameCamSysInfo;
extern GameCamSysInfo gSysInfo;
void SysSoundQueueXA(s32 level, s32 track);
void PathSetupEX(Gobj *gobj, s32 arg1);
void FriendlyPreparePlayerAndCameraFaceListsBeforeUse(s32 arg0);
extern void (*gGameCamScriptEndCallback)(void);
void GameCameraSetModeScripted(u8 on, Gobj *primary, Gobj *target, u8 arg3);
void EGSFrameSetMatrix(EGSFrame *frame, s32 arg1, GOBJ_MATRIX *m);
void *EGSMemMalloc(u32 size);
void SysPostMessage(u8 id, u8 priority, s32 from, s32 to, s32 d0, s32 d1, s32 d2, s32 d3);

extern s32 gPlayerOffset;
void SysSoundPlayRandXA(void *table);
void GameSysSetLetterBoxMode(u32 mode);
void SysStopXA(void);
u8 SysSoundIsXAPlaying(void);
int rand(void);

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

/* Points a script camera's path (and its linked watch object's path) at the player's default view. */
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

void func_80022548(Gobj *cam) {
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
        view = D_80113B2C.views;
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
            func_80021230(&base, &d, &dir, &eye);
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
void func_800228D0(Gobj *eye, Gobj *watch) {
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
    if (D_8010FF78 != 0 || gInterfaceCurrentMode == 0 || gInterfaceCurrentMode == 9) {
        SysExeTickQueueTimer(GameCamCheckScriptCamDoneCallback, 1, done);
        return;
    }
    if (done != NULL) {
        done();
    }
}

#define GAMECAM_PARAM_VALUE(param, out) \
    if ((param).mode == 0) {           \
        (out).vx = (param).value.vx;   \
    } else {                           \
        (out) = (param).value;         \
    }

#define GAMECAM_NEAR(a, b) ((a) - (b) >= -3 && (a) - (b) <= 3)

/* PathHandleOneWay results. */
typedef struct GameCamPathState {
    u8 done;
    u8 reachedEnd;
} GameCamPathState;

/* Script camera object: 18 starts a scripted shot, 10 steps it along its path, 19 ends it,
 * 2 sets the object up. ref holds case 18's first refId and is reused by case 10 (one pseudo:
 * the v1 conflict from case 18 pushes it to a0 in case 10); the inner lookup is its own r2. */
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
    case 18:
        if (GOBJ_TYPE(gobj->id) != 8 || gobj->healthInfo->health <= 0) {
            break;
        }
        D_8010FF78 = 1;
        GameSysSetLetterBoxMode(2);
        ref = gameObjectsInfo[gobj->id].refId;
        if (ref == -1) {
            target = gobj;
        } else {
            xa = -1;
            target = gameObjectsInfo[ref].runtime;
            if (GOBJ_TYPE(gobj->id) == 0x5D) {
                xa = gameObjectsInfo[ref].pathStart;
                target = gobj;
            } else {
                s32 r2 = gameObjectsInfo[target->id].refId;
                if (r2 != -1 && GOBJ_TYPE(r2) == 0x5D) {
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
    case 10: {
        VECTOR32 eye;
        VECTOR32 eyeTarget;
        VECTOR32 watch;
        VECTOR32 watchTarget;

        path.done = 1;
        path.reachedEnd = 0;
        FriendlyPreparePlayerAndCameraFaceListsBeforeUse(0);
        SCRATCH_CALL1(func_80022548, gobj);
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
                    func_800228D0(gobj, target);
                }
            }
            behind = 0;
        }
        GAMECAM_PARAM_VALUE(CAM->eye, eye);
        GAMECAM_PARAM_TARGET(CAM->eye, eyeTarget);
        GAMECAM_PARAM_VALUE(CAM->watch, watch);
        GAMECAM_PARAM_TARGET(CAM->watch, watchTarget);
        if (path.done && GAMECAM_NEAR(eye.vx, eyeTarget.vx) && GAMECAM_NEAR(eye.vy, eyeTarget.vy) &&
            GAMECAM_NEAR(eye.vz, eyeTarget.vz) && GAMECAM_NEAR(watch.vx, watchTarget.vx) &&
            GAMECAM_NEAR(watch.vy, watchTarget.vy) && GAMECAM_NEAR(watch.vz, watchTarget.vz) &&
            !SysSoundIsXAPlaying()) {
            gobj->healthInfo->health = 0;
        }
        if (gobj->healthInfo->health > 0) {
            SysPostMessage(10, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        } else {
            player = gameObjectsInfo[gCASJoystickGobjID].runtime;
            GameCameraSetModeScripted(0, player, player, behind);
            GameCameraRequestGetBehind();
            GameSysSetLetterBoxMode(0);
            D_8010FF78 = 0;
            if (gGameCamScriptEndCallback != NULL) {
                gGameCamScriptEndCallback();
            }
        }
        break;
    }
    case 19:
        gobj->healthInfo->health = 0;
        break;
    case 2:
        if (GOBJ_TYPE(gobj->id) == 8 || GOBJ_TYPE(gobj->id) == 9) {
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

static inline void iVecSet(VECTOR32 *out, s32 x, s32 y, s32 z) {
    out->vx = x;
    out->vy = y;
    out->vz = z;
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
    s32 view;
    u8 flag;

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
            view = 2;
            flag = 1;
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
            view = 9;
            flag = 0;
        }
        break;
    case 0x14:
        flag = 0;
        view = D_80113B2C.mode != 0x14 ? 9 : 0;
        break;
    case 0x13:
        view = 9;
        flag = 0;
        break;
    default:
        view = 0;
        flag = 0;
        break;
    }
    if (view != 0) {
        GameCameraSetModeDeath(1, view, (s32)gobj, 0, &eye, &look, &D_80112DD0, flag);
    }
    if (anim == 0x5F) {
        GameCameraSetCollision(0);
    }
    if (SysSoundIsXAPlaying() && gStartedEOLFade) {
        SysStopXA();
    }
    SysSoundPlayRandXA(mQuipDeaths);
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
        EGSAnimSimpleCreate(model, frame, 0x01100000, &D_80113B2C.scrimAnim);
        FixupEMDGameObject(model, D_80113B2C.scrimAnim);
        scrim[1] = 0xF0;
        GSAddAnim(D_80113B2C.scrimAnim);
        D_80113B2C.scrimOn = 1;
    } else {
        D_80113B2C.scrimOn = -1;
    }
    if (*(s16 *)((u8 *)gLevData + 0x54) != 0) {
        GameCamRect src;
        GameCamRect dst;

        src.x = *(s16 *)((u8 *)gLevData + 0x54);
        src.y = *(s16 *)((u8 *)gLevData + 0x56);
        dst.x = *(s16 *)((u8 *)gLevData + 0x58);
        dst.y = *(s16 *)((u8 *)gLevData + 0x5A);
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
            pmi->unk4 = 1;
            pmi->unk0 = 0;
        }
        mPMIRect[6].x = src.x + 1;
        mPMIRect[6].y = src.y;
        mPMIRect[6].w = 0x3F;
        mPMIRect[6].h = 0x100;
        SetDrawMove(&mPMI[6].move, &mPMIRect[6], src.x, src.y);
        mPMI[6].unk4 = 1;
        mPMI[6].unk0 = 0;
        for (i = 7; i < 13; i++) {
            mPMIRect[i].x = dst.x - (7 - i);
            mPMIRect[i].y = dst.y;
            mPMIRect[i].w = 1;
            mPMIRect[i].h = 0x40;
        }
        SetDrawMove(&mPMI[7].move, &mPMIRect[7], src.x + 0x3F, src.y + 0x40);
        mPMI[7].unk4 = 1;
        mPMI[7].unk0 = 0;
        SetDrawMove(&mPMI[8].move, &mPMIRect[8], src.x + 0x3E, src.y + 0x40);
        mPMI[8].unk4 = 1;
        mPMI[8].unk0 = 0;
        SetDrawMove(&mPMI[9].move, &mPMIRect[9], src.x + 0x3F, src.y);
        mPMI[9].unk4 = 1;
        mPMI[9].unk0 = 0;
        SetDrawMove(&mPMI[10].move, &mPMIRect[10], src.x + 0x3F, src.y + 0xC0);
        mPMI[10].unk4 = 1;
        mPMI[10].unk0 = 0;
        SetDrawMove(&mPMI[11].move, &mPMIRect[11], src.x + 0x3E, src.y + 0xC0);
        mPMI[11].unk4 = 1;
        mPMI[11].unk0 = 0;
        SetDrawMove(&mPMI[12].move, &mPMIRect[12], src.x + 0x3F, src.y + 0x80);
        mPMI[12].unk4 = 1;
        mPMI[12].unk0 = 0;
    }
    D_80113B2C.scrimRate = 0;
}

void iScrimRemoveVRAMScroll(void) {
    void *display;
    s32 i;

    CameraGetDisplay(gCamera, &display);
    for (i = 0; i < 13; i++) {
        EGSDisplayDeletePoly(display, &mPMI[i]);
    }
}

void GameCameraSetScrimOnFlag(u8 on) {
    if (D_80113B2C.scrimOn != -1) {
        D_80113B2C.scrimOn = on;
        if (on) {
            GSAddAnim(D_80113B2C.scrimAnim);
            if (*(s16 *)((u8 *)gLevData + 0x54)) {
                D_80113B2C.scrimRate = -1;
            }
        } else {
            GSDeleteAnim(D_80113B2C.scrimAnim);
            if (D_80113B2C.scrimRate > 0) {
                iScrimRemoveVRAMScroll();
            }
            D_80113B2C.scrimRate = 0;
        }
    }
}

void GameCameraSetScrimScrollRate(s32 rate) {
    if (D_80113B2C.scrimRate > 0 || rate == 0) {
        iScrimRemoveVRAMScroll();
    }
    D_80113B2C.scrimRate = -rate;
}

void func_80023D70(void) {
    VECTOR32 pos;
    VECTOR32 dir;
    void *display;
    s32 i;
    s32 rate;

    if ((u8)(D_80113B2C.scrimOn + 1) >= 2) {
        pos.vx = (*(EGSFrame **)*gCamera)->pos.vx;
        pos.vy = (*(EGSFrame **)*gCamera)->pos.vy;
        pos.vz = (*(EGSFrame **)*gCamera)->pos.vz;
        pos.vy = -pos.vy;
        dir.vx = (*(EGSFrame **)*gCamera)->m[0][2];
        dir.vy = (*(EGSFrame **)*gCamera)->m[1][2];
        dir.vz = (*(EGSFrame **)*gCamera)->m[2][2];
        dir.vy = -dir.vy;
        dir.vx = EGSMathFIXMul(dir.vx, 32);
        dir.vy = EGSMathFIXMul(dir.vy, 32);
        dir.vz = EGSMathFIXMul(dir.vz, 32);
        pos.vx += dir.vx;
        pos.vy += dir.vy;
        pos.vz += dir.vz;
        EGSFrameSetPosition(((GameCamAnim *)D_80113B2C.scrimAnim)->frame, 0, &pos);
    }
    if (D_80113B2C.scrimRate != 0) {
        CameraGetDisplay(gCamera, &display);
        rate = D_80113B2C.scrimRate;
        if ((u32)gExeTick % (u32)(rate < 0 ? -rate : rate) == 0 && rate < 0) {
            for (i = 0; i < 13; i++) {
                EGSDisplayAddPoly(display, &mPMI[i]);
            }
            D_80113B2C.scrimRate = D_80113B2C.scrimRate >= 0 ? D_80113B2C.scrimRate : -D_80113B2C.scrimRate;
        } else if (D_80113B2C.scrimRate > 0) {
            for (i = 0; i < 13; i++) {
                EGSDisplayDeletePoly(display, &mPMI[i]);
            }
            D_80113B2C.scrimRate = -D_80113B2C.scrimRate;
        }
    }
}


#ifndef NON_MATCHING
INCLUDE_RODATA("asm/main/nonmatchings/gamecam", jtbl_80010274); /* func_8001B000 */
#endif
