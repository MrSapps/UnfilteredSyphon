#include "common.h"
#include "system.h"
#include "level.h"
#include "gobj.h"
#include "weapon.h"
#include "egsdisp.h"
#include "interface.h"
#include "joystick.h"
#include "npc.h"
#include "save.h"
#include "stream.h"
#include "strings.h"
#include "text.h"

/*
 * menu.ovl: the pause menu (options, controller setup, objectives and level map).
 *
 * The main menu (right column) stays up; the menu of its current row is shown in the
 * item window on the left.  Each menu has a set of items (mMenuItems), a move handler
 * that moves the cursor (mMoveHandlers), and optional select, build (before the item
 * text is added), built (after) and leave handlers.  Sub-menus entered from the main
 * menu or from each other are pushed on mMenuStack.
 */

/* Menus (mMenu) */
enum {
    MENU_MAIN,
    MENU_CHEATS,
    MENU_LEVELS,      /* cheat level select */
    MENU_SETTINGS,    /* volumes, interface, gamma, centering, controller */
    MENU_CONTROLLER,
    MENU_OPTIONS,
    MENU_DIALOG,      /* message or yes/no question */
    MENU_WEAPONS,
    MENU_MAP,
    MENU_GAMMA,
    MENU_OBJECTIVES,
    MENU_PARAMETERS,
    MENU_BRIEFING,
    MENU_CENTERING,   /* screen centering */
    MENU_COUNT
};

#define MENU_STACK_SIZE 10
/* move handler argument: drop the highlight and keep the cursor */
#define MENU_CURSOR_NONE 0x7F

/* Main menu rows (mSubmenus maps them to menus) */
enum { MAIN_MAP, MAIN_OBJECTIVES, MAIN_PARAMETERS, MAIN_WEAPONS, MAIN_OPTIONS, MAIN_ROWS };

/* Options menu rows */
enum {
    OPTION_BRIEFING,
    OPTION_RESTART_MISSION,
    OPTION_RESTART_CHECKPOINT,
    OPTION_PREVIOUS_MISSION,
    OPTION_SETTINGS,
    OPTION_QUIT,
    OPTION_CHEATS
};

/* Cheats menu rows; the on/off rows are also their bit in MenuCheatFlags() */
enum {
    CHEAT_LEVEL_SELECT,
    CHEAT_ZOOM_POINT,         /* "To first zoom point" */
    CHEAT_COMPLETE_OBJECTIVES,
    CHEAT_INVINCIBILITY,
    CHEAT_COBJ_DRAWING,
    CHEAT_RESURRECT,
    CHEAT_DEBUG_DISPLAY,
    CHEAT_LOTS_OF_BULLETS,
    CHEAT_POLY_DEBUG,
    CHEAT_NPCS_ON_RADAR,
    CHEAT_INVISIBLE,
    CHEAT_END_LEVEL,
    CHEAT_ROWS
};

/* Settings menu rows; the first three are also the SysSoundSetMasterVolume channels */
enum {
    SETTING_SFX_VOLUME,
    SETTING_MUSIC_VOLUME,
    SETTING_VOICE_VOLUME,
    SETTING_INTERFACE,
    SETTING_GAMMA,
    SETTING_CENTERING,
    SETTING_CONTROLLER
};

/* Controller menu rows: three toggles, a heading, one row per action (gJoyMap value), the
 * cancel/accept/reset row */
enum {
    CONTROL_VIBRATION,
    CONTROL_INVERT_AIM,
    CONTROL_PRESET,
    CONTROL_HEADING,
    CONTROL_FIRST_ACTION,
    CONTROL_CONFIRM = CONTROL_FIRST_ACTION + 9,
    CONTROL_ROWS
};
#define JOY_MAPPED_BUTTONS 9 /* buttons with an action in gJoyMap */
#define NO_ACTION 0xFF        /* mJoyMap: button without an action */

/* Choices of the controller menu's confirm row (its text ids in this order) */
enum { CONFIRM_CANCEL, CONFIRM_ACCEPT, CONFIRM_RESET };

/* Controller presets (mControllerPresetNames); MenuControllerPreset() returns
 * PRESET_CUSTOM when the edited mapping is neither */
enum { PRESET_STANDARD, PRESET_ALTERNATE, PRESET_CUSTOM };

/* Help lines (mHelpStrings) */
enum {
    HELP_SELECT_EXIT,
    HELP_SELECT_BACK,
    HELP_BACK,
    HELP_NEXT_BACK,
    HELP_PRESS_BUTTON,
    HELP_ACCEPT_CANCEL,
    HELP_CONTINUE,
    HELP_EQUIP_BACK,
    HELP_SELECT,
    HELP_EXIT,
    HELP_NONE
};

/* MenuDialog types */
enum {
    DIALOG_MESSAGE, /* "Press %x to continue" */
    DIALOG_TEXT,    /* text only, the caller sets the help line */
    DIALOG_YES_NO
};

/* Pad button bits (pad->buttons, 1 = pressed) */
#define PAD_TRIANGLE 4
#define PAD_CROSS 6
#define PAD_START 11
#define PAD_UP 12
#define PAD_RIGHT 13
#define PAD_DOWN 14
#define PAD_LEFT 15
#define PAD_DPAD_MASK 0xF000
#define PAD_NONE 0xFF /* PadState.status of a missing pad */
#define PAD_BUTTONS_MASK 0x0FFF /* everything but the d-pad */

/* Directions read by MenuInput */
#define MENU_DIR_NONE 0
#define MENU_DIR_LEFT 1
#define MENU_DIR_RIGHT 2
#define MENU_DIR_UP 3
#define MENU_DIR_DOWN 4

/* Screen centering: POSITION's range */
#define CENTER_X_MIN 0xB0
#define CENTER_X_MAX 0xD0
#define CENTER_Y_MIN 0x68
#define CENTER_Y_MAX 0x88

/* Text id of no string (TextAddString failed, or not added yet) */
#define TEXT_NONE 0xFFFF
#define TEXT_WINDOW_NONE 0xFF
#define MENU_TEXT_IDS 35 /* mTextIds.item */

/* TextSetStringIntensity / TextSetWindowColor colours */
#define RGB_ITEM 0x50, 0x82, 0xF0
#define RGB_SELECTED 0xB4, 0xB4, 0xF0
#define RGB_GREEN 0x8C, 0xF0, 0x8C /* on/off choices, accept */
#define RGB_GREEN_DIM 0x5A, 0xA0, 0x5A
#define RGB_GREEN_DARK 0x3C, 0x64, 0x3C
#define RGB_RED 0xF0, 0x78, 0x78
#define RGB_RED_DIM 0xA0, 0x5A, 0x5A
#define RGB_RED_DARK 0x64, 0x3C, 0x3C
#define RGB_HELP 0xA0, 0x60, 0x70
#define RGB_STATUS 0xF0, 0xB4, 0xB4

/* Primitive colour words (code << 24 | 0xBBGGRR): the same blue and highlight */
#define BGR_ITEM 0xF08250
#define BGR_SELECTED 0xF0B4B4
#define BGR_MARKER 0xC08000 /* map objective markers */
#define BGR_ARROW 0x5CFFFF  /* the player's arrow on the map */
#define CODE_LINE_F2 0x40000000
#define CODE_POLY_F4 0x28000000

/* Menu text windows are filled this many ticks after a menu change */
#define MENU_BUILD_DELAY 10

/* Main menu layout: rows of MAIN_ROW_HEIGHT from (MAIN_MENU_X, MAIN_MENU_Y), each framed by
 * four lines from gMenuLines[MAIN_FRAME_LINES] */
#define MAIN_MENU_X 0x32
#define MAIN_MENU_Y 0x14
#define MAIN_ROW_HEIGHT 16
#define MAIN_FRAME_LINES 112

/* Centre of the item panel (screen coordinates from the centre): map images, sliders */
#define PANEL_X (-0x39)
#define PANEL_Y (-5)

#define GAMMA_LEVELS 31
#define MAP_MARKERS 8 /* objective markers on the map */
#define MAP_NONE 0xFF  /* MapLocation.map: not on any map */
#define BACKGROUND_QUADS 15
#define MENU_POLYS 31     /* gMenuPolys */
#define HIGHLIGHT_POLY 30 /* gMenuPolys[]: the highlight box */
#define MENU_LINES 132    /* gMenuLines */

/* InterfaceSetMode modes */
#define IFACE_MODE_OFF 0
#define IFACE_MODE_HUD 1
#define IFACE_MODE_MENU 4

/* Weapon ids (gWeaponInfo) */
#define WEAPON_GLOCK_SILENCED 1 /* GLOKSIL: first in the selection order */
#define WEAPON_DEVICE 24        /* DEVICE.ZZZ */

/* Display characters / sprites allocated by MenuOpen */
#define ITEM_CHARS 300
#define MAIN_MENU_CHARS 37
#define HELP_CHARS 25
#define MENU_SPRITES 16 /* map images, or weapon icons */
#define WORK_BUFFER_SIZE 0xF000
#define WEAPON_COUNT 26 /* weapon ids; WEAPDESC.TXT has a description for each */

/* SysHalt mode: back to the title screen */
#define HALT_TO_TITLE 5

/* Levels (gSysInfo.level; the order of mLevelTitles) */
#define LEVEL_CATACOMBS 13
#define LEVEL_COUNT 19

/* CAS (character animation) states of the player */
#define CAS_DEAD 6
#define CAS_HANGING 8

/* Volume tests: SFX block sound 0, a voice-over XA; the next one may play this many ticks
 * later (bits 26-30 of the silenced pistol's gWeaponInfo word 0x14: maybe its sound's length) */
#define SOUND_BLOCK_SFX 1
#define XA_VOICE_TEST 0xD0
#define TEST_SOUND_TICKS (gWeaponInfo[WEAPON_GLOCK_SILENCED].fireDelay)
#define MAX_VOLUME 0x7F

/* EGSDeviceControllerVibrate commands, and its result */
#define VIBRATE_STOP 2
#define VIBRATE_ENABLE 3
#define VIBRATE_DISABLE 4 /* and stop */
#define VIBRATE_QUERY 5
#define VIBRATE_ENABLED 7 /* else 6 */

/* MenuItem.count of an on/off row: label, "on", "off" */
#define TOGGLE_ITEM 3

/* Menu sounds: SysPlaySong(SOUND_BLOCK_MENU, MENU_SOUND_...) */
#define SOUND_BLOCK_MENU 5
#define MENU_SOUND_SWITCH 1
#define MENU_SOUND_MOVE 2

/* Packs a map position into the two s16 halves of a screen xy word. */
#define MAP_XY(x, y) (((x) & 0xFFFF) | ((y) << 16))

/* color plus primitive code, as one word */
#define setColorCode(p, c) (*(u32 *)&(p)->r = (c))


/* The highlight rectangle words hold two s16 halves (x, y; 10.6 fixed point) */
#define XY(v) (*(ScreenPos *)&(v))
/* Moves cur a quarter of the way to target, snapping once within half a step */
#define HILITE_STEP(cur, target, step)          \
    if (ABS((step) / 2) < ABS((target) - (cur))) { \
        (cur) += (step);                          \
    } else {                                      \
        (cur) = (target);                         \
    }

/* Objective index of a map-menu row (each objective row has two text ids) */
#define OBJECTIVE_INDEX(row) ((mListItems[row].textIds - &mTextIds.item[1]) / 2)
#define MAP_LOCATION(row) \
    ((row) != 0 ? &mObjectiveMapLocations[gSysInfo.level][OBJECTIVE_INDEX(row)] : &mPlayerMapLocation)
#define OBJECTIVE_ON_MAP(row) (gObjectives != NULL && (gObjectives->unk1C & (1 << OBJECTIVE_INDEX(row))))

/* 20.12 fixed point to int, rounding toward zero */
#define FIXED_INT(x) ((x) < 0 ? -(-(x) >> 12) : (x) >> 12)

/* libgpu-style semi-transparency bit in a primitive's code byte */
#define setSemiTrans(p, abe) ((abe) ? ((p)->code |= 2) : ((p)->code &= ~2))

typedef struct {
    s16 x, y, w, h;
} RECT;

typedef struct {
    s16 x, y;
} ScreenPos;

/* libgs GsIMAGE */
typedef struct {
    /* 0x00 */ u32 pmode;
    /* 0x04 */ s16 px, py;
    /* 0x08 */ u16 pw, ph;
    /* 0x0C */ u32 *pixel;
    /* 0x10 */ s16 cx, cy;
    /* 0x14 */ u16 cw, ch;
    /* 0x18 */ u32 *clut;
} GsIMAGE;

typedef struct {
    /* 0x00 */ u32 *tim;
    /* 0x04 */ void *slot;
    /* 0x08 */ u8 animated;
    /* 0x09 */ u8 loaded;
    /* 0x0C */ GsIMAGE image;
    /* 0x28 */ s32 unk28;
} EGSTexture;

/* Flat line built by EGSDisplayBuildLineF (0x18 bytes) */
typedef struct MenuLine {
    /* 0x00 */ s32 data; /* nonzero while in the display list */
    /* 0x04 */ s32 z;
    /* 0x08 */ u32 tag;
    /* 0x0C */ u8 r, g, b, code; /* written as one word by setColorCode */
    /* 0x10 */ s16 x0, y0;
    /* 0x14 */ s16 x1, y1;
} MenuLine;

/* Flat quad built by EGSDisplayBuildPoly4F (0x24 bytes) */
typedef struct MenuQuad {
    /* 0x00 */ s32 data;
    /* 0x04 */ s32 z;
    /* 0x08 */ u32 tag;
    /* 0x0C */ u8 r, g, b, code; /* written as one word by setColorCode */
    /* 0x10 */ s16 x0, y0;
    /* 0x14 */ s16 x1, y1;
    /* 0x18 */ s16 x2, y2;
    /* 0x1C */ s16 x3, y3;
    /* 0x20 */ s32 unk20;
} MenuQuad;

/* A slider/frame on screen: two lines and two quads */
typedef struct MenuBox {
    /* 0x00 */ MenuLine lines[2];
    /* 0x30 */ MenuQuad quads[2];
} MenuBox; /* size 0x78 */

typedef struct MenuQuadPair {
    MenuQuad q[2];
} MenuQuadPair;

/* One menu line: a label plus (count - 1) option strings, each with its text id */
typedef struct MenuItem {
    /* 0x00 */ s32 count;
    /* 0x04 */ char **strings;
    /* 0x08 */ u16 *textIds;
} MenuItem; /* size 0xC */

/* A file extension, copied as one 4-byte block */
typedef struct FileExt {
    char s[4];
} FileExt;

typedef struct MenuStackEntry {
    u8 menu;
    u8 cursor;
} MenuStackEntry;

/* Mission briefing text of the current level */
typedef struct Briefings {
    /* 0x00 */ char *names[3];
    /* 0x0C */ s32 count; /* pages */
    /* 0x10 */ char **texts;
} Briefings;


/* One displayed character / icon: a GsSPRITE plus two words (0x2C bytes, see text.c) */
typedef struct TextChar {
    /* 0x00 */ u32 attribute;
    /* 0x04 */ s16 x, y;
    /* 0x08 */ u16 w, h;
    /* 0x0C */ u16 tpage;
    /* 0x0E */ u8 u, v;
    /* 0x10 */ s16 cx, cy;
    /* 0x14 */ u8 r, g, b, pad17;
    /* 0x18 */ s16 mx, my;
    /* 0x1C */ s16 scalex, scaley;
    /* 0x20 */ s32 rotate;
    /* 0x24 */ s32 pri;         /* OT depth */
    /* 0x28 */ EGSListNode *node; /* display list node, NULL while not displayed */
} TextChar;

/* The EGS display camera (egsdisp.c's EGSCamera, 0xF4 bytes): the members used here */
typedef struct EGSCamera {
    /* 0x00 */ EGSFrame *frame;
    /* 0x04 */ u16 projection;
    /* 0x06 */ u16 flags; /* CAMERA_DISPLAYED */
    /* 0x08 */ u8 unk08[0x88];
    /* 0x90 */ EGSListNode *sprites;
} EGSCamera;

#define CAMERA_DISPLAYED 1

/* What MenuOpen allocates from the display packet area: MenuChars, the work buffer
 * (WORK_BUFFER_SIZE), MenuPrims */
typedef struct MenuChars {
    /* 0x0000 */ TextChar item[ITEM_CHARS];
    /* 0x3390 */ TextChar mainMenu[MAIN_MENU_CHARS];
    /* 0x39EC */ TextChar help[HELP_CHARS];
    /* 0x3E38 */ TextChar sprites[MENU_SPRITES];
} MenuChars; /* size 0x40F8 */

typedef struct MenuPrims {
    /* 0x0000 */ u32 savedClut[0x80];
    /* 0x0200 */ MenuQuad background[BACKGROUND_QUADS];
    /* 0x041C */ MenuQuad mapArrow[2];
    /* 0x0464 */ MenuQuad polys[MENU_POLYS];
    /* 0x08C0 */ MenuQuadPair mapMarkers[MAP_MARKERS];
    /* 0x0B00 */ MenuLine lines[MENU_LINES];
    /* 0x1760 */ u8 unused[0x800];
} MenuPrims; /* size 0x1F60 */

/* Pad state from EGSDeviceControllerRead (main.c's PadState) */
typedef struct PadState {
    /* 0x0 */ u8 status; /* PAD_NONE: no pad */
    /* 0x1 */ u8 unk1[3];
    /* 0x4 */ u16 buttons;
} PadState;

/* Where an objective (or the player) is drawn on the level map */
typedef struct MapLocation {
    /* 0x00 */ u8 unk00;
    /* 0x01 */ u8 map; /* map icon index, 0xFF: not on any map */
    /* 0x02 */ s8 x;
    /* 0x03 */ s8 y;
} MapLocation;

/* "bin/menu.c" (the asserts here don't use the usual "s/..." path), defined below */
#define ASSERT_MENU(cond, line) if (!(cond)) EGSDebugAssert(1, 0, (char *)mSourceFile, line)

/* The 0xF000-byte work buffer is reused: slider boxes, or the weapon description strings */
#define MENU_BOXES ((MenuBox *)mWorkBuffer)
#define MENU_STRINGS ((char **)mWorkBuffer)

/* main.exe */
extern s32 gAmbientLight;
extern ScreenPos POSITION;
extern EGSCamera gCameraArray[];
extern MenuLine *gMenuLines;
extern MenuQuad *gMenuPolys;
extern Briefings *gBriefings;
void SysChangeLevel(u32 level);
void InterfaceSetMode(s32 mode);
void TextSetStringIntensity(u16 str, s32 r, s32 g, s32 b);
u16 TextAddString(u8 window, char *str, s32 ticks, TextChar *chars);
s32 TextStringLength(u16 str, s32 all);
void TextRemoveString(u16 str);
s32 TextRemoveWindow(u8 window);
s32 TextRemoveWindowNow(u8 window);
void InterfacePlaceQuad(MenuQuad *quad, s32 xy, s32 arg2, s32 arg3);
void EGSDisplayAddPoly(void *window, void *poly);
void EGSDisplayDeletePoly(void *window, void *poly);
void EGSDisplayDeleteSprite(void *window, TextChar *sprite);
void LoadImage(RECT *rect, u32 *p);
void StoreImage(RECT *rect, u32 *p);
void WeaponSelect(Gobj *obj, s32 weapon, s32 arg2);
u8 LevelZoom(s32 arg0);
void TextSetWindowColor(u8 window, s32 r, s32 g, s32 b);
void TextSetWindowMini(u8 window, s32 on);
s32 ratan2(s32 y, s32 x);
void *EGSDisplayPacketAreaMalloc(u32 size);
s32 LevelGetMenuHogHeader(void);
void InterfaceBuildMenuBackgroundPolys(MenuQuad *polys);
void TextSpriteInitialize(TextChar *chars, s32 count);
u8 TextAddWindow(s32 x, s32 y, s32 w, s32 h);
void TextSetStringSpeed(u16 str, s32 speed);
void OpenHogForStreaming(char *path, s32 header);
s32 EGSTextureCreate(EGSTexture *tex);
s32 EGSTextureCreateSprite(EGSTexture *tex, TextChar *sprite, s16 x, s16 y, s16 w, u16 h);
s32 EGSTextureLoad(EGSTexture *tex);
void TextActivateAllWindows(s32 on);
void EGSDisplayPacketAreaFree(void);
s32 rcos(s32 a);
u16 TextAddPersistentString(char *str, TextChar *chars, s16 x, s16 y);
s32 LevelDoEOL(u8 force);
void CASReset(s16 id);
void CatacombRescueCheatZoomPoint(void); /* level overlay (CATACOMB) */
void EGSDisplayAddSprite(void *window, TextChar *sprite);
void TextAddStringMulti(u8 window, s32 count, char **strs, s32 ticks, TextChar *chars, u16 *ids);
void WeaponMakeRoundsString(u16 str, s32 weapon);
u16 TextReplaceString(u16 str, char *text);
void TextSetStringJustification(u16 str, s32 just);
RECT *TextStringRect(u16 str, s32 all);
void InterfaceAnimate(void);
void EGSDisplayBuildLineF(MenuLine *line, s32 color, s32 xy0, s32 xy1);
void EGSDisplayBuildPoly4F(MenuQuad *quad, s32 color, s32 xy0, s32 xy1, s32 xy2, s32 xy3);
void EGSDisplayBuildPoly4G(MenuQuad *quad, s32 c0, s32 xy0, s32 xy1, s32 xy2, s32 xy3, s32 c1, s32 c2, s32 c3);
s32 StreamHogBlock(char *name, void *dst, u32 size, s32 tag, void (*done)());
void EGSDeviceControllerRead(PadState **pad, s32 port);
void JoystickSetFlightControls(u8 enable);

/* The game view (display camera 0) behind the menu.  Through a pointer, the flags
 * access keeps its constant address (gCameraArray[0].flags gets it cse'd into a register). */
static inline void MenuShowGameView(void) {
    EGSCamera *camera = gCameraArray;

    camera->flags |= CAMERA_DISPLAYED;
}

static inline void MenuHideGameView(void) {
    EGSCamera *camera = gCameraArray;

    camera->flags &= ~CAMERA_DISPLAYED;
}

/* this file */
s32 MapLocateSubway(s32 map, VECTOR32 *pos, u32 *xy);
s32 MapLocatePark(s32 map, VECTOR32 *pos, u32 *xy);
s32 MapLocateMuseum(s32 map, VECTOR32 *pos, u32 *xy);
s32 MapLocateMuseum2(s32 map, VECTOR32 *pos, u32 *xy);
s32 MapLocateBaseExt(s32 map, VECTOR32 *pos, u32 *xy);
s32 MapLocateChurch(s32 map, VECTOR32 *pos, u32 *xy);
s32 MapLocateChurch2(s32 map, VECTOR32 *pos, u32 *xy);
s32 MapLocateWhouse(s32 map, VECTOR32 *pos, u32 *xy);
s32 MapLocateInWhouse(s32 map, VECTOR32 *pos, u32 *xy);
s32 MapLocateSilo(s32 map, VECTOR32 *pos, u32 *xy);
void MenuMapPulseMarkers(void);
void MenuSetHelp(s32 help);
void MenuSetHighlight(s32 x, s32 y, s32 w, s32 h);
void MenuSwitch(s32 menu);
void MenuPush(s32 menu);
void MenuPop(void);
void MenuQuitGame(void);
void MenuRestartCheckpoint(void);
void MenuRestartMission(void);
void MenuDialog(char *msg, u32 type, s32 cursor, void (*done)());
void MenuSetToggleColors(MenuItem *item, s32 on, s32 enabled);
void MenuSliderBuild(MenuBox *box, s32 y, s32 width, s32 value);
void MenuSliderSelect(MenuBox *box, s32 selected);
void MenuSliderSetValue(MenuBox *box, s32 value);
void MenuSliderRemove(MenuBox *box);
void MenuSaveClut(EGSTexture *tex);
void MenuMainSelect(void);
void MenuBriefingSelect(void);
void MenuCheatsSelect(void);
void MenuOptionsSelect(void);
void MenuLevelsSelect(void);
void MenuSettingsSelect(void);
void MenuWeaponEquip(s32 accepted);
void MenuWeaponsSelect(void);
void MenuDialogSelect(void);
void MenuGammaSelect(void);
void MenuCenteringSelect(void);
void MenuListMove(s32 cursor);
void MenuMainMove(s32 cursor);
void MenuObjectivesMove(s32 cursor);
void MenuBriefingPage(s32 page);
void MenuDialogMove(s32 cursor);
void MenuMapMove(s32 cursor);
void MenuGammaMove(s32 cursor);
void MenuCenteringMove(s32 cursor);
void MenuWeaponsMove(s32 cursor);
void MenuSettingsLeave(void);
void MenuMapLeave(void);
void MenuGammaLeave(void);
void MenuCenteringLeave(void);
s32 MenuCheatFlags(void);
void MenuCheatsMove(s32 cursor);
s32 MenuCheatOn(void);
s32 MenuCheatOff(void);
void MenuSettingsMove(s32 cursor);
void MenuSoundTestDone(); /* display interrupt callback; also called with an argument */
void MenuSfxTest(void);
void MenuMusicTest(void);
void MenuVoiceTest(void);
void MenuVolumeAdjust(s32 delta);
s32 MenuSettingsChange(s32 delta);
void MenuControllerMove(s32 cursor);
u32 MenuControllerPreset(void);
s32 MenuControllerChanged(void);
void MenuControllerInput(u16 pressed);
void MenuInput(void);
void MenuWeaponStreamDone(u32 tag);
void MenuWeaponsBuild(void);
void MenuMapBuild(void);
void MenuObjectivesBuild(void);
void MenuParametersBuild(void);
void MenuBriefingBuild(void);
void MenuCenteringBuild(void);
void MenuCheatsBuilt(void);
void MenuSettingsBuilt(void);
void MenuLevelsBuild(void);
void MenuControllerBuilt(void);
void MenuGammaBuilt(void);
void MenuHighlightUpdate(void);
void MenuOpen(void);
void MenuReset(void);
void MenuClose(void);
void MenuBuild(void);

/* .rdata starts with "" (word padded) and an unused {1, 1, 1, 0}: one object here */
static const s32 mEmptyString[5] = {0, 1, 1, 1, 0};

/* .bss */
static struct {
    u16 item[MENU_TEXT_IDS]; /* the menu items' strings (MenuItem.textIds point in here) */
    u16 status;   /* map status line or centering help */
} mTextIds;
static TextChar *mMainMenuChars; /* [MAIN_MENU_CHARS] */
static TextChar *mItemChars;     /* [ITEM_CHARS], the item window's text */
static TextChar *mHelpChars;     /* [HELP_CHARS] */
static s32 mHogFile;             /* MENU.HOG, opened for streaming */
static void *mWorkBuffer;        /* [WORK_BUFFER_SIZE]: TIM loads, slider boxes or weapon descriptions */
static RECT mSavedClutRect;      /* the CLUT the menu images overwrite, */
static u32 *mSavedClut;          /* and its saved contents */
static s32 mMenuHogHeader;
/* The highlight box (words of two s16, 10.6 fixed point): target, current, step per frame
 * and remaining distance (zero: start a new move) */
static s32 mHighlightPos;
static s32 mHighlightSize;
static s32 mHighlightCurPos;
static s32 mHighlightCurSize;
static s32 mHighlightPosStep;
static s32 mHighlightSizeStep;
static s32 mHighlightPosDelta;
static s32 mHighlightSizeDelta;
static s32 mUnused[4]; /* never referenced */
static MenuQuad *mMapArrow;        /* [2] the player's arrow and its outline */
static MenuQuadPair *mMapMarkers;  /* [8] objective markers */
static MenuQuad *mBackground;      /* [15] backdrop; [0] covers the screen */
static u16 mMainMenuTextIds[MAIN_ROWS];
static MenuStackEntry mMenuStack[MENU_STACK_SIZE];
/* commons */
u8 mSfxSampleCanBePlayedAgain; /* volume test sounds: set again by MenuSoundTestDone */
s32 mIncomingInterfaceMode;
MapLocation mPlayerMapLocation;
TextChar *mMap; /* [MENU_SPRITES] map images or weapon icons */

/* .data (and the level map tables in .rdata) */
static char *mMainMenuStrings[5] = { /* main menu */
    "Map\n",
    "Objectives\n",
    "Parameters\n",
    "Weapons\n",
    "Options\n",
};
static char *mOptionsStrings[7] = { /* options menu */
    "Review Briefing",
    "Restart Mission",
    "Restart At Last Checkpoint",
    "Select Previous Mission",
    "Game Settings",
    "Quit Game",
    "Cheats",
};
static char *mCheatsStrings[23] = { /* debug menu */
    "Select Level",
    "Invincibility",
    " on",
    " off",
    "Toggle CObj drawing",
    "Resurrect Gabriel",
    "Debug Display",
    " on",
    " off",
    "Lots o' Bullets",
    "Poly Debug",
    " on",
    " off",
    "Invisible",
    " on",
    " off",
    "To first zoom point",
    "End Level",
    "Save Game",
    "NPCs on Radar",
    " on",
    " off",
    "Complete Objectives",
};
static char *mLevelTitles[19] = { /* level names */
    "Subway District",
    "Destroyed Subway",
    "Tunnel Chase",
    "Washington Park",
    "Freedom Memorial",
    "Expo Center Hunt",
    "Expo Center Search",
    "Terrorist Base",
    "Base Bunker",
    "Base Radar Tower",
    "Base Escape",
    "Secret Prison Top",
    "Secret Prison Bottom",
    "Catacombs",
    "Warehouse District",
    "Warehouse 76",
    "Mining Tunnels",
    "Silo Access Tunnels",
    "Missile Silo",
};
static char *mSettingsStrings[9] = { /* sound menu */
    "Sound FX\n",
    "Music\n",
    "Voice-over\n",
    "Controller",
    "Gamma Level",
    "\nInterface\t",
    "on ",
    "off",
    "Screen Centering",
};
static char *mControllerStrings[30] = { /* controller menu */
    "   Aim\t\t\t\t  ",
    "?",
    "   Use\t\t\t\t  ",
    "?",
    "   Target Lock\t\t  ",
    "?",
    "   Strafe Left\t\t  ",
    "?",
    "   Strafe Right\t\t  ",
    "?",
    "   Roll\t\t\t\t  ",
    "?",
    "   Kneel\t\t\t\t  ",
    "?",
    "   Shoot\t\t\t\t  ",
    "?",
    "   Change Weapon\t  ",
    "?",
    "   Cancel   ",
    "Accept   ",
    "Reset",
    "Vibration\t",
    "on ",
    "off",
    "Invert Aim\t",
    "yes ",
    "no",
    "\nController Configuration:",
    "Preset config\t",
    "zzzzzzzzz",
};
static char *mGammaString = "Adjust game lighting levels by moving bar up or down"; /* brightness help */
static char *mCurrentLocationString = "Current Location"; /* "you" row text */
static char *mYesNoStrings[2] = {
    "\nNo\t",
    "Yes",
};
static char *mHelpStrings[10] = { /* help line per mode */
    "%x select\t%t exit menu",
    "%x select\t%t back",
    "%t back",
    "%x next\t%t back",
    "Press new button for action",
    "%x accept\t%t cancel",
    "Press %x to continue",
    "%x equip\t%t back",
    "%x select",
    "%t exit menu",
};
static char *mNoneString = "  none"; /* "no objectives" */
static char *mHangingString = "Cannot change weapons while hanging";
static char *mNoControllerString = "Controller missing.\n\nPlease reinsert controller into controller port 1 and press the START button to continue"; /* "no controller" */
static char *mQuitPrompt = "Do you really want to abort this game?"; /* quit prompt */
static char *mRestartMissionPrompt = "Do you really want to restart this mission?"; /* restart-from-start prompt */
static char *mRestartCheckpointPrompt = "Do you really want to restart at the last checkpoint?"; /* restart prompt */
static char *mObjectivesHeading = "Mission Objectives:";
static char *mCompletedObjectivesHeading = "\nCompleted Objectives:";
static char *mFailedObjectivesHeading = "\nFailed Objectives:";
static char *mParametersHeading = "Mission Parameters:"; /* objectives heading */
static char *mFailedParametersHeading = "\nFailed Parameters:"; /* completed heading */
static char *mNoMapDataString = "No Reconnaissance\nData Available"; /* map: "you are here" */
static char *mLocationUnknownString = "Location Unknown"; /* map: objective location */
static char *mCenteringString = "Use D-Pad to center the image.\n\nHit %x to save  %t to Cancel";
static char *mControllerPresetNames[3] = { /* controller configuration names */
    "Standard",
    "Alternate",
    "Custom",
};
static char *mAmmoStrings[2] = {
    "Ammo: ",
    "../...",
};
static u8 mItemWindow = TEXT_WINDOW_NONE;     /* the current menu's items */
static u8 mMainMenuWindow = TEXT_WINDOW_NONE; /* the main menu column */
static u8 mHelpWindow = TEXT_WINDOW_NONE;     /* help line at the bottom */
static u8 mMiniWindow = TEXT_WINDOW_NONE;     /* small text: weapon rounds, map rows */
static s32 mCursor = 0; /* selected row, or the value being adjusted (gamma; the saved POSITION while centering) */
static s32 mBuildFrom = 0; /* first item whose text still has to be added */
static s32 mImagesMenu = -1; /* menu whose images (map or weapon TIMs) are in VRAM, -1: none */
/* Items of the menus built at run time (weapons, map, objectives, parameters, briefing) */
static MenuItem mListItems[13] = {
    {1, 0, mTextIds.item},
    {1, 0, &mTextIds.item[3]},
    {1, 0, &mTextIds.item[6]},
    {1, 0, &mTextIds.item[9]},
    {1, 0, &mTextIds.item[12]},
    {1, 0, &mTextIds.item[15]},
    {1, 0, &mTextIds.item[18]},
    {1, 0, &mTextIds.item[21]},
    {1, 0, &mTextIds.item[24]},
    {1, 0, &mTextIds.item[27]},
    {1, 0, &mTextIds.item[30]},
    {1, 0, &mTextIds.item[33]},
    {1, 0, &mTextIds.item[34]},
};
static MenuItem mMainMenuItems[MAIN_ROWS] = {
    {1, mMainMenuStrings, mMainMenuTextIds},
    {1, &mMainMenuStrings[1], &mMainMenuTextIds[1]},
    {1, &mMainMenuStrings[2], &mMainMenuTextIds[2]},
    {1, &mMainMenuStrings[3], &mMainMenuTextIds[3]},
    {1, &mMainMenuStrings[4], &mMainMenuTextIds[4]},
};
static MenuItem mOptionsItems[7] = {
    {1, mOptionsStrings, mTextIds.item},
    {1, &mOptionsStrings[1], &mTextIds.item[1]},
    {1, &mOptionsStrings[2], &mTextIds.item[2]},
    {1, &mOptionsStrings[3], &mTextIds.item[3]},
    {1, &mOptionsStrings[4], &mTextIds.item[4]},
    {1, &mOptionsStrings[5], &mTextIds.item[5]},
    {1, &mOptionsStrings[6], &mTextIds.item[6]},
};
static MenuItem mGammaItems[1] = {
    {1, &mGammaString, mTextIds.item},
};
static MenuItem mCheatsItems[CHEAT_ROWS] = {
    {1, mCheatsStrings, mTextIds.item},
    {1, &mCheatsStrings[16], &mTextIds.item[1]},
    {1, &mCheatsStrings[22], &mTextIds.item[22]},
    {3, &mCheatsStrings[1], &mTextIds.item[2]},
    {1, &mCheatsStrings[4], &mTextIds.item[5]},
    {1, &mCheatsStrings[5], &mTextIds.item[6]},
    {3, &mCheatsStrings[6], &mTextIds.item[7]},
    {1, &mCheatsStrings[9], &mTextIds.item[10]},
    {3, &mCheatsStrings[10], &mTextIds.item[11]},
    {3, &mCheatsStrings[19], &mTextIds.item[19]},
    {3, &mCheatsStrings[13], &mTextIds.item[14]},
    {1, &mCheatsStrings[17], &mTextIds.item[18]},
};
static MenuItem mLevelsItems[LEVEL_COUNT] = {
    {1, mLevelTitles, mTextIds.item},
    {1, &mLevelTitles[1], &mTextIds.item[1]},
    {1, &mLevelTitles[2], &mTextIds.item[2]},
    {1, &mLevelTitles[3], &mTextIds.item[3]},
    {1, &mLevelTitles[4], &mTextIds.item[4]},
    {1, &mLevelTitles[5], &mTextIds.item[5]},
    {1, &mLevelTitles[6], &mTextIds.item[6]},
    {1, &mLevelTitles[7], &mTextIds.item[7]},
    {1, &mLevelTitles[8], &mTextIds.item[8]},
    {1, &mLevelTitles[9], &mTextIds.item[9]},
    {1, &mLevelTitles[10], &mTextIds.item[10]},
    {1, &mLevelTitles[11], &mTextIds.item[11]},
    {1, &mLevelTitles[12], &mTextIds.item[12]},
    {1, &mLevelTitles[13], &mTextIds.item[13]},
    {1, &mLevelTitles[14], &mTextIds.item[14]},
    {1, &mLevelTitles[15], &mTextIds.item[15]},
    {1, &mLevelTitles[16], &mTextIds.item[16]},
    {1, &mLevelTitles[17], &mTextIds.item[17]},
    {1, &mLevelTitles[18], &mTextIds.item[18]},
};
static MenuItem mSettingsItems[7] = {
    {1, mSettingsStrings, mTextIds.item},
    {1, &mSettingsStrings[1], &mTextIds.item[1]},
    {1, &mSettingsStrings[2], &mTextIds.item[2]},
    {3, &mSettingsStrings[5], &mTextIds.item[5]},
    {1, &mSettingsStrings[4], &mTextIds.item[4]},
    {1, &mSettingsStrings[8], &mTextIds.item[8]},
    {1, &mSettingsStrings[3], &mTextIds.item[3]},
};
static s8 mArrowShapes[8][6] = {6, 0, -3, 3, -3, -3, 4, 4, -4, 0, 0, -5, -1, 6, -4, -4, 3, -3, -5, 4, 0, -6, 5, 0, -6, 0, 3, -3, 3, 3, -5, -5, 6, 0, 0, 4, -1, -6, 3, 3, -4, 4, 5, -5, 0, 3, -5, 0}; /* player arrow shape per direction */
const MapLocation mSubwayMapLocations[5] = {{0, 0, 1, -84}, {1, 0, 48, 83}, {2, 0, -17, -67}, {3, 1, -11, 3}, {4, 1, 28, -14}};
const MapLocation mSubway2MapLocations[3] = {{0, 255, 0, 0}, {1, 1, -19, -12}, {2, 1, -32, -78}};
const MapLocation mParkMapLocations[5] = {{0, 255, 0, 0}, {1, 0, 31, -8}, {2, 0, 14, -24}, {3, 0, 13, -44}, {4, 0, 15, -85}};
const MapLocation mBaseExtMapLocations[6] = {{0, 255, 0, 0}, {1, 255, 0, 0}, {2, 0, 70, 37}, {3, 0, 39, 8}, {4, 255, 0, 0}, {5, 0, -12, -46}};
const MapLocation mMuseumMapLocations[4] = {{0, 0, 8, -34}, {1, 255, 0, 0}, {2, 0, 27, 69}, {3, 255, 0, 0}};
const MapLocation mMuseum2MapLocations[4] = {{0, 255, 0, 0}, {1, 255, 0, 0}, {2, 255, 0, 0}, {2, 0, -47, 62}};
const MapLocation mChurch2MapLocations[3] = {{0, 255, 0, 0}, {1, 255, 0, 0}, {2, 0, 23, -41}};
const MapLocation mWhouseMapLocations[4] = {{0, 255, 0, 0}, {1, 255, 0, 0}, {2, 255, 0, 0}, {3, 0, 28, 0}};
const MapLocation mSiloMapLocations[6] = {{0, 255, 0, 0}, {1, 255, 0, 0}, {2, 0, 6, 56}, {3, 0, 54, 42}, {4, 0, 54, 42}, {5, 255, 0, 0}};
const MapLocation *mObjectiveMapLocations[19] = {
    mSubwayMapLocations, mSubway2MapLocations, 0, mParkMapLocations, mParkMapLocations,
    mMuseumMapLocations, mMuseum2MapLocations, mBaseExtMapLocations, 0, 0,
    mBaseExtMapLocations, 0, 0, 0, mWhouseMapLocations, 0, 0, 0, mSiloMapLocations,
};
typedef s32 (*MapLocator)(s32 map, VECTOR32 *pos, u32 *xy);
static MapLocator mMapLocators[LEVEL_COUNT] = {
    MapLocateSubway,   MapLocateSubway,   0,
    MapLocatePark,     MapLocatePark,     MapLocateMuseum,
    MapLocateMuseum2,  MapLocateBaseExt,  0,
    0,                             MapLocateBaseExt,  MapLocateChurch,
    MapLocateChurch2,  0,                             MapLocateWhouse,
    MapLocateInWhouse, 0,                             0,
    MapLocateSilo,
};
static char *mObjectiveRows[8][2] = { /* objective rows: bullet, text */
    {"- ", 0},
    {"- ", 0},
    {"- ", 0},
    {"- ", 0},
    {"- ", 0},
    {"- ", 0},
    {"- ", 0},
    {"- ", 0},
};
static MenuItem mControllerItems[CONTROL_ROWS] = {
    {3, &mControllerStrings[21], &mTextIds.item[21]},
    {3, &mControllerStrings[24], &mTextIds.item[24]},
    {2, &mControllerStrings[28], &mTextIds.item[28]},
    {1, &mControllerStrings[27], &mTextIds.item[27]},
    {2, mControllerStrings, mTextIds.item},
    {2, &mControllerStrings[2], &mTextIds.item[2]},
    {2, &mControllerStrings[4], &mTextIds.item[4]},
    {2, &mControllerStrings[6], &mTextIds.item[6]},
    {2, &mControllerStrings[8], &mTextIds.item[8]},
    {2, &mControllerStrings[10], &mTextIds.item[10]},
    {2, &mControllerStrings[12], &mTextIds.item[12]},
    {2, &mControllerStrings[14], &mTextIds.item[14]},
    {2, &mControllerStrings[16], &mTextIds.item[16]},
    {3, &mControllerStrings[18], &mTextIds.item[18]},
};
static char *mDialogMessage = 0;
static MenuItem mDialogItems[1] = {
    {1, &mDialogMessage, mTextIds.item},
};
static s32 mDialogChoiceCount = 0;
static char **mDialogChoices = 0;
static u16 *mDialogChoiceIds = &mTextIds.item[1];
static u32 mDialogType = 0;
static void (*mDialogCallback)() = 0; /* called with 1 when the dialog is accepted */
static u32 mOpenTick = -1;  /* tick the menu opened at; -1: closed */
static u32 mBuildTick = -1; /* tick the current menu's text is added at */
static u8 mSubmenus[MAIN_ROWS] = {MENU_MAP, MENU_OBJECTIVES, MENU_PARAMETERS, MENU_WEAPONS, MENU_OPTIONS};
static s32 mMenu = 0;
static u8 mMenuDepth = 0;
static MenuItem *mItems = 0; /* items of mMenu */
static u8 mItemCounts[MENU_COUNT] = {MAIN_ROWS, CHEAT_ROWS, LEVEL_COUNT, 7, CONTROL_ROWS, 7, 2, 0, 0, 1, 0, 0, 0, 0};
static MenuItem *mMenuItems[MENU_COUNT] = {
    mMainMenuItems, mCheatsItems, mLevelsItems, mSettingsItems, mControllerItems, mOptionsItems, mDialogItems,
    mListItems, mListItems, mGammaItems, mListItems, mListItems, mListItems, 0,
};
static void (*mSelectHandlers[MENU_COUNT])(void) = { /* cross pressed */
    MenuMainSelect, MenuCheatsSelect, MenuLevelsSelect, MenuSettingsSelect, 0, MenuOptionsSelect,
    MenuDialogSelect, MenuWeaponsSelect, 0, MenuGammaSelect, 0, 0, MenuBriefingSelect, MenuCenteringSelect,
};
static void (*mBuildHandlers[MENU_COUNT])(void) = { /* before the item text is added */
    0, 0, MenuLevelsBuild, 0, 0, 0, 0, MenuWeaponsBuild, MenuMapBuild, 0, MenuObjectivesBuild,
    MenuParametersBuild, MenuBriefingBuild, MenuCenteringBuild,
};
static void (*mBuiltHandlers[MENU_COUNT])(void) = { /* after */
    0, MenuCheatsBuilt, 0, MenuSettingsBuilt, MenuControllerBuilt, 0, 0, 0, 0, MenuGammaBuilt, 0, 0, 0,
    0,
};
static void (*mLeaveHandlers[MENU_COUNT])(void) = {
    0, 0, 0, MenuSettingsLeave, 0, 0, 0, 0, MenuMapLeave, MenuGammaLeave, 0, 0, 0,
    MenuCenteringLeave,
};
static s32 mHelp = HELP_NONE;
/* The controller menu's mapping being edited: action per button, as gJoyMap; 0xFF: none */
static u8 mJoyMap[JOY_MAPPED_BUTTONS] = {255, 255, 255, 255, 255, 255, 255, 255, 255};
static u8 mJoyPresets[2][JOY_MAPPED_BUTTONS] = { /* PRESET_STANDARD, PRESET_ALTERNATE */
    {3, 4, 0, 2, 1, 5, 6, 7, 8},
    {1, 2, 7, 6, 5, 4, 0, 3, 8},
};
static u32 mConfirmChoice = 0; /* CONFIRM_ */
/* Pad auto-repeat */
static s32 mRepeatDir = 0; /* MENU_DIR_ being repeated */
static u16 mRepeatButtons = (1 << PAD_START) | (1 << PAD_CROSS); /* buttons held; 0xFFFF: no pad */
static u16 mRepeatTicks = 0; /* reads since the last repeat */
static u16 mRepeatCount = 0; /* repeats so far */
static u16 mRepeatDelay = 4; /* reads between repeats */
static u16 mValueStep = 1;   /* slider step, grows while held */

/* Move handlers: called with the new cursor (or MENU_CURSOR_NONE) */
static void (*const mMoveHandlers[MENU_COUNT])(s32 cursor) = {
    MenuMainMove, MenuCheatsMove, MenuListMove, MenuSettingsMove, MenuControllerMove, MenuListMove, MenuDialogMove,
    MenuWeaponsMove, MenuMapMove, MenuGammaMove, MenuObjectivesMove, MenuObjectivesMove, MenuBriefingPage,
    MenuCenteringMove,
};
/* the asserts' file name (the original source path, not the usual "s/...") */
static const char mSourceFile[] = "bin/menu.c";

/* Stops the volume test sounds (and pauses the music). */
void iMenuVolumeMusicStop(void) {
    SysPauseSound(1);
    SysStopSong(SOUND_BLOCK_SFX, 0);
    if (SysSoundIsXAPlaying()) {
        SysStopXA();
    }
}

/* Map position (MAP_XY, relative to the map image) of a world position on map image
 * `map` of the level, if it is on that map. */
s32 MapLocateSubway(s32 map, VECTOR32 *pos, u32 *xy) {
    s32 ret = 0;

    if (pos->vy >= 0x79F) {
        if (map == 0) {
            ret = 1;
            *xy = MAP_XY(pos->vz / 114 - 0x3B, pos->vx / 95 - 0x45);
        }
    } else if (pos->vy >= 0x407) {
        if (map == 2) {
            ret = 1;
            *xy = MAP_XY(pos->vx / 33 - 0x25, pos->vz / -34 + 0x6B);
        }
    } else if (pos->vy > 0) {
        if (map == 1) {
            ret = 1;
            *xy = MAP_XY(pos->vx / 110 - 0x17, pos->vz / -138 - 4);
        }
    } else if (map == 1) {
        ret = 1;
        *xy = MAP_XY(pos->vx / 118 + 0x1F, pos->vz / -140 - 6);
    }
    return ret;
}

s32 MapLocatePark(s32 map, VECTOR32 *pos, u32 *xy) {
    *xy = MAP_XY(pos->vx / 276 - 1, pos->vz / -280 + 3);
    return 1;
}

s32 MapLocateMuseum(s32 map, VECTOR32 *pos, u32 *xy) {
    *xy = MAP_XY(pos->vx / 95 + 0x45, pos->vz / -95 - 0x12);
    return 1;
}

s32 MapLocateMuseum2(s32 map, VECTOR32 *pos, u32 *xy) {
    *xy = MAP_XY(pos->vx / 51 + 0x22, pos->vz / -61 - 0xD6);
    return 1;
}

s32 MapLocateBaseExt(s32 map, VECTOR32 *pos, u32 *xy) {
    if (pos->vy < -0x63) {
        return 0;
    }
    *xy = MAP_XY(pos->vx / 107 - 0xD, pos->vz / -112 - 0x18);
    return 1;
}

s32 MapLocateChurch(s32 map, VECTOR32 *pos, u32 *xy) {
    *xy = MAP_XY(pos->vz / 144 + 0x1B, pos->vx / 120 - 0xB);
    return 1;
}

s32 MapLocateChurch2(s32 map, VECTOR32 *pos, u32 *xy) {
    *xy = MAP_XY(pos->vz / 133 + 0x36, pos->vx / 133 + 0x26);
    return 1;
}

s32 MapLocateWhouse(s32 map, VECTOR32 *pos, u32 *xy) {
    *xy = MAP_XY(pos->vx / 123 - 2, pos->vz / -150 + 0xE);
    return 1;
}

s32 MapLocateInWhouse(s32 map, VECTOR32 *pos, u32 *xy) {
    *xy = MAP_XY(pos->vx / 77 - 0x1B, pos->vz / -94 + 0x2A);
    return 1;
}

s32 MapLocateSilo(s32 map, VECTOR32 *pos, u32 *xy) {
    *xy = MAP_XY(pos->vx / 27 - 0x108, pos->vy / -33 + 0x1D);
    return 1;
}

/* The quad colour word as a struct member: unlike setColorCode, the store can be
 * scheduled past the blend's stack stores. */
typedef struct MenuQuadColour {
    /* 0x00 */ u32 unk00[3];
    /* 0x0C */ u32 rgbc;
} MenuQuadColour;
#define setQuadColour(p, c) (((MenuQuadColour *)(p))->rgbc = (c))

/* Blends two colours (0x00BBGGRR) with a cosine pulse on the system tick. */
static inline u32 MenuBlendColour(u32 a, u32 b) {
    u8 out[4];
    s32 t;
    s32 i;

    t = (rcos(gSystemTick << 8) + 0x1000) >> 5;
    out[3] = 0;
    for (i = 0; i < 3; i++) {
        out[i] = (t * ((u8 *)&a)[i] + (0x100 - t) * ((u8 *)&b)[i]) >> 8;
    }
    return *(u32 *)out;
}

/* Pulses the colour of quad mCursor - 1 (if any) and of mMapArrow. */
void MenuMapPulseMarkers(void) {
    if (mCursor > 0) {
        setQuadColour(&mMapMarkers[mCursor - 1].q[0], MenuBlendColour(0x5C5CFF, 0xFFFF) | CODE_POLY_F4);
        setQuadColour(mMapArrow, MenuBlendColour(0xA4A45C, 0xC05C00) | CODE_POLY_F4);
        return;
    }
    setQuadColour(mMapArrow, MenuBlendColour(BGR_ARROW, 0x5CFF) | CODE_POLY_F4);
}

void MenuSetHelp(s32 help) {
    TextChar *chars;
    char *str;

    if (mHelp != help) {
        mHelp = help;
        if (mHelpWindow != TEXT_WINDOW_NONE) {
            if (help == HELP_NONE) {
                TextRemoveWindow(mHelpWindow);
            } else {
                TextRemoveWindowNow(mHelpWindow);
            }
        }
        if (help != HELP_NONE) {
            chars = mHelpChars;
            str = mHelpStrings[help];
            TextSetWindowJustification(mHelpWindow, 0);
            chars += TextStringLength(TextAddString(mHelpWindow, str, -1, chars), 1);
            ASSERT_MENU(chars <= mHelpChars + HELP_CHARS, 1165);
        }
    }
}

void MenuSetHighlight(s32 x, s32 y, s32 w, s32 h) {
    mHighlightPos = ((x << 6) & 0xFFFF) | (y << 22);
    mHighlightSize = ((w << 6) & 0xFFFF) | (h << 22);
    mHighlightSizeDelta = 0;
    mHighlightPosDelta = 0;
}

void MenuSwitch(s32 menu) {
    s32 old = mMenu;
    u8 sub;

    if (mLeaveHandlers[old] != NULL && (menu != 0 || old != mSubmenus[mMenuStack[mMenuDepth].cursor])) {
        mLeaveHandlers[old]();
    }
    if (old == 0) {
        sub = mSubmenus[mCursor];
        if (mLeaveHandlers[sub] != NULL && menu != sub) {
            mLeaveHandlers[sub]();
        }
    } else if (mTextIds.status != TEXT_NONE) {
        TextRemoveString(mTextIds.status);
        mTextIds.status = TEXT_NONE;
    }
    if ((menu == 0 && old == mSubmenus[mMenuStack[mMenuDepth].cursor]) ||
        (old == 0 && menu == mSubmenus[mCursor])) {
        if (old == 0) {
            mCursor = 0;
            mMenu = menu;
            mItems = mMenuItems[menu];
            mMoveHandlers[menu](0);
        }
        if (menu == 0) {
            mMoveHandlers[old](MENU_CURSOR_NONE);
        }
        mMenu = menu;
    } else {
        TextRemoveWindow(mItemWindow);
        TextRemoveWindow(mMiniWindow);
        mMenu = menu;
        mCursor = 0;
        mBuildTick = gSystemTick + MENU_BUILD_DELAY;
    }
    mBuildFrom = 0;
    mItems = mMenuItems[mMenu];
    TextSetWindowColor(mItemWindow, RGB_ITEM);
    if (menu == MENU_DIALOG && mDialogType != DIALOG_TEXT) {
        TextSetWindowJustification(mItemWindow, 0);
    } else {
        TextSetWindowJustification(mItemWindow, -1);
    }
    SysPlaySong(SOUND_BLOCK_MENU, MENU_SOUND_SWITCH, 0, 0);
}

void MenuPush(s32 menu) {
    s32 i;

    while (mMenuDepth >= MENU_STACK_SIZE) {
        for (i = 0; i < MENU_STACK_SIZE; i++) {
            mMenuStack[i].menu = mMenuStack[i + 1].menu;
            mMenuStack[i].cursor = mMenuStack[i + 1].cursor;
        }
        mMenuDepth--;
    }
    mMenuStack[mMenuDepth].menu = mMenu;
    mMenuStack[mMenuDepth].cursor = mCursor;
    mMenuDepth++;
    MenuSwitch(menu);
}

void MenuPop(void) {
    iMenuVolumeMusicStop();
    if (mMenuDepth != 0) {
        mMenuDepth--;
        MenuSwitch(mMenuStack[mMenuDepth].menu);
        mCursor = mMenuStack[mMenuDepth].cursor;
        mMoveHandlers[mMenu](mCursor);
    } else {
        MenuClose();
    }
}

void MenuQuitGame(void) {
    MenuClose();
    InterfaceSetMode(IFACE_MODE_OFF);
    MenuHideGameView();
    SysHalt(HALT_TO_TITLE);
}

void MenuRestartCheckpoint(void) {
    MenuClose();
    InterfaceSetMode(IFACE_MODE_OFF);
    LevelDoRestart();
}

void MenuRestartMission(void) {
    SaveReturnToSOL();
    MenuClose();
    InterfaceSetMode(IFACE_MODE_OFF);
    SysChangeLevel(gSysInfo.level);
}

void MenuDialog(char *msg, u32 type, s32 cursor, void (*done)()) {
    mDialogType = type;
    if (mMenu == MENU_DIALOG) {
        MenuSwitch(MENU_DIALOG);
    } else {
        MenuPush(MENU_DIALOG);
    }
    mDialogCallback = done;
    mDialogMessage = msg;
    mCursor = cursor;
    switch (type) {
        case DIALOG_MESSAGE:
            MenuSetHelp(HELP_CONTINUE);
        case DIALOG_TEXT:
            mItemCounts[MENU_DIALOG] = 1;
            mDialogChoiceCount = 0;
            mDialogChoices = NULL;
            break;
        case DIALOG_YES_NO:
            MenuSetHelp(HELP_SELECT_BACK);
            mItemCounts[MENU_DIALOG] = 2;
            mDialogChoiceCount = 2;
            mDialogChoices = mYesNoStrings;
            break;
    }
}

/* Colours the two choices of an on/off row: the active one green (on) or red (off), bright
 * when the row is selected. */
void MenuSetToggleColors(MenuItem *item, s32 on, s32 enabled) {
    if (enabled) {
        if (on) {
            TextSetStringIntensity(item->textIds[1], RGB_GREEN);
            TextSetStringIntensity(item->textIds[2], RGB_RED_DIM);
        } else {
            TextSetStringIntensity(item->textIds[1], RGB_GREEN_DIM);
            TextSetStringIntensity(item->textIds[2], RGB_RED);
        }
    } else if (on) {
        TextSetStringIntensity(item->textIds[1], RGB_GREEN_DIM);
        TextSetStringIntensity(item->textIds[2], RGB_RED_DARK);
    } else {
        TextSetStringIntensity(item->textIds[1], RGB_GREEN_DARK);
        TextSetStringIntensity(item->textIds[2], RGB_RED_DIM);
    }
}

/* Builds a volume slider: a bar from the left end to `value` and its knob, at row y of the
 * item panel.  (half = width; half /= 2: the two sets give it the refs to outrank
 * x1/quad/top for s3.) */
void MenuSliderBuild(MenuBox *box, s32 y, s32 width, s32 value) {
    MenuQuad *quad = box->quads;
    MenuLine *line = box->lines;
    s32 i = 0;
    s32 top = (y + PANEL_Y) << 16;
    s32 half = width;
    s32 xy0;
    s32 x1;

    half /= 2;
    for (; i < 2; i++, line++) {
        if (i == 0) {
            xy0 = ((-half + PANEL_X) & 0xFFFF) | top;
        } else {
            xy0 = ((half + PANEL_X) & 0xFFFF) | top;
        }
        x1 = value - half + PANEL_X;
        EGSDisplayBuildLineF(line, BGR_ITEM, xy0, (x1 & 0xFFFF) | top);
        setSemiTrans(line, 1);
        line->z = 5;
        EGSDisplayAddPoly(gInterfaceWindow, line);
    }
    for (i = 0; i < 2; i++, quad++) {
        EGSDisplayBuildPoly4F(quad, BGR_ITEM, 0, 0, 0, 0);
        quad->z = i + 3;
        setSemiTrans(quad, 1);
        EGSDisplayAddPoly(gInterfaceWindow, quad);
        InterfacePlaceQuad(quad, MAP_XY(x1, y + PANEL_Y), i * 2 + 3, i + 1);
    }
}

/* Colours a slider as selected or not. */
void MenuSliderSelect(MenuBox *box, s32 selected) {
    u32 color = BGR_ITEM;
    MenuLine *line;
    MenuQuad *quad;
    s32 trans;

    if (selected) {
        color = BGR_SELECTED;
    }
    line = box->lines;
    quad = box->quads;
    trans = selected == 0;
    setColorCode(line, color | CODE_LINE_F2);
    setSemiTrans(line, trans);
    line++;
    setColorCode(line, color | CODE_LINE_F2);
    setSemiTrans(line, 1);
    setSemiTrans(quad, 1);
    quad++;
    setColorCode(quad, color | CODE_POLY_F4);
    setSemiTrans(quad, trans);
}

/* Moves a slider's bar end and knob to `value`. */
void MenuSliderSetValue(MenuBox *box, s32 value) {
    s32 xy;
    s32 x = box->lines[0].x0 + value;

    xy = (x & 0xFFFF) | (box->lines[0].y0 << 16);
    box->lines[0].x1 = x;
    box->lines[1].x1 = x;
    InterfacePlaceQuad(&box->quads[0], xy, 3, 1);
    InterfacePlaceQuad(&box->quads[1], xy, 5, 2);
}

void MenuSliderRemove(MenuBox *box) {
    MenuQuad *quad = box->quads;
    MenuLine *line;

    if (box->lines[0].data != 0) {
        EGSDisplayDeletePoly(gInterfaceWindow, &box->lines[0]);
    }
    line = &box->lines[1];
    if (box->lines[1].data != 0) {
        EGSDisplayDeletePoly(gInterfaceWindow, line);
    }
    if (box->quads[0].data != 0) {
        EGSDisplayDeletePoly(gInterfaceWindow, quad);
    }
    quad = &box->quads[1];
    if (box->quads[1].data != 0) {
        EGSDisplayDeletePoly(gInterfaceWindow, quad);
    }
}

/* Saves the CLUT area a menu image is about to overwrite (restored by MenuClose), once;
 * restores the previous one first if a different area was saved. */
void MenuSaveClut(EGSTexture *tex) {
    if (mImagesMenu != -1) {
        if (mSavedClutRect.x != tex->image.cx || mSavedClutRect.y != mSavedClutRect.x /* sic */ || mSavedClutRect.w != tex->image.cw ||
            mSavedClutRect.h != tex->image.ch) {
            DrawSync(0);
            LoadImage(&mSavedClutRect, mSavedClut);
            mImagesMenu = -1;
        }
        if (mImagesMenu != -1) {
            return;
        }
    }
    mSavedClutRect.x = tex->image.cx;
    mSavedClutRect.y = tex->image.cy;
    mSavedClutRect.w = tex->image.cw;
    mSavedClutRect.h = tex->image.ch;
    DrawSync(0);
    StoreImage(&mSavedClutRect, mSavedClut);
}

void MenuMainSelect(void) {
    s32 cursor = mCursor;

    if (cursor != MAIN_OBJECTIVES && cursor != MAIN_PARAMETERS && (cursor != MAIN_MAP || mItemCounts[MENU_MAP])) {
        MenuPush(mSubmenus[cursor]);
    }
}

void MenuBriefingSelect(void) {
    MenuBriefingPage(mCursor + 1);
}


void MenuCheatsSelect(void) {
    Gobj *player;
    s32 v;

    v = mCursor;
    switch (v) {
        case CHEAT_LEVEL_SELECT:
            MenuPush(MENU_LEVELS);
            break;
        case CHEAT_ZOOM_POINT:
        case CHEAT_COMPLETE_OBJECTIVES:
            v = 0xFF; /* all objectives */
            gObjectives->unk24 = gObjectives->completed = gObjectives->unk18 = gObjectives->unk1C = v;
            gObjectives->unk20 = gObjectives->unk14 = gMissionFailed = 0;
            if (mCursor == CHEAT_ZOOM_POINT && LevelZoom(0) && gSysInfo.level == LEVEL_CATACOMBS) {
                CatacombRescueCheatZoomPoint();
            }
            MenuClose();
            break;
        case CHEAT_RESURRECT:
            player = gameObjectsInfo[gPlayerOffset].runtime;
            player->healthInfo->health = 150;
            player->healthInfo->armor = 600;
            if (player->cas->active == CAS_DEAD) {
                CASReset(player->id);
            }
            MenuClose();
            break;
        case CHEAT_LOTS_OF_BULLETS:
            WeaponUnlimitedAmmo();
        case CHEAT_COBJ_DRAWING:
            MenuClose();
            break;
        case CHEAT_END_LEVEL:
            MenuClose();
            LevelDoEOL(1);
            break;
    }
}

void MenuOptionsSelect(void) {
    switch (mCursor) {
        case OPTION_BRIEFING:
            if (gBriefings != NULL) {
                MenuPush(MENU_BRIEFING);
            } else {
                MenuSwitch(MENU_OPTIONS);
            }
            break;
        case OPTION_RESTART_MISSION:
            MenuDialog(mRestartMissionPrompt, DIALOG_YES_NO, 0, MenuRestartMission);
            break;
        case OPTION_RESTART_CHECKPOINT:
            MenuDialog(mRestartCheckpointPrompt, DIALOG_YES_NO, 0, MenuRestartCheckpoint);
            break;
        case OPTION_SETTINGS:
            MenuPush(MENU_SETTINGS);
            break;
        case OPTION_QUIT:
            MenuDialog(mQuitPrompt, DIALOG_YES_NO, 0, MenuQuitGame);
            break;
        case OPTION_PREVIOUS_MISSION:
            MenuPush(MENU_LEVELS);
            break;
        case OPTION_CHEATS:
            MenuPush(MENU_CHEATS);
            break;
    }
}

void MenuLevelsSelect(void) {
    MenuClose();
    SysChangeLevel(mCursor);
}

void MenuSettingsSelect(void) {
    switch (mCursor) {
        case SETTING_CONTROLLER:
            MenuPush(MENU_CONTROLLER);
            break;
        case SETTING_GAMMA:
            MenuPush(MENU_GAMMA);
            break;
        case SETTING_CENTERING:
            MenuPush(MENU_CENTERING);
            MenuSetHighlight(0, 0, 0, 0);
            break;
    }
}

void MenuWeaponEquip(s32 accepted) {
    s32 n = mMenuStack[mMenuDepth].cursor;
    s32 weapon = WEAPON_GLOCK_SILENCED;

    if (gObjPlayer->cas->active != CAS_HANGING) {
        if (mMap[n].node != NULL) {
            EGSDisplayDeleteSprite(gInterfaceWindow, &mMap[n]);
        }
        for (n--; n != -1; n--) {
            weapon = WeaponGetNextID(weapon);
        }
        MenuClose();
        WeaponSelect(gObjPlayer, weapon, 0);
    } else {
        MenuDialog(mHangingString, DIALOG_MESSAGE, 0, NULL);
    }
}

/* Shows the weapon's description (once WEAPDESC.TXT is loaded); accepting it equips it. */
void MenuWeaponsSelect(void) {
    s32 i;

    for (i = 0; i < WEAPON_COUNT; i++) {
        do {
            if (MENU_STRINGS[i] < (char *)mWorkBuffer || MENU_STRINGS[i] > (char *)mWorkBuffer + WORK_BUFFER_SIZE) {
                StreamSynchronous();
            }
        } while (0);
    }
    MenuDialog(MENU_STRINGS[mListItems[mCursor].textIds - mTextIds.item], DIALOG_TEXT, 0, MenuWeaponEquip);
    MenuSetHelp(gObjPlayer->cas->active != CAS_HANGING ? HELP_EQUIP_BACK : HELP_BACK);
}

void MenuDialogSelect(void) {
    s32 cursor = mCursor;

    MenuPop();
    switch (mDialogType) {
        case DIALOG_MESSAGE:
        case DIALOG_TEXT:
            if (mDialogCallback != NULL) {
                mDialogCallback(1);
            }
            break;
        case DIALOG_YES_NO:
            if (cursor != 0) {
                mDialogCallback(1);
            }
            break;
    }
}

void MenuGammaSelect(void) {
    gAmbientLight = (mCursor << 16) + (mCursor << 8) + mCursor;
    MenuPop();
}

void MenuCenteringSelect(void) {
    ((ScreenPos *)&mCursor)->x = POSITION.x;
    ((ScreenPos *)&mCursor)->y = POSITION.y;
    MenuPop();
}

void MenuListMove(s32 cursor) {
    MenuItem *item;
    RECT *rect;
    s32 i;

    if (mMoveHandlers[mMenu] == MenuListMove) {
        MenuSetHelp(HELP_SELECT_BACK);
    }
    if (gSystemTick >= mBuildTick) {
        if (mCursor < mItemCounts[mMenu]) {
            MenuItem *cur = &mItems[mCursor];

            if (*cur->textIds != TEXT_NONE) {
                TextSetStringIntensity(*cur->textIds, RGB_ITEM);
            }
        }
    }
    if (cursor != MENU_CURSOR_NONE) {
        if (cursor < 0) {
            cursor = mItemCounts[mMenu] - 1;
        } else if (cursor >= mItemCounts[mMenu]) {
            cursor = 0;
        }
        mCursor = cursor;
        if (gSystemTick >= mBuildTick) {
            item = &mItems[cursor];
            if (*item->textIds != TEXT_NONE) {
                rect = TextStringRect(*item->textIds, 0);
                rect->x -= 3;
                rect->y -= 2;
                rect->w += 6;
                rect->h += 4;
                MenuSetHighlight(rect->x, rect->y, rect->w, rect->h);
                TextSetStringIntensity(*item->textIds, RGB_SELECTED);
            } else {
                for (i = cursor; i >= 0; i--) {
                    if (*mItems[i].textIds != TEXT_NONE) {
                        break;
                    }
                }
                mBuildFrom = i + 1;
                for (; i >= 0; i--) {
                    *mItems[i].textIds = TEXT_NONE;
                }
                TextRemoveWindowNow(mItemWindow);
                TextRemoveWindowNow(mMiniWindow);
                MenuBuild();
            }
        }
    }
}

void MenuMainMove(s32 cursor) {
    s32 i;
    s32 first = MAIN_FRAME_LINES;
    s32 row;
    MenuLine *lines;

    if (cursor < 0) {
        cursor = MAIN_ROWS - 1;
    } else if ((u32)cursor >= MAIN_ROWS) {
        cursor = 0;
    }
    MenuSetHelp(cursor == MAIN_OBJECTIVES || cursor == MAIN_PARAMETERS || (cursor == MAIN_MAP && !mItemCounts[MENU_MAP])
                    ? HELP_EXIT
                    : HELP_SELECT_EXIT);
    if (cursor != mCursor) {
        if (mLeaveHandlers[mSubmenus[mCursor]] != NULL) {
            mLeaveHandlers[mSubmenus[mCursor]]();
        }
        TextSetStringIntensity(mMainMenuItems[mCursor].textIds[0], RGB_ITEM);
        row = mCursor * 4;
        lines = gMenuLines;
        for (i = 0; i < 4; i++) {
            setColorCode(&lines[row + (first + i)], CODE_LINE_F2 | BGR_ITEM);
        }
        mCursor = cursor;
        TextRemoveWindow(mItemWindow);
        TextRemoveWindow(mMiniWindow);
        mBuildTick = gSystemTick + MENU_BUILD_DELAY;
    }
    TextSetStringIntensity(mMainMenuItems[mCursor].textIds[0], RGB_SELECTED);
    row = mCursor * 4;
    lines = gMenuLines;
    for (i = 0; i < 4; i++) {
        setColorCode(&lines[row + (first + i)], CODE_LINE_F2 | BGR_SELECTED);
    }
    MenuSetHighlight(MAIN_MENU_X, mCursor * MAIN_ROW_HEIGHT + MAIN_MENU_Y, 0x6E, 0xB);
}

void MenuObjectivesMove(s32 cursor) {
    s32 dir = cursor - mCursor;
    MenuItem *item;
    RECT *rect;

    MenuSetHelp(HELP_BACK);
    if (mItemCounts[mMenu] == 1) {
        goto reset;
    }
    if (dir != 0) {
        if (mCursor < mItemCounts[mMenu]) {
            item = &mItems[mCursor];
            if (item->textIds[0] != TEXT_NONE) {
                TextSetStringIntensity(item->textIds[0], RGB_ITEM);
            }
            if (item->textIds[1] != TEXT_NONE) {
                TextSetStringIntensity(item->textIds[1], RGB_ITEM);
            }
        }
    } else {
        dir = 1;
    }
    if (cursor == MENU_CURSOR_NONE) {
    reset:
        MenuSetHighlight(0, 0, 0, 0);
        return;
    }
    if (cursor < 0) {
        cursor = mItemCounts[mMenu] - 1;
    } else if (cursor >= mItemCounts[mMenu]) {
        cursor = 0;
    }
    if (mListItems[cursor].count == 1) {
        do {
            cursor += dir;
            if (cursor <= 0) {
                cursor = mItemCounts[mMenu] - 1;
            } else if (cursor >= mItemCounts[mMenu]) {
                cursor = 0;
            }
        } while (mListItems[cursor].count == 1);
    }
    item = &mItems[cursor];
    mCursor = cursor;
    ASSERT_MENU(item->textIds[1] != TEXT_NONE, 2117);
    rect = TextStringRect(item->textIds[1], 0);
    rect->x -= 3;
    rect->y -= 2;
    rect->w += 6;
    rect->h += 4;
    MenuSetHighlight(rect->x, rect->y, rect->w, rect->h);
    TextSetStringIntensity(item->textIds[0], RGB_SELECTED);
    TextSetStringIntensity(item->textIds[1], RGB_SELECTED);
}

void MenuBriefingPage(s32 page) {
    if (mBuildTick < gSystemTick) {
        if (page < 0 || page >= gBriefings->count) {
            MenuPop();
            return;
        }
        mCursor = page;
        TextRemoveString(*mListItems[mItemCounts[MENU_BRIEFING] - 1].textIds);
        mItemCounts[MENU_BRIEFING] = 1;
        mBuildTick = gSystemTick + MENU_BUILD_DELAY;
        mListItems[0].strings = &gBriefings->texts[mCursor];
        SysPlaySong(SOUND_BLOCK_MENU, MENU_SOUND_MOVE, 0, 0);
    } else {
        MenuSetHelp(HELP_NEXT_BACK);
    }
}

void MenuDialogMove(s32 cursor) {
    u16 *ids;
    RECT *rect;

    if (mDialogType < DIALOG_YES_NO) {
        MenuSetHighlight(0, 0, 0, 0);
    } else {
        ids = mDialogChoiceIds;
        if (cursor >= mDialogChoiceCount) {
            cursor = 0;
        } else if (cursor < 0) {
            cursor = mDialogChoiceCount - 1;
        }
        TextSetStringIntensity(ids[mCursor], RGB_ITEM);
        mCursor = cursor;
        TextSetStringIntensity(ids[cursor], RGB_SELECTED);
        rect = TextStringRect(ids[mCursor], 0);
        rect->x -= 3;
        rect->y -= 2;
        rect->w += 6;
        rect->h += 4;
        MenuSetHighlight(rect->x, rect->y, rect->w, rect->h);
    }
}

void MenuMapMove(s32 cursor) {
    s32 old;
    const MapLocation *loc;
    s32 map;
    s32 i;
    s32 xy;
    TextChar *chars;

    if (mCursor > 0 && mCursor < mItemCounts[MENU_MAP]) {
        setColorCode(&mMapMarkers[mCursor - 1].q[0], CODE_POLY_F4 | BGR_MARKER);
    }
    old = mCursor;
    MenuObjectivesMove(cursor);
    if (cursor == MENU_CURSOR_NONE) {
        return;
    }
    loc = MAP_LOCATION(mCursor);
    map = loc->map;
    if (map != MAP_NONE && (mCursor == 0 || OBJECTIVE_ON_MAP(mCursor))) {
        MenuMapLeave();
        mMap[map].node = EGSListAdd(&((EGSCamera *)gInterfaceWindow)->sprites, &mMap[map]);
        for (i = 0; i < mItemCounts[MENU_MAP]; i++) {
            if (mListItems[i].count > 0) {
                loc = MAP_LOCATION(i);
                if (loc->map == map) {
                    xy = MAP_XY(loc->x + PANEL_X, loc->y + PANEL_Y);
                    if (i != 0 && OBJECTIVE_ON_MAP(i)) {
                        if (mCursor == i) {
                            mMapMarkers[i - 1].q[0].z = 0;
                        } else {
                            setColorCode(&mMapMarkers[i - 1].q[0], CODE_POLY_F4 | BGR_MARKER);
                            mMapMarkers[i - 1].q[0].z = 1;
                        }
                        InterfacePlaceQuad(&mMapMarkers[i - 1].q[0], xy, 1, 1);
                        InterfacePlaceQuad(&mMapMarkers[i - 1].q[1], xy, 2, 2);
                    } else if (mMapArrow->data == 0) {
                        EGSDisplayAddPoly(gInterfaceWindow, &mMapArrow[0]);
                        EGSDisplayAddPoly(gInterfaceWindow, &mMapArrow[1]);
                    }
                }
            }
        }
        if (mTextIds.status != TEXT_NONE) {
            TextRemoveString(mTextIds.status);
            mTextIds.status = TEXT_NONE;
        }
    } else if (mTextIds.status == TEXT_NONE) {
        chars = &mItemChars[ITEM_CHARS - 29];
        if (mCursor == 0) {
            mTextIds.status = TextAddPersistentString(mNoMapDataString, chars, PANEL_X, PANEL_Y - 12);
        } else {
            mTextIds.status = TextAddPersistentString(mLocationUnknownString, chars, PANEL_X, PANEL_Y - 8);
        }
        if (mTextIds.status != TEXT_NONE) {
            TextSetStringSpeed(mTextIds.status, 0x2000);
            TextSetStringJustification(mTextIds.status, 0);
            TextSetStringIntensity(mTextIds.status, RGB_STATUS);
        }
    } else if (old == 0 || mCursor == 0) {
        if (mCursor == 0) {
            mTextIds.status = TextReplaceString(mTextIds.status, mNoMapDataString);
        } else {
            mTextIds.status = TextReplaceString(mTextIds.status, mLocationUnknownString);
        }
    }
}

void MenuGammaMove(s32 cursor) {
    MenuBox *box = mWorkBuffer;

    if ((u32)cursor < GAMMA_LEVELS) {
        mCursor = cursor;
        *(s32 *)&box->lines[0].x0 = MAP_XY(-0x91, (u32)cursor * 5 - 0x5F);
        *(s32 *)&box->lines[0].x1 = MAP_XY(0x1F, (u32)cursor * 5 - 0x5F);
    }
}

void MenuCenteringMove(s32 cursor) {
}

void MenuWeaponsMove(s32 cursor) {
    u16 ids[2];
    s32 n;
    s32 weapon;

    if (mMap[mCursor].node != NULL) {
        EGSDisplayDeleteSprite(gInterfaceWindow, &mMap[mCursor]);
    }
    TextRemoveWindowNow(mMiniWindow);
    MenuListMove(cursor);
    MenuSetHelp(HELP_SELECT_BACK);
    if (cursor != MENU_CURSOR_NONE) {
        n = mCursor;
        weapon = WEAPON_GLOCK_SILENCED;
        for (n--; n != -1; n--) {
            weapon = WeaponGetNextID(weapon);
        }
        EGSDisplayAddSprite(gInterfaceWindow, &mMap[mCursor]);
        if (weapon == WEAPON_DEVICE || gWeaponInfo[weapon].clipSize * ((gWeaponInfo[weapon].flags & 7) + 1) != 0) {
            TextAddStringMulti(mMiniWindow, 2, mAmmoStrings, -1, &mItemChars[ITEM_CHARS - 15], ids);
            WeaponMakeRoundsString(ids[1], weapon);
        }
    }
}

void MenuSettingsLeave(void) {
    s32 i;

    mImagesMenu = -1;
    for (i = 0; i < 3; i++) { /* the volume sliders */
        MenuSliderRemove(&MENU_BOXES[i]);
    }
}

void MenuMapLeave(void) {
    s32 i;

    for (i = 0; i < MENU_SPRITES; i++) {
        if (mMap[i].node != NULL) {
            EGSDisplayDeleteSprite(gInterfaceWindow, &mMap[i]);
        }
    }
    if (mMapArrow->data != 0) {
        EGSDisplayDeletePoly(gInterfaceWindow, &mMapArrow[0]);
        EGSDisplayDeletePoly(gInterfaceWindow, &mMapArrow[1]);
    }
    for (i = 0; i < MAP_MARKERS; i++) {
        if (mMapMarkers[i].q[0].data != 0) {
            EGSDisplayDeletePoly(gInterfaceWindow, &mMapMarkers[i].q[0]);
            EGSDisplayDeletePoly(gInterfaceWindow, &mMapMarkers[i].q[1]);
        }
    }
    if (mTextIds.status != TEXT_NONE) {
        TextRemoveString(mTextIds.status);
        mTextIds.status = TEXT_NONE;
    }
}

void MenuGammaLeave(void) {
    MenuBox *box = mWorkBuffer;
    MenuLine *line = &box->lines[1];

    EGSDisplayDeletePoly(gInterfaceWindow, &box->lines[0]);
    EGSDisplayDeletePoly(gInterfaceWindow, line);
    gAmbientLight = (mCursor << 16) + (mCursor << 8) + mCursor;
    setSemiTrans(mBackground, 1);
}

void MenuCenteringLeave(void) {
    s32 i;

    InterfaceSetMode(IFACE_MODE_MENU);
    *(s32 *)&mBackground->x0 = MAP_XY(-0xC0, -0x78);
    *(s32 *)&mBackground->x1 = MAP_XY(0xC0, -0x78);
    *(s32 *)&mBackground->x2 = MAP_XY(-0xC0, 0x78);
    *(s32 *)&mBackground->x3 = MAP_XY(0xC0, 0x78);
    for (i = 1; i < BACKGROUND_QUADS; i++) {
        EGSDisplayAddPoly(gInterfaceWindow, &mBackground[i]);
    }
    for (i = 0; i < MAIN_ROWS; i++) {
        TextSetStringIntensity(mMainMenuTextIds[i], RGB_ITEM);
    }
    POSITION.x = ((ScreenPos *)&mCursor)->x;
    POSITION.y = ((ScreenPos *)&mCursor)->y;
    MenuHideGameView();
}

/* The cheats that are on, a bit per cheats menu row. */
s32 MenuCheatFlags(void) {
    s32 flags = (NPCDebugGetNoDamageFlag() != 0) << CHEAT_INVINCIBILITY;

    if (gNpcAllOnRadarFlag) {
        flags |= 1 << CHEAT_NPCS_ON_RADAR;
    }
    if (!gSystemStopDebugDisplay) {
        flags |= 1 << CHEAT_DEBUG_DISPLAY;
    }
    if (gColorCollisionFaces) {
        flags |= 1 << CHEAT_POLY_DEBUG;
    }
    if (npcPCInvisibleFlag) {
        flags |= 1 << CHEAT_INVISIBLE;
    }
    return flags;
}

void MenuCheatsMove(s32 cursor) {
    s32 flags = MenuCheatFlags();
    MenuItem *item = &mCheatsItems[mCursor];

    if (item->count == TOGGLE_ITEM) {
        MenuSetToggleColors(item, (flags & (1 << mCursor)) == (1 << mCursor), 0);
    }
    MenuListMove(cursor);
    MenuSetHelp(HELP_SELECT_BACK);
    item = &mCheatsItems[mCursor];
    if (item->count == TOGGLE_ITEM) {
        MenuSetToggleColors(item, (flags & (1 << mCursor)) == (1 << mCursor), 1);
    }
}

/* Left on an on/off cheat: turns it on. */
s32 MenuCheatOn(void) {
    MenuItem *item = &mCheatsItems[mCursor];

    if (item->count != TOGGLE_ITEM) {
        return 0;
    }
    MenuSetToggleColors(item, 1, 1);
    switch (mCursor) {
        case CHEAT_INVINCIBILITY:
            NPCSetShooting(0);
            break;
        case CHEAT_NPCS_ON_RADAR:
            NPCPutAllOnRadar(1);
            break;
        case CHEAT_DEBUG_DISPLAY:
            gSystemStopDebugDisplay = 0;
            break;
        case CHEAT_POLY_DEBUG:
            gColorCollisionFaces = 1;
            break;
        case CHEAT_INVISIBLE:
            npcPCInvisibleFlag = 1;
            break;
    }
    return 1;
}

/* Right on an on/off cheat: turns it off. */
s32 MenuCheatOff(void) {
    MenuItem *item = &mCheatsItems[mCursor];

    if (item->count != TOGGLE_ITEM) {
        return 0;
    }
    MenuSetToggleColors(item, 0, 1);
    switch (mCursor) {
        case CHEAT_INVINCIBILITY:
            NPCSetShooting(1);
            break;
        case CHEAT_NPCS_ON_RADAR:
            NPCPutAllOnRadar(0);
            break;
        case CHEAT_DEBUG_DISPLAY:
            gSystemStopDebugDisplay = 1;
            break;
        case CHEAT_POLY_DEBUG:
            gColorCollisionFaces = 0;
            break;
        case CHEAT_INVISIBLE:
            npcPCInvisibleFlag = 0;
            break;
    }
    return 1;
}

void MenuSettingsMove(s32 cursor) {
    MenuItem *item;
    u8 stop = 1;

    item = &mSettingsItems[mCursor];
    switch (mCursor) {
        case SETTING_SFX_VOLUME:
        case SETTING_MUSIC_VOLUME:
        case SETTING_VOICE_VOLUME:
            MenuSliderSelect(&MENU_BOXES[mCursor], 0);
            break;
        case SETTING_INTERFACE:
            MenuSetToggleColors(item, gInterfaceOn, 0);
            break;
    }
    MenuListMove(cursor);
    if (cursor != MENU_CURSOR_NONE) {
        MenuSetHelp(mCursor >= SETTING_GAMMA ? HELP_SELECT_BACK : HELP_BACK);
        item = &mSettingsItems[mCursor];
        switch (mCursor) {
            case SETTING_SFX_VOLUME:
            case SETTING_MUSIC_VOLUME:
            case SETTING_VOICE_VOLUME:
                stop = 0;
                MenuSliderSelect(&MENU_BOXES[mCursor], 1);
                break;
            case SETTING_INTERFACE:
                MenuSetToggleColors(item, gInterfaceOn, 1);
                break;
        }
        if (stop) {
            iMenuVolumeMusicStop();
        } else {
            SysPauseSound(0);
        }
    }
}

/* Display interrupt callback: the volume test sound may play again. */
void MenuSoundTestDone() {
    mSfxSampleCanBePlayedAgain = 1;
}

/* Plays SFX sound 0 at the player to try the SFX volume. */
void MenuSfxTest(void) {
    VECTOR32 pos;

    SysPauseSound(0);
    if (mSfxSampleCanBePlayedAgain) {
        pos = gObjPlayer->move->pos;
        SysPlaySong(SOUND_BLOCK_SFX, 0, 0, (s32)&pos);
        mSfxSampleCanBePlayedAgain = 0;
        EGSDisplayQueueInterrupt(MenuSoundTestDone, TEST_SOUND_TICKS, 0xE0C00000);
    }
    if (SysSoundIsXAPlaying()) {
        SysStopXA();
    }
}

/* Resumes the music to try the music volume. */
void MenuMusicTest(void) {
    SysPauseSound(0);
    SysStopSong(SOUND_BLOCK_SFX, 0);
    if (SysSoundIsXAPlaying()) {
        SysStopXA();
    }
}

/* Plays a voice-over XA to try the voice volume. */
void MenuVoiceTest(void) {
    SysPauseSound(0);
    if (mSfxSampleCanBePlayedAgain && !SysSoundIsXAPlaying()) {
        SysStopSong(SOUND_BLOCK_SFX, 0);
        SysPlayXA(XA_VOICE_TEST, 0, 0);
        mSfxSampleCanBePlayedAgain = 0;
        EGSDisplayQueueInterrupt(MenuSoundTestDone, TEST_SOUND_TICKS + 10, 0xE0C00000);
    }
}

void MenuVolumeAdjust(s32 delta) {
    s32 channel = mCursor;
    s16 vol = SysSoundGetMasterVolume(channel) + delta;

    if (vol < 0) {
        vol = 0;
    }
    if (vol > MAX_VOLUME) {
        vol = MAX_VOLUME;
    }
    SysSoundSetMasterVolume(channel, vol);
    MenuSliderSetValue(&MENU_BOXES[channel], vol);
}

/* Left/right on a settings row: adjusts a volume (negative delta: left), or turns the
 * interface on (left) or off. */
s32 MenuSettingsChange(s32 delta) {
    MenuItem *item = &mSettingsItems[mCursor];

    switch (mCursor) {
        case SETTING_SFX_VOLUME:
            MenuVolumeAdjust(delta);
            MenuSfxTest();
            return 1;
        case SETTING_MUSIC_VOLUME:
            MenuVolumeAdjust(delta);
            MenuMusicTest();
            return 1;
        case SETTING_VOICE_VOLUME:
            MenuVolumeAdjust(delta);
            MenuVoiceTest();
            return 1;
        case SETTING_INTERFACE:
            gInterfaceOn = (u32)delta >> 31;
            MenuSetToggleColors(item, (u32)delta >> 31, 1);
            return 1;
    }
    return 0;
}

void MenuControllerMove(s32 cursor) {
    MenuItem *item = &mControllerItems[mCursor];
    s32 help;

    switch (mCursor) {
        case CONTROL_VIBRATION:
            MenuSetToggleColors(item, EGSDeviceControllerVibrate(VIBRATE_QUERY, 0, 0) == VIBRATE_ENABLED, 0);
            break;
        case CONTROL_INVERT_AIM:
            MenuSetToggleColors(item, JoystickGetFlightControls(), 0);
            break;
        case CONTROL_CONFIRM:
            TextSetStringIntensity(item->textIds[2], RGB_ITEM);
        default:
            TextSetStringIntensity(item->textIds[1], RGB_ITEM);
            break;
    }
    /* Up and down skip the heading and the last action row (Change Weapon); with the
     * mapping changed, they stay in the action and confirm rows */
    if (cursor == CONTROL_FIRST_ACTION + 8) {
        cursor = 24 - mCursor;
    } else if (MenuControllerChanged()) {
        if (cursor < CONTROL_FIRST_ACTION) {
            cursor = CONTROL_CONFIRM;
        } else if (cursor >= CONTROL_ROWS) {
            cursor = CONTROL_FIRST_ACTION;
        }
    } else if (cursor == CONTROL_HEADING) {
        cursor = 6 - mCursor;
    }
    MenuListMove(cursor);
    if (mCursor == CONTROL_CONFIRM) {
        help = HELP_SELECT;
    } else {
        help = HELP_BACK;
        if (mCursor >= CONTROL_FIRST_ACTION) {
            help = HELP_PRESS_BUTTON;
        }
    }
    MenuSetHelp(help);
    item = &mControllerItems[mCursor];
    switch (mCursor) {
        case CONTROL_VIBRATION:
            MenuSetToggleColors(item, EGSDeviceControllerVibrate(VIBRATE_QUERY, 0, 0) == VIBRATE_ENABLED, 1);
            break;
        case CONTROL_INVERT_AIM:
            MenuSetToggleColors(item, JoystickGetFlightControls(), 1);
            break;
        case CONTROL_CONFIRM:
            TextSetStringIntensity(item->textIds[CONFIRM_CANCEL], RGB_RED);
            break;
        case CONTROL_PRESET:
        case CONTROL_FIRST_ACTION + 0:
        case CONTROL_FIRST_ACTION + 1:
        case CONTROL_FIRST_ACTION + 2:
        case CONTROL_FIRST_ACTION + 3:
        case CONTROL_FIRST_ACTION + 4:
        case CONTROL_FIRST_ACTION + 5:
        case CONTROL_FIRST_ACTION + 6:
        case CONTROL_FIRST_ACTION + 7:
        case CONTROL_FIRST_ACTION + 8:
            TextSetStringIntensity(item->textIds[1], RGB_SELECTED);
            break;
    }
}

/* The preset the edited mapping is, or PRESET_CUSTOM. */
u32 MenuControllerPreset(void) {
    u32 n;
    s32 i;

    for (n = 0; n < PRESET_CUSTOM; n++) {
        for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
            if (mJoyMap[i] != mJoyPresets[n][i]) {
                break;
            }
        }
        if (i == JOY_MAPPED_BUTTONS) {
            break;
        }
    }
    return n;
}

/* Whether the edited mapping differs from gJoyMap. */
s32 MenuControllerChanged(void) {
    s32 i;

    for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
        if (mJoyMap[i] != gJoyMap[i]) {
            return 1;
        }
    }
    return 0;
}



/* Bit-string access tolerant of an unaligned base (the pad buttons are tested
 * through the address of a u16).  The two test variants differ only in whether
 * the bit index is a fresh local or the parameter itself, which changes how the
 * base address is kept in a loop. */
static inline u32 BitTest(void *base, s32 n) {
    u32 *words = base;
    s32 bit = n;
    s32 misalign = (u32)base & 3;
    s32 word;
    u32 mask;

    if (misalign) {
        bit = n + misalign * 8;
        words = (u32 *)((u32)base & ~3);
    }
    word = bit >> 5;
    mask = 1 << (bit & 0x1F);
    return words[word] & mask;
}

static inline u32 BitTestAt(void *base, s32 bit) {
    u32 *words = base;
    s32 misalign = (u32)base & 3;
    s32 word;
    u32 mask;

    if (misalign) {
        bit = bit + misalign * 8;
        words = (u32 *)((u32)base & ~3);
    }
    word = bit >> 5;
    mask = 1 << (bit & 0x1F);
    return words[word] & mask;
}

static inline void BitSet(void *base, s32 n) {
    u32 *words = base;
    s32 bit = n;
    s32 misalign = (u32)base & 3;
    s32 word;
    u32 mask;

    if (misalign) {
        bit = n + misalign * 8;
        words = (u32 *)((u32)base & ~3);
    }
    word = bit >> 5;
    mask = 1 << (bit & 0x1F);
    words[word] |= mask;
}


/* Controller menu input: vibration and flight-control toggles, preset layouts,
 * button assignment and the accept/default/cancel row. */
void MenuControllerInput(u16 pressed) {
    MenuItem *item = &mControllerItems[mCursor];
    u32 used;
    s32 i;
    u32 n;
    s32 action;
    RECT *rect;

    if (mCursor < CONTROL_FIRST_ACTION) {
        if (BitTest(&pressed, PAD_START)) {
            MenuClose();
            return;
        }
        if (BitTest(&pressed, PAD_TRIANGLE)) {
            MenuPop();
            return;
        }
    }
    switch (mCursor) {
        case CONTROL_FIRST_ACTION + 0:
        case CONTROL_FIRST_ACTION + 1:
        case CONTROL_FIRST_ACTION + 2:
        case CONTROL_FIRST_ACTION + 3:
        case CONTROL_FIRST_ACTION + 4:
        case CONTROL_FIRST_ACTION + 5:
        case CONTROL_FIRST_ACTION + 6:
        case CONTROL_FIRST_ACTION + 7:
        case CONTROL_FIRST_ACTION + 8:
            /* the buttons pressed now do this row's action (and lose theirs) */
            action = mCursor - CONTROL_FIRST_ACTION;
            for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
                if (BitTest(&pressed, i)) {
                    u8 old = mJoyMap[i];
                    s32 j;

                    if (old != action && old != NO_ACTION) {
                        mControllerItems[old + CONTROL_FIRST_ACTION].textIds[1] =
                            TextReplaceString(mControllerItems[old + CONTROL_FIRST_ACTION].textIds[1], (char *)mEmptyString);
                    }
                    for (j = 0; j < JOY_MAPPED_BUTTONS; j++) {
                        if (mJoyMap[j] == action) {
                            mJoyMap[j] = NO_ACTION;
                        }
                    }
                    mJoyMap[i] = action;
                    item->textIds[1] = TextReplaceString(item->textIds[1], gButtonStrings[i]);
                    item = &mControllerItems[CONTROL_PRESET];
                    item->textIds[1] = TextReplaceString(item->textIds[1], mControllerPresetNames[MenuControllerPreset()]);
                }
            }
            mConfirmChoice = CONFIRM_CANCEL;
            break;
        case CONTROL_VIBRATION:
            if (BitTest(&pressed, PAD_RIGHT)) {
                EGSDeviceControllerVibrate(VIBRATE_DISABLE, 0, 0);
                MenuSetToggleColors(item, 0, 1);
            } else if (BitTest(&pressed, PAD_LEFT)) {
                EGSDeviceControllerVibrate(VIBRATE_ENABLE, 0, 0);
                MenuSetToggleColors(item, 1, 1);
            }
            mConfirmChoice = CONFIRM_CANCEL;
            break;
        case CONTROL_INVERT_AIM:
            if (BitTest(&pressed, PAD_RIGHT)) {
                JoystickSetFlightControls(0);
                MenuSetToggleColors(item, 0, 1);
            } else if (BitTest(&pressed, PAD_LEFT)) {
                JoystickSetFlightControls(1);
                MenuSetToggleColors(item, 1, 1);
            }
            mConfirmChoice = CONFIRM_CANCEL;
            break;
        case CONTROL_PRESET:
            mConfirmChoice = CONFIRM_CANCEL;
            n = MenuControllerPreset();
            if (BitTest(&pressed, PAD_RIGHT)) {
                n++;
            }
            if (BitTest(&pressed, PAD_LEFT)) {
                n--;
            }
            if (n < PRESET_CUSTOM) {
                for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
                    gJoyMap[i] = mJoyPresets[n][i];
                }
                GameSysJoystickInit();
                MenuControllerBuilt();
            }
            break;
        case CONTROL_HEADING:
            break;
        case CONTROL_CONFIRM:
            if (BitTest(&pressed, PAD_CROSS)) {
                switch (mConfirmChoice) {
                    case CONFIRM_RESET:
                        for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
                            gJoyMap[i] = mJoyPresets[PRESET_STANDARD][i];
                        }
                        MenuControllerBuilt();
                        break;
                    case CONFIRM_ACCEPT:
                        /* only once every action has a button */
                        used = 0;
                        for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
                            if (mJoyMap[i] != NO_ACTION) {
                                BitSet(&used, mJoyMap[i]);
                            }
                        }
                        for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
                            if (!BitTestAt(&used, i)) {
                                break;
                            }
                        }
                        if (i == JOY_MAPPED_BUTTONS) {
                            for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
                                gJoyMap[i] = mJoyMap[i];
                            }
                            GameSysJoystickInit();
                            MenuPop();
                        } else {
                            MenuControllerMove(i + CONTROL_FIRST_ACTION);
                        }
                        break;
                    case CONFIRM_CANCEL:
                        MenuControllerBuilt();
                        MenuControllerMove(CONTROL_PRESET);
                        break;
                }
                break;
            }
            if (BitTest(&pressed, PAD_RIGHT)) {
                switch (mConfirmChoice) {
                    case CONFIRM_CANCEL:
                        mConfirmChoice = CONFIRM_ACCEPT;
                        TextSetStringIntensity(item->textIds[CONFIRM_CANCEL], RGB_ITEM);
                        TextSetStringIntensity(item->textIds[CONFIRM_ACCEPT], RGB_GREEN);
                        break;
                    case CONFIRM_ACCEPT:
                        mConfirmChoice = CONFIRM_RESET;
                        TextSetStringIntensity(item->textIds[CONFIRM_ACCEPT], RGB_ITEM);
                        TextSetStringIntensity(item->textIds[CONFIRM_RESET], RGB_RED);
                        break;
                }
            } else if (BitTest(&pressed, PAD_LEFT)) {
                switch (mConfirmChoice) {
                    case CONFIRM_ACCEPT:
                        mConfirmChoice = CONFIRM_CANCEL;
                        TextSetStringIntensity(item->textIds[CONFIRM_CANCEL], RGB_RED);
                        TextSetStringIntensity(item->textIds[CONFIRM_ACCEPT], RGB_ITEM);
                        break;
                    case CONFIRM_RESET:
                        mConfirmChoice = CONFIRM_ACCEPT;
                        TextSetStringIntensity(item->textIds[CONFIRM_ACCEPT], RGB_GREEN);
                        TextSetStringIntensity(item->textIds[CONFIRM_RESET], RGB_ITEM);
                        break;
                }
            }
            rect = TextStringRect(item->textIds[mConfirmChoice], 0);
            rect->x -= 3;
            rect->y -= 2;
            rect->w += 6;
            rect->h += 4;
            MenuSetHighlight(rect->x, rect->y, rect->w, rect->h);
            break;
    }
}

/* Reads the pad and drives the menu: cursor moves, value changes, auto-repeat. */
void MenuInput(void) {
    PadState *pad;
    u16 pressed;
    s32 dir = MENU_DIR_NONE;
    s32 handled;
    u16 buttons;

    if (gSystemTick < mBuildTick) {
        return;
    }
    EGSDeviceControllerRead(&pad, 0);
    if (pad->status == PAD_NONE) {
        if (mRepeatButtons != 0xFFFF) {
            mRepeatButtons = 0xFFFF;
            MenuDialog(mNoControllerString, DIALOG_MESSAGE, 0, NULL);
        }
        return;
    }
    buttons = pad->buttons;
    if (gSystemTick == mBuildTick) {
        mRepeatButtons = buttons;
        return;
    }
    if (!(buttons & mRepeatButtons)) {
        pressed = buttons & ~mRepeatButtons;
    } else {
        pressed = 0;
    }

    if (BitTest(&pressed, PAD_DOWN)) {
        dir = MENU_DIR_DOWN;
    }
    if (BitTest(&pressed, PAD_UP)) {
        if (dir == MENU_DIR_DOWN) {
            dir = MENU_DIR_NONE;
        } else {
            dir = MENU_DIR_UP;
        }
    }
    if (dir == MENU_DIR_NONE) {
        if (BitTest(&pressed, PAD_LEFT)) {
            dir = MENU_DIR_LEFT;
        }
        if (BitTest(&pressed, PAD_RIGHT)) {
            if (dir == MENU_DIR_LEFT) {
                dir = MENU_DIR_NONE;
            } else {
                dir = MENU_DIR_RIGHT;
            }
        }
    }

    if (pressed != 0) {
        handled = 0;
        if (dir == MENU_DIR_DOWN) {
            mMoveHandlers[mMenu](mCursor + 1);
        }
        if (dir == MENU_DIR_UP) {
            mMoveHandlers[mMenu](mCursor - 1);
        }
        switch (mMenu) {
            case MENU_CHEATS:
                if (dir == MENU_DIR_RIGHT) {
                    handled = MenuCheatOff();
                }
                if (dir == MENU_DIR_LEFT) {
                    handled = MenuCheatOn();
                }
                break;
            case MENU_SETTINGS:
                if (dir == MENU_DIR_RIGHT) {
                    handled = MenuSettingsChange(mValueStep);
                }
                if (dir == MENU_DIR_LEFT) {
                    handled = MenuSettingsChange(-mValueStep);
                }
                break;
            case MENU_DIALOG:
                if (dir == MENU_DIR_RIGHT) {
                    MenuDialogMove(mCursor + 1);
                }
                if (dir == MENU_DIR_LEFT) {
                    MenuDialogMove(mCursor - 1);
                }
                handled = 1;
                break;
            case MENU_CONTROLLER:
            case MENU_GAMMA:
                handled = 1;
                break;
            case MENU_CENTERING:
                switch (dir) {
                    case MENU_DIR_NONE:
                        break;
                    case MENU_DIR_UP:
                        if (POSITION.y > CENTER_Y_MIN) {
                            POSITION.y--;
                        }
                        break;
                    case MENU_DIR_DOWN:
                        if (POSITION.y < CENTER_Y_MAX) {
                            POSITION.y++;
                        }
                        break;
                    case MENU_DIR_LEFT:
                        if (POSITION.x > CENTER_X_MIN) {
                            POSITION.x--;
                        }
                        break;
                    case MENU_DIR_RIGHT:
                        if (POSITION.x < CENTER_X_MAX) {
                            POSITION.x++;
                        }
                        break;
                }
                handled = 1;
                break;
        }
        if (!handled) {
            if (mMenu == MENU_MAIN) {
                if (dir == MENU_DIR_LEFT) {
                    MenuMainSelect();
                }
            } else if (dir == MENU_DIR_RIGHT) {
                while (mMenuDepth != 0) {
                    MenuPop();
                }
                if (mMenu != MENU_MAIN) {
                    MenuSwitch(MENU_MAIN);
                }
            }
        }
        mRepeatTicks = 0;
        if (mMenu == MENU_CONTROLLER) {
            MenuControllerInput(pressed);
        } else {
            if (BitTest(&pressed, PAD_START)) {
                MenuClose();
            }
            if (dir == MENU_DIR_NONE) {
                if (BitTest(&pressed, PAD_TRIANGLE)) {
                    if (mMenu == MENU_BRIEFING && mCursor > 0) {
                        MenuBriefingPage(mCursor - 1);
                    } else {
                        MenuPop();
                    }
                }
                if (mSelectHandlers[mMenu] != NULL && BitTest(&pressed, PAD_CROSS)) {
                    buttons |= 1 << PAD_START;
                    mSelectHandlers[mMenu]();
                }
            }
        }
    }

    if (buttons & PAD_DPAD_MASK) {
        if (mRepeatButtons != 0 || mRepeatDir == dir) {
            mRepeatButtons = buttons;
            mRepeatTicks++;
            if (mRepeatTicks > mRepeatDelay) {
                mRepeatTicks = 0;
                mRepeatButtons = buttons & PAD_BUTTONS_MASK;
                mRepeatCount++;
            }
            if (mRepeatCount >= 5) {
                if (mRepeatDelay != 0) {
                    mRepeatCount = 0;
                    mRepeatDelay--;
                } else {
                    mValueStep = (mRepeatCount >> 4) + 2;
                }
            }
        } else {
            mRepeatButtons = buttons;
            mRepeatTicks = 0;
            mRepeatCount = 0;
            mValueStep = 1;
            mRepeatDir = dir;
            if ((dir == MENU_DIR_LEFT || dir == MENU_DIR_RIGHT || mMenu == MENU_CENTERING) && mMenu != MENU_DIALOG &&
                mMenu != MENU_CONTROLLER) {
                mRepeatDelay = 1;
            } else {
                mRepeatDelay = 6;
            }
        }
    } else {
        mRepeatButtons = buttons;
        mRepeatDir = MENU_DIR_NONE;
        mRepeatCount = 0;
    }
    if (dir == MENU_DIR_UP || dir == MENU_DIR_DOWN) {
        SysPlaySong(SOUND_BLOCK_MENU, MENU_SOUND_MOVE, 0, 0);
    }
}

/* StreamHogBlock callback of the weapons menu's loads: a weapon icon TIM (tag: its row + 1,
 * starting with GLOKSIL.TIM) becomes mMap[row] and the next one is requested; after the last
 * one, WEAPDESC.TXT is loaded behind the strings table, then split into it (tag -1). */
void MenuWeaponStreamDone(u32 tag) {
    char name[24];
    EGSTexture tex;
    s32 weapon;
    s32 i;
    s32 busy;
    TextChar *icon;
    char *p;
    char **strings;

    if (tag < WEAPON_COUNT) {
        weapon = mListItems[tag].textIds - mTextIds.item;
        icon = &mMap[tag];
        tex.tim = mWorkBuffer;
        EGSTextureCreate(&tex);
        EGSTextureCreateSprite(&tex, icon, POSITION.x + 99, POSITION.y - 45, 0, 0);
        if (weapon == WEAPON_GLOCK_SILENCED) {
            MenuSaveClut(&tex);
            mImagesMenu = MENU_WEAPONS;
            DrawSync(0);
        } else {
            tex.image.cx = tex.image.cy = tex.image.cw = tex.image.ch = 0;
        }
        EGSTextureLoad(&tex);
        icon->pri = 3;
        DrawSync(0);
        do {
            if (mImagesMenu == MENU_WEAPONS) {
                weapon = WeaponGetNextID(weapon);
                if (weapon != WEAPON_GLOCK_SILENCED) {
                    strcpy(name, gWeaponInfo[weapon].name);
                    i = 0;
                    while (name[i] != '.') {
                        ASSERT_MENU(name[i] != '\0', 3570);
                        i++;
                    }
                    i++;
                    *(FileExt *)&name[i] = *(FileExt *)"TIM";
                    busy = StreamHogBlock(name, mWorkBuffer, WORK_BUFFER_SIZE, tag + 1, MenuWeaponStreamDone);
                } else {
                    busy = StreamHogBlock("WEAPDESC.TXT", MENU_STRINGS + WEAPON_COUNT, WORK_BUFFER_SIZE, -1, MenuWeaponStreamDone);
                }
            } else {
                busy = 0;
            }
        } while (busy != 0 && weapon != WEAPON_GLOCK_SILENCED);
    } else {
        p = (char *)(MENU_STRINGS + WEAPON_COUNT);
        strings = MENU_STRINGS;
        for (i = 0; i < WEAPON_COUNT; i++) {
            while (!(*p >= '0' && *p <= '9') && !(*p >= 'A' && *p <= 'Z') && *p != '.') {
                p++;
            }
            *strings++ = p;
            while (*p != '*') {
                p++;
            }
            *p = '\0';
        }
    }
}

/* Weapons menu: a row per weapon the player has, then the icons are streamed in. */
void MenuWeaponsBuild(void) {
    MenuItem *item = mListItems;
    s32 weapon = WEAPON_GLOCK_SILENCED;
    s32 i;

    do {
        item->count = 1;
        item->strings = &gUseMsgs[gWeaponInfo[weapon].nameMsg];
        item->textIds = &mTextIds.item[weapon];
        item++;
    } while ((weapon = WeaponGetNextID(weapon)) != WEAPON_GLOCK_SILENCED);
    mItemCounts[MENU_WEAPONS] = item - mListItems;
    if (mImagesMenu != MENU_WEAPONS) {
        for (i = 0; i < MENU_SPRITES; i++) {
            mMap[i].h = 0;
            mMap[i].w = 0;
        }
        mImagesMenu = MENU_WEAPONS;
        StreamHogBlock("GLOKSIL.TIM", mWorkBuffer, WORK_BUFFER_SIZE, 0, MenuWeaponStreamDone);
    }
}

/* Sized 12 (padding included): as a plain literal, ccpsx packs the next string with no word padding. */
static const char mMapFileFormat[12] = "MAP%d.TIM";

/* Map menu: loads the level's map images (MAP1.TIM...), places the player's arrow, and lists
 * the player ("Current Location") and the open primary objectives. */
void MenuMapBuild(void) {
    char name[24];
    EGSTexture tex;
    ScreenPos pt[2];
    VECTOR32 pos;
    s32 arrow[6];
    MenuItem *item = mListItems;
    char **row = mObjectiveRows[0];
    s32 maps = 0;
    s32 i;
    s32 j;
    s32 k;
    s32 angle;
    MenuQuad *quad;
    EGSFrame *frame;
    s32 cursor;

    row[1] = mCurrentLocationString;
    item->count = 2;
    item->strings = row;
    row += 2;
    item->textIds = mTextIds.item;
    item++;
    ASSERT_MENU(gObjectives != NULL, 3666);
    ASSERT_MENU(gObjectives->primaryCount <= MAP_MARKERS, 3667);
    if (mImagesMenu != MENU_MAP) {
        for (i = 0; i < MENU_SPRITES; i++) {
            mMap[i].h = 0;
            mMap[i].w = 0;
        }
        EGSDisplayBuildPoly4F(&mMapArrow[0], BGR_ARROW, 0, 0, 0, 0);
        EGSDisplayBuildPoly4F(&mMapArrow[1], 0, 0, 0, 0, 0);
        mMapArrow[0].z = 1;
        mMapArrow[1].z = 2;
        for (i = 0; i < MAP_MARKERS; i++) {
            EGSDisplayBuildPoly4F(&mMapMarkers[i].q[0], 0, 0, 0, 0, 0);
            EGSDisplayBuildPoly4F(&mMapMarkers[i].q[1], 0, 0, 0, 0, 0);
            mMapMarkers[i].q[1].z = 2;
        }
        tex.tim = mWorkBuffer;
        FlushAllStreamRequests();
        for (i = 0; i < MENU_SPRITES; i++) {
            sprintf(name, mMapFileFormat, i + 1);
            mImagesMenu = MENU_MAP;
            if (StreamHogBlock(name, mWorkBuffer, WORK_BUFFER_SIZE, 0, NULL) == 0) {
                StreamSynchronous();
                EGSTextureCreate(&tex);
                EGSTextureCreateSprite(&tex, &mMap[i], POSITION.x + PANEL_X, POSITION.y + PANEL_Y, 0, 0);
                if (i == 0) {
                    MenuSaveClut(&tex);
                } else {
                    tex.image.cx = tex.image.cy = tex.image.cw = tex.image.ch = 0;
                }
                DrawSync(0);
                EGSTextureLoad(&tex);
                mMap[i].pri = 3;
            } else {
                maps = i;
                break;
            }
        }
        mImagesMenu = MENU_MAP;
        if (maps > 0 && mMapLocators[gSysInfo.level] != NULL) {
            for (i = 0; i < maps; i++) {
                pos = gObjPlayer->move->pos;
                quad = mMapArrow;
                if (mMapLocators[gSysInfo.level](i, &pos, (u32 *)&pt[0])) {
                    mPlayerMapLocation.map = i;
                    frame = gObjPlayer->anim->frame;
                    pos.vx += frame->m[0][2];
                    pos.vz += frame->m[2][2];
                    mMapLocators[gSysInfo.level](i, &pos, (u32 *)&pt[1]);
                    pos.vy = pt[1].y - pt[0].y;
                    pos.vx = pt[1].x - pt[0].x;
                    angle = ratan2(pos.vy, pos.vx);
                    angle += 0x100;
                    if (angle < 0) {
                        angle += 0x1000;
                    }
                    angle = FIXED_INT(angle * 8); /* octant */
                    for (k = 0; k < 6; k++) {
                        arrow[k] = mArrowShapes[angle][k];
                    }
                    /* the arrow, then its outline one pixel larger */
                    for (k = 0; k < 2; k++) {
                        *(s32 *)&quad[k].x0 = MAP_XY(pt[0].x + arrow[2] + PANEL_X, pt[0].y + arrow[3] + PANEL_Y);
                        *(s32 *)&quad[k].x1 = MAP_XY(pt[0].x + arrow[0] + PANEL_X, pt[0].y + arrow[1] + PANEL_Y);
                        *(s32 *)&quad[k].x2 = MAP_XY(pt[0].x + PANEL_X, pt[0].y + PANEL_Y);
                        *(s32 *)&quad[k].x3 = MAP_XY(pt[0].x + arrow[4] + PANEL_X, pt[0].y + arrow[5] + PANEL_Y);
                        for (j = 0; j < 6; j++) {
                            if (arrow[j] > 0) {
                                arrow[j]++;
                            } else if (arrow[j] < 0) {
                                arrow[j]--;
                            }
                        }
                    }
                    break;
                }
            }
            if (i == maps) {
                mPlayerMapLocation.map = MAP_NONE;
            }
        } else {
            mPlayerMapLocation.map = MAP_NONE;
        }
    } else {
        setColorCode(mMapArrow, CODE_POLY_F4 | BGR_ARROW);
    }
    if (mObjectiveMapLocations[gSysInfo.level] != NULL) {
        for (i = 0; i < gObjectives->primaryCount; i++) {
            if (gObjectives != NULL && (gObjectives->unk18 & (1 << i)) && !(gObjectives->completed & (1 << i)) &&
                !(gObjectives->unk14 & (1 << i))) {
                row[1] = gObjectives->primaryTexts[i];
                item->count = 2;
                item->strings = row;
                row += 2;
                item->textIds = &mTextIds.item[(i + 1) * 2];
                item++;
            }
        }
    }
    if (mMap[0].w != 0) {
        mItemCounts[MENU_MAP] = item - mListItems;
    } else {
        mItemCounts[MENU_MAP] = 0;
    }
    cursor = mCursor;
    MenuMapMove(0);
    MenuMapMove(MENU_CURSOR_NONE);
    mCursor = cursor;
    mMoveHandlers[mMenu](cursor);
}

void MenuObjectivesBuild(void) {
    MenuItem *item = mListItems;
    u16 *ids = mTextIds.item;
    s32 i;
    s32 done;

    item->count = 1;
    item->textIds = ids++;
    item->strings = &mObjectivesHeading;
    item++;
    for (i = 0; i < gObjectives->primaryCount; i++) {
        if (gObjectives != NULL && (gObjectives->unk18 & (1 << i)) && !(gObjectives->completed & (1 << i)) &&
            !(gObjectives->unk14 & (1 << i))) {
            mObjectiveRows[i][1] = gObjectives->primaryTexts[i];
            item->count = 2;
            item->strings = mObjectiveRows[i];
            item->textIds = ids;
            ids += 2;
            item++;
        }
    }
    done = 0;
    for (i = 0; i < gObjectives->primaryCount; i++) {
        if (gObjectives != NULL && (gObjectives->unk18 & (1 << i)) && (gObjectives->completed & (1 << i)) &&
            !(gObjectives->unk14 & (1 << i))) {
            if (done == 0) {
                item->count = 1;
                item->textIds = ids++;
                item->strings = &mCompletedObjectivesHeading;
                item++;
            }
            done++;
            mObjectiveRows[i][1] = gObjectives->primaryTexts[i];
            item->count = 2;
            item->strings = mObjectiveRows[i];
            item->textIds = ids;
            ids += 2;
            item++;
        }
    }
    done = 0;
    for (i = 0; i < gObjectives->primaryCount; i++) {
        if (gObjectives != NULL && (gObjectives->unk18 & (1 << i)) && (gObjectives->unk14 & (1 << i))) {
            if (done == 0) {
                item->count = 1;
                item->textIds = ids++;
                item->strings = &mFailedObjectivesHeading;
                item++;
            }
            done++;
            mObjectiveRows[i][1] = gObjectives->primaryTexts[i];
            item->count = 2;
            item->strings = mObjectiveRows[i];
            item->textIds = ids;
            ids += 2;
            item++;
        }
    }
    mItemCounts[MENU_OBJECTIVES] = item - mListItems;
}

void MenuParametersBuild(void) {
    MenuItem *item = mListItems;
    u16 *ids = mTextIds.item;
    s32 i;
    s32 done;

    item->count = 1;
    item->textIds = ids++;
    item->strings = &mParametersHeading;
    item++;
    for (i = 0; i < gObjectives->count; i++) {
        if (gObjectives != NULL && (gObjectives->unk24 & (1 << i)) && !(gObjectives->unk20 & (1 << i))) {
            mObjectiveRows[i][1] = gObjectives->texts[i];
            item->count = 2;
            item->strings = mObjectiveRows[i];
            item->textIds = ids;
            ids += 2;
            item++;
        }
    }
    done = 0;
    for (i = 0; i < gObjectives->count; i++) {
        if (gObjectives != NULL && (gObjectives->unk24 & (1 << i)) && (gObjectives->unk20 & (1 << i))) {
            if (done == 0) {
                item->count = 1;
                item->textIds = ids++;
                item->strings = &mFailedParametersHeading;
                item++;
            }
            done++;
            mObjectiveRows[i][1] = gObjectives->texts[i];
            item->count = 2;
            item->strings = mObjectiveRows[i];
            item->textIds = ids;
            ids += 2;
            item++;
        }
    }
    if (item == &mListItems[1]) {
        item->count = 1;
        item++;
        mListItems[1].strings = &mNoneString;
        mListItems[1].textIds = ids;
    }
    mItemCounts[MENU_PARAMETERS] = item - mListItems;
}

/* Briefing menu: the three name lines and the current page. */
void MenuBriefingBuild(void) {
    MenuItem *items = mListItems;
    u16 *ids;
    char **names;
    s32 i;

    if (mItemChars->node == NULL) {
        s32 one;

        i = 0;
        one = 1;
        ids = mTextIds.item;
        names = gBriefings->names;
        mHighlightSize = 0;
        mHighlightPos = 0;
        mHighlightSizeDelta = 0;
        mHighlightPosDelta = 0;
        for (; i < 3; i++) {
            items[i].textIds = ids++;
            items[i].strings = names++;
            items[i].count = one;
        }
        items[3].count = 1;
        items[3].strings = &gBriefings->texts[mCursor];
        items[3].textIds = &mTextIds.item[3];
        mItemCounts[MENU_BRIEFING] = 4;
    }
}

/* Screen centering: shows the game view with only the help text boxed by mBackground[0],
 * and saves POSITION (in mCursor) for cancelling. */
void MenuCenteringBuild(void) {
    s32 i;
    u16 id;
    RECT *rect;

    InterfaceSetMode(IFACE_MODE_HUD);
    MenuSetHelp(HELP_NONE);
    for (i = 1; i < BACKGROUND_QUADS; i++) {
        EGSDisplayDeletePoly(gInterfaceWindow, &mBackground[i]);
    }
    for (i = 0; i < MAIN_ROWS; i++) {
        TextSetStringIntensity(mMainMenuTextIds[i], 0, 0, 0);
    }
    id = TextAddPersistentString(mCenteringString, mItemChars, 0, 0);
    TextSetStringJustification(id, 0);
    TextSetStringIntensity(id, RGB_HELP);
    rect = TextStringRect(id, 0);
    *(s32 *)&mBackground->x0 = MAP_XY(rect->x - 5, rect->y - 4);
    *(s32 *)&mBackground->x1 = MAP_XY(rect->x + rect->w + 5, rect->y - 4);
    *(s32 *)&mBackground->x2 = MAP_XY(rect->x - 5, rect->y + rect->h + 4);
    *(s32 *)&mBackground->x3 = MAP_XY(rect->x + rect->w + 5, rect->y + rect->h + 4);
    mTextIds.status = id;
    ((ScreenPos *)&mCursor)->x = POSITION.x;
    ((ScreenPos *)&mCursor)->y = POSITION.y;
    MenuShowGameView();
}

void MenuCheatsBuilt(void) {
    MenuItem *item = mCheatsItems;
    s32 flags = MenuCheatFlags();
    u32 i;

    for (i = 0; i < CHEAT_ROWS; i++, item++) {
        switch (item->count) {
            case 1:
                break;
            case TOGGLE_ITEM:
                if ((flags & (1 << i)) == (1 << i)) {
                    TextSetStringIntensity(item->textIds[1], RGB_GREEN_DIM);
                    TextSetStringIntensity(item->textIds[2], RGB_RED_DARK);
                } else {
                    TextSetStringIntensity(item->textIds[1], RGB_GREEN_DARK);
                    TextSetStringIntensity(item->textIds[2], RGB_RED_DIM);
                }
                break;
        }
    }
}

void MenuSettingsBuilt(void) {
    s32 i;

    MenuSoundTestDone(0);
    for (i = 0; i < 3; i++) { /* SETTING_SFX_VOLUME... */
        MenuSliderBuild(&MENU_BOXES[i], i * 16 - 0x47, MAX_VOLUME + 1, SysSoundGetMasterVolume(i));
    }
    MenuSetToggleColors(&mSettingsItems[SETTING_INTERFACE], gInterfaceOn, 0);
}

/* Level select starts at the current level. */
void MenuLevelsBuild(void) {
    mCursor = gSysInfo.level;
}

/* Controller menu: (re)starts editing from gJoyMap and shows its toggles and buttons. */
void MenuControllerBuilt(void) {
    s32 i;
    s32 action;
    MenuItem *item;
    u16 id;

    for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
        mJoyMap[i] = gJoyMap[i];
    }
    mControllerItems[CONTROL_PRESET].textIds[1] =
        TextReplaceString(mControllerItems[CONTROL_PRESET].textIds[1], mControllerPresetNames[MenuControllerPreset()]);
    item = mControllerItems;
    MenuSetToggleColors(item, EGSDeviceControllerVibrate(VIBRATE_QUERY, 0, 0) == VIBRATE_ENABLED, 0);
    item++;
    MenuSetToggleColors(item, JoystickGetFlightControls(), 0);
    for (i = 0; i < JOY_MAPPED_BUTTONS; i++) {
        action = mJoyMap[i];
        if (action >= 0) {
            id = TextReplaceString(mControllerItems[action + CONTROL_FIRST_ACTION].textIds[1], gButtonStrings[i]);
            do {
                TextSetStringJustification(id, 0);
                mControllerItems[action + CONTROL_FIRST_ACTION].textIds[1] = id;
            } while (0);
        }
    }
}

/* Gamma menu: the level bar over a dark-to-light ramp; the game is shown at full
 * ambient light while adjusting (mCursor holds the level). */
void MenuGammaBuilt(void) {
    MenuLine *line = mWorkBuffer;
    MenuQuad *quad;
    s32 level;

    MenuListMove(0);
    MenuSetHelp(HELP_ACCEPT_CANCEL);
    level = gAmbientLight & 0xFF;
    mImagesMenu = -1;
    gAmbientLight = 0;
    mCursor = level;
    EGSDisplayBuildLineF(line, 0xFF5C00, 0, 0);
    quad = (MenuQuad *)(line + 1);
    EGSDisplayBuildPoly4G(quad, 0x5A1E1E, MAP_XY(-0x89, -0x5F), MAP_XY(0x17, -0x5F), MAP_XY(-0x89, 0x37),
                          MAP_XY(0x17, 0x37), 0x5A1E1E, 0, 0);
    line->z = 1;
    quad->z = 2;
    EGSDisplayAddPoly(gInterfaceWindow, line);
    EGSDisplayAddPoly(gInterfaceWindow, quad);
    setSemiTrans(mBackground, 0);
    TextSetStringIntensity(*mGammaItems[0].textIds, RGB_SELECTED);
}

/* Eases the highlight box toward its target. The same four locals hold the deltas and then the
 * box's x, y, width and height (so they live to the end and cse keeps them, not expand_divmod's
 * copy, as the /4 operands); the corner sums are inline. */
void MenuHighlightUpdate(void) {
    s32 x, y, w, h;
    MenuQuad *quad;

    if (*(s32 *)&XY(mHighlightPosDelta) == 0 && mHighlightSizeDelta == 0) {
        x = XY(mHighlightPos).x - XY(mHighlightCurPos).x;
        y = XY(mHighlightPos).y - XY(mHighlightCurPos).y;
        w = XY(mHighlightSize).x - XY(mHighlightCurSize).x;
        h = XY(mHighlightSize).y - XY(mHighlightCurSize).y;
        XY(mHighlightPosDelta).x = x;
        XY(mHighlightPosDelta).y = y;
        XY(mHighlightSizeDelta).x = w;
        XY(mHighlightSizeDelta).y = h;
        XY(mHighlightPosStep).x = x / 4;
        XY(mHighlightPosStep).y = y / 4;
        XY(mHighlightSizeStep).x = w / 4;
        XY(mHighlightSizeStep).y = h / 4;
    }
    HILITE_STEP(XY(mHighlightCurPos).x, XY(mHighlightPos).x, XY(mHighlightPosStep).x);
    HILITE_STEP(((s16 *)&mHighlightCurPos)[1], XY(mHighlightPos).y, XY(mHighlightPosStep).y);
    HILITE_STEP(XY(mHighlightCurSize).x, XY(mHighlightSize).x, XY(mHighlightSizeStep).x);
    HILITE_STEP(((s16 *)&mHighlightCurSize)[1], XY(mHighlightSize).y, XY(mHighlightSizeStep).y);
    x = XY(mHighlightCurPos).x >> 6;
    y = XY(mHighlightCurPos).y >> 6;
    w = XY(mHighlightCurSize).x >> 6;
    h = XY(mHighlightCurSize).y >> 6;
    quad = &gMenuPolys[HIGHLIGHT_POLY];
    *(s32 *)&quad->x0 = MAP_XY(x, y);
    *(s32 *)&quad->x1 = MAP_XY(x + w, y);
    *(s32 *)&quad->x2 = MAP_XY(x, y + h);
    *(s32 *)&quad->x3 = MAP_XY(x + w, y + h);
}

/* the original's padding byte after the terminator is 0x01 */
static const char mHogPathFormat[16] = "\\%s\\MENU.HOG;1\0\1";

/* Sets the menu up: carves its memory out of the display packet area, the text windows,
 * the main menu and its frame, and opens the level's MENU.HOG for streaming. */
void MenuOpen(void) {
    char path[32];
    MenuChars *mem;
    TextChar *chars;
    MenuLine *lines;
    MenuItem *item;
    u32 i;
    s32 j;
    s32 top;
    s32 bottom;
    s32 a, b;
    TextChar *p;
    u8 *buffer;
    MenuPrims *prims;

    mem = EGSDisplayPacketAreaMalloc(sizeof(MenuChars) + WORK_BUFFER_SIZE + sizeof(MenuPrims));
    chars = mMainMenuChars = mem->mainMenu;
    p = mem->help;
    mHelpChars = p;
    p = mem->sprites;
    mItemChars = mem->item;
    buffer = (u8 *)(mem + 1);
    mMap = p;
    mWorkBuffer = buffer;
    prims = (MenuPrims *)(buffer + WORK_BUFFER_SIZE);
    mBackground = prims->background;
    mMapArrow = prims->mapArrow;
    gMenuPolys = prims->polys;
    mMapMarkers = prims->mapMarkers;
    mSavedClut = prims->savedClut;
    gMenuLines = prims->lines;
    lines = &prims->lines[MAIN_FRAME_LINES];
    mMenuHogHeader = LevelGetMenuHogHeader();
    InterfaceBuildMenuBackgroundPolys(mBackground);
    TextSpriteInitialize(mMainMenuChars, MAIN_MENU_CHARS);
    TextSpriteInitialize(mItemChars, ITEM_CHARS);
    TextSpriteInitialize(mHelpChars, HELP_CHARS);
    TextActivateAllWindows(0);
    mItemWindow = TextAddWindow(-0x8C, -0x55, 0xA5, 0x96);
    mMainMenuWindow = TextAddWindow(0x32, 0x16, 0x6E, 0x64);
    mMiniWindow = TextAddWindow(0x2C, -0x50, 0x6D, 0x46);
    mHelpWindow = TextAddWindow(-0x8C, 0x50, 0xA5, 0xA);
    TextSetWindowColor(mItemWindow, RGB_ITEM);
    TextSetWindowColor(mMiniWindow, RGB_ITEM);
    TextSetWindowColor(mMainMenuWindow, RGB_ITEM);
    TextSetWindowColor(mHelpWindow, RGB_HELP);
    TextSetWindowJustification(mMainMenuWindow, 0);
    TextSetWindowMini(mMiniWindow, 1);
    item = mItems = mMainMenuItems;
    for (i = 0, top = MAIN_MENU_Y, bottom = MAIN_MENU_Y + 0xB; i < MAIN_ROWS;
         top += MAIN_ROW_HEIGHT, bottom += MAIN_ROW_HEIGHT, i++, item++) {
        *item->textIds = TextAddString(mMainMenuWindow, *item->strings, -1, chars);
        if (*item->textIds == TEXT_NONE) {
            MenuClose();
            break;
        }
        TextSetStringSpeed(*item->textIds, 0x800);
        chars += TextStringLength(*item->textIds, 1);
        /* the row's frame */
        for (j = 0; j < 4; j++) {
            a = ((j & 2) ? MAIN_MENU_X + 0x6E : MAIN_MENU_X) | ((j & 2) ? bottom << 16 : top << 16);
            b = ((j & 1) ? MAIN_MENU_X + 0x6E : MAIN_MENU_X) | (!(j & 1) ? bottom << 16 : top << 16);
            EGSDisplayBuildLineF(&lines[j + i * 4], BGR_ITEM, a, b);
        }
    }
    EGSDisplayBuildPoly4F(&gMenuPolys[HIGHLIGHT_POLY], 0, 0, 0, 0, 0);
    gMenuPolys[HIGHLIGHT_POLY].z = 5;
    sprintf(path, mHogPathFormat, gLevelNames[gSysInfo.level]);
    OpenHogForStreaming(path, mMenuHogHeader);
    MenuMainMove(0);
    XY(mHighlightCurPos).x = MAIN_MENU_X;
    XY(mHighlightCurPos).y = 0x17;
    mHighlightSizeStep = 0;
    mHighlightPosStep = 0;
    mHighlightSizeDelta = 0;
    mHighlightPosDelta = 0;
    XY(mHighlightCurSize).x = 0;
    XY(mHighlightCurSize).y = 0xB;
    EGSDisplayFadeOff();
}

/* First tick of the menu: resets its state. */
void MenuReset(void) {
    MenuHideGameView();
    EGSDeviceControllerVibrate(VIBRATE_STOP, 0, 0);
    SysStopXA();
    SysPauseSound(1);
    mItemWindow = TEXT_WINDOW_NONE;
    mMainMenuWindow = TEXT_WINDOW_NONE;
    mHelpWindow = TEXT_WINDOW_NONE;
    mMiniWindow = TEXT_WINDOW_NONE;
    mHelp = HELP_NONE;
    mTextIds.status = TEXT_NONE;
    mMenu = MENU_MAIN;
    mCursor = 0;
    mMenuDepth = 0;
    mOpenTick = gSystemTick;
}

/* Leaves the menu: removes everything, frees its memory, restores the saved CLUT and the
 * game view and pops back to the game state. */
void MenuClose(void) {
    void (*leave)(void);
    MenuQuad *quad;
    MenuLine *line;

    if (mTextIds.status != TEXT_NONE) {
        TextRemoveString(TextReplaceString(mTextIds.status, (char *)mEmptyString));
        mTextIds.status = TEXT_NONE;
    }
    TextRemoveWindowNow(mItemWindow);
    TextRemoveWindowNow(mMainMenuWindow);
    leave = mLeaveHandlers[mMenu];
    if (leave != NULL || (mMenu == MENU_MAIN && (leave = mLeaveHandlers[mSubmenus[mCursor]]) != NULL)) {
        leave();
    }
    for (quad = gMenuPolys; quad < gMenuPolys + MENU_POLYS; quad++) {
        EGSDisplayDeletePoly(gInterfaceWindow, quad);
    }
    for (quad = mBackground; quad < mBackground + BACKGROUND_QUADS; quad++) {
        EGSDisplayDeletePoly(gInterfaceWindow, quad);
    }
    for (line = gMenuLines; line < gMenuLines + MENU_LINES; line++) {
        EGSDisplayDeletePoly(gInterfaceWindow, line);
    }
    TextRemoveWindowNow(mHelpWindow);
    TextRemoveWindowNow(mMiniWindow);
    MenuMapLeave();
    mOpenTick = -1;
    mBuildTick = -1;
    mItemChars = NULL;
    gMenuPolys = NULL;
    gMenuLines = NULL;
    TextActivateAllWindows(1);
    InterfaceSetMode(IFACE_MODE_HUD);
    EGSDisplayPacketAreaFree();
    InterfaceWeaponChange();
    SysStatePop();
    LoadImage(&mSavedClutRect, mSavedClut);
    StreamVramPage(14, 0);
    StreamVramPage(15, 0);
    StreamVramPage(30, 0);
    mImagesMenu = -1;
    EGSDisplayQueueInterrupt(MenuSoundTestDone, 0, 0xE0C00000);
    EGSFileClose(&mHogFile);
    MenuShowGameView();
    EGSDisplayFadeFull();
    EGSDisplayFade(-1, 30, NULL);
}

/* Adds the text of the current menu (or, on the main menu, of its row's menu) from item
 * mBuildFrom on, with its build and built handlers around. */
void MenuBuild(void) {
    TextChar *chars = mItemChars;
    MenuItem *item;
    s32 menu;
    s32 i;
    s32 window;

    if (mItemWindow != TEXT_WINDOW_NONE) {
        u16 none = TEXT_NONE;
        for (i = MENU_TEXT_IDS - 1; i >= 0; i--) {
            mTextIds.item[i] = none;
        }
        if (mMenu == MENU_MAIN) {
            menu = mSubmenus[mCursor];
        } else {
            menu = mMenu;
        }
        if (mBuildHandlers[menu] != NULL) {
            mBuildHandlers[menu]();
        }
        item = &mMenuItems[menu][mBuildFrom];
        if (menu == MENU_MAP || menu == MENU_GAMMA) {
            window = mMiniWindow;
            TextSetWindowMini(window, 1);
        } else {
            window = mItemWindow;
        }
        if (mMenu == MENU_BRIEFING && chars->node != NULL) {
            do {
                chars++;
            } while (chars->node != NULL);
        }
        if (item != NULL) {
            for (i = mBuildFrom; i < mItemCounts[menu]; i++, item++) {
                if (item->count != 0) {
                    if (item->count == 1) {
                        *item->textIds = TextAddString(window, *item->strings, -1, chars);
                    } else {
                        TextAddStringMulti(window, item->count, item->strings, -1, chars, item->textIds);
                    }
                    if (*item->textIds == TEXT_NONE) {
                        if (mMenu == MENU_MAP || (mMenu == MENU_MAIN && mSubmenus[mCursor] == MENU_MAP)) {
                            i = mItemCounts[menu];
                            continue;
                        }
                        MenuClose();
                        return;
                    }
                    chars += TextStringLength(*item->textIds, 1);
                    ASSERT_MENU(chars < mItemChars + ITEM_CHARS, 4686);
                }
            }
        }
        if (mBuiltHandlers[menu] != NULL) {
            mBuiltHandlers[menu]();
        }
        if (mMenu != MENU_MAIN) {
            mMoveHandlers[mMenu](mCursor);
        }
    }
}

/* SYS_STATE_MENU's tick: opens the menu on the first one, then builds the menu text when
 * due, animates and reads the pad. */
void MenuExecute(void) {
    if (gSystemTick < mOpenTick) {
        mIncomingInterfaceMode = 0;
        MenuReset();
        if (gPacketAreaMallocSize != 0) {
            InterfaceSetMode(IFACE_MODE_OFF);
        }
    }
    if (gPacketAreaMallocSize == 0) {
        InterfaceSetMode(IFACE_MODE_MENU);
        MenuOpen();
        mBuildTick = gSystemTick;
    }
    if (gSystemTick == mBuildTick) {
        MenuBuild();
    }
    if (gSystemTick >= mOpenTick) {
        if (mMenu == MENU_MAP) {
            MenuMapPulseMarkers();
        }
        if (mHighlightCurPos != mHighlightPos || mHighlightCurSize != mHighlightSize) {
            MenuHighlightUpdate();
        }
        MenuInput();
        TextUpdate();
        InterfaceAnimate();
    }
}
