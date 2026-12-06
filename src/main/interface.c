#include "common.h"
#include "system.h"
#include "gameobj.h"
#include "gobj.h"
#include "game.h"
#include "scratch.h"
#include "interface.h"
#include "joystick.h"
#include "npc.h"
#include "sniper.h"
#include "sprite.h"
#include "strings.h"
#include "text.h"
#include "egsdisp.h"
#include "camera.h"
#include "gamecam.h"

/* Screen-space point, passed by value (PsyQ DVECTOR layout). */
typedef struct IfacePoint {
    s16 vx, vy;
} IfacePoint;

typedef union IfacePointW {
    s32 w; /* (y << 16) | x */
    IfacePoint p;
} IfacePointW;

/* GsSPRITE plus extras, 0x2C bytes. */
typedef struct IfaceSprite {
    /* 0x00 */ u32 attribute;
    /* 0x04 */ s16 x, y;
    /* 0x08 */ u16 w, h;
    /* 0x0C */ u16 tpage;
    /* 0x0E */ u8 u, v;
    /* 0x10 */ s16 cx, cy;
    /* 0x14 */ u8 r, g, b;
    /* 0x18 */ s16 mx, my;
    /* 0x1C */ s16 scalex, scaley;
    /* 0x20 */ s32 rotate;
    /* 0x24 */ s32 pri;  /* OT depth */
    /* 0x28 */ s32 node; /* EGS display list node while shown */
} IfaceSprite;

/* Node of a sprite group's list. */
typedef struct IfaceSpriteNode {
    /* 0x0 */ IfaceSprite *sprite;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct IfaceSpriteNode *next;
} IfaceSpriteNode;

/* Sprite group handle used with SpriteShowMulti/SpriteHideMulti (8 bytes). */
typedef struct IfaceMulti {
    /* 0x0 */ s16 x; /* group position, see SpriteSetMultiXY */
    /* 0x2 */ s16 count;
    /* 0x4 */ IfaceSpriteNode *sprites;
} IfaceMulti;

/* Flat line as built by EGSDisplayBuildLineF (EGS display link + LINE_F2). */
typedef struct IfaceLine {
    /* 0x00 */ s32 link;
    /* 0x04 */ s32 pri; /* OT depth */
    /* 0x08 */ u32 tag;
    /* 0x0C */ union {
        s32 word; /* code << 24 | bgr */
        u8 c[4];
    } color;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ s32 xy1;
} IfaceLine;

/* PsyQ RECT */
typedef struct IfaceRect {
    s16 x, y, w, h;
} IfaceRect;

/* Flat-shaded quad as built by EGSDisplayBuildPoly4F; nonzero link while displayed. */
typedef struct IfacePoly4 {
    /* 0x00 */ s32 link;
    /* 0x04 */ s32 pri; /* OT depth */
    /* 0x08 */ u32 tag;
    /* 0x0C */ union {
        s32 word; /* code << 24 | bgr */
        u8 c[4];
    } color;
    /* 0x10 */ s32 xy[4]; /* (y << 16) | x */
    /* 0x20 */ s32 unk20;
} IfacePoly4;

/* NPC info as far as the radar cares (GameObjectRuntime.npc). */
typedef struct IfaceNpc {
    /* 0x00 */ u8 unk00[0x4C];
    /* 0x4C */ s8 radarSlot;
} IfaceNpc;

/* Weapon table (gWeaponInfo), 0x20 bytes per weapon id. */
typedef struct IfaceWeaponInfo {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ u8 sprite; /* index into mWeaponIcons */
    /* 0x09 */ u8 unk09[0x17];
} IfaceWeaponInfo;

/* Radar scale matrix pieces. */
typedef struct IfaceSV3 {
    s16 vx, vy, vz;
} IfaceSV3;

/*
 * interface.c's data (docs/data_migration.md), each section in address order.
 */
/* .data */
static IfaceRect mCompassLetterRects[8][2] = { /* compass letter quads per heading */
    { { -129, 72, 3, 16 }, { 0, 0, 0, 0 } },
    { { -139, 60, 13, -2 }, { -129, 60, 3, 8 } },
    { { -163, 60, 20, -2 }, { 0, 0, 0, 0 } },
    { { -180, 60, 13, -2 }, { -177, 60, -3, 8 } },
    { { -177, 72, -3, 16 }, { 0, 0, 0, 0 } },
    { { -180, 100, 13, 2 }, { -177, 100, -3, -8 } },
    { { -163, 100, 20, 2 }, { 0, 0, 0, 0 } },
    { { -139, 100, 13, 2 }, { -129, 100, 3, -8 } },
};
static s32 mModeStep[8] = { -1, -1, -1, -1, -1, -1, -1, -1 }; /* per-mode animation step, [mode] for modes 1-7 */

/* .sdata; the literals only asm functions use are named arrays */
static char mIfaceEmptyString[4] = "";
static u8 mHudColorR = 0x28;            /* interface colour */
static u8 mHudColorG = 0x30;
static u8 mHudColorB = 0x50;
static u8 mIfaceUnused0 = 0;               /* unreferenced */
static u8 mIfaceUnusedColor[3] = { 0x30, 0x50, 0x28 }; /* unreferenced */
static u16 mHealthString = 0xFFFF;         /* objective text strings */
static u16 mTargetString = 0xFFFF;
static u16 mDangerString = 0xFFFF;
u8 gSpareTextWindow = 0xFF;
static u8 mRadarOn = 1;               /* radar on */
u8 gInterfaceOn = 1;
static s32 mBombPointerOn = 0;
static u16 mRoundsString = 0xFFFF;         /* rounds string */
static u16 mCountdownString = 0xFFFF;         /* countdown string, 0xFFFF when none */
static s32 mCountdownColorState = 5;
static s32 mCountdownRunning = 1;              /* countdown running */
s16 mSniperViewMax = -100;
static s16 mSniperViewTop = -45;
static u16 mSniperViewWidth = 200;            /* sniper view width */
static s16 mSniperViewHeight = 90;
IfacePoly4 *gMenuPolys = NULL;          /* menu background quads, [30] is the backdrop */
IfaceLine *gMenuLines = NULL;           /* menu outline lines */
static s32 mRequestedMode = 0;              /* requested interface mode */
static u8 mTextColorR = 0xD0;
static u8 mTextColorG = 0xD0;
static u8 mTextColorB = 0xD0;
static s32 mKeepView = 0;
static IfaceSprite *mDirectionSpritesV = NULL;  /* direction sprites (5) */
static IfaceSprite *mDirectionSpritesH = NULL;  /* direction sprites (8) */
static s32 mWeaponSelectTicks = 0;              /* weapon select ticks, -5 when closed */
static void (*mAddNPCCallback)() = NULL;     /* add level specific NPC callback */
static u8 mInterfaceRect[8] = { 0, 0, 0, 0, 0x80, 0x01, 0xF0, 0x00 }; /* RECT 0, 0, 384, 240 */
static char mRoundsTemplate[8] = "......";
static IfaceSV3 mRadarScaleRow = { 0, 0, 0 }; /* radar scale matrix, last row */
static s32 mCountdownFlicker = 0;              /* countdown flicker digit */
static u8 mWeaponSelectChanged = 0;               /* weapon changed while selecting */
static s32 mSavedJoystickMode = 6;              /* joystick mode to restore */
static char mSpaceString[4] = " ";
static s32 mTargetLockTick = -1;             /* target-lock message tick */
static struct { u16 id; u16 zoom; } mSniperText = { 0xFFFF, 0 }; /* sniper text string, last zoom shown */
static u8 mZoomTextShown = 0;               /* zoom text shown */
static u8 mBodyPartShown = 0;               /* body part last reported */

/* .sbss */
static s32 mScopeNoise;
static s32 mTargetCursorSize;                  /* target cursor size */
static s16 mRadarScaleX;                  /* radar scale */
static s16 mRadarScaleZ;
static IfaceRect mHealthClutRect;            /* health meter clut */
static s32 mWeaponShown;                  /* weapon shown */
static s32 mDanger;                  /* danger, 0x1000 = none */
static s32 mCountdownTicks;                  /* countdown ticks */
static s32 mCountdownEndTicks;                  /* countdown end ticks */
static void (*mCountdownDone)();            /* countdown done callback */
static s32 mDeferredSeconds;                  /* deferred countdown args */
static s32 mDeferredEndSeconds;
static void (*mDeferredDone)();
static u8 mModeChanging;                   /* mode transition in progress */
/* 0x80110024: psylink 8-aligns weapon's .sbss; the 4-byte gap is a splat piece */

/* .bss: laid out by hand (after InterfaceForceOff), see the end of the block below */

/* commons this TU reaches through $gp */
s32 gInterfaceCurrentMode;
void *gInterfaceWindow;
s16 mTargetCursorPosition;

extern IfaceWeaponInfo gWeaponInfo[];

extern VECTOR mBombPosition; /* pad holds the bomb's object id */
extern IfacePoly4 mBombPoly;
extern s32 gCurrentWeapon;
extern s32 gSystemTick;

void EGSDisplayAddPoly(void *camera, void *poly);
void EGSDisplayDeletePoly(void *camera, void *poly);
void EGSDisplayBuildPoly4F(void *poly, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void iInterfaceRadarRemove(void);
void iInterfaceRadarAdd(void);
void iDeleteTargetCursor(void);
void InterfaceMetersUpdate(void);
u16 WeaponMakeRoundsString(u16 str, s32 weapon);
void TextRemoveString();
void EGSDisplayInfraredOn(void *camera, s32 mode);
void EGSDisplayInfraredOff(); /* takes only the camera (egshmd.c); one caller passes a stray mode */
u8 TextAddWindow(s32 x, s32 y, s32 w, s32 h);
void TextSetWindowMini(u8 window, s32 on);
void TextSetWindowColor(u8 window, s32 r, s32 g, s32 b);
void TextRemoveWindow(u8 window);
u16 TextAddString(u8 window, char *str, s32 arg2, s32 arg3);
u16 TextAddPersistentString(char *fmt, char *buf, s32 x, s32 y);
void TextSetStringJustification(u16 str, s32 just);
void SysExeTickQueueTimer(void (*fn)(), s32 ticks, void (*arg)());
s32 GameCamCheckScriptCamDoneCallback();
void InterfaceCountdownDisplay(void);
void InterfaceStartCountdown(s16 seconds, s16 endSeconds, void (*done)());
void SpriteHideMulti(void *window, IfaceMulti *multi);
void SpriteShowMulti(void *window, IfaceMulti *multi);
void *memcpy(void *dst, void *src, s32 n);
int rand(void);
u8 AnimateMemCardScreen(u8 on, s32 level); /* title.ovl */

/* Health meter texture header handed to InterfaceHealthMeterTexture. */
typedef struct IfaceTexture {
    /* 0x00 */ u8 unk00[0x1C];
    /* 0x1C */ IfaceRect rect; /* clut position, w = entries */
    /* 0x24 */ u16 *clut;
} IfaceTexture;

u8 InterfaceModeNormalAnimate(u8 active);
u8 InterfaceModeScopeAnimate(u8 active);
u8 InterfaceModeNightvisionAnimate(u8 active);
u8 InterfaceModeMenuAnimate(u8 active);
u8 InterfaceModeScannerAnimate(u8 active);
u8 InterfaceModeBriefingAnimate(u8 active);
u8 InterfaceModeMemCardAnimate(u8 active);

extern s16 D_8011031E;                  /* target cursor lines shown */
void SpriteSetMultiXY(IfaceMulti *multi, s32 x, s32 y);
void SpriteDestroyMulti(IfaceMulti *multi);
void SpriteDisposeTemporary(void *sprite);
void EGSDisplayDeleteSprite(void *camera, IfaceSprite *sprite);
s32 EGSTextureSetSpriteTransparency(IfaceSprite *sprite, s32 mode);
void EGSDisplayBuildLineF(IfaceLine *line, s32 color, s32 xy0, s32 xy1);
s32 WeaponGetNextID(s32 weapon);
s32 WeaponGetPreviousID(s32 weapon);
void InterfaceWeaponSelectCreateIcons(s32 weapon);

/* Gouraud quad (EGS display link + POLY_G4). */
typedef struct IfacePoly30 {
    /* 0x00 */ s32 link;
    /* 0x04 */ s32 pri; /* OT depth */
    /* 0x08 */ u32 tag;
    /* 0x0C */ s32 c0;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ s32 c1;
    /* 0x18 */ s32 xy1;
    /* 0x1C */ s32 c2;
    /* 0x20 */ s32 xy2;
    /* 0x24 */ s32 c3;
    /* 0x28 */ s32 xy3;
    /* 0x2C */ s32 unk2C;
} IfacePoly30;

/* Weapon icon sprite ranges, indexed by IfaceWeaponInfo.sprite. */
typedef struct IfaceIconDef {
    u8 first;
    u8 count;
} IfaceIconDef;

/* Flat triangle (EGS display link + POLY_F3). */
typedef struct IfacePolyF3 {
    /* 0x00 */ s32 link;
    /* 0x04 */ s32 pri; /* OT depth */
    /* 0x08 */ u32 tag;
    /* 0x0C */ s32 color;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ s32 xy1;
    /* 0x18 */ s32 xy2;
} IfacePolyF3;

/* Gouraud triangle (EGS display link + POLY_G3). */
typedef struct IfacePolyG3 {
    /* 0x00 */ s32 link;
    /* 0x04 */ s32 pri; /* OT depth */
    /* 0x08 */ u32 tag;
    /* 0x0C */ s32 c0; /* code << 24 | bgr */
    /* 0x10 */ s32 xy0;
    /* 0x14 */ s32 c1;
    /* 0x18 */ s32 xy1;
    /* 0x1C */ s32 c2;
    /* 0x20 */ s32 xy2;
} IfacePolyG3;

/* .bss, in address order (aspsx word-aligns each .lcomm, so this is the original layout) */
static VECTOR mChaseTarget;        /* chase pointer target, zero when off */
static IfacePolyG3 mRadarPlayerArrow;     /* radar: the player's arrow */
static IfacePolyG3 mChasePointer;     /* radar: chase pointer */
static IfaceSprite mRadarBackground;     /* radar background sprite */
static IfaceMulti mWeaponIcons[23];  /* weapon icons, by gWeaponInfo[].sprite */
static IfacePoly4 mMeters[4];   /* status meters: armor, health, target, danger */
static IfaceSprite mMeterTextSprites[19]; /* meter caption text sprites: [0] health/armor, [6] target, [12] danger */
static IfaceLine mMeterBrackets[6];    /* meter bracket lines, two per meter 1..3 */
static IfacePoly4 mRadarNPCBoxes[6];   /* radar NPC boxes */
static IfacePoly4 mRadarTargetBox;      /* radar target box */
static s16 mRadarNPCIds[6];          /* radar NPC slot -> object id, -1 when free */
static IfacePoly30 mRadarThreatArrows[6];  /* radar threat arrows */
static s32 mRadarNPCThreat[6];          /* radar NPC slot threat level */
static IfacePoly4 mRadarFrame[2];   /* radar frame */
static IfacePoly4 mRadarCompass[2];   /* radar compass letter */
static IfacePolyG3 mRadarCone;     /* radar view cone */
static IfaceLine mRadarLines[5];    /* radar cross lines */
static IfaceLine mFrameLines[4];    /* meter frame lines */
static s16 mHealthClut[256];        /* health meter clut */
static IfaceSprite mRoundsTextSprites[6];  /* rounds text sprites */
static IfaceSprite mCountdownTextSprites[8];  /* countdown text sprites */
static IfaceLine mCursorLines[36];   /* target cursor lines; also the menu, sniffer and briefing lines */
static IfacePoly4 mScopePolys[26];  /* scope/nightvision view frame; [8..15] are the zoom bars */
static IfacePolyF3 mScopeArrows[2];  /* scope range arrows */
static IfacePoly4 mWeaponSelectBoxes[2];   /* weapon select boxes */
static IfaceLine mWeaponSelectLines[2];    /* weapon select frame lines */
static IfaceMulti mWeaponSelectIcons[7];   /* weapon select icons, [3] is the current weapon */

/* The sniffer gauge reuses the cursor lines with their x halves addressed */
#define SNIFFER_LINES ((IfaceSnifferLine *)mCursorLines)

int ratan2(int y, int x);
void GTEMath_VectorNormal(VECTOR *in, VECTOR *out);
#define FIX12(x) ((x) >= 0 ? (x) >> 12 : -(-(x) >> 12))
extern const IfaceIconDef mWeaponIconDefs[];
extern s16 gLevelSpecificNpcID;
extern s16 gLevelSpecificNpcID2;
extern char *gLevelSpecificNpcName;
extern char *gLevelSpecificNpc2Name;
u16 TextAddMarker(u16 objId, char *str, s32 arg2, s32 arg3);
void InterfaceTargetCursorUpdate(void);
void InterfaceRadarUpdate(void);
void WeaponUpdate(void);
void iInterfaceDoSniffer(void);
void InterfaceScopeNoiseUpdate(void);
void InterfaceScannerFillerText(void);
IfaceSprite *SpriteGetTemporary(s32 count);
IfaceSprite *SpriteGet(s32 idx);
void SpriteCreateMulti(IfaceMulti *multi, s32 count, IfaceSprite *sprites);

/* Target cursor position x/y/z, then D_8011031E (an SVECTOR in the original; the
 * y/z/pad halves are addressed by their own symbols, which keeps them off $gp) */
extern s16 D_8011031A;
extern s16 D_8011031C;
extern const s32 mMenuVertices[];          /* menu background vertices, (y << 16) | x */
extern const u8 mMenuQuads[7][4];       /* menu background quads (indices into mMenuVertices) */
s32 SquareRoot0(s32 x);
IfaceLine *InterfaceShowLines(IfaceLine *lines, s32 count, s32 color, s32 trans);

/* Returns the previous callback. */
void (*InterfaceSetAddLevelSpecificNPCCallback(void (*cb)()))() {
    void (*old)() = mAddNPCCallback;
    mAddNPCCallback = cb;
    return old;
}

void InterfaceForceOff(void) {
    s32 i;
    s32 off;
    IfaceLine *poly;

    for (i = 1; i < 8; i++) {
        if (mModeStep[i] > 0) {
            mModeStep[i] = 1;
        }
    }
    i = 0;
    off = 0x04000400;
    poly = mMeterBrackets;
    for (; i < 6; i++) {
        (poly++)->xy1 = off;
        mMeterBrackets[i].xy0 = off;
    }
    mMeters[1].xy[0] = mMeters[0].xy[0];
    mMeters[1].xy[2] = mMeters[0].xy[2];
    for (i = 0; i < 4; i++) {
        mMeters[i].xy[1] = mMeters[i].xy[0];
        mMeters[i].xy[3] = mMeters[i].xy[2];
    }
}

void InterfacePlaceQuad(IfacePoly4 *poly, IfacePoint pos, s32 w, s32 h) {
    s32 left, right;

    if (poly->link == 0) {
        EGSDisplayAddPoly(gInterfaceWindow, poly);
    }
    left = (pos.vx - w) & 0xFFFF;
    right = (pos.vx + w) & 0xFFFF;
    poly->xy[0] = left | ((pos.vy - h) << 16);
    poly->xy[1] = right | ((pos.vy - h) << 16);
    poly->xy[2] = left | ((pos.vy + h) << 16);
    poly->xy[3] = right | ((pos.vy + h) << 16);
}

extern Gobj *gObjPlayer;

extern s16 POSITION;     /* screen centre x */
extern s16 D_8012C7FA;   /* screen centre y */
void TextRemoveWindowNow(u8 window);

u16 TextReplaceString(u16 str, char *text);
void TextSetStringIntensity(u16 str, u8 r, u8 g, u8 b);

/* A colour word with byte access (r, g, b, code). */
typedef union IfaceColor {
    s32 w;
    u8 c[4];
} IfaceColor;

extern u8 gTargetModeFlag;
int rcos(int a);

/* Head of a GPU primitive (PsyQ P_TAG). */
typedef struct IfacePrimTag {
    u32 tag;
    u8 r0, g0, b0, code;
} IfacePrimTag;

#define SET_SEMI_TRANS(p) (((IfacePrimTag *)(p))->code |= 2)
#define PRIM_COLOR(p) (*(s32 *)&((IfacePrimTag *)(p))->r0)

/* Text colour passed by value. */
typedef struct IfaceRGB {
    u8 r, g, b, pad;
} IfaceRGB;

/* Sniffer gauge lines (mCursorLines[10..27]) with the x halves addressable. */
typedef struct IfaceSnifferLine {
    /* 0x00 */ s32 link;
    /* 0x04 */ s32 pri; /* OT depth */
    /* 0x08 */ u32 tag;
    /* 0x0C */ s32 color;
    /* 0x10 */ s16 x0, y0;
    /* 0x14 */ s16 x1, y1;
} IfaceSnifferLine;

void EGSDisplayTransformWorldPointToScreen(VECTOR *world, void *camera, VECTOR *screen);

VECTOR *SniperGetTarget(s32 arg0);
void InterfaceTargetCursorDrawLarge(VECTOR *screen, s32 fresh);
void InterfaceTargetCursorDrawSmall(VECTOR *screen, s32 fresh);
void InterfaceTargetGetAimPoint(VECTOR *out);
void InterfaceTargetCursorClampMove(VECTOR *pos);

#define XY(x, y) ((u16)(x) | ((u16)(y) << 16))

extern s32 gPlayerOffset;
void WeaponSelect(Gobj *obj, s32 action, s32 arg2);
void WeaponReload(s32 weapon);
void CASRequestAction(s32 id, s32 action);
s32 GameSysJoystickSetMode(s32 mode);
void InterfaceWeaponSelectDestroyIcons(void);
void InterfaceWeaponSelectScroll(s32 weapon, s32 dir);

extern char *gHeadMsg, *gWeaponMsg, *gHandMsg, *gBodyMsg, *gLimbMsg;
int sprintf(char *buf, const char *fmt, ...);

INCLUDE_RODATA("asm/main/nonmatchings/interface", sIfaceRdataOnes);

INCLUDE_RODATA("asm/main/nonmatchings/interface", mWeaponIconDefs);

INCLUDE_RODATA("asm/main/nonmatchings/interface", mMeterColors);

INCLUDE_RODATA("asm/main/nonmatchings/interface", mMeterOrigins);

/* Per-mode animation steps, called every tick while a mode change is in progress. */
static u8 (*const mModeAnimateFuncs[])(u8) = {
    InterfaceModeNormalAnimate, InterfaceModeScopeAnimate, InterfaceModeNightvisionAnimate, InterfaceModeMenuAnimate,
    InterfaceModeScannerAnimate, InterfaceModeBriefingAnimate, InterfaceModeMemCardAnimate,
};

u8 InterfaceAnimate(void) {
    s32 i;
    u8 busy = 0;
    u8 (*const *fn)(u8);

    if (mModeChanging) {
        for (i = 1, fn = mModeAnimateFuncs; i < 8; fn++, i++) {
            if (i == mRequestedMode) {
                busy |= (*fn)(1);
            } else {
                busy |= (*fn)(0);
            }
        }
        if (!busy) {
            mModeChanging = 0;
            gInterfaceCurrentMode = mRequestedMode;
        }
    }
    InterfaceMetersUpdate();
    return busy;
}

void InterfaceSetRadarWorldRadius(s32 radius) {
    mRadarScaleX = 0x18000 / (radius << 5);
    mRadarScaleZ = -0x14000 / (radius << 5);
}

INCLUDE_RODATA("asm/main/nonmatchings/interface", mModeKeepsCursor);

INCLUDE_RODATA("asm/main/nonmatchings/interface", mMenuVertices);

INCLUDE_RODATA("asm/main/nonmatchings/interface", mMenuQuads);

static inline void iPointAdd(IfacePointW *pt, IfacePointW *d) {
    pt->p.vx += d->p.vx;
    pt->p.vy += d->p.vy;
}

/* Offsets a packed screen point to the radar centre. */
static inline s32 iRadarXY(s32 xy) {
    IfacePointW pt;
    s32 center;

    pt.w = xy;
    center = 0x50FF67;
    iPointAdd(&pt, (IfacePointW *)&center);
    {
        u8 unused[8]; /* leftover: inlined, it still takes 8 bytes of the caller's frame */
    }
    return pt.w;
}

/* iRadarXY(0) as InterfaceSetup has it: same code, but its leftover block is 16 bytes. */
static inline s32 iRadarOrigin(void) {
    IfacePointW pt;
    s32 center;

    pt.w = 0;
    center = 0x50FF67;
    iPointAdd(&pt, (IfacePointW *)&center);
    {
        u8 unused[16];
    }
    return pt.w;
}

/* Matching notes: (&D[i])->pri = k in the prim loops makes the pri address a giv of the
 * &D[i] call-arg pointer; SET_SEMI_TRANS on &D[i].tag gives the +8 base giv with the code byte at
 * +7; the meter origins go through a pointer (no i*4 giv); block-local copies / loop-local spr
 * and none keep the original register choices; iRadarOrigin's 16-byte leftover is the frame gap
 * at sp+0x48. */

const VECTOR mIfaceZeroVector = {0, 0, 0};
extern const IfacePoint mMeterOrigins[];   /* meter origins */
extern const s32 mMeterColors[];          /* meter colours */
void EGSDeviceGraphicsGetResolution(u16 *w, u16 *h);
void EGSCameraCreate(s32 arg0, VECTOR *pos, s32 arg2, void *arg3, s32 arg4, s32 arg5, s32 arg6, void **out);
void EGSDisplayAddSprite(void *window, IfaceSprite *sprite);
void EGSDisplayBuildPoly3F(void *prim, s32 color, s32 xy0, s32 xy1, s32 xy2);
void EGSDisplayBuildPoly3G(void *prim, s32 c0, s32 xy0, s32 xy1, s32 xy2, s32 c1, s32 c2);
void EGSDisplayBuildPoly4G(void *prim, s32 c0, s32 xy0, s32 xy1, s32 xy2, s32 xy3, s32 c1, s32 c2, s32 c3);
void LoadImage(IfaceRect *rect, void *pixels);
void SpriteSuperSetXY(IfaceSprite *sprites, s32 count, s32 x, s32 y);
void TextSpriteInitialize(void *buf, s32 count);
s32 InterfaceSetMode(s32 mode);

#define OFFSCREEN 0x04000400

void InterfaceSetup(void) {
    VECTOR pos;
    u16 w;
    u16 h;
    s32 i;
    s32 j;
    IfaceSprite *spr;
    s32 n;

    pos = mIfaceZeroVector;
    mBombPointerOn = 0;
    mChaseTarget.vx = 0;
    mChaseTarget.vy = 0;
    mChaseTarget.vz = 0;
    EGSDeviceGraphicsGetResolution(&w, &h);
    EGSCameraCreate(0, &pos, 1, mInterfaceRect, 3, 3, 0x12C, &gInterfaceWindow);
    ((u16 *)gInterfaceWindow)[3] |= 1;
    for (i = 1; i < 23; i++) {
        const IfaceIconDef *def = &mWeaponIconDefs[i];

        spr = SpriteGet(def->first);
        n = def->count;
        SpriteSuperSetXY(spr, n, 400, 400);
        SpriteCreateMulti(&mWeaponIcons[i], n, spr);
        {
            s32 k;

            k = 0;
            if (n != 0) {
                IfaceSprite *s = spr;
                s32 c = n;

                do {
                    s[k].pri = 0;
                    s[k].node = 0;
                } while (++k < c);
            }
        }
    }
    {
        IfaceSprite *bg = &mRadarBackground;

        *bg = *SpriteGet(0);
        bg->pri = 7;
        EGSTextureSetSpriteTransparency(bg, 1);
        EGSDisplayAddSprite(gInterfaceWindow, bg);
        bg->h = 1;
        bg->w = 1;
    }

    for (i = 0; i < 2; i++) {
        EGSDisplayBuildPoly4F(&mRadarFrame[i], 0x503028, OFFSCREEN, OFFSCREEN, OFFSCREEN, OFFSCREEN);
        (&mRadarFrame[i])->pri = 3;
        SET_SEMI_TRANS(&mRadarFrame[i].tag);
        mRadarFrame[i].link = 0;
    }
    EGSDisplayBuildPoly3G(&mRadarCone, 0, 0x50FF67, OFFSCREEN, OFFSCREEN, 0x503028, 0x503028);
    mRadarCone.pri = 4;
    mRadarCone.link = 0;
    SET_SEMI_TRANS(&mRadarCone.tag);
    for (i = 0; i < 5; i++) {
        EGSDisplayBuildLineF(&mRadarLines[i], 0xE77E6B, OFFSCREEN, OFFSCREEN);
        (&mRadarLines[i])->pri = 2;
        SET_SEMI_TRANS(&mRadarLines[i].tag);
        mRadarLines[i].link = 0;
    }
    for (i = 0; i < 2; i++) {
        EGSDisplayBuildPoly4F(&mRadarCompass[i], 0xE77E6B, OFFSCREEN, OFFSCREEN, OFFSCREEN, OFFSCREEN);
        mRadarCompass[i].link = 0;
        SET_SEMI_TRANS(&mRadarCompass[i].tag);
    }
    for (i = 0; i < 4; i++) {
        EGSDisplayBuildLineF(&mFrameLines[i], 0xE77E6B, OFFSCREEN, OFFSCREEN);
        (&mFrameLines[i])->pri = 2;
        SET_SEMI_TRANS(&mFrameLines[i].tag);
        mFrameLines[i].link = 0;
    }
    for (i = 0; i < 6; i++) {
        EGSDisplayBuildPoly4F(&mRadarNPCBoxes[i], 0, OFFSCREEN, OFFSCREEN, OFFSCREEN, OFFSCREEN);
        mRadarNPCBoxes[i].link = 0;
        mRadarNPCIds[i] = -1;
        EGSDisplayBuildPoly4G(&mRadarThreatArrows[i], 0x400040, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF);
        (&mRadarThreatArrows[i])->pri = 3;
        SET_SEMI_TRANS(&mRadarThreatArrows[i].tag);
        mRadarNPCThreat[i] = 0;
    }
    EGSDisplayBuildPoly4F(&mRadarTargetBox, 0xFFFFFF, OFFSCREEN, OFFSCREEN, OFFSCREEN, OFFSCREEN);
    mRadarTargetBox.pri = 1;
    mRadarTargetBox.link = 0;
    EGSDisplayBuildPoly3G(&mRadarPlayerArrow, 0xFEC4C4, iRadarOrigin(), 0, 0, 0x75583E, 0x75583E);
    mRadarPlayerArrow.link = 0;
    EGSDisplayBuildPoly3G(&mChasePointer, 0xFEC4C4, 0, 0, 0, 0x75583E, 0x75583E);
    mChasePointer.link = 0;
    mTargetCursorSize = 0;
    SniperInit();
    SpriteInitTemporary();
    mCountdownTicks = 0x7FFFFFFF;
    mCountdownEndTicks = 0x7FFFFFFF;
    mWeaponShown = 0;
    TextSpriteInitialize(mRoundsTextSprites, 6);
    mRoundsString = TextAddPersistentString(mRoundsTemplate, mRoundsTextSprites, 400, 400);
    mRoundsString = TextReplaceString(mRoundsString, mIfaceEmptyString);
    TextSetStringIntensity(mRoundsString, 0xD0, 0xD0, 0xD0);
    mCountdownString = 0xFFFF;
    TextSpriteInitialize(mCountdownTextSprites, 8);
    TextSpriteInitialize(mMeterTextSprites, 0x13);
    mHealthString = 0xFFFF;
    mTargetString = 0xFFFF;
    mDangerString = 0xFFFF;
    for (i = 0; i < 4; i++) {
        const IfacePoint *o = &mMeterOrigins[i];
        s32 top = (u16)o->vx | (o->vy << 16);
        s32 bottom = (u16)o->vx | ((o->vy + 4) << 16);

        EGSDisplayBuildPoly4F(&mMeters[i], mMeterColors[i], top, top, bottom, bottom);
        SET_SEMI_TRANS(&mMeters[i].tag);
        (&mMeters[i])->pri = 1;
        mMeters[i].link = 0;
        EGSDisplayAddPoly(gInterfaceWindow, &mMeters[i]);
        if (i > 0) {
            for (j = 0; j < 2; j++) {
                s32 k = (i - 1) * 2 + j;
                IfaceLine *line = &mMeterBrackets[k];

                EGSDisplayBuildLineF(line, 0xE77E6B, OFFSCREEN, OFFSCREEN);
                mMeterBrackets[i].link = 0;
                EGSDisplayAddPoly(gInterfaceWindow, line);
                SET_SEMI_TRANS(&mMeterBrackets[k].tag);
                line->pri = 0;
            }
        }
    }
    for (i = 0; i < 36; i++) {
        EGSDisplayBuildLineF(&mCursorLines[i], 0x106010, OFFSCREEN, OFFSCREEN);
        SET_SEMI_TRANS(&mCursorLines[i].tag);
    }
    for (i = 0; i < 26; i++) {
        EGSDisplayBuildPoly4F(&mScopePolys[i], 0x40FF40, 0, 0, 0, 0);
    }
    for (i = 0; i < 2; i++) {
        EGSDisplayBuildPoly3F(&((u8 *)mScopeArrows)[i * 0x1C], 0x106010, 0, 0, 0);
    }
    for (i = 0x2D; i < 0x3B; i++) {
        IfaceSprite *spr = SpriteGet(i);

        EGSTextureSetSpriteTransparency(SpriteGet(i), 1);
        spr->b = 0x40;
        spr->g = 0x40;
        spr->r = 0x40;
        spr->node = 0;
    }
    mDirectionSpritesV = NULL;
    mDirectionSpritesH = SpriteGet(0x33);
    InterfaceSetMode(0);
    mModeChanging = 1;
    {
        s32 none = -1;

        for (i = 7; i >= 0; i--) {
            mModeStep[i] = none;
        }
    }
    mWeaponSelectTicks = -5;
    InterfaceSetAddLevelSpecificNPCCallback(NULL);
    InterfaceSetRadarWorldRadius(0x3C);
    SysPostMessage(MSG_INTERFACE_UPDATE, 4, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
    LoadImage(&mHealthClutRect, mHealthClut);
}

void InterfaceRadarPulseThreatArrows(void) {
    s32 phase = (u32)gSystemTick % 6;
    s32 prev = 5;
    s32 i;
    IfacePoly30 *blip;

    if (phase != 0) {
        prev = phase - 1;
    }
    for (i = 0, blip = mRadarThreatArrows; i < 6; blip++, i++) {
        if (phase == i && mRadarNPCThreat[i] >= 0xE66) {
            if (blip->link == 0) {
                EGSDisplayAddPoly(gInterfaceWindow, blip);
            }
        } else if (i != prev && blip->link != 0) {
            EGSDisplayDeletePoly(gInterfaceWindow, blip);
        }
    }
}

/* Steps each channel of colour from toward to by at most 10. */
static inline s32 iFadeColor(s32 from, s32 to) {
    IfaceColor cur;
    IfaceColor want;
    s32 c;

    want.w = to;
    cur.w = from;
    for (c = 0; c < 3; c++) {
        if (want.c[c] < cur.c[c]) {
            want.c[c] = (want.c[c] < cur.c[c] - 10) ? cur.c[c] - 10 : want.c[c];
        } else {
            want.c[c] = (cur.c[c] + 10 < want.c[c]) ? cur.c[c] + 10 : want.c[c];
        }
    }
    return want.w;
}

/* k/256 of colour a plus the rest of b, per channel. */
static inline s32 iBlendColor(IfaceColor *a, IfaceColor *b, s32 k) {
    u8 unused[8];
    u8 mix[4];
    s32 i;
    s32 ik = 0x100 - k;
    u8 *p;

    p = mix;
    __asm__("" : : "r"(p));
    mix[3] = 0;
    for (i = 0; i < 3; i++) {
        mix[i] = (k * a->c[i] + ik * b->c[i]) >> 8;
    }
    return *(s32 *)mix;
}

/* Clamps each channel of *want to within 10 of *cur (a fade step from *cur toward *want). */
static inline void iStepColor(IfaceColor *cur, IfaceColor *want) {
    s32 c;

    for (c = 0; c < 3; c++) {
        if (want->c[c] < cur->c[c]) {
            want->c[c] = (want->c[c] < cur->c[c] - 10) ? cur->c[c] - 10 : want->c[c];
        } else {
            s32 v = want->c[c];
            if (cur->c[c] + 10 < v) {
                v = cur->c[c] + 10;
            }
            want->c[c] = v;
        }
    }
}

void InterfaceRadarSetNPCThreat(s32 slot, s32 level) {
    IfacePoly4 *blip;
    s32 k;
    IfaceColor cur;
    IfaceColor want;

    mRadarNPCThreat[slot] = level;
    blip = &mRadarNPCBoxes[slot];
    if (level < 0) {
        level = 0xFA6464;
    } else if (level < 0x553) {
        level *= 0x300;
        k = level >> 12;
        if (level < 0) {
            k = -(-level >> 12);
        }
        level = (k & 0xFF) | 0xFF00;
    } else if (level < 0xAA7) {
        level = (level - 0x553) * 0x300;
        k = level >> 12;
        if (level < 0) {
            k = -(-level >> 12);
        }
        level = ((~k & 0xFF) << 8) | 0xFF;
    } else {
        level = 0xFF;
    }
    cur.w = blip->color.word;
    want.w = level;
    iStepColor(&cur, &want);
    level = want.w;
    blip->color.word = level | 0x28000000;
    if (gObjPlayer->target->targetId == mRadarNPCIds[slot] && gTargetModeFlag) {
        cur.w = level;
        want.w = 0x503028;
        {
            u8 unused[8];
            u8 mix[4];
            u8 *m = mix;
            s32 t;
            s32 i;

            t = (rcos(gSystemTick << 8) + 0x1000) >> 5;
            m[3] = 0;
            for (i = 0; i < 3; i++) {
                m[i] = (t * cur.c[i] + (0x100 - t) * want.c[i]) >> 8;
            }
            mRadarTargetBox.color.word = *(s32 *)mix | 0x28000000;
        }
    }
}

INCLUDE_RODATA("asm/main/nonmatchings/interface", mRadarScaleTrans);

int rsin(int a);

/* Radar blip for NPC slot at radar-space pos (vx, vy): corner box, target box, threat arrow. */
void InterfaceRadarPlaceNPC(s32 slot, VECTOR *pos) {
    s32 w;
    s32 h;
    s32 x;
    s32 y;
    s32 n;
    s32 i;
    s32 d;
    s32 cx;
    s32 cy;
    s32 xy;

    if (mModeStep[1] >= 12) {
        w = 24;
        h = 20;
    } else {
        w = mModeStep[1] * 2;
        h = mModeStep[1] * 20 / 12;
    }
    x = pos->vx;
    y = pos->vy;
    if (x > w) {
        x = w;
    } else if (x < -w) {
        x = -w;
    }
    if (y > h) {
        y = h;
    } else if (y < -h) {
        y = -h;
    }
    n = 4;
    if (gObjPlayer->target->targetId == mRadarNPCIds[slot] && gTargetModeFlag) {
        n = 8;
    }
    for (i = 0; i < n; i++) {
        d = 1;
        if (i >= 4) {
            d = 2;
        }
        if (i & 1) {
            cx = x + d;
            if (w < cx) {
                cx = w;
            }
        } else {
            cx = x - d < -w ? -w : x - d;
        }
        if (i & 2) {
            cy = y + d;
            if (h < cy) {
                cy = h;
            }
        } else {
            cy = y - d < -h ? -h : y - d;
        }
        xy = iRadarXY(XY(cx, cy));
        switch (i) {
        case 0:
            mRadarNPCBoxes[slot].xy[0] = xy;
            break;
        case 1:
            mRadarNPCBoxes[slot].xy[1] = xy;
            break;
        case 2:
            mRadarNPCBoxes[slot].xy[2] = xy;
            break;
        case 3:
            mRadarNPCBoxes[slot].xy[3] = xy;
            break;
        case 4:
            mRadarTargetBox.xy[0] = xy;
            break;
        case 5:
            mRadarTargetBox.xy[1] = xy;
            break;
        case 6:
            mRadarTargetBox.xy[2] = xy;
            break;
        case 7:
            mRadarTargetBox.xy[3] = xy;
            break;
        }
    }
    if (mRadarNPCThreat[slot] >= 0xE66) {
        IfacePoint p[3];
        s32 angle;
        s32 a;
        s32 s;
        s32 c;

        angle = ratan2(y, x);
        mRadarThreatArrows[slot].xy0 = iRadarXY(0);
        for (i = 0; i < 2; i++) {
            if (i != 0) {
                a = angle - 0xAA;
            } else {
                a = angle + 0xAA;
            }
            s = rsin(a);
            c = rcos(a);
            if (s == 0) {
                p[i].vy = 0;
                p[i].vx = c > 0 ? 24 : -24;
            } else if (c == 0) {
                p[i].vx = 0;
                p[i].vy = s > 0 ? 20 : -20;
            } else {
                if (__builtin_abs(0x18000 / c) < __builtin_abs(0x14000 / s)) {
                    p[i].vy = FIX12(s * 31);
                    if (c > 0) {
                        p[i].vx = 24;
                    } else {
                        p[i].vx = -24;
                    }
                } else {
                    p[i].vx = FIX12(c * 31);
                    p[i].vy = s > 0 ? 20 : -20;
                }
            }
        }
        if (p[0].vx == p[1].vx || p[0].vy == p[1].vy) {
            p[2].vx = (p[0].vx + p[1].vx) / 2;
            p[2].vy = (p[0].vy + p[1].vy) / 2;
        } else {
            s32 a0 = p[0].vx;
            s32 a1 = p[1].vx;

            p[2].vx = (a0 >= 0 ? a0 : -a0) < (a1 >= 0 ? a1 : -a1) ? p[1].vx : p[0].vx;
            if (__builtin_abs(p[0].vy) < __builtin_abs(p[1].vy)) {
                p[2].vy = p[1].vy;
            } else {
                p[2].vy = p[0].vy;
            }
        }
        mRadarThreatArrows[slot].xy1 = iRadarXY(XY(p[0].vx, p[0].vy));
        mRadarThreatArrows[slot].xy2 = iRadarXY(XY(p[1].vx, p[1].vy));
        mRadarThreatArrows[slot].xy3 = iRadarXY(XY(p[2].vx, p[2].vy));
    }
}

void iInterfaceRadarRemove(void) {
    s32 i;
    IfacePoly4 *p;
    IfacePoly30 *blip;

    EGSDisplayDeletePoly(gInterfaceWindow, &mRadarFrame[0]);
    EGSDisplayDeletePoly(gInterfaceWindow, &mRadarFrame[1]);
    EGSDisplayDeletePoly(gInterfaceWindow, &mRadarCone);
    for (i = 0; i < 5; i++) {
        EGSDisplayDeletePoly(gInterfaceWindow, &mRadarLines[i]);
    }
    for (i = 0, blip = mRadarThreatArrows, p = mRadarNPCBoxes; i < 6; i++, p++) {
        if (p->link) {
            EGSDisplayDeletePoly(gInterfaceWindow, p);
        }
        if (blip->link) {
            EGSDisplayDeletePoly(gInterfaceWindow, blip);
        }
        blip++;
    }
    for (i = 0, p = mRadarCompass; i < 2; i++, p++) {
        if (p->link) {
            EGSDisplayDeletePoly(gInterfaceWindow, p);
        }
    }
    if (mRadarTargetBox.link) {
        EGSDisplayDeletePoly(gInterfaceWindow, &mRadarTargetBox);
    }
    EGSDisplayDeletePoly(gInterfaceWindow, &mRadarPlayerArrow);
    if (mChasePointer.link) {
        EGSDisplayDeletePoly(gInterfaceWindow, &mChasePointer);
    }
    mBombPoly.xy[0] = 0x04000400;
    mBombPoly.xy[1] = 0x04000400;
    mBombPoly.xy[2] = 0x04000400;
    mBombPoly.xy[3] = 0x04000400;
}

void InterfaceRadarTurnOff(void) {
    if (mRadarOn) {
        mRadarOn = 0;
        iInterfaceRadarRemove();
    }
}

void iInterfaceRadarAdd(void) {
    s32 i;
    IfacePoly4 *p;

    EGSDisplayAddPoly(gInterfaceWindow, &mRadarFrame[0]);
    EGSDisplayAddPoly(gInterfaceWindow, &mRadarFrame[1]);
    EGSDisplayAddPoly(gInterfaceWindow, &mRadarCone);
    for (i = 0; i < 5; i++) {
        EGSDisplayAddPoly(gInterfaceWindow, &mRadarLines[i]);
    }
    if (mRadarPlayerArrow.link == 0) {
        EGSDisplayAddPoly(gInterfaceWindow, &mRadarPlayerArrow);
    }
    for (i = 0, p = mRadarCompass; i < 2; i++, p++) {
        if (p->link == 0) {
            EGSDisplayAddPoly(gInterfaceWindow, p);
        }
    }
    if ((mChaseTarget.vx != 0 || mChaseTarget.vy != 0 || mChaseTarget.vz != 0) && mChasePointer.link == 0) {
        EGSDisplayAddPoly(gInterfaceWindow, &mChasePointer);
    }
}

void InterfaceRadarTurnOn(void) {
    if (!mRadarOn) {
        mRadarOn = 1;
        iInterfaceRadarAdd();
    }
}

u8 InterfaceRadarIsOn(void) {
    return mRadarOn;
}

void InterfaceSetViewColors(s32 polyColor, s32 lineColor, s32 textColor) {
    s32 i;
    u8 r;
    u8 g;
    u8 b;

    polyColor &= 0xFFFFFF;
    for (i = 0; i < 2; i++) {
        mRadarFrame[i].color.word = polyColor | 0x28000000;
        SET_SEMI_TRANS(&mRadarFrame[i].tag);
    }
    lineColor &= 0xFFFFFF;
    mRadarCone.c0 = 0x30000000;
    mRadarCone.c1 = polyColor;
    mRadarCone.c2 = polyColor;
    SET_SEMI_TRANS(&mRadarCone.tag);
    for (i = 0; i < 5; i++) {
        mRadarLines[i].color.word = lineColor | 0x40000000;
        SET_SEMI_TRANS(&mRadarLines[i].tag);
    }
    for (i = 0; i < 4; i++) {
        mFrameLines[i].color.word = lineColor | 0x40000000;
        SET_SEMI_TRANS(&mFrameLines[i].tag);
    }
    for (i = 0; i < 6; i++) {
        mMeterBrackets[i].color.word = lineColor | 0x40000000;
        SET_SEMI_TRANS(&mMeterBrackets[i].tag);
    }
    for (i = 0; i < 2; i++) {
        mRadarCompass[i].color.word = lineColor | 0x28000000;
        SET_SEMI_TRANS(&mRadarCompass[i].tag);
    }
    *(s32 *)&mTextColorR = textColor;
    r = ((u8 *)&textColor)[0];
    g = ((u8 *)&textColor)[1];
    b = ((u8 *)&textColor)[2];
    if (mHealthString != 0xFFFF) {
        TextSetStringIntensity(mHealthString, r, g, b);
    }
    if (mTargetString != 0xFFFF) {
        TextSetStringIntensity(mTargetString, r, g, b);
    }
    if (mDangerString != 0xFFFF) {
        TextSetStringIntensity(mDangerString, r, g, b);
    }
    TextSetStringIntensity(mRoundsString, r, g, b);
    mCountdownColorState = 5;
}

void InterfaceRemoveNPC(s32 id) {
    IfaceNpc *npc = (IfaceNpc *)gameObjectsInfo[id].runtime->npc;
    s32 slot;

    if (npc != NULL) {
        slot = npc->radarSlot;
        if (mRadarNPCIds[slot] != -1) {
            mRadarNPCIds[slot] = -1;
        }
        mRadarNPCThreat[slot] = 0;
    }
}

void InterfaceViralRadarInit(void) {
    EGSDisplayBuildPoly4F(&mBombPoly, 0, 0x04000400, 0x04000400, 0x04000400, 0x04000400);
    mBombPoly.link = 0;
    mBombPoly.pri = 2;
    EGSDisplayAddPoly(gInterfaceWindow, &mBombPoly);
    mBombPointerOn = 1;
}

void InterfaceAddBomb(s32 id) {
    Gobj *obj = gameObjectsInfo[id].runtime;

    mBombPosition.vx = obj->anim->frame->matrix.t[0];
    mBombPosition.vy = obj->anim->frame->matrix.t[1];
    mBombPosition.vz = obj->anim->frame->matrix.t[2];
    mBombPosition.vy = -mBombPosition.vy;
    if (mBombPosition.vx == 0 && mBombPosition.vy == 0 && mBombPosition.vz == 0) {
        mBombPosition.vy = 1;
    }
    mBombPosition.pad = id;
}

void InterfaceDeleteBomb(void) {
    mBombPoly.xy[0] = mBombPoly.xy[1] = mBombPoly.xy[2] = mBombPoly.xy[3] = 0x04000400;
    mBombPosition.vx = 0;
    mBombPosition.vy = 0;
    mBombPosition.vz = 0;
}

void InterfaceRadarUpdateBombPointer(VECTOR *pos) {
    IfacePointW pt;
    IfacePointW center;
    u32 f;
    s32 c;
    s32 col;

    if (pos != NULL) {
        if ((pos->vx < 0 ? -pos->vx : pos->vx) < 24 && (pos->vy < 0 ? -pos->vy : pos->vy) < 20) {
            center.w = 0x50FF67;
            f = ~gSystemTick & 7;
            c = f << 5;
            col = ((c | 0x1F) << 16) | ((c & 0xFF) << 8) | (c & 0xFF);
            mBombPoly.color.word = col | 0x28000000;
            pt.w = (u16)pos->vx | ((u16)pos->vy << 16);
            iPointAdd(&pt, &center);
            {
                u8 unused[8]; /* frame is 0x28: 8 bytes beyond pt/center (cf. iRadarXY) */
            }
            /* passed as the word-aligned union (one lw from the stack); with the IfacePoint
             * prototype the struct goes in as two halves. menu.c declares the parameter s32. */
            ((void (*)(IfacePoly4 *, IfacePointW, s32, s32))InterfacePlaceQuad)(&mBombPoly, pt, f >> 1, f >> 1);
            mBombPoly.color.c[3] |= 2;
            return;
        }
    }
    mBombPoly.xy[0] = 0x04000400;
    mBombPoly.xy[1] = 0x04000400;
    mBombPoly.xy[2] = 0x04000400;
}

void InterfaceAddNPC(s32 id) {
    mRadarNPCIds[((IfaceNpc *)gameObjectsInfo[id].runtime->npc)->radarSlot] = id;
    if (gLevelSpecificNpcName != NULL && id == gLevelSpecificNpcID) {
        TextAddMarker(id, gLevelSpecificNpcName, 60, 0);
        if (mAddNPCCallback != NULL) {
            mAddNPCCallback((s16)id);
        }
    }
    if (gLevelSpecificNpc2Name != NULL && id == gLevelSpecificNpcID2) {
        TextAddMarker(id, gLevelSpecificNpc2Name, 60, 0);
        if (mAddNPCCallback != NULL) {
            mAddNPCCallback((s16)id);
        }
    }
}

typedef struct IfaceRows {
    IfaceSV3 r[3];
} IfaceRows;

typedef struct IfaceT3 {
    s32 t[3];
} IfaceT3;

extern const IfaceT3 mRadarScaleTrans;
void MatrixNormal_0(MATRIX *in, MATRIX *out);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
void InterfaceRadarUpdatePlayerArrow(MATRIX *m);
void InterfaceRadarPulseThreatArrows(void);

/* The radar's scale matrix (x by mRadarScaleX, z by mRadarScaleZ). */
static inline void iRadarScale(MATRIX *out) {
    MATRIX tmp;
    IfaceRows rows;
    IfaceSV3 r0;
    IfaceSV3 r1;
    s16 v;

    do {
        v = mRadarScaleX;
        r0.vx = v;
        r0.vy = 0;
        r0.vz = 0;
    } while (0);
    rows.r[0] = r0;
    r1.vx = 0;
    r1.vy = 0;
    v = mRadarScaleZ;
    r1.vz = v;
    rows.r[1] = r1;
    rows.r[2] = mRadarScaleRow;
    *(IfaceRows *)tmp.m = rows;
    *(IfaceT3 *)tmp.t = mRadarScaleTrans;
    tmp = tmp;
    tmp = tmp;
    tmp = tmp;
    tmp = tmp;
    *out = tmp;
}

static inline s32 iXYAdd(s32 xy, s32 d) {
    IfacePointW pt;
    s32 delta;

    delta = d;
    pt.w = xy;
    iPointAdd(&pt, (IfacePointW *)&delta);
    return pt.w;
}

static inline void iFadeBox(IfacePoly4 *box) {
    IfaceColor cur;
    IfaceColor want;

    cur.w = box->color.word;
    want.w = 0x503028;
    iStepColor(&cur, &want);
    box->color.word = want.w | 0x28000000;
}

/* Matching notes: m.t[k] = m.t[k] and tmp = tmp are no-op copies that only exist for the
 * scheduler. sched.c flushes its pending memory lists at the first store after 32 pending
 * references; the four BLKmode tmp self-copies (dropped after reload) make that flush land on
 * the m.t[2] store, so the heading-only zero stores follow it. The do/while(0) in iRadarScale
 * puts loop notes (full sched barriers) on the mRadarScaleX load (keeps it below the prologue
 * saves) and on the rows.r[0] copy (keeps the mRadarScaleZ load after it). p = box before the
 * link test puts the copy in the beqz delay slot. */
/* Radar update: NPC boxes and blips (with the danger level they add), the target box and
 * the bomb pointer, all in the player's frame scaled to the radar. */
void InterfaceRadarUpdate(void) {
    VECTOR pos;
    MATRIX m;
    MATRIX scale;
    IfacePoly4 *box;
    s32 i;
    s32 id;
    s32 type;
    s32 level;
    Gobj *obj;
    IfacePoly4 *base;

    iRadarScale(&scale);
    m.m[0][0] = gCamera->display->frame->matrix.m[0][0];
    m.m[0][1] = -gCamera->display->frame->matrix.m[0][1];
    m.m[0][2] = gCamera->display->frame->matrix.m[0][2];
    m.m[1][0] = -gCamera->display->frame->matrix.m[1][0];
    m.m[1][1] = gCamera->display->frame->matrix.m[1][1];
    m.m[1][2] = -gCamera->display->frame->matrix.m[1][2];
    m.m[2][0] = gCamera->display->frame->matrix.m[2][0];
    m.m[2][1] = -gCamera->display->frame->matrix.m[2][1];
    m.m[2][2] = gCamera->display->frame->matrix.m[2][2];
    m.t[0] = gCamera->display->frame->matrix.t[0];
    m.t[1] = -gCamera->display->frame->matrix.t[1];
    m.t[2] = gCamera->display->frame->matrix.t[2];
    /* keep only the heading */
    m.m[2][1] = 0;
    m.m[1][2] = 0;
    m.m[1][0] = 0;
    m.m[0][1] = 0;
    m.m[1][1] = 0x1000;
    MatrixNormal_0(&m, &m);
    TransposeMatrix(&m, &m);
    m.t[0] = m.t[0];
    m.t[1] = m.t[1];
    m.t[2] = m.t[2];
    InterfaceRadarUpdatePlayerArrow(&m);
    MulMatrix0(&scale, &m, &m);
    base = mRadarNPCBoxes;
    for (i = 0; i < 6; i++) {
        box = &base[i];
        id = mRadarNPCIds[i];
        if (id == -1) {
            IfacePoly4 *p = box;

            if (box->link != 0) {
                if (box->color.word != 0x28503028) {
                    iFadeBox(p);
                } else {
                    EGSDisplayDeletePoly(gInterfaceWindow, box);
                }
            }
            continue;
        }
        obj = gameObjectsInfo[id].runtime;
        type = GOBJ_TYPE(id);
        if ((type == 0x35 && !copKilledByPCFlag) || type == 0x4C || type == 0x5C || type == 0x65) {
            level = -1;
        } else {
            level = obj->target->threat;
            if ((u32)level > 0x1000) {
                level = (level > 0x1000) << 12;
            }
            if (obj->target->targetId != gPlayerOffset) {
                level = 0;
            }
        }
        pos.vx = obj->move->pos.vx - gObjPlayer->move->pos.vx;
        pos.vy = obj->move->pos.vy - gObjPlayer->move->pos.vy;
        pos.vz = obj->move->pos.vz - gObjPlayer->move->pos.vz;
        ApplyMatrixLV(&m, &pos, &pos);
        InterfaceRadarPlaceNPC(i, &pos);
        if (type == 0x35) {
            InterfaceRadarSetNPCThreat(i, -1);
            mRadarNPCThreat[i] = level;
        } else {
            InterfaceRadarSetNPCThreat(i, level);
        }
        mDanger = EGSMathFIXMul(mDanger, 0x1000 - level);
        if (box->link == 0) {
            EGSDisplayAddPoly(gInterfaceWindow, box);
            box->color.word = 0x28FFFFFF;
            box->xy[0] = iXYAdd(box->xy[0], XY(-2, -2));
            box->xy[1] = iXYAdd(box->xy[1], XY(2, -2));
            box->xy[2] = iXYAdd(box->xy[2], XY(-2, 2));
            box->xy[3] = iXYAdd(box->xy[3], XY(2, 2));
        }
    }
    if (gTargetModeFlag && gObjPlayer->target->targetId >= 0) {
        if (mRadarTargetBox.link == 0) {
            EGSDisplayAddPoly(gInterfaceWindow, &mRadarTargetBox);
        }
    } else if (mRadarTargetBox.link != 0) {
        EGSDisplayDeletePoly(gInterfaceWindow, &mRadarTargetBox);
    }
    if (mBombPointerOn != 0) {
        if (mBombPosition.vx != 0 || mBombPosition.vy != 0 || mBombPosition.vz != 0) {
            pos.vx = mBombPosition.vx - gObjPlayer->move->pos.vx;
            pos.vy = mBombPosition.vy - gObjPlayer->move->pos.vy;
            pos.vz = mBombPosition.vz - gObjPlayer->move->pos.vz;
            ApplyMatrixLV(&m, &pos, &pos);
            InterfaceRadarUpdateBombPointer(&pos);
        } else {
            InterfaceRadarUpdateBombPointer(NULL);
        }
    }
    InterfaceRadarPulseThreatArrows();
}

/* Grows or shrinks weapon-select bar idx by 8 (hides it when shrunk to nothing); returns 1 when
 * done. Block-local j = idx + 1 keeps (idx+1)*24 from folding into idx*24+24; the hide path
 * uses a base pointer and mMeterBrackets[idx] for the last store; (u16)(v + (w - 3)) with v = pt->vx in
 * a local keeps the w - 3 add (an & 0xFFFF lets fold reassociate the constant). */
s32 InterfaceMeterBracketResize(s32 idx, u8 grow) {
    const IfacePoint *pt = &mMeterOrigins[1 + idx];
    s32 w;
    s32 x;
    s32 done;

    idx *= 2;
    if (grow || mMeterBrackets[idx].xy0 != mMeterBrackets[idx].xy1) {
        w = (s16)mMeterBrackets[idx].xy1 - (s16)mMeterBrackets[idx].xy0;
        if (grow) {
            if (mMeterBrackets[idx].xy0 == mMeterBrackets[idx].xy1) {
                s32 j = idx + 1;
                s32 m = (pt->vx - 3) & 0xFFFF;
                mMeterBrackets[j].xy0 = m | (pt->vy << 16);
                mMeterBrackets[j].xy1 = m | ((pt->vy + 4) << 16);
                mMeterBrackets[idx].xy0 = m | ((pt->vy + 5) << 16);
            }
            x = w + 8;
            if (x > 52) {
                w = 53;
                done = 1;
            } else {
                w = x;
                done = 0;
            }
        } else {
            w -= 8;
            if (w < 0) {
                w = 0;
            }
            done = 0;
        }
        {
            s32 v = pt->vx;
            mMeterBrackets[idx].xy1 = (u16)(v + (w - 3)) | ((pt->vy + 5) << 16);
        }
        return done;
    } else {
        IfaceLine *p = mMeterBrackets;
        s32 j = idx + 1;
        p[j].xy1 = 0x04000400;
        p[j].xy0 = 0x04000400;
        p[idx].xy1 = 0x04000400;
        mMeterBrackets[idx].xy0 = 0x04000400;
        return 1;
    }
}

extern const u8 mModeKeepsCursor[];
extern char *gHealthMsg, *gArmorMsg, *gTargetMsg, *gDangerMsg;

/* Moves a meter quad's left or right edge (xy[0]/xy[2] or xy[1]/xy[3]). */
static inline void iMeterEdge(IfacePoint *xy, s16 top, s16 bottom) {
    xy[0].vx = top;
    xy[2].vx = bottom;
}

/* a meter quad's corners as screen points */
#define METER_XY(k) ((IfacePoint *)mMeters[k].xy)

#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
/* cur moved toward want by at most 5 */
#define IFACE_STEP(n, want, cur) \
    n = MAX(want, (cur) - 5);     \
    n = MIN(n, (cur) + 5)

#ifdef NON_MATCHING
/* (r6F, 105 -> 85) armor/health read through block temps (a s16 field in s32 armor kept the raw
 * value in s2). Left: the orig's meter edges use a base reg (lui a1 = &mMeters[k].xy[0], stores
 * at 0x24(a1)/8(a0)) and lhu (HImode adds): cse1 makes those (plus P k) addresses from
 * use_related_value, but cse2's find_best_addr folds (plus P k) back to constants whenever P's
 * constant is known in its extended block (a do-while(0) macro keeps only REG addresses); so the
 * orig's base was probably not cse-known (set before an if/else join?). Also health s0/s1 swap and
 * the danger clamp branch layout. Armor edge: base/dst pointers set before IFACE_STEP keep reg addresses.
 * (r7I) a function-scope P = mMeters[0].xy (set at the top or after InterfaceMeterBracketResize) with
 * a/b = &P[9]/&P[1] and iMeterEdge(&P[10], ...) only gets 85 -> 80: the orig re-materialises
 * lui/addiu P in each edge block (P is a per-block constant, a/b separate regs, top stores folded
 * to 0x24(P)/0x28(P), bottom stores through a/b +8).
 * (r13AG) target edge alone, tried: inline iMeterStep(xy, n) { iMeterEdge(&xy[1], xy[0].vx+n,
 * xy[2].vx+n); } on mMeters[2].xy (const arg is substituted by integrate.c -> absolute);
 * a pointer tp = mMeters[2].xy set early: before `str =` cse1 relates the color/shown
 * accesses to it (lh 0(tp)); after `shown =` same; before `level = -1` (separate EBB) tp gets
 * s3 and all edge accesses use it (0x4/0xC(tp)). The orig's per-block lui/addiu at the edge
 * label + a2 = P+4 + `8(a2)` looks like a pseudo that cse never saw as constant (update_equiv_regs
 * single-use replacement after cse2, or a reload rematerialisation), not yet reproduced.
 * (r14AJ) iMeterEdge takes s16 top/bottom: the orig loads the edges with lhu (HImode add).
 * Tried for the edges: block/inline `e = &xy[1]; e[0].vx = xy[0].vx + n` (absolute as before).
 * iBlendColor's `addiu v0,sp,0x20; addu v1,v0` (mix base pseudo + giv copy) not reproduced by
 * *(mix+i), p = mix, IfaceColor mix / m = &mix (105).
 * (r15 85 -> 9) The edge blocks now match via empty `"=r"(P) : "0"(P)` asm on the base and edge
 * pointers (cse never sees them as constants, so 8(e) stays a reg store) plus `register ... __asm__("$5"/"$6"/"$4")`
 * pins; the danger clamp is `if (>= 3) { if (> 50) } else`. Left (9): the two iBlendColor
 * `addiu v0,sp,0x20; addu v1,v0` copies (asm-hidden p, *p++, pointer-param iBlendInto all fail), the
 * target `shown` lh xy[0] scheduled late (after the lbu) with subu in the bne delay slot, and the
 * danger IFACE_STEP temp ($3 in the orig, $4 here).
 * (r16, 11/4 -> 9/3) the FAKE twice-set asm on `str` is no longer needed (str gets s0 with the pins) so
 * `lhu s0,0x280(gp)` is direct. Tried without effect: iBlendColor via `u8 *p = mix` (folded unless p lives
 * after the loop, then it keeps a reg and the read goes through it), asm-hidden p before/inside the loop,
 * IfaceColor mix, pointer-increment loops; target `shown` statement permutations and volatile-asm barriers
 * for the late lh xy[0]; danger temp pinned/asm'd/hand-expanded.
 * (r17, 9 -> 3 diff lines) iBlendColor: loop writes mix[i] (so cse folds the bound to sp+0x23) and
 * `p = mix; asm("" : : "r"(p))` before it keeps a pseudo holding sp+0x20 that cse2 turns into the giv
 * `addu` copy. IFACE_STEP in the target/danger blocks is expanded with `register s32 hi` pinned to
 * $4 / $3 (p409 prefers a0 otherwise). Left (3): target block `lh xy[0]` is hoisted above the `sw`
 * (orig: in the lbu delay slot); 60 + 240 statement-order permutations of A/B/str/xy1/xy0/sub: none. */
/* Status meters: armor/health, target health and danger, each with its caption. The bars
 * move at most 5 pixels a frame toward their value; an empty armor bar or a full danger
 * bar pulses. */
void InterfaceMetersUpdate(void) {
    IfaceColor from;
    IfaceColor to;
    char *msg;
    s32 health;
    s32 armor;
    s32 armorShown;
    s32 healthShown;
    s32 k;
    s32 level;
    s32 shown;
    u16 str;

    msg = NULL;
    if (mModeKeepsCursor[mRequestedMode] == 0) {
        GameObjectHealth *h = gObjPlayer->healthInfo;

        {
            s32 a = h->armor;
            armor = a / 12;
        }
        {
            s32 b = h->health;
            health = b / 3;
        }
        if (armor == 0) {
            from.w = 0xFF;
            to.w = 0;
            k = iBlendColor(&from, &to, (rcos(gSystemTick << 8) + 0x1000) >> 5);
            msg = gHealthMsg;
            mMeters[1].color.word = k | 0x28000000;
        } else {
            mMeters[1].color.word = mMeterColors[1] | 0x28000000;
            msg = gArmorMsg;
            mMeters[1].color.c[3] |= 2;
        }
    } else {
        health = 0;
        armor = 0;
    }
    armorShown = METER_XY(0)[1].vx - METER_XY(0)[0].vx;
    healthShown = METER_XY(1)[1].vx - METER_XY(0)[0].vx;
    if (msg != NULL) {
        str = mHealthString;
        if (str != 0xFFFF) {
            if (armorShown > 0 && armor == 0) {
                mHealthString = TextReplaceString(str, msg);
            } else if (armorShown == 0 && armor > 0) {
                mHealthString = TextReplaceString(mHealthString, msg);
            }
        } else if (health > 0) {
            mHealthString = TextAddPersistentString(msg, mMeterTextSprites, -0xAC, -0x66);
            if (mHealthString != str) {
                TextSetStringIntensity(mHealthString, mTextColorR, mTextColorG, mTextColorB);
            }
        }
    } else if (mHealthString != 0xFFFF) {
        TextRemoveString(mHealthString);
        mHealthString = 0xFFFF;
    }
    InterfaceMeterBracketResize(0, health > 0);
    if (armor != armorShown) {
        s32 n;
        s16 top;
        s16 bottom;
        register IfacePoint *xy __asm__("$5");
        register IfacePoint *a __asm__("$4");
        register IfacePoint *b __asm__("$6");

        IFACE_STEP(n, armor, armorShown);
        xy = METER_XY(0);
        __asm__("" : "=r"(xy) : "0"(xy));
        b = &xy[1];
        a = &xy[9];
        __asm__("" : "=r"(a) : "0"(a));
        __asm__("" : "=r"(b) : "0"(b));
        top = xy[0].vx + n;
        bottom = xy[2].vx + n;
        xy[9].vx = top;
        xy[1].vx = top;
        a[2].vx = bottom;
        b[2].vx = bottom;
        health = MAX(health, n);
    } else {
        health = MAX(health, armor);
    }
    if (health != healthShown) {
        IFACE_STEP(health, health, healthShown);
        {
            register IfacePoint *P __asm__("$5") = METER_XY(0);
            register IfacePoint *e __asm__("$6");
            s16 top;
            s16 bottom;
            __asm__("" : "=r"(P) : "0"(P));
            e = &P[10];
            __asm__("" : "=r"(e) : "0"(e));
            top = P[0].vx + health;
            bottom = P[2].vx + health;
            P[10].vx = top;
            e[2].vx = bottom;
        }
    }

    level = -1;
    if (mModeKeepsCursor[mRequestedMode] == 0) {
        register TargetInfo *target __asm__("$5") = gObjPlayer->target;

        if (target->targetId >= 0 && gTargetModeFlag) {
            level = target->hitChance;
            if (level > 100) {
                level = 100;
            }
            level /= 2;
        }
    }
    mMeters[2].color.word = mMeterColors[2] | 0x28000000;
    mMeters[2].color.c[3] |= 2;
    str = mTargetString;
    shown = METER_XY(2)[1].vx - METER_XY(2)[0].vx;
    if (str == 0xFFFF) {
        if (level >= 0) {
            mTargetString = TextAddPersistentString(gTargetMsg, &mMeterTextSprites[6], -0xAC, -0x48);
            if (mTargetString != str) {
                TextSetStringIntensity(mTargetString, mTextColorR, mTextColorG, mTextColorB);
            }
        }
    } else if (level < 0) {
        TextRemoveString(str);
        mTargetString = 0xFFFF;
    }
    InterfaceMeterBracketResize(1, level != -1);
    if (level < 0) {
        level = 0;
    }
    if (level != shown) {
        register s32 hi __asm__("$4");
        level = MAX(level, shown - 5);
        hi = shown + 5;
        level = MIN(level, hi);
        {
            register IfacePoint *P __asm__("$5") = METER_XY(2);
            register IfacePoint *e __asm__("$6");
            s16 top;
            s16 bottom;
            __asm__("" : "=r"(P) : "0"(P));
            e = &P[1];
            __asm__("" : "=r"(e) : "0"(e));
            top = P[0].vx + level;
            bottom = P[2].vx + level;
            P[1].vx = top;
            e[2].vx = bottom;
        }
    }

    level = 0;
    if (mModeKeepsCursor[mRequestedMode] == 0) {
        level = 50 - FIX12(mDanger * 50);
        if (level >= 3) {
            if (level > 50) {
                level = 50;
            }
        } else {
            level = 0;
        }
    }
    if (level >= 49) {
        from.w = 0;
        to.w = 0xFF;
        mMeters[3].color.word = iBlendColor(&from, &to, (rcos(gSystemTick << 8) + 0x1000) >> 5) | 0x28000000;
    } else {
        mMeters[3].color.word = mMeterColors[3] | 0x28000000;
        mMeters[3].color.c[3] |= 2;
    }
    str = mDangerString;
    shown = METER_XY(3)[1].vx - METER_XY(3)[0].vx;
    if (str == 0xFFFF) {
        if (level > 0) {
            mDangerString = TextAddPersistentString(gDangerMsg, &mMeterTextSprites[12], -0xAC, -0x57);
            if (mDangerString != str) {
                TextSetStringIntensity(mDangerString, mTextColorR, mTextColorG, mTextColorB);
            }
        }
    } else if (level == 0) {
        TextRemoveString(str);
        mDangerString = 0xFFFF;
    }
    InterfaceMeterBracketResize(2, level);
    if (level != shown) {
        register s32 hi __asm__("$3");
        level = MAX(level, shown - 5);
        hi = shown + 5;
        level = MIN(level, hi);
        {
            register IfacePoint *P __asm__("$5") = METER_XY(3);
            register IfacePoint *e __asm__("$6");
            s16 top;
            s16 bottom;
            __asm__("" : "=r"(P) : "0"(P));
            e = &P[1];
            __asm__("" : "=r"(e) : "0"(e));
            top = P[0].vx + level;
            bottom = P[2].vx + level;
            P[1].vx = top;
            e[2].vx = bottom;
        }
    }
    mDanger = 0x1000;
}
#else
INCLUDE_ASM("asm/main/nonmatchings/interface", InterfaceMetersUpdate);
#endif

/* Radar: the player's arrow (rotated into view space by m) and the compass letters. */
void InterfaceRadarUpdatePlayerArrow(MATRIX *m) {
    VECTOR dir;
    s32 sx;
    s32 sz;
    s32 tipX;
    s32 tipY;
    s32 sideX;
    s32 sideY;
    s32 xy0;
    s32 xy1;
    s32 xy2;
    s32 angle;
    IfaceRect *r;
    IfacePoly4 *poly;
    s32 i;

    dir.vx = gObjPlayer->anim->frame->matrix.m[0][2];
    dir.vy = gObjPlayer->anim->frame->matrix.m[1][2];
    dir.vz = gObjPlayer->anim->frame->matrix.m[2][2];
    dir.vy = 0;
    GTEMath_VectorNormal(&dir, &dir);
    ApplyMatrixLV(m, &dir, &dir);
    sx = 1;
    if (dir.vx < 0) {
        sx = -1;
    }
    sz = 1;
    if (dir.vz < 0) {
        sz = -1;
    }
    tipX = (FIX12(dir.vx * 24) - sx) / 8;
    tipY = (FIX12(-dir.vz * 20) - sz) / 8;
    sideY = (FIX12(dir.vx * 20) - sx) / 6;
    sideX = (FIX12(-dir.vz * 24) - sz) / 6;
    xy0 = iRadarXY((tipX & 0xFFFF) | (tipY << 16));
    xy1 = iRadarXY(((sideX - tipX) & 0xFFFF) | ((-sideY - tipY) << 16));
    xy2 = iRadarXY(((-sideX - tipX) & 0xFFFF) | ((sideY - tipY) << 16));
    mRadarPlayerArrow.xy0 = xy0;
    mRadarPlayerArrow.xy1 = xy1;
    mRadarPlayerArrow.xy2 = xy2;

    dir.vx = m->m[0][2];
    dir.vy = m->m[1][2];
    dir.vz = m->m[2][2];
    angle = ratan2(dir.vz, dir.vx);
    angle += 0x100;
    if (angle < 0) {
        angle += 0x1000;
    }
    angle = FIX12(angle * 8);
    r = mCompassLetterRects[angle];
    poly = mRadarCompass;
    for (i = 0; i < 2; i++, r++, poly++) {
        if (r->x == 0) {
            break;
        }
        poly->xy[0] = (r->x & 0xFFFF) | ((r->y & 0xFFFF) << 16);
        poly->xy[1] = ((r->x + r->w) & 0xFFFF) | ((r->y & 0xFFFF) << 16);
        poly->xy[2] = (r->x & 0xFFFF) | (((r->y + r->h) & 0xFFFF) << 16);
        poly->xy[3] = ((r->x + r->w) & 0xFFFF) | (((r->y + r->h) & 0xFFFF) << 16);
    }
    for (; i < 2; i++, poly++) {
        poly->xy[0] = poly->xy[1] = poly->xy[2] = poly->xy[3] = 0x04000400;
    }
}

s32 InterfaceTargetCursorShow(big)
    u8 big;
{
    void *cam = gCamera->display;
    s32 i;
    IfaceLine *line;

    if (mScopePolys[0].link) {
        return 0;
    }
    if (big) {
        for (i = 0, line = mCursorLines; i < 36; i++, line++) {
            if (line->link == 0) {
                EGSDisplayAddPoly(cam, line);
            }
        }
        InterfaceShowLines(&mCursorLines[0], 12, 0x40FF40, 0);
        InterfaceShowLines(&mCursorLines[12], 8, 0x1EC01E, 0);
        InterfaceShowLines(&mCursorLines[20], 8, 0x148014, 0);
        InterfaceShowLines(&mCursorLines[28], 8, 0x0A400A, 0);
        D_8011031E = 1;
    } else {
        for (i = 0, line = mCursorLines; i < 30; i++, line++) {
            if (line->link == 0) {
                EGSDisplayAddPoly(cam, line);
            }
        }
        InterfaceShowLines(&mCursorLines[0], 12, 0x40FF40, 0);
        InterfaceShowLines(&mCursorLines[12], 6, 0x1EC01E, 0);
        InterfaceShowLines(&mCursorLines[18], 6, 0x148014, 0);
        InterfaceShowLines(&mCursorLines[24], 6, 0x0A400A, 0);
        D_8011031E = 2;
    }
    return 1;
}

void iDeleteTargetCursor(void) {
    void *cam = gCamera->display;
    s32 i;
    IfaceLine *line;

    if (D_8011031E) {
        for (i = 0, line = mCursorLines; i < 36; i++, line++) {
            if (line->link) {
                EGSDisplayDeletePoly(cam, line);
            }
        }
        D_8011031E = 0;
    }
    mTargetCursorSize = 0;
}

s32 InterfaceTargetCursorResize(s32 delta) {
    if (delta < 0) {
        if (mTargetCursorSize == 0) {
            return 0;
        }
        mTargetCursorSize += delta;
        if (mTargetCursorSize <= 0) {
            iDeleteTargetCursor();
        }
    } else if (mTargetCursorSize < 4) {
        mTargetCursorSize += delta;
        if (mTargetCursorSize > 4) {
            mTargetCursorSize = 4;
        }
    }
    return mTargetCursorSize;
}

void InterfaceTargetCursorDrawLarge(VECTOR *scr, s32 fresh) {
    IfaceLine *lines = mCursorLines;
    s32 i;
    s32 size;
    s32 len;
    s32 half;
    s32 prod;
    s32 w;
    s32 t;

    for (i = 35; i >= 20; i--) {
        lines[i].xy0 = lines[i - 8].xy0;
        lines[i].xy1 = lines[i - 8].xy1;
        lines[i].pri = lines[i - 8].pri + 4;
    }
    if (fresh) {
        for (i = 20; i >= 12; i--) {
            lines[i].xy0 = lines[i - 8].xy0;
            lines[i].xy1 = lines[i - 8].xy1;
            lines[i].pri = lines[i - 8].pri + 4;
        }
    } else {
        for (i = 20; i >= 12; i--) {
            lines[i].xy1 = 0x04000400;
            lines[i].xy0 = 0x04000400;
        }
    }
    if (scr->vz > 0) {
        w = gCamera->display->projection * 60 / scr->vz;
        size = 4;
        if (w >= 4) {
            size = w;
        }
        w = size * mTargetCursorSize / 4;
        half = w / 2;
        prod = w * mTargetCursorSize;
        len = w;
        w = prod / 4;
        t = w / 3;
        lines[0].xy0 = XY(scr->vx - w * 2, scr->vy);
        lines[0].xy1 = XY(scr->vx - w, scr->vy);
        lines[1].xy0 = XY(scr->vx + w, scr->vy);
        lines[1].xy1 = XY(scr->vx + w * 2, scr->vy);
        lines[2].xy0 = XY(scr->vx, scr->vy - len);
        lines[2].xy1 = XY(scr->vx, scr->vy - half);
        lines[3].xy0 = XY(scr->vx, scr->vy + half);
        lines[3].xy1 = XY(scr->vx, scr->vy + len);
        lines[4].xy0 = XY(scr->vx - t, scr->vy - half);
        lines[4].xy1 = XY(scr->vx + t, scr->vy - half);
        lines[5].xy0 = XY(scr->vx - t, scr->vy + half);
        lines[5].xy1 = XY(scr->vx + t, scr->vy + half);
        lines[6].xy0 = XY(scr->vx - w, scr->vy - half);
        lines[6].xy1 = XY(scr->vx - w, scr->vy + half);
        lines[7].xy0 = XY(scr->vx + w, scr->vy - half);
        lines[7].xy1 = XY(scr->vx + w, scr->vy + half);
        lines[8].xy0 = XY(scr->vx - w, scr->vy - half);
        lines[8].xy1 = XY(scr->vx - (w - t), scr->vy - half);
        lines[9].xy0 = XY(scr->vx - w, scr->vy + half);
        lines[9].xy1 = XY(scr->vx - (w - t), scr->vy + half);
        lines[10].xy0 = XY(scr->vx + w, scr->vy - half);
        lines[10].xy1 = XY(scr->vx + (w - t), scr->vy - half);
        lines[11].xy0 = XY(scr->vx + w, scr->vy + half);
        lines[11].xy1 = XY(scr->vx + (w - t), scr->vy + half);
        for (i = 0; i < 12; i++) {
            lines[i].pri = (scr->vz >> 3) - 10;
        }
        return;
    }
    for (i = 0; i < 12; i++) {
        lines[i].xy1 = 0x04000400;
        lines[i].xy0 = 0x04000400;
    }
}

void InterfaceTargetCursorDrawSmall(VECTOR *scr, s32 fresh) {
    IfaceLine *lines = mCursorLines;
    s32 i;
    s32 size;
    s32 len;
    s32 prod;
    s32 q;
    s32 h2;
    s32 t;

    for (i = 29; i >= 18; i--) {
        lines[i].xy0 = lines[i - 6].xy0;
        lines[i].xy1 = lines[i - 6].xy1;
        lines[i].pri = lines[i - 6].pri + 4;
    }
    if (fresh) {
        for (i = 17; i >= 12; i--) {
            lines[i].xy0 = lines[i - 8].xy0;
            lines[i].xy1 = lines[i - 8].xy1;
            lines[i].pri = lines[i - 8].pri + 4;
        }
    } else {
        for (i = 17; i >= 12; i--) {
            lines[i].xy1 = 0x04000400;
            lines[i].xy0 = 0x04000400;
        }
    }
    if (scr->vz > 0) {
        t = gCamera->display->projection * 30 / scr->vz;
        size = 4;
        if (t >= 4) {
            size = t;
        }
        len = size * mTargetCursorSize / 4;
        q = len * 2;
        t = len * mTargetCursorSize / 4;
        lines[0].xy0 = XY(scr->vx - q, scr->vy);
        lines[0].xy1 = XY(scr->vx - len, scr->vy);
        lines[1].xy0 = XY(scr->vx + len, scr->vy);
        lines[1].xy1 = XY(scr->vx + q, scr->vy);
        h2 = t / 2;
        lines[2].xy0 = XY(scr->vx, scr->vy - t);
        lines[2].xy1 = XY(scr->vx, scr->vy - h2);
        lines[3].xy0 = XY(scr->vx, scr->vy + h2);
        lines[3].xy1 = XY(scr->vx, scr->vy + t);
        lines[4].xy0 = XY(scr->vx - len, scr->vy - h2);
        lines[4].xy1 = XY(scr->vx + len, scr->vy - h2);
        lines[5].xy0 = XY(scr->vx - len, scr->vy + h2);
        lines[5].xy1 = XY(scr->vx + len, scr->vy + h2);
        t = h2 / 2;
        lines[6].xy0 = XY(scr->vx - len, scr->vy - h2);
        lines[6].xy1 = XY(scr->vx - len, scr->vy - t);
        lines[7].xy0 = XY(scr->vx - len, scr->vy + h2);
        lines[7].xy1 = XY(scr->vx - len, scr->vy + t);
        lines[8].xy0 = XY(scr->vx + len, scr->vy - h2);
        lines[8].xy1 = XY(scr->vx + len, scr->vy - t);
        lines[9].xy0 = XY(scr->vx + len, scr->vy + h2);
        lines[9].xy1 = XY(scr->vx + len, scr->vy + t);
        prod = len / 8;
        t = h2 / 6;
        lines[10].xy0 = XY(scr->vx, scr->vy - t);
        lines[10].xy1 = XY(scr->vx, scr->vy + t);
        lines[11].xy0 = XY(scr->vx - prod, scr->vy);
        lines[11].xy1 = XY(scr->vx + prod, scr->vy);
        for (i = 0; i < 12; i++) {
            lines[i].pri = (scr->vz >> 3) - 10;
        }
        return;
    }
    for (i = 0; i < 12; i++) {
        lines[i].xy1 = 0x04000400;
        lines[i].xy0 = 0x04000400;
    }
}

void InterfaceTargetGetAimPoint(VECTOR *out) {
    Gobj *obj = gameObjectsInfo[gObjPlayer->target->targetId].runtime;
    VECTOR a;
    VECTOR b;

    if (obj->kind == GOBJ_KIND_PLAYER || obj->kind == GOBJ_KIND_NPC) {
        a.vx = obj->anim->frames[0]->matrix.t[0];
        a.vy = obj->anim->frames[0]->matrix.t[1];
        a.vz = obj->anim->frames[0]->matrix.t[2];
        a.vy = -a.vy;
        b.vx = obj->anim->frames[13]->matrix.t[0];
        b.vy = obj->anim->frames[13]->matrix.t[1];
        b.vz = obj->anim->frames[13]->matrix.t[2];
        b.vy = -b.vy;
        out->vx = (a.vx * 3 + b.vx) >> 2;
        out->vy = (a.vy * 3 + b.vy) >> 2;
        out->vz = (a.vz * 3 + b.vz) >> 2;
    } else {
        *out = obj->move->pos;
    }
}

/* The stores go through a plain s32 pointer, which keeps the cursor reloads after each one. */
void InterfaceTargetCursorClampMove(VECTOR *pos) {
    s32 dx = pos->vx - mTargetCursorPosition;
    s32 dy = pos->vy - D_8011031A;
    s32 dz = pos->vz - D_8011031C;
    s32 dist = SquareRoot0(dx * dx + dy * dy + dz * dz);
    s32 *p;

    if (dist > 320) {
        p = &pos->vx;
        *p = mTargetCursorPosition + dx * 320 / dist;
        p = &pos->vy;
        *p = D_8011031A + dy * 320 / dist;
        p = &pos->vz;
        *p = D_8011031C + dz * 320 / dist;
    }
}

void InterfaceTargetCursorUpdate(void) {
    VECTOR pos;
    s32 targeting = 0;
    s32 sniper;
    s32 fresh;
    s32 r;
    s32 c;
    s32 i;

    if (gTargetModeFlag) {
        targeting = (u32)~gObjPlayer->target->targetId >> 31;
    }
    sniper = gSniperMode == 1;
    fresh = 0;
    if ((targeting || sniper) && gObjPlayer->healthInfo->health > 0) {
        if ((targeting || sniper) && D_8011031E == 0) {
            InterfaceTargetCursorShow(targeting);
        } else if (targeting) {
            if (D_8011031E == 2) {
                iDeleteTargetCursor();
                InterfaceTargetCursorShow(1);
            }
        } else if (D_8011031E == 1) {
            iDeleteTargetCursor();
            InterfaceTargetCursorShow(0);
        }
        if (D_8011031E) {
            InterfaceTargetCursorResize(1);
            if (targeting) {
                InterfaceTargetGetAimPoint(&pos);
            } else {
                pos.vx = SniperGetTarget(0)->vx;
                pos.vy = SniperGetTarget(0)->vy;
                pos.vz = SniperGetTarget(0)->vz;
            }
            if (targeting && mTargetCursorSize >= 4) {
                InterfaceTargetCursorClampMove(&pos);
            }
            if ((u32)(pos.vx - mTargetCursorPosition + 16) < 33 && (u32)(pos.vy - D_8011031A + 16) < 33 &&
                (u32)(pos.vz - D_8011031C + 16) < 33) {
                if (mTargetCursorSize < 4) {
                    fresh = 1;
                }
            } else {
                mTargetCursorPosition = pos.vx;
                D_8011031A = pos.vy;
                D_8011031C = pos.vz;
                fresh = 1;
            }
        }
    } else {
        if (!InterfaceTargetCursorResize(-1)) {
            return;
        }
        fresh = 1;
        pos.vx = mTargetCursorPosition;
        pos.vy = D_8011031A;
        pos.vz = D_8011031C;
    }
    EGSDisplayTransformWorldPointToScreen(&pos, gCamera->display, &pos);
    pos.vy = -pos.vy;
    if (D_8011031E) {
        if (D_8011031E == 1) {
            InterfaceTargetCursorDrawLarge(&pos, fresh);
        } else {
            InterfaceTargetCursorDrawSmall(&pos, fresh);
        }
        r = rand() & 0x1F;
        c = ((r + 0x21) << 16) | ((r | 0xE0) << 8) | (r + 0x21) | 0x40000000;
        for (i = 0x108; i >= 0; i -= 0x18) {
            *(s32 *)((u8 *)&mCursorLines[0].color + i) = c;
        }
    }
}

void InterfaceUpdate(void) {
    if (!gInEOLState) {
        NPCLosCheck();
        NPCAim();
    }
    SniperUpdate();
    if (mRequestedMode == IFACE_MODE_NORMAL) {
        SCRATCH_CALL0(InterfaceTargetCursorUpdate);
    }
    if (mRadarOn && gInterfaceOn && mRadarFrame[0].link) {
        InterfaceRadarUpdate();
    }
    WeaponUpdate();
    if (mModeChanging) {
        InterfaceAnimate();
    } else {
        switch (mRequestedMode) {
        case IFACE_MODE_NONE:
        case IFACE_MODE_NORMAL:
        case IFACE_MODE_MENU:
        case IFACE_MODE_BRIEFING:
        case IFACE_MODE_MEMCARD:
        case 8:
        case IFACE_MODE_CHANGING:
            break;
        case IFACE_MODE_SCOPE:
        case IFACE_MODE_NIGHTVISION:
            InterfaceScopeNoiseUpdate();
            break;
        case IFACE_MODE_SCANNER:
            iInterfaceDoSniffer();
            InterfaceScannerFillerText();
            break;
        }
        InterfaceMetersUpdate();
    }
    SysPostMessage(MSG_INTERFACE_UPDATE, 4, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
}

void InterfaceSetChasePointerTarget(VECTOR *target) {
    mChaseTarget.vx = target->vx;
    mChaseTarget.vy = target->vy;
    mChaseTarget.vz = target->vz;
    if (mChaseTarget.vx == 0 && mChaseTarget.vy == 0 && mChaseTarget.vz == 0) {
        mChaseTarget.vy = 1;
    }
    if (mChasePointer.link == 0 && mRadarOn) {
        EGSDisplayAddPoly(gInterfaceWindow, &mChasePointer);
    }
}

void InterfaceChasePointerOff(void) {
    mChaseTarget.vx = 0;
    mChaseTarget.vy = 0;
    mChaseTarget.vz = 0;
    if (mChasePointer.link) {
        EGSDisplayDeletePoly(gInterfaceWindow, &mChasePointer);
    }
}

void InterfaceHealthMeterTexture(IfaceTexture *tex) {
    s32 i;
    s16 *p;

    mHealthClutRect.x = tex->rect.x;
    mHealthClutRect.y = tex->rect.y;
    mHealthClutRect.w = tex->rect.w;
    mHealthClutRect.h = tex->rect.h;
    p = mHealthClut;
    memcpy(p, tex->clut, mHealthClutRect.w * 2);
    for (i = 0; i < 0x100; i++, p++) {
        if (*p & 0x7FFF) {
            *p |= 0x8000;
        }
    }
    mHealthClut[205] &= 0x7FFF;
}

void InterfaceWeaponDisplayUpdate(void) {
    if (gInterfaceOn) {
        mRoundsString = WeaponMakeRoundsString(mRoundsString, gCurrentWeapon);
    }
}

void InterfaceCountdownPause(s32 pause) {
    mCountdownRunning = !pause;
    if (mCountdownRunning && mCountdownString != 0xFFFF) {
        SysPostMessage(MSG_COUNTDOWN_UPDATE, 4, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
    }
}

void InterfaceCountdownDisplay(void) {
    char buf[9];
    s32 min;
    s32 sec;
    s32 tick;

    if (mCountdownTicks > 0) {
        min = mCountdownTicks / 1200;
        sec = mCountdownTicks % 1200;
        tick = sec % 20 / 3;
        sec /= 20;
        if (tick == 0 && sec == 0) {
            mCountdownFlicker = 0;
        } else {
            mCountdownFlicker -= 7;
            if (mCountdownFlicker < 0) {
                mCountdownFlicker += 10;
            }
        }
    } else {
        mCountdownFlicker = 0;
        min = 0;
        sec = 0;
        tick = 0;
    }
    buf[0] = min / 10 + '0';
    buf[1] = min % 10 + '0';
    buf[2] = ':';
    buf[3] = sec / 10 + '0';
    buf[4] = sec % 10 + '0';
    buf[5] = ':';
    buf[6] = tick + '0';
    buf[7] = mCountdownFlicker + '0';
    buf[8] = '\0';
    mCountdownString = TextReplaceString(mCountdownString, buf);
    if (min > 0) {
        if (mCountdownColorState != 2) {
            mCountdownColorState = 2;
            if (mRequestedMode == IFACE_MODE_NORMAL) {
                TextSetStringIntensity(mCountdownString, mHudColorR + 20, mHudColorG + 30, mHudColorB + 40);
            } else {
                TextSetStringIntensity(mCountdownString, mTextColorR, mTextColorG, mTextColorB);
            }
        }
    } else if (mCountdownColorState != 1) {
        mCountdownColorState = 1;
        TextSetStringIntensity(mCountdownString, 0xC0, 0x50, 0x60);
    }
}

void InterfaceCountdownUpdate(void) {
    if (mCountdownRunning) {
        if (mCountdownEndTicks > mCountdownTicks) {
            mCountdownDone();
            mCountdownTicks = 0x7FFFFFFF;
            mCountdownEndTicks = 0x7FFFFFFF;
            return;
        }
        mCountdownTicks--;
        if (mCountdownString != 0xFFFF) {
            InterfaceCountdownDisplay();
            SysPostMessage(MSG_COUNTDOWN_UPDATE, 4, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
        }
    }
}

void InterfaceStartDeferredCountdown(void) {
    InterfaceStartCountdown(mDeferredSeconds, mDeferredEndSeconds, mDeferredDone);
}

void InterfaceStartCountdownAfterGameCam(s16 seconds, s16 endSeconds, void (*done)()) {
    mDeferredSeconds = seconds;
    mDeferredEndSeconds = endSeconds;
    mDeferredDone = done;
    SysExeTickQueueTimer(GameCamCheckScriptCamDoneCallback, 20, InterfaceStartDeferredCountdown);
}

void InterfaceStartCountdown(s16 seconds, s16 endSeconds, void (*done)()) {
    mCountdownDone = done;
    mCountdownTicks = seconds * 20;
    mCountdownEndTicks = endSeconds * 20;
    mCountdownString = TextAddPersistentString(gCountdownFmt, mCountdownTextSprites, -0x99, 0x32);
    TextSetStringJustification(mCountdownString, 0);
    SysPostMessage(MSG_COUNTDOWN_UPDATE, 4, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
    InterfaceCountdownDisplay();
    mCountdownColorState = 5;
}

void InterfaceCountdownAbort(void) {
    TextRemoveString(mCountdownString);
    mCountdownString = 0xFFFF;
    mCountdownTicks = 0;
}

void InterfaceCountdownReset(s32 ticks) {
    mCountdownTicks = ticks;
}

s16 InterfaceCountdownGet(void) {
    return mCountdownTicks;
}

void InterfaceWeaponChange(void) {
    s32 sprite = gWeaponInfo[mWeaponShown].sprite;

    if (gInterfaceOn) {
        SpriteHideMulti(gInterfaceWindow, &mWeaponIcons[sprite]);
        mWeaponShown = gCurrentWeapon;
        SpriteShowMulti(gInterfaceWindow, &mWeaponIcons[gWeaponInfo[gCurrentWeapon].sprite]);
        InterfaceWeaponDisplayUpdate();
    }
}

void InterfaceWeaponSelectCreateIcons(s32 weapon) {
    s32 i;
    s32 j;
    s32 x;
    const IfaceIconDef *def;
    IfaceSprite *tmp;
    IfaceSprite *src;

    for (i = 2; i != -1; i--) {
        weapon = WeaponGetPreviousID(weapon);
    }
    for (i = 0, x = -294; i < 7; i++, x += 98) {
        def = &mWeaponIconDefs[gWeaponInfo[weapon].sprite];
        tmp = SpriteGetTemporary(6);
        src = SpriteGet(def->first);
        for (j = 0; j < def->count; j++) {
            tmp[j] = src[j];
            tmp[j].pri = 0;
            tmp[j].node = 0;
        }
        SpriteCreateMulti(&mWeaponSelectIcons[i], j, tmp);
        SpriteShowMulti(gInterfaceWindow, &mWeaponSelectIcons[i]);
        SpriteSetMultiXY(&mWeaponSelectIcons[i], x, -80);
        weapon = WeaponGetNextID(weapon);
    }
}

void InterfaceWeaponSelectDestroyIcons(void) {
    s32 i;
    IfaceSpriteNode *node;

    for (i = 0; i < 7; i++) {
        SpriteHideMulti(gInterfaceWindow, &mWeaponSelectIcons[i]);
        node = mWeaponSelectIcons[i].sprites;
        while (node->next) {
            node = node->next;
        }
        SpriteDisposeTemporary(node->sprite);
        SpriteDestroyMulti(&mWeaponSelectIcons[i]);
    }
}

void InterfaceWeaponSelectScroll(s32 weapon, s32 dir) {
    s32 i;
    s32 x;

    InterfaceWeaponSelectDestroyIcons();
    if (dir > 0) {
        weapon = WeaponGetNextID(weapon);
    } else {
        weapon = WeaponGetPreviousID(weapon);
    }
    InterfaceWeaponSelectCreateIcons(weapon);
    for (i = 0; i < 7; i++) {
        x = i - 3;
        SpriteSetMultiXY(&mWeaponSelectIcons[i], (x + dir) * 98, -80);
    }
}

void InterfaceWeaponSelect(u8 held, s32 dir) {
    s32 i;
    s32 step;
    s32 n;
    s32 weapon;
    u8 sprite;
    s16 x;

    if ((u32)gInterfaceCurrentMode >= IFACE_MODE_SCOPE) {
        if (!held && mWeaponSelectTicks >= -4) {
            WeaponSelect(gObjPlayer, 27, 0);
            mWeaponShown = gCurrentWeapon;
            InterfaceWeaponDisplayUpdate();
        }
        return;
    }
    if (held) {
        if (mWeaponSelectTicks == -5) {
            mSavedJoystickMode = GameSysJoystickSetMode(6);
        } else {
            if (GameSysJoystickGetMode() != 6) {
                mSavedJoystickMode = GameSysJoystickGetMode();
            }
            GameSysJoystickSetMode(6);
        }
    }
    if (dir != 0 && !mWeaponSelectChanged) {
        if (mWeaponSelectTicks < 0) {
            goto done;
        }
        mWeaponSelectChanged = 1;
    }
    if (mWeaponSelectTicks >= 0) {
        if (held) {
            if (mWeaponSelectTicks == 0) {
                EGSDisplayBuildLineF(&mWeaponSelectLines[0], 0x808080, 0xFFA4FF38, 0xFFA400C8);
                EGSDisplayBuildLineF(&mWeaponSelectLines[1], 0x808080, 0xFFBCFF38, 0xFFBC00C8);
                EGSDisplayBuildPoly4F(&mWeaponSelectBoxes[0], 0x503028, 0xFFA6FF38, 0xFFA600C8, 0xFFBBFF38, 0xFFBB00C8);
                EGSDisplayBuildPoly4F(&mWeaponSelectBoxes[1], 0x503028, 0xFFA3FFCF, 0xFFA30031, 0xFFBEFFCF, 0xFFBE0031);
                mWeaponSelectBoxes[0].color.c[3] |= 2;
                mWeaponSelectBoxes[1].color.c[3] |= 2;
                EGSDisplayAddPoly(gInterfaceWindow, &mWeaponSelectBoxes[0]);
                EGSDisplayAddPoly(gInterfaceWindow, &mWeaponSelectBoxes[1]);
                EGSDisplayAddPoly(gInterfaceWindow, &mWeaponSelectLines[0]);
                EGSDisplayAddPoly(gInterfaceWindow, &mWeaponSelectLines[1]);
                weapon = gCurrentWeapon;
                SpriteHideMulti(gInterfaceWindow, &mWeaponIcons[gWeaponInfo[weapon].sprite]);
                InterfaceWeaponSelectCreateIcons(weapon);
                mRoundsString = TextReplaceString(mRoundsString, mSpaceString);
            }
            x = mWeaponSelectIcons[3].x;
            if (x != 0) {
                step = x;
                if ((u32)(x + 32) > 64) {
                    step >>= 2;
                } else {
                    step >>= 1;
                }
                if (step == 0) {
                    step = -1;
                    if (mWeaponSelectIcons[3].x > 0) {
                        step = 1;
                    }
                }
                for (i = 0; i < 7; i++) {
                    SpriteSetMultiXY(&mWeaponSelectIcons[i], mWeaponSelectIcons[i].x - step, -80);
                }
            }
            if (dir != 0) {
                InterfaceWeaponSelectScroll(gCurrentWeapon, dir);
                n = dir;
                for (; n > 0; n--) {
                    WeaponSelect(gObjPlayer, 27, 1);
                }
                for (; n < 0; n++) {
                    WeaponSelect(gObjPlayer, 28, 1);
                }
            }
        } else if (mWeaponSelectTicks > 0) {
            sprite = gWeaponInfo[gCurrentWeapon].sprite;
            InterfaceWeaponSelectDestroyIcons();
            EGSDisplayDeletePoly(gInterfaceWindow, &mWeaponSelectBoxes[0]);
            EGSDisplayDeletePoly(gInterfaceWindow, &mWeaponSelectBoxes[1]);
            EGSDisplayDeletePoly(gInterfaceWindow, &mWeaponSelectLines[0]);
            EGSDisplayDeletePoly(gInterfaceWindow, &mWeaponSelectLines[1]);
            if (gInterfaceOn) {
                SpriteShowMulti(gInterfaceWindow, &mWeaponIcons[sprite]);
            }
        }
    }
done:
    if (held) {
        mWeaponSelectTicks++;
        return;
    }
    if (mWeaponSelectTicks >= -4) {
        if (mWeaponSelectTicks < 2 && !mWeaponSelectChanged) {
            WeaponSelect(gObjPlayer, 27, 0);
        } else if (mWeaponSelectChanged) {
            WeaponReload(gCurrentWeapon);
            CASRequestAction(gPlayerOffset, 37);
        }
        mWeaponSelectTicks = -5;
        mWeaponSelectChanged = 0;
        mWeaponShown = gCurrentWeapon;
        InterfaceWeaponDisplayUpdate();
        if (mSavedJoystickMode != 6) {
            mSavedJoystickMode = GameSysJoystickSetMode(mSavedJoystickMode);
        }
    }
}

u8 InterfaceModeStep(u8 up, s32 *level) {
    if (up) {
        if (*level >= 13) {
            return 0;
        }
        if (++*level >= 13) {
            return 0;
        }
    } else {
        if (*level < 0) {
            return 0;
        }
        (*level)--;
    }
    return 1;
}

inline void iSetupDirectionSprites(s32 mode) {
    IfaceSprite *src;
    s32 i;
    s32 x;
    s32 y;

    switch (mode) {
    case 2:
        y = mSniperViewTop + mSniperViewHeight + 25;
        x = mSniperViewMax - 27;
        break;
    case 3:
        y = -60;
        x = 150;
        break;
    default:
        return;
    }
    mDirectionSpritesV = SpriteGetTemporary(5);
    src = SpriteGet(0x35);
    mDirectionSpritesV[0] = mDirectionSpritesV[4] = *src;
    src = SpriteGet(0x34);
    mDirectionSpritesV[1] = mDirectionSpritesV[3] = *src;
    src = SpriteGet(0x33);
    mDirectionSpritesV[2] = *src;
    for (i = 0; i < 5; i++) {
        mDirectionSpritesV[i].node = (s32)EGSListAdd((EGSListNode **)((u8 *)gInterfaceWindow + 0x90), &mDirectionSpritesV[i]);
        mDirectionSpritesV[i].x = x;
    }
    for (i = 0; i < 8; i++) {
        mDirectionSpritesH[i].node = (s32)EGSListAdd((EGSListNode **)((u8 *)gInterfaceWindow + 0x90), &mDirectionSpritesH[i]);
        mDirectionSpritesH[i].y = y;
    }
}

inline void iDestroyDirectionSprites(void) {
    s32 i;

    for (i = 0; i < 5; i++) {
        EGSDisplayDeleteSprite(gInterfaceWindow, &mDirectionSpritesV[i]);
    }
    for (i = 0; i < 8; i++) {
        EGSDisplayDeleteSprite(gInterfaceWindow, &mDirectionSpritesH[i]);
    }
    SpriteDisposeTemporary(mDirectionSpritesV);
    mDirectionSpritesV = NULL;
}

inline void iAnimateDirectionSprites(s32 step) {
    s32 i;
    s32 d = 180 - step * 15;
    IfaceSprite *sp;

    for (i = 0; i < 5; i++) {
        sp = &mDirectionSpritesV[i];
        EGSTextureSetSpriteTransparency(sp, 1);
        if (sp->y >= -0xFF) {
            sp->y += d;
        }
    }
    for (i = 0; i < 8; i++) {
        sp = &mDirectionSpritesH[i];
        EGSTextureSetSpriteTransparency(sp, 1);
        if (sp->x >= -0xFF) {
            sp->x -= d;
        }
    }
}

IfaceLine *InterfaceShowLines(IfaceLine *lines, s32 count, s32 color, s32 trans) {
    IfaceLine *line = lines;
    s32 i;

    color = (color & 0xFFFFFF) | 0x40000000;
    for (i = 0; i < count; i++, line++) {
        EGSDisplayBuildLineF(line, color, 0x04000400, 0x04000400);
        if (trans) {
            line->color.c[3] |= 2;
        } else {
            line->color.c[3] &= ~2;
        }
        if (line->link == 0) {
            EGSDisplayAddPoly(gInterfaceWindow, line);
        }
    }
    return lines;
}

void TextMoveString(u16 str, s32 x, s32 y);

/* n * lvl / 12; inlined, so a constant n stays a mult. */
static inline s32 iLevelScale(s32 n, s32 lvl) {
    return n * lvl / 12;
}

/* Radar view (mode 1): one zoom step of the radar frame, weapon icons and text. */
u8 InterfaceModeNormalAnimate(u8 active) {
    s32 *level;
    s32 lvl;
    s32 w;
    s32 h;
    s32 i;
    s32 len;
    s32 x;
    s32 y;
    IfaceLine *line;

    if (mModeKeepsCursor[mRequestedMode] == 0 && !active) {
        iDeleteTargetCursor();
        return 0;
    }
    level = &mModeStep[1];
    if (!InterfaceModeStep(active, level)) {
        return 0;
    }
    lvl = *level;
    if (!active) {
        if (lvl < 0) {
            if (mRadarOn) {
                iInterfaceRadarRemove();
            }
            for (i = 0; i < 4; i++) {
                line = &mFrameLines[i];
                if (line->link) {
                    EGSDisplayDeletePoly(gInterfaceWindow, line);
                }
            }
            return 0;
        }
        iDeleteTargetCursor();
    } else if (lvl == 0) {
        if (mRadarOn) {
            iInterfaceRadarAdd();
        }
        InterfaceShowLines(mFrameLines, 4, 0xE77E6B, 1);
    }

    w = lvl * 2;
    h = lvl * 20 / 12;
    mRadarFrame[0].xy[0] = iRadarXY(XY(-w, -h));
    mRadarFrame[0].xy[1] = iRadarXY(XY(w, -h));
    mRadarFrame[0].xy[2] = iRadarXY(XY(-w, h));
    mRadarFrame[0].xy[3] = iRadarXY(XY(w, h));
    mRadarCone.xy1 = iRadarXY(XY(-w, -h));
    mRadarCone.xy2 = iRadarXY(XY(w, -h));
    line = mRadarLines;
    line->xy0 = iRadarXY(XY(-w, 0));
    line->xy1 = iRadarXY(XY(w - 1, 0));

    w = lvl * 18 / 12 * lvl / 12;
    h = lvl * 15 / 12 * lvl / 12;
    mRadarFrame[1].xy[0] = iRadarXY(XY(-w, -h));
    mRadarFrame[1].xy[1] = iRadarXY(XY(w, -h));
    mRadarFrame[1].xy[2] = iRadarXY(XY(-w, h));
    mRadarFrame[1].xy[3] = iRadarXY(XY(w, h));

    h -= 7;
    if (h < 0) {
        h = 0;
    }
    w = h ? 9 : 0;
    for (i = 1; i < 5; i++) {
        line[i].xy0 = iRadarXY(XY((i & 1) ? w : -w, (i & 1) ? h : -h));
        line[i].xy1 = iRadarXY(XY((i & 2) ? w : -w, (i & 2) ? -h : h));
    }

    line = mFrameLines;
    line->xy0 = XY(-182, -94);
    line->xy1 = XY(-182, lvl * 30 / 12 - 94);
    for (i = 1; i < 4; i++) {
        len = mMeterOrigins[i].vx;
        len += 178;
        len = len * lvl / 12 * 4 - len * 3;
        if (len > 0) {
            line[i].xy0 = XY(-181, mMeterOrigins[i].vy);
            line[i].xy1 = XY(len - 182, mMeterOrigins[i].vy);
        } else {
            line[i].xy0 = line[i].xy1 = 0x04000400;
        }
    }

    x = 404;
    x -= iLevelScale(271, lvl);
    y = 91;
    for (i = 0; i < 23; i++) {
        SpriteSetMultiXY(&mWeaponIcons[i], x, y);
    }
    TextMoveString(mRoundsString, x - 15, y + 3);
    if (mCountdownString != 0xFFFF) {
        TextMoveString(mCountdownString, -153, 130 - lvl * 80 / 12);
    }
    return 1;
}

extern char *D_80107818, *D_8010781C, *D_80107820;

/* Sniper view frame: POLY_F4s (mScopePolys) and POLY_F3s (mScopeArrows). */
#define mSniperPolys mScopePolys
#define mSniperArrows mScopeArrows
#define mSniperBars (&mScopePolys[8])
#define XY32(x, y) (((x) & 0xFFFF) | ((y) << 16))
#define XYB(x, y) (((y) << 16) | ((x) & 0xFFFF))

#ifdef NON_MATCHING
/* regalloc in the corner-bracket loop and scheduling around the rangefinder/arrow blocks; the inlined iSetupDirectionSprites copies differ as in that function */
/* (r7I) everything before the corner-bracket loop matches. Corner loop is pure global-alloc: orig
 * x=a1 y=a2 x2=t1 y2=t0 x3=a0 y3=a3 with the block-local p base in v1; ours gives y3 v1 (prio
 * y3 > x3 > y2 > x2 > y > x) and p a1. Direct mSniperPolys[i*2] stores, a block-local p, decl order
 * and computing the XY32s first change nothing. Second region: reg numbers off by one around the
 * /10 and /5 magic-constant divides in the rangefinder tick loop.
 * (r8T) the corner-loop order is decided by local-alloc, not global: &mSniperPolys is hoisted,
 * spilled and rematerialised by reload into p's reg, and the globals x/y/x3/y3/... just follow the
 * hard regs local-alloc gave the XY32 temps (set_preference). Orig p = v1, ours y3<<16 takes v1 first.
 * (r14AJ) correction: the base `lui/addiu mScopePolys` stays in the loop (loop.c: life 1, savings 1,
 * not desirable at 90 insns), but cse2 relates the first post-loop store (mSniperPolys[8].xy[0],
 * expanded as a reg address sym+0x130) to it -> `sw 0x130(base)`, making the base global (t3) so
 * local-alloc can't tie it into p (orig: lui/addiu straight into v1 = p, post-loop stores all
 * absolute). Tried: do{}while(0) before/inside the post-loop block, p = mSniperPolys + i*2 /
 * byte-offset forms, a dummy first store: no change.
 * (r15AP) fixed that: the zoom bars [8..13] are reached through D_801186E4 (cast to IfacePoly4 *), a
 * different SYMBOL_REF, so cse2 can't relate them to the loop base (orig splat symbols D_801186F4... are
 * absolute). Then pinned x/y/x2/x3/y3 to a1/a2/t1/a0/a3 (orig order x3 x y y3 y2 x2 vs ours y3 x3 y2 x2 y x
 * by priority); y2 left free (pinning it is worse). x/y use `x = cx; if (!(i&1)) { x = cx+w; asm; x++ }` so loop.c
 * doesn't hoist cx+w+1 (orig computes it in the branch). 125 -> 79. Left: orig recomputes `andi i,1` per test
 * (ours cse-shares it in v1 after the y block), x2/y2&mask temps are fresh v0 in orig but in place in ours, and
 * the rangefinder loop regs are one lower in orig (t2 giv at $9, mfhi $7)
 * (r15AQ) 79 -> 34. x/y as if/else (cse skip_blocks path shared andi i,1 across the x/y blocks; an if/else
 * ends the path); the cx+w temp t is kept live by an empty asm use so local-alloc doesn't tie it to the
 * pinned x (orig: temp in v0, `addiu x,v0,1`). Rangefinder loop 1: explicit induction var j pinned $6 (loop.c
 * giv landed in $7 because a local mfhi temp took $6) + block-local d; loop 2: `top` declared before `x`
 * (puts the 0x66666667 constant back in the loop: movable no longer desirable). Arrow ay in one expression.
 * Left: (c) corner-loop final stores (orig andi x2 into a fresh v0, `or y,v0,y`; ours ties it to pinned x2 in
 * place; a use of x2 afterwards via empty asm acts as a sched barrier and is worse), loop-1 preheader order
 * (orig giv init after the hoisted 0x66666667 lui), loop 2 v0/v1 swap, arrow block load/mult schedule. */
/* Sniper view (mode 2): one zoom step of the scope frame, rangefinder and sprites. */
u8 InterfaceModeScopeAnimate(u8 active) {
    s32 *level;
    s32 lvl;
    s32 i;
    s32 d;
    s32 cx;
    s32 cy;
    s32 w;
    s32 h;
    IfaceSprite *spr;
    IfaceLine *line;

    if (mModeStep[2] < 0 && (mKeepView != 0 || mCursorLines[0].link != 0)) {
        return mRequestedMode == IFACE_MODE_SCOPE;
    }
    level = &mModeStep[2];
    if (!InterfaceModeStep(active, level)) {
        return 0;
    }
    lvl = *level;
    if (!active) {
        if (gSpareTextWindow != 0xFF) {
            TextRemoveWindow(gSpareTextWindow);
            gSpareTextWindow = 0xFF;
        }
        if (lvl < 0) {
            iDestroyDirectionSprites();
            for (i = 0; i < 2; i++) {
                EGSDisplayDeletePoly(gInterfaceWindow, &mSniperArrows[i]);
            }
            EGSDisplayDeleteSprite(gInterfaceWindow, SpriteGet(0x2D));
            for (i = 0; i < 26; i++) {
                EGSDisplayDeletePoly(gInterfaceWindow, &mCursorLines[i]);
            }
            for (i = 0; i < 14; i++) {
                EGSDisplayDeletePoly(gInterfaceWindow, &mSniperPolys[i]);
            }
            return 0;
        }
    } else {
        if (gSpareTextWindow == 0xFF) {
            gSpareTextWindow = TextAddWindow((s16)(mSniperViewMax + mSniperViewWidth + 11), -2, 100, 100);
            TextSetWindowMini(gSpareTextWindow, 1);
            TextSetWindowColor(gSpareTextWindow, 0x10, 0x60, 0x10);
            TextAddString(gSpareTextWindow, gStringSniperSpareText, 30, 0);
            TextAddString(gSpareTextWindow, D_80107818, 20, 0);
            TextAddString(gSpareTextWindow, D_8010781C, 20, 0);
            TextAddString(gSpareTextWindow, D_80107820, 25, 0);
        }
        if (lvl == 0) {
            spr = SpriteGet(0x2D);
            spr->y = 0;
            spr->x = 0;
            spr->node = (s32)EGSListAdd((EGSListNode **)((u8 *)gInterfaceWindow + 0x90), spr);
            InterfaceShowLines(mCursorLines, 26, 0x40FF40, 1);
            for (i = 0; i < 14; i++) {
                mSniperPolys[i].color.word = 0x2840FF40;
                if (i >= 8) {
                    SET_SEMI_TRANS(&mSniperPolys[i].tag);
                } else {
                    ((IfacePrimTag *)&mSniperPolys[i].tag)->code &= ~2;
                }
                EGSDisplayAddPoly(gInterfaceWindow, &mSniperPolys[i]);
            }
            for (i = 0; i < 2; i++) {
                EGSDisplayAddPoly(gInterfaceWindow, &mSniperArrows[i]);
            }
            iSetupDirectionSprites(mRequestedMode);
        }
    }

    SpriteGet(0x2D)->scalex = (lvl << 12) / 12;
    cx = mSniperViewMax * lvl / 12;
    gSniperView.x = POSITION + cx;
    cy = mSniperViewTop * lvl / 12;
    gSniperView.y = D_8012C7FA + cy;
    w = (s16)mSniperViewWidth * lvl / 12;
    h = mSniperViewHeight * lvl / 12;
    if (w != 0 || h != 0) {
        gSniperView.w = w + 1;
        gSniperView.h = h + 1;
    } else {
        gSniperView.w = 0;
        gSniperView.h = 0;
    }

    /* corner brackets: two quads per corner */
    for (i = 0; i < 4; i++) {
        register s32 x __asm__("$5");
        register s32 y __asm__("$6");
        register s32 x2 __asm__("$9");
        s32 y2;
        register s32 x3 __asm__("$4");
        register s32 y3 __asm__("$7");
        IfacePoly4 *p;

        if (i & 1) {
            x = cx;
        } else {
            s32 t = cx + w;
            __asm__ volatile("" : "=r"(t) : "0"(t));
            x = t + 1;
            __asm__ volatile("" : : "r"(t));
        }
        if (i & 2) {
            y = cy;
        } else {
            s32 t = cy + h;
            __asm__ volatile("" : "=r"(t) : "0"(t));
            y = t + 1;
            __asm__ volatile("" : : "r"(t));
        }
        x2 = (i & 1) ? x + 20 : x - 20;
        y2 = (i & 2) ? y + 15 : y - 15;
        x3 = (i & 1) ? x + 3 : x - 3;
        y3 = (i & 2) ? y + 2 : y - 2;
        if (i & 1) {
            x2 = x2 > 0 ? 0 : x2;
            x3 = x3 > 0 ? 0 : x3;
        } else {
            if (x2 < 0) {
                x2 = 0;
            }
            if (x3 < 0) {
                x3 = 0;
            }
        }
        if (i & 2) {
            y2 = y2 > 0 ? 0 : y2;
            y3 = y3 > 0 ? 0 : y3;
        } else {
            if (y2 < 0) {
                y2 = 0;
            }
            if (y3 < 0) {
                y3 = 0;
            }
        }
        p = &mSniperPolys[i * 2];
        p[0].xy[0] = p[1].xy[0] = XY32(x, y);
        p[0].xy[1] = p[1].xy[2] = XY32(x3, y3);
        p[1].xy[3] = XYB(x2, y3);
        p[0].xy[2] = XY32(x, y2);
        p[0].xy[3] = XY32(x3, y2);
        p[1].xy[1] = XYB(x2, y);
    }

    {
        s32 top = mSniperViewTop + mSniperViewHeight;
        s32 m = mSniperViewMax;

        mSniperBars[0].xy[0] = XY32(cx, top + 15);
        mSniperBars[0].xy[1] = XY32(cx + w + 1, top + 15);
        mSniperBars[0].xy[2] = XY32(cx, top + 16);
        mSniperBars[0].xy[3] = XY32(cx + w + 1, top + 16);
        mSniperBars[1].xy[0] = XY32(cx, top + 9);
        mSniperBars[1].xy[1] = XY32(cx + 2, top + 9);
        mSniperBars[1].xy[2] = XY32(cx, top + 15);
        mSniperBars[1].xy[3] = XY32(cx + 2, top + 15);
        mSniperBars[2].xy[0] = XY32(cx + w - 1, top + 9);
        mSniperBars[2].xy[1] = XY32(cx + w + 1, top + 9);
        mSniperBars[2].xy[2] = XY32(cx + w - 1, top + 15);
        mSniperBars[2].xy[3] = XY32(cx + w + 1, top + 15);
        mSniperBars[3].xy[0] = XY32(m - 19, cy);
        mSniperBars[3].xy[1] = XY32(m - 17, cy);
        mSniperBars[3].xy[2] = XY32(m - 19, cy + h + 1);
        mSniperBars[3].xy[3] = XY32(m - 17, cy + h + 1);
        mSniperBars[4].xy[0] = XY32(m - 17, cy);
        mSniperBars[4].xy[1] = XY32(m - 10, cy);
        mSniperBars[4].xy[2] = XY32(m - 17, cy + 1);
        mSniperBars[4].xy[3] = XY32(m - 10, cy + 1);
        mSniperBars[5].xy[0] = XY32(m - 17, cy + h);
        mSniperBars[5].xy[1] = XY32(m - 10, cy + h);
        mSniperBars[5].xy[2] = XY32(m - 17, cy + h + 1);
        mSniperBars[5].xy[3] = XY32(m - 10, cy + h + 1);
    }

    /* cross hairs: long arms when the view is big enough, jittering otherwise */
    if (w > 100) {
        mCursorLines[0].xy0 = XY32(cx + 40, cy);
        mCursorLines[0].xy1 = XY32(cx + w - 40, cy);
        mCursorLines[1].xy0 = XY32(cx + 40, cy + h);
        mCursorLines[1].xy1 = XY32(cx + w - 40, cy + h);
    } else {
        s32 r;

        r = rand() % (h + 1) - h / 2;
        mCursorLines[0].xy0 = XY32(cx, r);
        mCursorLines[0].xy1 = XY32(cx + w, r);
        r = rand() % (h + 1) - h / 2;
        mCursorLines[1].xy0 = XY32(cx, r);
        mCursorLines[1].xy1 = XY32(cx + w, r);
    }
    if (h > 70) {
        mCursorLines[2].xy0 = XY32(cx, cy + 30);
        mCursorLines[2].xy1 = XY32(cx, cy + h - 30);
        mCursorLines[3].xy0 = XY32(cx + w, cy + 30);
        mCursorLines[3].xy1 = XY32(cx + w, cy + h - 30);
    } else {
        s32 r;

        r = rand() % (h + 1) - h / 2;
        mCursorLines[2].xy0 = XY32(cx, r);
        mCursorLines[2].xy1 = XY32(cx + w, r);
        r = rand() % (h + 1) - h / 2;
        mCursorLines[3].xy0 = XY32(cx, r);
        mCursorLines[3].xy1 = XY32(cx + w, r);
    }

    /* rangefinder ticks */
    {
        register s32 j __asm__("$6");
        s32 d;

        for (i = 0, j = -4; i < 9; i++, j++) {
            line = &mCursorLines[4 + i];
            line->xy0 = XY32(mSniperViewMax - 18 + lvl * ((i & 1) ? 5 : 7) / 12, j * h / 10);
            d = lvl / 3 + 18;
            line->xy1 = XY32(mSniperViewMax - d, j * h / 10);
        }
    }
    for (i = 0, line = &mCursorLines[13]; i < 9; i++, line++) {
        s32 top = mSniperViewTop + mSniperViewHeight;
        s32 x = (i - 4) * w / 10;

        d = lvl / 4 + 15;
        __asm__ volatile("" : "=r"(line) : "0"(line));
        line->xy0 = XY32(x, top + d);
        line->xy1 = XY32(x, top + 15 - ((i & 1) ? lvl / 3 : lvl / 2));
    }

    {
        s32 top = mSniperViewTop + mSniperViewHeight;
        s32 ax;
        s32 ay;

        mSniperArrows[0].xy0 = XY32(mSniperViewMax - 17, 0);
        mSniperArrows[1].xy0 = (top + 15) << 16;
        ax = lvl * 9 / 12 - 17;
        ax += mSniperViewMax;
        mSniperArrows[0].xy1 = XY32(ax, 3);
        mSniperArrows[0].xy2 = XY32(ax, -3);
        ay = top - (lvl * 7 / 12 - 15);
        mSniperArrows[1].xy1 = XY32(4, ay);
        mSniperArrows[1].xy2 = XY32(-4, ay);
    }

    iAnimateDirectionSprites(lvl);

    switch (lvl) {
    case 0:
        mCursorLines[22].xy0 = 0;
        break;
    case 3:
        mCursorLines[23].xy0 = mCursorLines[23].xy1 = 0x04000400;
        /* fallthrough */
    case 1:
    case 2:
        mCursorLines[22].xy1 = ((mSniperViewTop - 20) * lvl / 4) << 16;
        break;
    case 4:
        mCursorLines[22].xy1 = (mSniperViewTop - 20) << 16;
        mCursorLines[23].xy0 = mCursorLines[23].xy1 = mCursorLines[22].xy1 | 1;
        break;
    case 6:
        mCursorLines[24].xy0 = mCursorLines[24].xy1 = 0x04000400;
        /* fallthrough */
    case 5:
        mCursorLines[23].xy1 = XY32((lvl - 4) * 25, mSniperViewTop - 20);
        break;
    case 7:
        mCursorLines[23].xy1 = XY32(mSniperViewMax + (s16)mSniperViewWidth + 16, mSniperViewTop - 20);
        mCursorLines[24].xy0 = mCursorLines[24].xy1 = XY32(mSniperViewMax + (s16)mSniperViewWidth + 16, mSniperViewTop - 19);
        break;
    case 8:
        mCursorLines[25].xy0 = mCursorLines[25].xy1 = 0x04000400;
        mCursorLines[24].xy1 = XY32(mSniperViewMax + (s16)mSniperViewWidth + 16, (mSniperViewTop - 20) / 2);
        break;
    case 9:
        mCursorLines[24].xy1 = mCursorLines[25].xy0 = mCursorLines[25].xy1 = XY32(mSniperViewMax + (s16)mSniperViewWidth + 16, -6);
        break;
    case 10:
        mCursorLines[25].xy0 = XY32(mSniperViewMax + (s16)mSniperViewWidth + 11, -5);
        mCursorLines[25].xy1 = XY32(mSniperViewMax + (s16)mSniperViewWidth + 41, -5);
        break;
    }
    mCursorLines[22].xy0 = XY32(0, cy - 1);
    return 1;
}
#else
INCLUDE_ASM("asm/main/nonmatchings/interface", InterfaceModeScopeAnimate);
#endif

#ifdef NON_MATCHING
/* (r8T, 156 -> 136) busy returns written in place (loop.c moves the in-loop return block to the
 * last outer BARRIER, inside the inlined iSetupDirectionSprites), EGSDisplayInfraredOff takes one
 * arg, spr[2].mx = ((w3 >> 1) - 1) + w2. Left: before the goggle-frame loop the original schedules
 * the scale mult first (ours last) and allocates the hoisted lvl*50/lvl*31 quotients differently
 * (orig uses fp, spills one sign word at 0x20); the rangefinder/zoom-bar code after it also differs.
 * (r14AJ, 136 -> 126) scale as one chained assignment `spr[1].scalex = ... = (lvl << 12) / 12`
 * puts its mult first, as in the orig. Left: the 8 hoisted lvl*50 / lvl*31 quotient halves (hi>>1
 * and sign for +-A, +-B) are allocated in a different order: orig sign(lvl*31) -> fp and
 * sign(-(lvl*31)) spilled to 0x20 (s7 reload reg); ours spills sign(lvl*31), never uses fp. */
/* Infrared view (mode 3): one zoom step of the goggle frame, rangefinder and sprites. */
u8 InterfaceModeNightvisionAnimate(u8 active) {
    IfaceSprite *spr = SpriteGet(0x2E); /* goggle frame, 5 sprites */
    s32 *level;
    s32 lvl;
    s32 i;
    s32 y;
    s32 h;
    IfaceLine *line;
    IfacePoly4 *p;

    if (mModeStep[3] < 0) {
        if (mKeepView != 0) {
            return mRequestedMode == IFACE_MODE_NIGHTVISION;
        }
        {
            IfacePolyF3 *f3;

            for (i = 0, f3 = mSniperArrows; i < 2; i++, f3++) {
                if (f3->link != 0) {
                    return mRequestedMode == IFACE_MODE_NIGHTVISION;
                }
            }
        }
        {
            IfaceLine *l;

            for (i = 0, l = mCursorLines; i < 18; i++, l++) {
                if (l->link != 0) {
                    return mRequestedMode == IFACE_MODE_NIGHTVISION;
                }
            }
        }
        {
            IfacePoly4 *q;

            for (i = 0, q = mSniperPolys; i < 16; i++, q++) {
                if (q->link != 0) {
                    return mRequestedMode == IFACE_MODE_NIGHTVISION;
                }
            }
        }
    }
    level = &mModeStep[3];
    if (!InterfaceModeStep(active, level)) {
        return 0;
    }
    lvl = *level;
    if (lvl < 0 && !active) {
        {
            iDestroyDirectionSprites();
            for (i = 0; i < 2; i++) {
                EGSDisplayDeletePoly(gInterfaceWindow, &mSniperArrows[i]);
            }
            for (i = 0; i < 18; i++) {
                EGSDisplayDeletePoly(gInterfaceWindow, &mCursorLines[i]);
            }
            for (i = 0; i < 16; i++) {
                EGSDisplayDeletePoly(gInterfaceWindow, &mSniperPolys[i]);
            }
            for (i = 0; i < 5; i++) {
                EGSDisplayDeleteSprite(gInterfaceWindow, &spr[i]);
            }
            EGSDisplayInfraredOff(gCamera->display);
            SysStatePush(6);
            InterfaceSetViewColors(0x503028, 0xE77E6B, 0xD0D0D0);
            mCountdownColorState = 5;
            for (i = 0x19; i < 0x1C; i++) {
                IfaceSprite *s = SpriteGet(i);

                s->b = 0x80;
                s->g = 0x80;
                s->r = 0x80;
            }
            for (i = 0; i < 4; i++) {
                mMeterBrackets[i].color.word = 0x40E77E6B;
                SET_SEMI_TRANS(&mMeterBrackets[i].tag);
            }
            return 0;
        }
    }
    if (active && lvl == 0) {
        iSetupDirectionSprites(mRequestedMode);
        spr[1].mx = -1;
        spr[0].mx = spr[0].w;
        spr[2].mx = spr[2].w + ((spr[3].w >> 1) - 1);
        spr[3].mx = (spr[3].w >> 1) - 1;
        spr[4].mx = 1 - (spr[3].w >> 1);
        for (i = 0; i < 5; i++) {
            spr[i].b = 0x20;
            spr[i].g = 0x20;
            spr[i].r = 0x20;
            spr[i].y = 0;
            spr[i].x = 0;
            spr[i].node = (s32)EGSListAdd((EGSListNode **)((u8 *)gInterfaceWindow + 0x90), &spr[i]);
        }
        for (i = 0; i < 16; i++) {
            mSniperPolys[i].color.word = 0x28106010;
            SET_SEMI_TRANS(&mSniperPolys[i].tag);
            EGSDisplayAddPoly(gInterfaceWindow, &mSniperPolys[i]);
        }
        InterfaceShowLines(mCursorLines, 18, 0x106010, 1);
        for (i = 0; i < 2; i++) {
            SET_SEMI_TRANS(&mSniperArrows[i].tag);
            EGSDisplayAddPoly(gInterfaceWindow, &mSniperArrows[i]);
        }
        EGSDisplayInfraredOn(gCamera->display, 0);
        SysStatePush(6);
        InterfaceSetViewColors(0x285030, 0x40FF40, 0x20D020);
        mCountdownColorState = 5;
        for (i = 0x19; i < 0x1C; i++) {
            IfaceSprite *s = SpriteGet(i);

            s->b = 0x20;
            s->r = 0x20;
            s->g = 0xA0;
        }
    }

    spr[1].scalex = spr[0].scalex = spr[4].scaley = spr[3].scaley = spr[2].scaley = (lvl << 12) / 12;

    /* goggle frame: four quads per side */
    for (i = 0; i < 2; i++) {
        s32 x0;
        s32 x1;
        s32 x2;
        s32 dx;
        s32 tx;
        s32 y2;
        s32 ty;
        s32 ty2;

        y = i ? lvl * 50 / 12 : -(lvl * 50) / 12;
        y2 = i ? y + 2 : y - 2;
        x1 = i ? 137 : -137;
        x2 = i ? 155 : -155;
        x0 = i ? 140 : -140;
        tx = i ? 2 : -2;
        dx = i ? -1 : 1;
        ty = i ? lvl * 31 / 12 : -(lvl * 31) / 12;
        ty2 = i ? lvl * 50 / 12 : -(lvl * 50) / 12;
        p = &mSniperPolys[i * 4];
        p[0].xy[0] = XY32(i ? -1 : 1, y);
        p[0].xy[1] = p[1].xy[3] = XY32(x0, y);
        p[0].xy[2] = XY32(i ? -1 : 1, y2);
        p[0].xy[3] = XY32(x0, y2);
        p[2].xy[3] = XY32(x2, -y);
        p[1].xy[2] = XY32(x1, y);
        p[1].xy[0] = p[2].xy[2] = XY32(x1, -y);
        p[2].xy[0] = XY32(x1, -y2);
        p[2].xy[1] = XY32(x2, -y2);
        p[3].xy[1] = XY32(dx, ty);
        p[1].xy[1] = XY32(x0, -y);
        p[3].xy[0] = XY32(tx, ty);
        p[3].xy[3] = XY32(dx, ty2);
        p[3].xy[2] = XY32(tx, ty2);
    }

    /* rangefinder ticks */
    {
    register s32 j __asm__("$6");
    s32 l10 = lvl * 10;
    for (j = -4, i = 0; i < 9; i++, j++) {
        IfaceLine *b = mCursorLines;
        IfaceLine *line;

        __asm__ volatile("" : "=r"(b) : "0"(b));
        line = &b[i];
        __asm__ volatile("" : "=r"(line) : "0"(line));
        line->xy0 = XY32(139 - lvl * ((i & 1) ? 5 : 8) / 12, j * l10 / 12);
        line->xy1 = XY32(lvl / 3 + 139, j * l10 / 12);
    }
    }
    for (i = 0; i < 9; i++) {
        line = &mCursorLines[9 + i];
        line->xy0 = XY32((i + 1) * -140 / 10, lvl * -55 / 12);
        line->xy1 = XY32((i + 1) * -140 / 10, (i & 1) ? -(lvl * 48) / 12 : -(lvl * 46) / 12);
    }

    /* zoom bars */
    {
    IfacePoly4 *p;
    register s32 zy __asm__("$6");

    zy = 52;
    for (i = 0, p = &mSniperPolys[8]; i < 8; i++, p++) {
        __asm__("" : "=r"(i) : "0"(i));
        h = i * 2 + 4;
        zy -= h + 2;
        p->xy[0] = XY32(-149, zy);
        p->xy[1] = XY32(-144, zy);
        p->xy[2] = XY32(-149, zy + h * lvl / 12);
        p->xy[3] = XY32(-144, zy + h * lvl / 12);
    }
    }

    mSniperArrows[0].xy0 = XY32(140 - lvl / 4, 0);
    mSniperArrows[0].xy1 = XY32(140 - lvl, 3);
    mSniperArrows[0].xy2 = XY32(140 - lvl, -3);
    mSniperArrows[1].xy0 = XY32(-70, -(lvl * 50) / 12);
    mSniperArrows[1].xy1 = XY32(-66, lvl * -43 / 12);
    mSniperArrows[1].xy2 = XY32(-74, lvl * -43 / 12);

    iAnimateDirectionSprites(lvl);
    return 1;

}
#else
INCLUDE_ASM("asm/main/nonmatchings/interface", InterfaceModeNightvisionAnimate);
#endif

extern IfacePoly4 *gMenuPolys; /* menu background quads, [30] is the backdrop */
extern IfaceLine *gMenuLines;  /* menu outline lines */

/* Delete a line from the display if it is linked. Inlined, its parameter copy keeps cse2
 * from folding line+0x18/line+0x30 into absolute addresses. */
static inline void iHideLine(IfaceLine *l) {
    if (l->link != 0) {
        EGSDisplayDeletePoly(gInterfaceWindow, l);
    }
}

/* Menu view (mode 4): one step of the menu background sweep and its tick lines.
 * mCursorLines[0..5] are the menu's highlight and pointer lines. */
u8 InterfaceModeMenuAnimate(u8 active) {
    s32 *level;
    s32 lvl;
    s32 i;
    s32 k;
    s32 from;   /* quads shown before this step */
    s32 to;     /* quads shown after it */
    s32 tick0;  /* left ticks, before/after */
    s32 tick1;
    s32 rule0;  /* bottom ticks, before/after */
    s32 rule1;
    s32 mark0;  /* menu markers, before/after */
    s32 mark1;
    IfacePoly4 *poly;
    IfaceLine *line;

    if (mModeStep[4] < 0) {
        IfaceLine *l;

        for (k = 0, l = mCursorLines; k < 6; k++, l++) {
            if (l->link != 0) {
                return mRequestedMode == IFACE_MODE_MENU;
            }
        }
    }
    if (gMenuPolys == NULL) {
        if (mModeStep[4] != -1) {
            IfaceLine *l;

            mModeStep[4] = -1;
            for (k = 0, l = mCursorLines; k < 36; k++, l++) {
                if (l->link != 0) {
                    EGSDisplayDeletePoly(gInterfaceWindow, l);
                }
            }
        }
        return active;
    }
    level = &mModeStep[4];
    lvl = *level;
    if (!InterfaceModeStep(active, level)) {
        return 0;
    }
    from = lvl * 30 / 12;
    tick0 = lvl * 26 / 12;
    rule0 = tick0;
    mark0 = lvl * 20 / 12;
    lvl = *level;
    to = lvl * 30 / 12;
    tick1 = lvl * 26 / 12;
    rule1 = tick1;
    mark1 = lvl * 20 / 12;
    if (lvl <= 0) {
        if (active) {
            IfaceLine *l = mCursorLines;

            EGSDisplayBuildLineF(l, 0xF060F0, 0x04000400, 0x04000400);
            for (k = 1, l++; k < 36; k++, l++) {
                EGSDisplayBuildLineF(l, 0xB4645A, 0x04000400, 0x04000400);
            }
            if (mCursorLines[0].link == 0) {
                EGSDisplayAddPoly(gInterfaceWindow, &mCursorLines[0]);
            }
            return active;
        }
        if (lvl < 0) {
            return 0;
        }
    } else if (lvl >= 12 && (!active || lvl >= 13)) {
        return !active;
    }
    if (mRadarFrame[0].link != 0) {
        InterfaceRadarUpdate();
    }

    if (active) {
        s32 j;
        s32 y;
        s32 a;
        s32 b;
        const s32 *v;
        IfacePoly4 *poly;
        IfaceLine *line;

        v = &mMenuVertices[from * 2];
        poly = &gMenuPolys[from];
        line = &gMenuLines[from * 2];
        if (gMenuPolys[30].link == 0) {
            EGSDisplayAddPoly(gInterfaceWindow, &gMenuPolys[30]);
            gMenuPolys[30].color.word = 0x28B46450;
            SET_SEMI_TRANS(&gMenuPolys[30].tag);
        }
        for (j = from; j < to; v += 2, j++) {
            EGSDisplayBuildPoly4F(poly, 0xA0463C, v[0], v[1], v[2], v[3]);
            SET_SEMI_TRANS(&poly->tag);
            poly->pri = 6;
            if (poly->link == 0) {
                EGSDisplayAddPoly(gInterfaceWindow, poly);
            }
            poly++;
            if (j != 14) {
                EGSDisplayBuildLineF(line, 0xB4645A, v[0], v[2]);
                line->pri = 5;
                if (line->link == 0) {
                    EGSDisplayAddPoly(gInterfaceWindow, line);
                }
            }
            line++;
            if (j != 16) {
                EGSDisplayBuildLineF(line, 0xB4645A, v[1], v[3]);
                line->pri = 5;
                if (line->link == 0) {
                    EGSDisplayAddPoly(gInterfaceWindow, line);
                }
            }
            line++;
        }
        if (to < 30) {
            EGSDisplayBuildPoly4F(poly, 0xFFB478, v[0], v[1], v[2], v[3]);
            poly->pri = 6;
            EGSDisplayAddPoly(gInterfaceWindow, poly);
            EGSDisplayBuildLineF(line, 0xFFB478, v[1], v[3]);
            line->pri = 5;
            EGSDisplayAddPoly(gInterfaceWindow, line);
            line++;
            EGSDisplayBuildLineF(line, 0xFFB478, v[1], v[3]);
            line->pri = 5;
            EGSDisplayAddPoly(gInterfaceWindow, line);
        }
        switch (to) {
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
            if (mCursorLines[1].link == 0) {
                EGSDisplayAddPoly(gInterfaceWindow, &mCursorLines[1]);
            }
            mCursorLines[1].xy0 = XY32(115, 4);
            mCursorLines[1].xy1 = XY32(-((to - 26) * 56) / 4 + 115, 4);
            /* fallthrough */
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
            if (mCursorLines[3].link == 0) {
                EGSDisplayAddPoly(gInterfaceWindow, &mCursorLines[3]);
            }
            mCursorLines[3].xy0 = XY32(-54, 98);
            mCursorLines[3].xy1 = XY32((to - 10) * -115 / 20 - 54, 98);
            /* fallthrough */
        case 8:
        case 9:
            if (mCursorLines[4].link == 0) {
                EGSDisplayAddPoly(gInterfaceWindow, &mCursorLines[4]);
            }
            mCursorLines[4].xy0 = XY32(-169, 90);
            mCursorLines[4].xy1 = XY32(-169, (to - 8) * 8 / 22 + 90);
            /* fallthrough */
        case 6:
        case 7:
            if (mCursorLines[5].link == 0) {
                EGSDisplayAddPoly(gInterfaceWindow, &mCursorLines[5]);
            }
            mCursorLines[5].xy0 = XY32(-169, 51);
            mCursorLines[5].xy1 = XY32(-169, -((to - 6) * 81) / 24 + 51);
            break;
        }
        if (mCursorLines[2].link == 0) {
            EGSDisplayAddPoly(gInterfaceWindow, &mCursorLines[2]);
        }
        mCursorLines[2].xy0 = XY32(35, -94);
        mCursorLines[2].xy1 = XY32(to * 78 / 30 + 35, -94);

        for (j = tick0, line = &gMenuLines[60 + tick0]; j <= tick1; line++, j++) {
            y = j < 18 ? j * 10 - 89 : -10 - (j - 18) * 10;

            if (j == 0) {
                b = 31;
            } else if (j < 18) {
                b = 34;
            } else {
                b = j == 18 ? 154 : 156;
            }
            a = -156;
            if (j >= 7) {
                if (j == 7) {
                    a = -151;
                } else {
                    a = -147;
                    if (j >= 18) {
                        if (j == 18) {
                            a = 43;
                        } else {
                            a = 43;
                            if (j < 25) {
                                a = 42;
                            }
                        }
                    }
                }
            }
            if (j == tick1) {
                if (tick1 < 26) {
                    EGSDisplayBuildLineF(line, 0xF0B478, XY32(a, y), XY32(b, y));
                    line->pri = 5;
                    EGSDisplayAddPoly(gInterfaceWindow, line);
                }
            } else {
                EGSDisplayBuildLineF(line, 0x8C3C46, XY32(a, y), XY32(b, y));
                SET_SEMI_TRANS(&line->tag);
                line->pri = 5;
                if (line->link == 0) {
                    EGSDisplayAddPoly(gInterfaceWindow, line);
                }
            }
        }
        for (j = rule0, line = &gMenuLines[86 + rule0]; j <= rule1; line++, j++) {
            y = j < 16 ? j * 12 - 151 : (j - 16) * 12 + 44;

            if (j == 0) {
                a = -20;
            } else {
                a = 88;
                if (j >= 15) {
                    a = 86;
                    if (j != 15) {
                        if (j == 16) {
                            a = -10;
                        } else {
                            a = -9;
                            if (j < 25) {
                                a = -5;
                            }
                        }
                    }
                }
            }
            if (j == 0) {
                b = -94;
            } else {
                b = -95;
                if (j >= 15) {
                    b = -91;
                    if (j != 15) {
                        if (j == 16) {
                            b = -82;
                        } else {
                            b = -84;
                            if (j < 25) {
                                b = -85;
                            }
                        }
                    }
                }
            }
            if (j == rule1) {
                if (rule1 < 26) {
                    u16 x = y;

                    EGSDisplayBuildLineF(line, 0xF0B478, XY32(x, a), XY32(x, b));
                    line->pri = 5;
                    EGSDisplayAddPoly(gInterfaceWindow, line);
                }
            } else {
                u16 x = y;

                EGSDisplayBuildLineF(line, 0x8C3C46, XY32(x, a), XY32(x, b));
                SET_SEMI_TRANS(&line->tag);
                line->pri = 5;
                if (line->link == 0) {
                    EGSDisplayAddPoly(gInterfaceWindow, line);
                }
            }
        }
        line = &gMenuLines[112];
        for (j = mark0; j < mark1; j++) {
            EGSDisplayAddPoly(gInterfaceWindow, &line[j]);
        }
        if (j < 12) {
            mCursorLines[0].xy0 = line[j].xy0;
            mCursorLines[0].xy1 = line[j].xy1;
        } else {
            EGSDisplayDeletePoly(gInterfaceWindow, &mCursorLines[0]);
        }
        return 1;
    }

    poly = &gMenuPolys[to];
    line = &gMenuLines[to * 2];
    if (gMenuPolys[30].link != 0) {
        EGSDisplayDeletePoly(gInterfaceWindow, &gMenuPolys[30]);
    }
    for (i = to; i < from; i++, poly++) {
        if (poly->link != 0) {
            EGSDisplayDeletePoly(gInterfaceWindow, poly);
        }
        if (line->link != 0) {
            EGSDisplayDeletePoly(gInterfaceWindow, line);
        }
        line++;
        if (line->link != 0) {
            EGSDisplayDeletePoly(gInterfaceWindow, line);
        }
        line++;
    }
    switch (to) {
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
        i = -((to - 26) * 56) / 4;
        mCursorLines[1].xy0 = XY32(115, 4);
        mCursorLines[1].xy1 = XY32(i + 115, 4);
        goto show3;
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
        if (mCursorLines[1].link != 0) {
            EGSDisplayDeletePoly(gInterfaceWindow, &mCursorLines[1]);
        }
    show3:
        i = (to - 10) * -115 / 20;
        mCursorLines[3].xy0 = XY32(-54, 98);
        mCursorLines[3].xy1 = XY32(i - 54, 98);
        /* fallthrough */
    case 8:
    case 9:
        i = (to - 8) * 8 / 22;
        mCursorLines[4].xy0 = XY32(-169, 90);
        mCursorLines[4].xy1 = XY32(-169, i + 90);
        /* fallthrough */
    case 6:
    case 7:
        i = -((to - 6) * 81) / 24;
        mCursorLines[5].xy0 = XY32(-169, 51);
        mCursorLines[5].xy1 = XY32(-169, i + 51);
        break;
    default:
        line = &mCursorLines[3];
        iHideLine(line);
        iHideLine(&line[1]);
        iHideLine(&line[2]);
        break;
    }
    i = to * 78 / 30;
    if (i <= 0) {
        if (mCursorLines[2].link != 0) {
            EGSDisplayDeletePoly(gInterfaceWindow, &mCursorLines[2]);
        }
    } else {
        mCursorLines[2].xy0 = XY32(35, -94);
        mCursorLines[2].xy1 = XY32(i + 35, -94);
    }
    for (i = tick1, line = &gMenuLines[60 + tick1]; i < tick0; i++, line++) {
        EGSDisplayDeletePoly(gInterfaceWindow, line);
    }
    for (i = rule1, line = &gMenuLines[86 + rule1]; i < rule0; i++, line++) {
        EGSDisplayDeletePoly(gInterfaceWindow, line);
    }
    line = &gMenuLines[112];
    for (i = mark1; i < mark0; i++) {
        EGSDisplayDeletePoly(gInterfaceWindow, &line[i]);
    }
    if (mCursorLines[0].link != 0) {
        EGSDisplayDeletePoly(gInterfaceWindow, &mCursorLines[0]);
    }
    return 1;
}

extern char *D_80107828;
extern char *D_8010782C;

static inline s32 iMax(s32 a, s32 b) {
    return a < b ? b : a;
}

/* Infrared view (mode 5): one zoom step of the line frame. */
u8 InterfaceModeScannerAnimate(u8 active) {
    s32 *level = &mModeStep[5];
    s32 lvl;
    s32 i;
    s32 y;
    s32 x;
    s32 bx;
    s32 by;
    s32 by2;
    s32 ox;
    s32 oy;
    s32 ix;
    s32 iy;

    if (!InterfaceModeStep(active, level)) {
        return 0;
    }
    lvl = *level;
    if (!active) {
        if (gSpareTextWindow != 0xFF) {
            TextRemoveWindow(gSpareTextWindow);
            gSpareTextWindow = 0xFF;
        }
    } else if (lvl >= 9 && gSpareTextWindow == 0xFF) {
        gSpareTextWindow = TextAddWindow(-132, 36, 100, 100);
        TextSetWindowMini(gSpareTextWindow, 1);
        TextSetWindowColor(gSpareTextWindow, 0x7F, 0x52, 0x27);
        TextSetWindowJustification(gSpareTextWindow, 1);
        TextAddString(gSpareTextWindow, gStringSnifferSpareText, 45, 0);
        TextAddString(gSpareTextWindow, D_80107828, 45, 0);
        TextAddString(gSpareTextWindow, D_8010782C, 30, 0);
    }
    if (lvl == 0) {
        if (active) {
            EGSDisplayInfraredOn(gCamera->display, 1);
            InterfaceSetViewColors(0x1E5080, 0x4DAEFF, 0x20D0D0);
            SysStatePush(6);
            for (i = 0; i < 28; i++) {
                EGSDisplayBuildLineF(&mCursorLines[i], 0x4DAEFF, 0, 0);
                EGSDisplayAddPoly(gInterfaceWindow, &mCursorLines[i]);
            }
            mCursorLines[0].xy0 = XY(0, 120);
            mCursorLines[1].xy0 = XY(0, -120);
            mCursorLines[6].xy0 = XY(192, 0);
            mCursorLines[7].xy0 = XY(-192, 0);
        } else {
            EGSDisplayInfraredOff(gCamera->display, 1);
            InterfaceSetViewColors(0x503028, 0xE77E6B, 0xD0D0D0);
            SysStatePush(6);
            for (i = 0; i < 28; i++) {
                EGSDisplayDeletePoly(gInterfaceWindow, &mCursorLines[i]);
            }
        }
    }

    y = iMax(120 - lvl * 10, 26);
    mCursorLines[0].xy1 = XY(0, y);
    mCursorLines[1].xy1 = XY(0, -y);
    mCursorLines[2].xy0 = XY(-42, y);
    mCursorLines[2].xy1 = XY(42, y);
    mCursorLines[3].xy0 = XY(-42, -y);
    mCursorLines[3].xy1 = XY(42, -y);
    mCursorLines[4].xy0 = XY(-42, y);
    mCursorLines[4].xy1 = XY(-42, y + 8);
    mCursorLines[5].xy0 = XY(-42, y + 8);
    mCursorLines[5].xy1 = XY(-32, y + 8);

    x = iMax(192 - lvl * 16, 36);
    mCursorLines[6].xy1 = XY(x, 0);
    mCursorLines[7].xy1 = XY(-x, 0);
    mCursorLines[8].xy0 = XY(x, 10);
    mCursorLines[8].xy1 = XY(x, -10);
    mCursorLines[9].xy0 = XY(-x, 10);
    mCursorLines[9].xy1 = XY(-x, -10);

    bx = lvl * 58 / 12 - 29;
    if (bx < 0) {
        bx = 0;
    }
    by = lvl * 40 / 12 - 20;
    if (by < 0) {
        by = 0;
    }
    by2 = by - 7;
    if (bx != 0 || by != 0) {
        mCursorLines[10].xy0 = XY(-bx, -by2);
        mCursorLines[10].xy1 = mCursorLines[11].xy0 = XY(-bx, -by);
        mCursorLines[11].xy1 = mCursorLines[12].xy0 = XY(bx, -by);
        mCursorLines[12].xy1 = mCursorLines[13].xy0 = XY(bx, by);
        mCursorLines[13].xy1 = mCursorLines[14].xy0 = XY(-bx, by);
        mCursorLines[14].xy1 = XY(-bx, by2);
        mCursorLines[15].xy0 = XY(bx, -by2);
        mCursorLines[15].xy1 = mCursorLines[16].xy0 = XY(bx, -by);
        mCursorLines[16].xy1 = mCursorLines[17].xy0 = XY(-bx, -by);
        mCursorLines[17].xy1 = mCursorLines[18].xy0 = XY(-bx, by);
        mCursorLines[18].xy1 = mCursorLines[19].xy0 = XY(bx, by);
        mCursorLines[19].xy1 = XY(bx, by2);
    } else {
        mCursorLines[10].xy0 = mCursorLines[10].xy1 = mCursorLines[11].xy0 = mCursorLines[11].xy1 =
        mCursorLines[12].xy0 = mCursorLines[12].xy1 = mCursorLines[13].xy0 = mCursorLines[13].xy1 =
        mCursorLines[14].xy0 = mCursorLines[14].xy1 = mCursorLines[15].xy0 = mCursorLines[15].xy1 =
        mCursorLines[16].xy0 = mCursorLines[16].xy1 = mCursorLines[17].xy0 = mCursorLines[17].xy1 =
        mCursorLines[18].xy0 = mCursorLines[18].xy1 = mCursorLines[19].xy0 = mCursorLines[19].xy1 = 0x04000400;
    }

    ox = lvl * 11;
    oy = lvl * 41 / 12;
    ix = ox - MIN(lvl * 32 / 12, 16);
    if (ox - MIN(lvl * 32 / 12, 16) < 0) {
        ix = 0;
    }
    iy = oy - MIN(lvl * 16 / 12, 8);
    if (oy - MIN(lvl * 16 / 12, 8) < 0) {
        iy = 0;
    }
    mCursorLines[20].xy0 = mCursorLines[21].xy0 = XY(-ox, -oy);
    mCursorLines[20].xy1 = XY(-ox, -iy);
    mCursorLines[21].xy1 = XY(-ix, -oy);
    mCursorLines[22].xy0 = mCursorLines[23].xy0 = XY(ox, -oy);
    mCursorLines[22].xy1 = XY(ox, -iy);
    mCursorLines[23].xy1 = XY(ix, -oy);
    mCursorLines[24].xy0 = mCursorLines[25].xy0 = XY(ox, oy);
    mCursorLines[24].xy1 = XY(ox, iy);
    mCursorLines[25].xy1 = XY(ix, oy);
    mCursorLines[26].xy0 = mCursorLines[27].xy0 = XY(-ox, oy);
    mCursorLines[26].xy1 = XY(-ox, iy);
    mCursorLines[27].xy1 = XY(-ix, oy);
    return 1;
}

u8 InterfaceModeBriefingAnimate(u8 active) {
    s32 *level = &mModeStep[6];
    s32 lvl;
    s32 i;
    s32 n;
    s32 x;
    s32 y;
    s32 cx;
    s32 cy;
    IfaceLine *line;

    if (!InterfaceModeStep(active, level)) {
        return 0;
    }
    lvl = *level;
    if (lvl == 0 && active) {
        line = mCursorLines;
        for (i = 0, y = 0, x = 0; i < 18; i++) {
            cx = POSITION - 10;
            EGSDisplayBuildLineF(line, 0x503028, ((x - cx) & 0xFFFF) | 0xFF6A0000, ((x - cx) & 0xFFFF) | 0x00960000);
            line->color.c[3] |= 2;
            line++;
            cy = D_8012C7FA - 6;
            EGSDisplayBuildLineF(line, 0x503028, ((y - cy) << 16) | 0xFF38, ((y - cy) << 16) | 0xC8);
            line->color.c[3] |= 2;
            line++;
            x += 21;
            y += 13;
        }
    }
    if (active) {
        n = lvl * 3;
        for (i = 0; i < n; i++) {
            line = &mCursorLines[i];
            if (line->link == 0) {
                EGSDisplayAddPoly(gTextCamera, line);
            }
        }
        return 1;
    }
    if (gSpareTextWindow != 0xFF) {
        TextRemoveWindowNow(gSpareTextWindow);
        gSpareTextWindow = 0xFF;
    }
    lvl = 12 - lvl;
    n = lvl * 3;
    if (n > 36) {
        n = 36;
    }
    for (i = 0; i < n; i++) {
        line = &mCursorLines[i];
        if (line->link != 0) {
            EGSDisplayDeletePoly(gTextCamera, line);
        }
    }
    return 1;
}

u8 InterfaceModeMemCardAnimate(u8 on) {
    s32 *level = &mModeStep[7];

    if (!InterfaceModeStep(on, level)) {
        return 0;
    }
    return AnimateMemCardScreen(on, *level);
}

s32 InterfaceSetMode(s32 mode) {
    s32 old;

    if (mode != mRequestedMode) {
        old = mRequestedMode;
        mModeChanging = 1;
        if (gInterfaceOn == 0 && mode == IFACE_MODE_NORMAL) {
            mRequestedMode = IFACE_MODE_NONE;
        } else {
            mRequestedMode = mode;
        }
        gInterfaceCurrentMode = IFACE_MODE_CHANGING;
        return old;
    }
    return mode;
}

void InterfaceScopeNoiseUpdate(void) {
    if (mRequestedMode != IFACE_MODE_SCOPE) {
        if (mRequestedMode != IFACE_MODE_NIGHTVISION) {
            return;
        }
    }
    if ((rand() & 0xF) == 0xF) {
        mScopeNoise = rand() % 6;
    } else if (mScopeNoise > 0) {
        mScopeNoise--;
    }
}

void InterfaceScannerFillerText(void) {
    s32 r = rand();

    if ((r & 0x3F) == (gSystemTick & 0x3F)) {
        TextAddString(gSpareTextWindow, gStringFillerText[(r >> 8) & 3], 20, 0);
    }
}

void InterfaceSetSniperDoodads(s32 angle, s32 pitch, s32 zoom) {
    char buf[16];
    s32 hi;
    s32 lo;
    s32 h;
    s32 step;
    s32 mid;
    s32 x;
    s32 y;
    s32 i;
    s32 n;
    char *msg;
    IfaceSprite *sp;

    switch (mRequestedMode) {
    case 2:
        h = mSniperViewHeight;
        hi = (s16)mSniperViewWidth / 2;
        lo = -(s16)mSniperViewWidth / 2;
        break;
    case 3:
        hi = 0;
        lo = -140;
        h = 100;
        break;
    default:
        return;
    }
    step = (hi - lo) * 3 / 10;
    angle *= 60;
    mid = (hi + lo) / 2;
    angle /= 1024;
    angle = -angle;
    sp = mDirectionSpritesV;
    if (sp != NULL) {
        for (i = 0; i < 5; i++) {
            y = i * 30 - 60;
            n = y + angle;
            if (n <= h / 2 && n >= -h / 2) {
                sp[i].y = n;
            } else {
                sp[i].y = -256;
            }
        }
    }
    {
        s32 t = pitch * 8;
        pitch = t * step;
    }
    pitch /= 4096;
    pitch = -pitch;
    sp = mDirectionSpritesH;
    for (i = 0; i < 8; i++) {
        x = i * step;
        n = pitch + x + mid;
        if (n > hi) {
            n -= step * 8;
            pitch -= step * 8;
            if (n > hi) {
                sp[i].x = -256;
                continue;
            }
        }
        if (n >= lo) {
            sp[i].x = n;
        } else {
            sp[i].x = -256;
        }
    }
    if (mRequestedMode == IFACE_MODE_NIGHTVISION) {
        h = (zoom - 181) * 8;
        h /= 646;
        h = 8 - h;
        for (i = 0; i < 8; i++) {
            IfacePoly4 *bar = &mScopePolys[8 + i];
            if (i < h) {
                bar->color.word = 0x2840FF40;
            } else {
                bar->color.word = 0x28106010;
            }
        }
        return;
    }
    if (gSniperGobjHit >= 0 && gameObjectsInfo[gSniperGobjHit].runtime->kind == GOBJ_KIND_NPC) {
        if (mTargetLockTick == -1) {
            mTargetLockTick = gSystemTick + 10;
        } else if (mTargetLockTick == gSystemTick) {
            TextAddString(gSpareTextWindow, gTargetLockMsg, 60, 0);
        } else if ((u32)gSystemTick >= (u32)(mTargetLockTick + 10)) {
            msg = NULL;
            if (gSniperBonesHit & 1) {
                if (mBodyPartShown != 1) {
                    msg = gHeadMsg;
                    mBodyPartShown = 1;
                }
            } else if (gSniperBonesHit & 0x8000) {
                if (mBodyPartShown != 5) {
                    msg = gWeaponMsg;
                    mBodyPartShown = 5;
                }
            } else if (gSniperBonesHit & 0x104) {
                if (mBodyPartShown != 3) {
                    msg = gHandMsg;
                    mBodyPartShown = 3;
                }
            } else if (gSniperBonesHit & 0x6000) {
                if (mBodyPartShown != 2) {
                    msg = gBodyMsg;
                    mBodyPartShown = 2;
                }
            } else if (mBodyPartShown != 4) {
                msg = gLimbMsg;
                mBodyPartShown = 4;
            }
            if (msg != NULL) {
                sprintf(buf, gTargetFmt, msg);
                if (mSniperText.id == 0xFFFF) {
                    mSniperText.id = TextAddString(gSpareTextWindow, buf, -1, 0);
                } else {
                    mSniperText.id = TextReplaceString(mSniperText.id, buf);
                }
            }
            mTargetLockTick = -2;
        }
    } else {
        if (TextIsStringShowing(mSniperText.id)) {
            TextRemoveString(mSniperText.id);
        }
        mSniperText.id = 0xFFFF;
        mTargetLockTick = -1;
        mBodyPartShown = 0;
    }
    if (zoom == mSniperText.zoom) {
        if (!mZoomTextShown) {
            mZoomTextShown = 1;
            h = 0xA6F99 / (zoom * zoom);
            sprintf(buf, gZoomFmt, h);
            TextAddString(gSpareTextWindow, buf, 50, 0);
        }
    } else {
        mSniperText.zoom = zoom;
        mZoomTextShown = 0;
    }
}

void InterfaceBuildMenuBackgroundPolys(IfacePoly4 *poly) {
    u32 i;
    s32 j;

    EGSDisplayBuildPoly4F(poly, 0, 0xFF88FF40, 0xFF8800C0, 0x0078FF40, 0x007800C0);
    poly->color.c[3] |= 2;
    poly->pri = 6;
    EGSDisplayAddPoly(gInterfaceWindow, poly);
    for (i = 0; i < 7; i++) {
        for (j = 0; j < 2; j++) {
            poly++;
            EGSDisplayBuildPoly4F(poly, 0, mMenuVertices[mMenuQuads[i][0]], mMenuVertices[mMenuQuads[i][1]],
                                  mMenuVertices[mMenuQuads[i][2]], mMenuVertices[mMenuQuads[i][3]]);
            poly->color.c[3] |= 2;
            poly->pri = 6;
            EGSDisplayAddPoly(gInterfaceWindow, poly);
        }
    }
}

void iInterfaceDoSniffer(void) {
    VECTOR scr;
    s32 color = 0x404DAEFF;
    s32 dist;
    s32 half;
    s32 i;
    IfaceSnifferLine *lines;

    if (mBombPosition.vx != 0 || mBombPosition.vy != 0 || mBombPosition.vz != 0) {
        EGSDisplayTransformWorldPointToScreen(&mBombPosition, gCamera->display, &scr);
        dist = 0;
        if (scr.vz > 0 && (scr.vx < 0 ? -scr.vx : scr.vx) < 30) {
            dist = -((scr.vy < 0 ? -scr.vy : scr.vy) < 21) & 30;
        }
    } else {
        dist = 0;
    }
    lines = &SNIFFER_LINES[10];
    half = (s16)(mCursorLines[10].xy0 - mCursorLines[17].xy0) / 2;
    if (half + 5 < dist) {
        dist = half + 5;
    }
    dist = (dist < half - 5) ? half - 5 : dist;
    if (dist == 30 && (gSystemTick & 4)) {
        color = 0x40070EDB;
        if (!(gSystemTick & 0x1B)) {
            TextAddString(gSpareTextWindow, gStringSnifferLock[((u32)gSystemTick >> 5) & 3], 20, 0);
        }
    }
    dist -= half;
    if (lines->color != color) {
        for (i = 17; i >= 0; i--) {
            lines[i].color = color;
        }
    }
    if (dist != 0) {
        for (i = 0; i < 5; i++) {
            lines[i].x0 += dist;
            lines[i].x1 += dist;
        }
        for (i = 5; i < 10; i++) {
            lines[i].x0 -= dist;
            lines[i].x1 -= dist;
        }
        SNIFFER_LINES[6].x1 += dist;
        SNIFFER_LINES[7].x1 -= dist;
        SNIFFER_LINES[8].x0 += dist;
        SNIFFER_LINES[8].x1 += dist;
        SNIFFER_LINES[9].x0 -= dist;
        SNIFFER_LINES[9].x1 -= dist;
    }
}

/* $gp commons: let maspsx use $gp for them (kept after the last function, in .text) */
SDATA_LOCAL(gInterfaceCurrentMode)
SDATA_LOCAL(gInterfaceWindow)
