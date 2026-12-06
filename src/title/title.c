#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "game.h"
#include "system.h"
#include "interface.h"
#include "movie.h"
#include "save.h"
#include "strings.h"
#include "text.h"

/*
 * title.ovl: the title screen menu and the memory card load/save screens
 * (TitleExecute, TitleSaveScreen). Card operations are queued and polled
 * through the libmcrd functions that live in movie.ovl.
 */

/* Title modes (mTitleMode). */
#define TITLE_MODE_MAIN 0      /* "New game" / "Load game" */
#define TITLE_MODE_MESSAGE 1   /* memory card message box */
#define TITLE_MODE_SAVE 2      /* "Do you wish to save your game?" */
#define TITLE_MODE_ATTRACT 3   /* 989 logo / Eidetic / intro movies */
#define TITLE_MODE_SLOTS 4     /* "Choose save slot to use" */
#define TITLE_MODE_SLOT 5      /* a slot was picked */
#define TITLE_MODE_INIT 6      /* first frame */
#define TITLE_MODE_NEW_GAME 7  /* exit: start a new game */
#define TITLE_MODE_LOAD_GAME 8 /* exit: load the saved game */
#define TITLE_MODE_DONE 9      /* exit: back to the game */

/* MemCardSync: finished command and result (libmcrd's McFunc* / McErr*) */
#define McFuncExist 1
#define McFuncAccept 2
#define McFuncReadFile 3
#define McFuncWriteFile 4

#define McErrNone 0
#define McErrCardNotExist 1
#define McErrCardInvalid 2
#define McErrNewCard 3
#define McErrNotFormat 4
#define McErrFileNotExist 5
#define McErrAlreadyExist 6
#define McErrBlockFull 7

/* MemCardSync return value */
#define MC_SYNC_IDLE -1 /* nothing registered */
#define MC_SYNC_BUSY 0
#define MC_SYNC_DONE 1

/* Memory card state (mCardState) */
#define CARD_OK 0            /* the Syphon Filter file is on the card */
#define CARD_NOT_FOUND 1
#define CARD_BAD 2
#define CARD_NOT_FORMATTED 4
#define CARD_NO_FILE 5
#define CARD_FULL 6
#define CARD_UNKNOWN 7       /* not checked yet */

/* Queued card operations (CardStartOp). */
#define CARD_OP_EXIST 0
#define CARD_OP_ACCEPT 1
#define CARD_OP_READ_HEADER 2
#define CARD_OP_WRITE_HEADER 3
#define CARD_OP_READ_SAVE 4
#define CARD_OP_SAVE 5
#define CARD_OP_SLOTS 7
#define CARD_OP_NONE 8

#define SAVE_SLOT_COUNT 5

/* Save file layout: mFileHeader, the SyphonHeader, then one save per slot. */
#define SAVE_HEADER_OFFSET 0x200
#define SAVE_DATA_OFFSET 0x280

#define CARD_BLOCK_SIZE 0x2000
#define CARD_BLOCK_COUNT 15

/* Message box types (TitleShowMessage) */
#define DLG_NONE 0
#define DLG_PRESS_X 1 /* "Press X to continue" */
#define DLG_NO_YES 2  /* No / Yes, answer passed to the callback */
#define DLG_BUSY 4    /* no choices; closed when the card operations are done */

/* Pad button bits */
#define PAD_TRIANGLE 4
#define PAD_CROSS 6
#define PAD_UP 12
#define PAD_RIGHT 13
#define PAD_DOWN 14
#define PAD_LEFT 15

/* Text intensities (TextSetStringIntensity r, g, b) */
#define TEXT_DIM 0x70, 0x70, 0x90
#define TEXT_LIT 0xA0, 0xC0, 0xF0

/* GPU primitive codes */
#define GP0_LINE_F2 0x40
#define GP0_POLY_F4 0x28
#define GP0_SEMI_TRANS 2
#define RGBC(code, rgb) ((code) << 24 | (rgb))

/* gSystemTick below this when the title starts: just booted, play the attract movies */
#define TITLE_BOOT_TICKS 40

/* libmcrd (linked into movie.ovl) */
typedef struct DIRENTRY {
    /* 0x00 */ char name[20];
    /* 0x14 */ s32 attr;
    /* 0x18 */ s32 size;
    /* 0x1C */ struct DIRENTRY *next;
    /* 0x20 */ s32 head;
    /* 0x24 */ char system[4];
} DIRENTRY; /* size 0x28 */

void MemCardStart(void);
void MemCardStop(void);
s32 MemCardExist(s32 chan);
s32 MemCardAccept(s32 chan);
s32 MemCardReadFile(s32 chan, char *file, void *adrs, s32 ofs, s32 bytes);
s32 MemCardWriteFile(s32 chan, char *file, void *adrs, s32 ofs, s32 bytes);
s32 MemCardGetDirentry(s32 chan, char *name, DIRENTRY *dir, s32 *files, s32 ofs, s32 max);
s32 MemCardSync(s32 mode, s32 *cmds, s32 *rslt);
s32 MemCardCreateFile(s32 chan, char *file, s32 blocks);
s32 MemCardFormat(s32 chan);
void MovieSetLoopFlag(s32 flag);

typedef struct TitleRGB {
    u8 r, g, b;
} TitleRGB;

typedef struct TitleColor {
    u8 r, g, b, cd;
} TitleColor;

typedef struct EGSSprite {
    /* 0x00 */ u8 unk00[0x14];
    /* 0x14 */ TitleRGB color;
    /* 0x17 */ u8 unk17[0x11];
    /* 0x28 */ u32 link; /* display list link, 0 when not displayed */
} EGSSprite; /* size 0x2C */

typedef struct EGSTexture {
    /* 0x00 */ void *data;
    /* 0x04 */ u8 unk04[0x2C];
} EGSTexture; /* size 0x30 */

/* EGSDisplay primitives: a list link and a type, then the GPU packet. */
typedef struct TitlePolyF4 {
    /* 0x00 */ void *next;
    /* 0x04 */ s32 type;
    /* 0x08 */ u32 tag;
    /* 0x0C */ union {
        u32 word;
        struct {
            u8 r, g, b, code;
        } c;
    } rgbc;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ s32 xy1;
    /* 0x18 */ s32 xy2;
    /* 0x1C */ s32 xy3;
    /* 0x20 */ s32 unk20;
} TitlePolyF4; /* size 0x24 */

typedef struct TitleLineF2 {
    /* 0x00 */ void *next;
    /* 0x04 */ s32 type;
    /* 0x08 */ u32 tag;
    /* 0x0C */ u32 rgbc;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ s32 xy1;
} TitleLineF2; /* size 0x18 */

#define XY(x, y) (((x) & 0xFFFF) | ((y) << 16))

typedef struct TitleRect {
    s16 x, y, w, h;
} TitleRect;

/* EGSDisplay primitive (0x28 bytes) */
typedef struct TitleBackground {
    /* 0x00 */ void *next;
    /* 0x04 */ u8 unk04[0x24];
} TitleBackground;

/* Both halves of a rect at once */
#define RECT_XY(r) (*(s32 *)&(r).x)
#define RECT_WH(r) (*(s32 *)&(r).w)

/* mTitleSelection: the highlight rect, 10.6 fixed point */
#define SEL_CUR 0
#define SEL_TARGET 1
#define SEL_STEP 2

/* Saved mode and menu item (TitlePushMode) */
typedef struct TitleModeStackEntry {
    s16 item;
    s16 mode;
} TitleModeStackEntry;

/* One line of a menu: count strings (1 = plain, 2+ = choices on one line). */
typedef struct TitleMenuEntry {
    /* 0x00 */ s32 count;
    /* 0x04 */ char **strings;
    /* 0x08 */ u16 *textIds;
} TitleMenuEntry; /* size 0xC */

/* Header block at SAVE_HEADER_OFFSET of the save file. */
typedef struct SyphonHeader {
    /* 0x00 */ s32 level[SAVE_SLOT_COUNT]; /* level saved in each slot, 0 = empty */
    /* 0x14 */ s32 levelCopy[SAVE_SLOT_COUNT]; /* written alongside level, never read */
    /* 0x28 */ s16 lastSlot;
    /* 0x2A */ s16 lastSlotCopy;
    /* 0x2C */ u8 unused2C[0x54];
} SyphonHeader; /* size 0x80 */

/* main.exe */
void EGSDisplayBuildPoly4F(void *poly, u32 color, s32 xy0, s32 xy1, s32 xy2, s32 xy3);
void EGSDisplayBuildLineF(void *line, u32 color, s32 xy0, s32 xy1);
void EGSDisplayAddPoly(void *camera, void *poly);
void EGSDisplayDeletePoly(void *camera, void *poly);
void EGSDisplayAddSprite(void *camera, EGSSprite *sprite);
void EGSDisplayDeleteSprite(void *camera, EGSSprite *sprite);
void *EGSDisplayPacketAreaMalloc(s32 size);
void EGSDisplayPacketAreaFree(void);
void EGSDisplayTextOverMovies(s32 on);
void EGSTextureCreate(EGSTexture *tex);
void EGSTextureLoad(EGSTexture *tex);
void EGSTextureCreateSprite(EGSTexture *tex, EGSSprite *sprite, s32 x, s32 y, s32 arg4, s32 arg5);
void EGSTextureSetSpriteTransparency(EGSSprite *sprite, s32 on);
void EGSDeviceControllerRead(u8 **pad, s32 port);
void SysLoadData(char *path, void *addr, s32 size);
void SysChangeLevel(s32 level);
void SaveGetDataBuffer(void **buf, s32 *size);
void SaveMemoryCardLoaded(void);
void InterfaceAnimate(void);
u8 TextAddWindow(s32 x, s32 y, s32 w, s32 h);
void TextRemoveWindowNow(u8 window);
void TextSpriteInitialize(void *buf, s32 count);
u16 TextAddString(u8 window, char *str, s32 ticks, EGSSprite *sprites);
void TextAddStringMulti(u8 window, s32 count, char **strs, s32 ticks, EGSSprite *sprites, u16 *ids);
void TextSetStringIntensity(u16 id, s32 r, s32 g, s32 b);
TitleRect *TextStringRect(u16 id, s32 arg1);
s32 TextStringLength(u16 id, s32 arg1);

/* .bss */
static s32 mCardOpQueue[10];             /* card op queue (ring) */
static TitlePolyF4 mCardOutline[13];     /* memory card outline */
static TitleLineF2 mCardOutlineEdges[13][2];  /* memory card outline edges */
static TitleLineF2 mCardGrid[30];     /* memory card grid */
static TitlePolyF4 mSelectionHighlight;         /* selection highlight */

/* commons: psylink lays them out after the .bss */
TitleRect mTitleSelection[3]; /* highlight: current, target, step (10.6 fixed point) */
u8 mFileBuffer[0x200];
u16 mTitleString[8];
s32 mNewMenu;
SyphonHeader mSyphonHeader;
EGSSprite mTitleScreenSprite[2];
EGSSprite *mTitleSprites;
TitleBackground bkgd; /* never set up by this overlay */
TitleModeStackEntry mTitleModeStack[10];

static void TitleMainConfirm(void);
static void TitleMessageConfirm(void);
static void TitleSaveConfirm(void);
static void TitleAttractNext(void);
static void TitleSlotsConfirm(void);
static void TitleMainSelect(s32 item);
static void TitleMenuSelect(s32 item);
static void TitleSlotsSelect(s32 item);
static void TitleMainShown(void);
static void TitleMenuShown(void);
static void TitleAttractShown(void);
static void TitleSlotsShown(void);
static void TitleMainUpdate(void);

#define EMPTY_STR ((char *)mEmptyString)

/* message per MemCardSync error */
static char *mCardErrorMessages[8] = {
    EMPTY_STR,
    "\n\nMemory card not found",
    "\n\nMemory card seems to be bad.\nPlease replace and retry",
    "\n\nMemory card has been unexpectedly changed...\n\nPlease try again",
    "\n\nMemory card isn't formatted.\nFormat now?",
    "\n\nMemory card doesn't have a \nSyphon Filter slot on it yet.\nWould you like to create one?",
    "\n\nOverwrite existing save game?",
    "There is no room on memory card to save a game.\nPlease insert a different memory card and try again",
};
/* message per card operation */
static char *mCardOpMessages[10] = {
    EMPTY_STR, "Searching memory card", EMPTY_STR, EMPTY_STR, "Reading save data",
    EMPTY_STR, EMPTY_STR, EMPTY_STR, EMPTY_STR, EMPTY_STR,
};
static const char mFormatCompleteMsg[] = "\n\nFormat complete";
static const char mSaveCompleteMsg[] = "\n\nSave complete";
static char *mNoYesChoices[2] = {"\nNo\t", "Yes"};
static char *mPressXChoices[1] = {"\nPress %x to continue"};
static char *mSavePromptMsg = "\n\nDo you wish to save your game?";
static char *mSaveNoYesChoices[2] = {"\nNo\t", "Yes"};
static char *mCancelMsg = "\nCancel";
static char *mChooseSlotMsg = "Choose save slot to use\n";
static char *mEmptySlotMsg = "--- Empty Slot ---";
static char *mCardFullMsg = "This memory card is full.  Syphon Filter requires one block on the memory card.  "
                          "You will not be able to save your game to this memory card.  Continue anyway?";
static char *mOverwriteSlotMsg = "\n\nDo you wish to overwrite this slot?";
/* attract movies */
static MovieInfo mAttractMovies[3] = {
    {"\\SOL\\989LOGO", 0x140, 0xF0},
    {"\\SOL\\EIDETIC", 0x140, 0xF0},
    {"\\SOL\\INTRO", 0x140, 0xF0, 0, 0x28, 1},
};
static s32 mSaveSlot = 0; /* selected save slot */
u32 mMovieInterruptTime = 0;
u8 mTitleWindow = 0xFF;
static s16 mCardQueueHead = 0; /* card op queue: last taken */
static s16 mCardQueueTail = 0; /* card op queue: last added */
static s32 mCardState = CARD_UNKNOWN; /* memory card state */
static char *mMessageText = NULL;       /* message box text */
/* message box menu */
static TitleMenuEntry mMessageMenu[2] = {{1, &mMessageText, &mTitleString[0]}, {0, NULL, &mTitleString[1]}};
static s32 mMessageType = DLG_NONE;            /* message box type */
static void (*mMessageCallback)(s32) = NULL; /* message box callback */
static s32 mCardMessagesOff = 0;            /* card messages are suppressed */
/* save prompt menu */
static TitleMenuEntry mSaveMenu[2] = {{1, &mSavePromptMsg, &mTitleString[0]}, {2, mSaveNoYesChoices, &mTitleString[1]}};
/* slot menu */
static TitleMenuEntry mSlotMenu[7] = {{1, &mChooseSlotMsg, &mTitleString[0]}};
u32 mTitleMode = TITLE_MODE_INIT;
static s32 mTitleMenuLines[6] = {2, 2, 2, 0, 0, 0}; /* menu lines per mode */
TitleMenuEntry *mTitleMenuTable[6] = {NULL, mMessageMenu, mSaveMenu, NULL, mSlotMenu, NULL};
s32 mTitleModeStackDepth = 0;
s32 mCurItem = 0;
void (*mCardSuccessCallback)(void) = NULL;
void (*mCardFailedCallback)(void) = NULL;
static s32 mPadLast = -1; /* pad buttons last frame */

/* memory card file header: "SC", icon frames, title, CLUT, icon */
const u8 mFileHeader[0x280] = {
    0x53, 0x43, 0x13, 0x01, 0x82, 0x72, 0x82, 0x99, 0x82, 0x90, 0x82, 0x88, 0x82, 0x8F, 0x82, 0x8E,
    0x81, 0x40, 0x82, 0x65, 0x82, 0x89, 0x82, 0x8C, 0x82, 0x94, 0x82, 0x85, 0x82, 0x92, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x18, 0x63, 0xB5, 0x56, 0x73, 0x4E, 0x31, 0x46, 0xEF, 0x3D, 0xAD, 0x35, 0x6B, 0x2D, 0x29, 0x25,
    0x08, 0x21, 0xE7, 0x1C, 0xC6, 0x18, 0xA5, 0x14, 0x84, 0x10, 0x63, 0x0C, 0x21, 0x04, 0x00, 0x80,
    0xEC, 0xCC, 0x9A, 0xCA, 0xAB, 0xA9, 0xDC, 0xCE, 0xEE, 0x9C, 0x88, 0xA7, 0x8A, 0x69, 0xD9, 0xEE,
    0xDD, 0x79, 0x3B, 0x75, 0x57, 0x87, 0xA5, 0xDD, 0xBC, 0xA6, 0x16, 0x33, 0x33, 0xE3, 0x74, 0xDC,
    0x8B, 0xE5, 0x45, 0xED, 0x5D, 0xF2, 0x54, 0xBA, 0x69, 0xF4, 0x8D, 0x35, 0x95, 0xF9, 0x34, 0xA7,
    0x67, 0xFE, 0x7F, 0x00, 0x50, 0xFF, 0x4E, 0x95, 0xE7, 0x6A, 0xE7, 0x2E, 0xFB, 0x7B, 0xFA, 0x75,
    0x5B, 0xA0, 0x13, 0x05, 0x35, 0xA2, 0x40, 0x79, 0x29, 0xD2, 0x07, 0x91, 0x03, 0xE5, 0x21, 0x77,
    0x67, 0x74, 0x1F, 0xF1, 0x02, 0x6F, 0x62, 0x87, 0x9A, 0x37, 0xCB, 0xF4, 0xD4, 0x1A, 0x85, 0xBA,
    0xCC, 0x58, 0x41, 0xFB, 0x4B, 0x30, 0xA7, 0xDD, 0xCD, 0x59, 0x74, 0xFF, 0x6F, 0x42, 0xB8, 0xDE,
    0xCE, 0xAA, 0xCD, 0x15, 0xD7, 0x8B, 0xC7, 0xEE, 0xCC, 0x48, 0x12, 0x11, 0x11, 0x41, 0xB7, 0xCD,
    0xED, 0xDE, 0xBC, 0xEC, 0xCE, 0xCB, 0xED, 0xDE, 0xFE, 0xCE, 0x9A, 0xEB, 0xCE, 0x8B, 0xEC, 0xEF,
    0xEE, 0x9D, 0x5C, 0xC9, 0x9C, 0x99, 0xD8, 0xEF, 0xEE, 0xCA, 0x37, 0x66, 0x66, 0xE4, 0xB5, 0xEE,
    0xDD, 0xE8, 0x56, 0xED, 0x7E, 0xF3, 0x95, 0xEE, 0xAD, 0xF6, 0x8C, 0x46, 0x96, 0xF9, 0x55, 0xDD,
    0x8B, 0xFE, 0x7F, 0x11, 0x52, 0xFF, 0x6E, 0xC8, 0xE9, 0x7A, 0xE7, 0x4E, 0xFC, 0x7B, 0xFA, 0xA7,
    0x6C, 0xB1, 0x24, 0x17, 0x47, 0xB3, 0x51, 0x8A, 0x4A, 0xD5, 0x18, 0xA4, 0x14, 0xE7, 0x53, 0x89,
    0x99, 0x88, 0x2F, 0xF4, 0x33, 0x7E, 0xA5, 0xB9, 0xDC, 0x6C, 0xDC, 0xF5, 0xD5, 0x3B, 0xD9, 0xDE,
    0xEE, 0x9D, 0x54, 0xFB, 0x4B, 0x62, 0xEC, 0xEE, 0xEE, 0x9D, 0x95, 0xFF, 0x7F, 0x74, 0xEC, 0xEF,
    0xEE, 0xBC, 0xCD, 0x26, 0xD7, 0xAC, 0xEA, 0xEF, 0xDC, 0x6A, 0x24, 0x43, 0x23, 0x53, 0xD9, 0xDE,
    0xED, 0xEE, 0xCE, 0xEE, 0xEE, 0xEC, 0xEE, 0xDE, 0xFE, 0xEF, 0xCC, 0xFE, 0xEF, 0xBD, 0xFE, 0xEF,
    0xFE, 0xDF, 0x8D, 0xFE, 0xEF, 0xBC, 0xFC, 0xEF, 0xFE, 0xDE, 0x89, 0xBC, 0xDB, 0xE8, 0xE9, 0xEF,
    0xFE, 0xEE, 0x88, 0xEE, 0xAE, 0xF7, 0xE8, 0xEF, 0xFE, 0xFB, 0xAD, 0x78, 0xB8, 0xFB, 0xC7, 0xEF,
    0xCE, 0xFE, 0x9F, 0x74, 0x87, 0xFF, 0x9E, 0xEE, 0xFC, 0x8B, 0xE9, 0x9E, 0xFD, 0x8C, 0xFB, 0xEA,
    0x8D, 0xC5, 0x56, 0x5A, 0x7A, 0xC5, 0x84, 0xBC, 0x7C, 0xEB, 0x7A, 0xD9, 0x78, 0xEA, 0xA8, 0xBB,
    0xDB, 0xBE, 0x6F, 0xF9, 0x86, 0x9F, 0xEB, 0xCD, 0xFE, 0xBF, 0xED, 0xF7, 0xE7, 0x7C, 0xFE, 0xEF,
    0xFE, 0xEF, 0x79, 0xFC, 0x7C, 0xC5, 0xFF, 0xEF, 0xFE, 0xEE, 0xBB, 0xFF, 0x8F, 0xD9, 0xFE, 0xEF,
    0xFE, 0xDE, 0xDE, 0x47, 0xE8, 0xCD, 0xED, 0xEF, 0xED, 0x8C, 0x56, 0x86, 0x57, 0x85, 0xEB, 0xDE,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

/* per mode: confirm pressed */
static void (*const mModeConfirmFuncs[6])(void) = {
    TitleMainConfirm, TitleMessageConfirm, TitleSaveConfirm, TitleAttractNext, TitleSlotsConfirm, NULL,
};
/* per mode: select item */
static void (*const mModeSelectFuncs[6])(s32) = {
    TitleMainSelect, TitleMenuSelect, TitleMenuSelect, NULL, TitleSlotsSelect, NULL,
};
/* per mode: menu built */
static void (*const mModeShownFuncs[6])(void) = {
    TitleMainShown, TitleMenuShown, TitleMenuShown, TitleAttractShown, TitleSlotsShown, NULL,
};
/* per mode: every frame */
static void (*const mModeUpdateFuncs[6])(void) = {TitleMainUpdate, NULL, NULL, NULL, NULL, NULL};

/* Bit test tolerant of an unaligned base. words is a modified param, so each call copies
 * &pressed into its own pseudo (cse then shares it across the skipped calls). */
static inline u32 BitTest(u32 *words, s32 bit) {
    s32 misalign = (u32)words & 3;

    if (misalign) {
        bit = misalign * 8 + bit;
        words = (u32 *)((u32)words & ~3);
    }
    {
        s32 idx = bit >> 5;
        u32 mask = 1 << (bit & 0x1F);
        return words[idx] & mask;
    }
}

#define TITLE_ASSERT(cond, line) \
    if (!(cond)) EGSDebugAssert(1, 0, mTitleSourceFile, line)

static void TitlePushMode(u32 mode);
static void TitlePopMode(void);
static void CardQueueOp(s32 op);
static s32 CardDequeueOp(void);
static void CardClearQueue(void);
static void TitleShowMessage(char *msg, u32 type, s32 unused, void (*cb)(s32));
static s32 CardHandleResult(s32 result);
static void CardStartOp(s32 op);
static void CardFullAnswered(s32 yes);
static void TitleAttractNext(void);
static void TitleBuildSlotMenu(void);
static void TitleSaveDone(void);
static void CardSaveWritten(void);
static void CardSaveLoaded(void);

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))

#define SLIDE(f)                                                                     \
    if (ABS(mTitleSelection[SEL_STEP].f) > ABS(mTitleSelection[SEL_CUR].f - mTitleSelection[SEL_TARGET].f)) { \
        mTitleSelection[SEL_STEP].f = 0;                                                    \
        mTitleSelection[SEL_CUR].f = mTitleSelection[SEL_TARGET].f;                                 \
    } else {                                                                         \
        mTitleSelection[SEL_CUR].f += mTitleSelection[SEL_STEP].f;                                \
    }

/* Memory card drawing colours; the piece being drawn glows */
#define CARD_FILL_COLOR 0x5A281E
#define CARD_EDGE_COLOR 0xB4645A
#define CARD_GRID_COLOR 0x461E28
#define CARD_GLOW_COLOR 0xFFB478
#define CARD_GLOW_COLOR2 0xF0B478

/* Memory card outline: 14 pairs of outer/inner points (x | y << 16). */
static const s32 mCardOutlinePoints[14][2] = {
    { 0xFFD1007B, 0xFFD60072 }, { 0xFFD1FF85, 0xFFD6FF8A }, { 0xFFDAFF7C, 0xFFDCFF84 },
    { 0x0026FF7C, 0x001CFF84 }, { 0x0030FF86, 0x0026FF8E }, { 0x0035FF8B, 0x0026FF98 },
    { 0x0035FFF0, 0x0026FFEB }, { 0x002BFFFA, 0x0026FFF6 }, { 0x002B0078, 0x00260065 },
    { 0x001F0084, 0x001F006C }, { 0x00050084, 0x0004006C }, { 0xFFFD0084, 0xFFF80078 },
    { 0xFFDA0084, 0xFFDC0078 }, { 0xFFD1007B, 0xFFD60072 },
};

/*
 * Keys: one `i` for every loop; grid loop x values are givs of i; `e = mCardOutlineEdges[i]` puts the
 * symbol in a reg so cse rewrites &mCardOutlineEdges[i][1] as e-base + 24 (a hoistable movable).
 *
 * Builds (frame 0) and shows/hides the memory card drawing a piece at a time;
 * frame counts up to 12.
 */
u8 AnimateMemCardScreen(u8 on, s32 frame) {
    s32 i;
    s32 x;
    s32 nPolys;
    s32 nLines;
    TitleLineF2 *line;

    if (frame <= 0 && on) {
        const s32 (*pt)[2] = mCardOutlinePoints;
        TitlePolyF4 *poly = mCardOutline;
        TitleLineF2 *edge = mCardOutlineEdges[0];

        line = mCardGrid;
        for (i = 0; i < ARRAY_COUNT(mCardOutline); i++, pt++) {
            s32 nextOuter, nextInner;

            nextOuter = pt[1][0];
            nextInner = pt[1][1];
            EGSDisplayBuildPoly4F(poly, CARD_FILL_COLOR, pt[0][0], pt[0][1], nextOuter, nextInner);
            poly->type = 2;
            poly++;
            EGSDisplayBuildLineF(edge, CARD_EDGE_COLOR, pt[0][0], nextOuter);
            edge->type = 1;
            edge++;
            EGSDisplayBuildLineF(edge, CARD_EDGE_COLOR, pt[0][1], nextInner);
            edge->type = 1;
            edge++;
        }
        for (i = 0; i < 20; i++) {
            x = i * 12 - 118;
            EGSDisplayBuildLineF(line, CARD_GRID_COLOR, XY(x, -42), XY(x, 38));
            line->type = 7;
            line++;
        }
        for (i = 0; i < 8; i++) {
            x = i * 10 - 37;
            /* (u16)x: the and blocks loop.c's x << 16 giv, combine folds it away later */
            EGSDisplayBuildLineF(line, CARD_GRID_COLOR, XY(-124, (u16)x), XY(120, (u16)x));
            line->type = 7;
            line++;
        }
        EGSDisplayBuildLineF(line++, CARD_EDGE_COLOR, XY(-11, 48), XY(128, 48));
        EGSDisplayBuildLineF(line, CARD_EDGE_COLOR, XY(128, 35), XY(128, 48));
    }
    if (frame < 0) {
        return on;
    }
    if (on) {
        nPolys = ARRAY_COUNT(mCardOutline) * frame / 12;
        nLines = ARRAY_COUNT(mCardGrid) * frame / 12;
        {
            TitlePolyF4 *polys = mCardOutline;

            for (i = 0; i < nPolys; i++) {
                if (polys[i].next == NULL) {
                    EGSDisplayAddPoly(gTextCamera, &polys[i]);
                } else {
                    mCardOutline[i].rgbc.word = RGBC(GP0_POLY_F4, CARD_FILL_COLOR);
                }
                {
                    TitleLineF2 *e = mCardOutlineEdges[i];

                    if (e->next == NULL) {
                        EGSDisplayAddPoly(gTextCamera, e);
                        EGSDisplayAddPoly(gTextCamera, &mCardOutlineEdges[i][1]);
                    }
                }
            }
        }
        {
            TitleLineF2 *lines = mCardGrid;

            for (i = 0; i < nLines; i++) {
                if (lines[i].next == NULL) {
                    EGSDisplayAddPoly(gTextCamera, &lines[i]);
                } else {
                    mCardGrid[i].rgbc = RGBC(GP0_LINE_F2, CARD_GRID_COLOR);
                }
            }
        }
    } else {
        nPolys = ARRAY_COUNT(mCardOutline) - ARRAY_COUNT(mCardOutline) * frame / 12;
        nLines = ARRAY_COUNT(mCardGrid) - ARRAY_COUNT(mCardGrid) * frame / 12;
        for (i = 0; i < nPolys; i++) {
            TitlePolyF4 *poly = &mCardOutline[i];

            if (poly->next != NULL) {
                EGSDisplayDeletePoly(gTextCamera, poly);
                EGSDisplayDeletePoly(gTextCamera, &mCardOutlineEdges[i][0]);
                EGSDisplayDeletePoly(gTextCamera, &mCardOutlineEdges[i][1]);
            }
        }
        for (i = 0; i < nLines; i++) {
            line = &mCardGrid[i];
            if (line->next != NULL) {
                EGSDisplayDeletePoly(gTextCamera, line);
            }
        }
    }
    if (nPolys < ARRAY_COUNT(mCardOutline)) {
        TitlePolyF4 *poly;

        mCardOutline[nPolys].rgbc.word = RGBC(GP0_POLY_F4, CARD_GLOW_COLOR);
        poly = &mCardOutline[nPolys];
        if (poly->next == NULL) {
            EGSDisplayAddPoly(gTextCamera, poly);
        }
    }
    if (nLines < ARRAY_COUNT(mCardGrid)) {
        TitleLineF2 *last = &mCardGrid[nLines];

        last->rgbc = RGBC(GP0_LINE_F2, CARD_GLOW_COLOR2);
        if (last->next == NULL) {
            EGSDisplayAddPoly(gTextCamera, last);
        }
    }
    return 1;
}

static const char mTitleSourceFile[] = "bin/title.c";
static const char mSaveFileName[] = "BASCUS-94240SYPHON";

/* Starts sliding the selection highlight to a new rect. */
static void TitleSelectionMoveTo(s32 x, s32 y, s32 w, s32 h) {
    RECT_XY(mTitleSelection[SEL_TARGET]) = ((x << 6) & 0xFFFF) | (y << 22);
    RECT_WH(mTitleSelection[SEL_TARGET]) = ((w << 6) & 0xFFFF) | (h << 22);
    mTitleSelection[SEL_STEP].x = (mTitleSelection[SEL_TARGET].x - mTitleSelection[SEL_CUR].x) / 8;
    mTitleSelection[SEL_STEP].y = (mTitleSelection[SEL_TARGET].y - mTitleSelection[SEL_CUR].y) / 8;
    mTitleSelection[SEL_STEP].w = (mTitleSelection[SEL_TARGET].w - mTitleSelection[SEL_CUR].w) / 8;
    mTitleSelection[SEL_STEP].h = (mTitleSelection[SEL_TARGET].h - mTitleSelection[SEL_CUR].h) / 8;
}

/* Moves the selection highlight one step. */
static void TitleSelectionStep(void) {
    s32 x, y, x2, y2;

    SLIDE(x);
    SLIDE(y);
    SLIDE(w);
    SLIDE(h);
    x = mTitleSelection[SEL_CUR].x >> 6;
    y = mTitleSelection[SEL_CUR].y >> 6;
    x2 = x + (mTitleSelection[SEL_CUR].w >> 6);
    y2 = y + (mTitleSelection[SEL_CUR].h >> 6);
    mSelectionHighlight.xy0 = XY(x, y);
    mSelectionHighlight.xy1 = XY(x2, y);
    mSelectionHighlight.xy2 = XY(x, y2);
    mSelectionHighlight.xy3 = XY(x2, y2);
}

/* Pushes the current mode and switches to a new one. */
static void TitlePushMode(u32 mode) {
    TITLE_ASSERT(mTitleModeStackDepth < 10, 0x360);
    TITLE_ASSERT(mode < 6, 0x361);
    if (mTitleMode != TITLE_MODE_ATTRACT) {
        mTitleModeStack[mTitleModeStackDepth].mode = mTitleMode;
        mTitleModeStack[mTitleModeStackDepth].item = mCurItem;
        mTitleModeStackDepth++;
    }
    mTitleMode = mode;
    mNewMenu = 1;
    mCurItem = 0;
}

/* Back to the previous mode. */
static void TitlePopMode(void) {
    if (mTitleModeStackDepth >= 2) {
        if (mTitleMode != TITLE_MODE_MESSAGE && mTitleMode != TITLE_MODE_SLOT) {
            CardClearQueue();
        }
        mNewMenu = 1;
        mTitleModeStackDepth--;
        mCurItem = mTitleModeStack[mTitleModeStackDepth].item;
        mTitleMode = mTitleModeStack[mTitleModeStackDepth].mode;
    }
}

static void TitleOpen(void) {
    s32 i;

    mTitleWindow = TextAddWindow(-124, -38, 232, 79);
    EGSDisplayFadeFull();
    EGSDisplayFade(-1, 0x33, NULL);
    mTitleModeStackDepth = 0;
    MemCardStart();
    mCardState = CARD_UNKNOWN;
    CardQueueOp(CARD_OP_ACCEPT);
    mTitleSprites = EGSDisplayPacketAreaMalloc(0x2418);
    TextSpriteInitialize(mTitleSprites, 0xD2);
    EGSDisplayBuildPoly4F(&mSelectionHighlight, 0xB46450, 0, 0, 0, 0);
    mSelectionHighlight.type = 1;
    mSelectionHighlight.rgbc.c.code |= GP0_SEMI_TRANS;
    EGSDisplayAddPoly(gTextCamera, &mSelectionHighlight);
    for (i = 0; i < 3; i++) {
        RECT_XY(mTitleSelection[i]) = RECT_WH(mTitleSelection[i]) = 0;
    }
}

static void TitleClose(void) {
    MemCardStop();
    mCardState = CARD_UNKNOWN;
    EGSDisplayDeletePoly(gTextCamera, &mSelectionHighlight);
    InterfaceSetMode(IFACE_MODE_NONE);
    TextRemoveWindowNow(mTitleWindow);
    EGSDisplayPacketAreaFree();
    if (bkgd.next != NULL) {
        EGSDisplayDeletePoly(gInterfaceWindow, &bkgd);
    }
}

/* Queues a card operation. */
static void CardQueueOp(s32 op) {
    if (++mCardQueueTail >= 10) {
        mCardQueueTail = 0;
    }
    mCardOpQueue[mCardQueueTail] = op;
    TITLE_ASSERT(mCardQueueTail != mCardQueueHead, 0x3DD);
}

/* Takes the next queued card operation. */
static s32 CardDequeueOp(void) {
    if (mCardQueueHead == mCardQueueTail) {
        return CARD_OP_NONE;
    }
    if (++mCardQueueHead >= 10) {
        mCardQueueHead = 0;
    }
    return mCardOpQueue[mCardQueueHead];
}

static void CardClearQueue(void) {
    mCardQueueHead = -1;
    mCardQueueTail = -1;
    mCardSuccessCallback = NULL;
    mCardFailedCallback = NULL;
}

/* Shows a message box (MSG_*); cb gets the chosen item. */
static void TitleShowMessage(char *msg, u32 type, s32 unused, void (*cb)(s32)) {
    if (mCardMessagesOff == 0) {
        if (mTitleMode != TITLE_MODE_MESSAGE) {
            TitlePushMode(TITLE_MODE_MESSAGE);
        } else {
            if (msg == mMessageText) {
                return;
            }
            mNewMenu = 1;
        }
        mMessageCallback = cb;
        mMessageText = msg;
        mMessageType = type;
        switch (type) {
        case DLG_NONE:
            EGSDebugAssert(1, 0, mTitleSourceFile, 0x417);
            break;
        case DLG_PRESS_X:
            mMessageMenu[1].count = type;
            mMessageMenu[1].strings = mPressXChoices;
            break;
        case DLG_BUSY:
            mMessageMenu[1].count = 0;
            mMessageMenu[1].strings = NULL;
            break;
        case DLG_NO_YES:
            mMessageMenu[1].count = type;
            mMessageMenu[1].strings = mNoYesChoices;
            break;
        }
    }
}

/* "Format now?" answered. */
static void CardFormatAnswered(s32 yes) {
    if (yes) {
        MemCardSync(0, NULL, NULL);
        if (CardHandleResult(MemCardFormat(0))) {
            mCardState = CARD_NO_FILE;
            CardStartOp(mCardQueueHead < mCardQueueTail ? mCardOpQueue[mCardQueueHead] : CARD_OP_NONE);
        }
    }
}

/* "Create a slot?" answered. */
static void CardCreateFileAnswered(s32 yes) {
    s32 i;

    if (yes) {
        MemCardSync(0, NULL, NULL);
        if (CardHandleResult(MemCardCreateFile(0, mSaveFileName, 1))) {
            mCardState = CARD_OK;
            MemCardWriteFile(0, mSaveFileName, mFileHeader, 0, sizeof(mFileHeader));
            for (i = 0; i < SAVE_SLOT_COUNT; i++) {
                mSyphonHeader.level[i] = 0;
                mSyphonHeader.levelCopy[i] = 0;
            }
            mSyphonHeader.lastSlot = 0;
            mSyphonHeader.lastSlotCopy = 0;
            TitleBuildSlotMenu();
            MemCardSync(0, NULL, NULL);
            CardStartOp(mCardQueueHead < mCardQueueTail ? mCardOpQueue[mCardQueueHead] : CARD_OP_NONE);
        }
    } else {
        CardClearQueue();
    }
}

/* "Overwrite this slot?" answered. */
static void CardOverwriteAnswered(s32 yes) {
    void *buf;
    s32 size;

    if (yes) {
        SavePrepareMemoryCardSave();
        SaveGetDataBuffer(&buf, &size);
        MemCardWriteFile(0, mSaveFileName, buf, size * mSaveSlot + SAVE_DATA_OFFSET, size);
        mSyphonHeader.level[mSaveSlot] = gSysInfo.level;
        mCardSuccessCallback = CardSaveWritten;
        mSyphonHeader.levelCopy[mSaveSlot] = gSysInfo.level;
        CardQueueOp(CARD_OP_WRITE_HEADER);
    } else {
        while (mTitleModeStackDepth >= 2) {
            TitlePopMode();
        }
    }
}

/* Handles a MemCardSync result; returns nonzero on success. */
static s32 CardHandleResult(s32 result) {
    void (*cb)(void);

    if (result == McErrNone) {
        if (mCardQueueHead >= mCardQueueTail) {
            mCardFailedCallback = NULL;
            cb = mCardSuccessCallback;
            if (cb != NULL) {
                mCardSuccessCallback = NULL;
                cb();
            }
        }
        return 1;
    }
    switch (result) {
    case McErrNewCard:
        mCardState = CARD_UNKNOWN;
        break;
    case McErrCardNotExist:
        mCardState = CARD_NOT_FOUND;
        break;
    case McErrBlockFull:
        mCardState = CARD_FULL;
        break;
    case McErrFileNotExist:
        mCardState = CARD_NO_FILE;
        break;
    case McErrNotFormat:
        mCardState = CARD_NOT_FORMATTED;
        break;
    default:
        mCardState = CARD_BAD;
        break;
    case McErrAlreadyExist:
        break;
    }
    cb = mCardFailedCallback;
    if (cb != NULL) {
        mCardFailedCallback = NULL;
        cb();
        return 0;
    }
    switch (result) {
    case McErrNewCard:
        CardStartOp(CARD_OP_ACCEPT);
        break;
    case McErrCardNotExist:
    case McErrCardInvalid:
    case McErrAlreadyExist:
    case McErrBlockFull:
        TitleShowMessage(mCardErrorMessages[result], DLG_PRESS_X, 0, NULL);
        CardClearQueue();
        break;
    case McErrFileNotExist:
        TitleShowMessage(mCardErrorMessages[result], DLG_NO_YES, 0, CardCreateFileAnswered);
        break;
    case McErrNotFormat:
        TitleShowMessage(mCardErrorMessages[result], DLG_NO_YES, 0, CardFormatAnswered);
        break;
    default:
        EGSDebugAssert(1, 0, mTitleSourceFile, 0x50B);
        break;
    }
    return 0;
}

/* Starts a card operation and shows its message. */
static void CardStartOp(s32 op) {
    void *buf;
    s32 size;

    if (op == CARD_OP_NONE) {
        return;
    }
    switch (op) {
    case CARD_OP_EXIST:
        MemCardExist(0);
        break;
    case CARD_OP_ACCEPT:
        MemCardAccept(0);
        break;
    case CARD_OP_READ_HEADER:
        MemCardReadFile(0, mSaveFileName, &mSyphonHeader, SAVE_HEADER_OFFSET, sizeof(SyphonHeader));
        break;
    case CARD_OP_WRITE_HEADER:
        mSyphonHeader.lastSlot = mSyphonHeader.lastSlotCopy = mSaveSlot;
        MemCardWriteFile(0, mSaveFileName, &mSyphonHeader, SAVE_HEADER_OFFSET, sizeof(SyphonHeader));
        break;
    case CARD_OP_READ_SAVE:
        if (mSyphonHeader.level[mSaveSlot] != 0) {
            SaveGetDataBuffer(&buf, &size);
            MemCardReadFile(0, mSaveFileName, buf, size * mSaveSlot + SAVE_DATA_OFFSET, size);
        }
        break;
    case CARD_OP_SAVE:
        if (mSyphonHeader.level[mSaveSlot] > 0) {
            TitleShowMessage(mOverwriteSlotMsg, DLG_NO_YES, 0, CardOverwriteAnswered);
        } else {
            CardOverwriteAnswered(1);
        }
        break;
    case CARD_OP_SLOTS:
        TitlePushMode(TITLE_MODE_SLOTS);
        break;
    }
    if (*mCardOpMessages[op] != '\0') {
        TitleShowMessage(mCardOpMessages[op], DLG_BUSY, 0, NULL);
    }
}

static inline void SpriteSetRGB(EGSSprite *sprite, u8 r, u8 g, u8 b) {
    sprite->color.r = r;
    sprite->color.g = g;
    sprite->color.b = b;
}

static inline void SpriteGetRGB(TitleRGB *c, EGSSprite *sprite) {
    c->r = sprite->color.r;
    c->g = sprite->color.g;
    c->b = sprite->color.b;
}

static inline void SpritePutRGB(EGSSprite *sprite, TitleRGB *c) {
    sprite->color.r = c->r;
    sprite->color.g = c->g;
    sprite->color.b = c->b;
}

/* Black, the starting colour of the menu sprites. */
static const TitleColor mBlack = { 0, 0, 0, 0 };

/* Loads the "New game" / "Load game" sprites. */
static void TitleLoadMenuSprites(void) {
    EGSTexture tex;
    TitleColor black = mBlack;
    char *files[2] = { "\\COMMON\\NEWB.TIM;1", "\\COMMON\\LOADB.TIM;1" };
    void *addr;
    s32 i;

    addr = mTitleSprites;
    tex.data = mTitleSprites;
    for (i = 0; i < 2; i++) {
        SysLoadData(files[i], &addr, 0x4000);
        EGSTextureCreate(&tex);
        EGSTextureLoad(&tex);
        if (i == 0) {
            EGSTextureCreateSprite(&tex, &mTitleScreenSprite[i], 60, 165, 0, 0);
        } else {
            EGSTextureCreateSprite(&tex, &mTitleScreenSprite[i], 60, 196, 0, 0);
        }
        SpriteSetRGB(&mTitleScreenSprite[i], black.r, black.g, black.b);
        EGSTextureSetSpriteTransparency(&mTitleScreenSprite[i], 1);
    }
    TextSpriteInitialize(mTitleSprites, 0xD2);
}

/* "This memory card is full" answered. */
static void CardFullAnswered(s32 yes) {
    if (yes) {
        TitleClose();
        mTitleMode = TITLE_MODE_NEW_GAME;
    }
}

/* Main menu: X pressed. */
static void TitleMainConfirm(void) {
    s32 i;

    MovieSetLoopFlag(0);
    SysStopMovie();
    EGSDisplayTextOverMovies(0);
    InterfaceSetMode(IFACE_MODE_MEMCARD);
    for (i = 0; i < 2; i++) {
        TitleColor black = mBlack;
        const u8 *c = &black.r; /* reads via const u8 * are RTX_UNCHANGING: loop hoists them above the copy */

        SpriteSetRGB(&mTitleScreenSprite[i], c[0], c[1], c[2]);
    }
    switch (mCurItem) {
    case 0: {
        DIRENTRY dir[CARD_BLOCK_COUNT];
        s32 nFiles;
        s32 j;
        s32 blocks;

        while (mCardQueueHead < mCardQueueTail) {
            MemCardSync(0, NULL, NULL);
            CardStartOp(CardDequeueOp());
        }
        MemCardSync(0, NULL, NULL);
        if (mCardState == CARD_NO_FILE && CardHandleResult(MemCardGetDirentry(0, "*", dir, &nFiles, 0, CARD_BLOCK_COUNT))) {
            blocks = 0;
            for (j = 0; j < nFiles; j++) {
                blocks += (dir[j].size + CARD_BLOCK_SIZE - 1) / CARD_BLOCK_SIZE;
            }
            if (blocks >= CARD_BLOCK_COUNT) {
                mCardMessagesOff = 0;
                TitleShowMessage(mCardFullMsg, DLG_NO_YES, 1, CardFullAnswered);
                break;
            }
        }
        CardFullAnswered(1);
        break;
    }
    case 1:
        CardQueueOp(CARD_OP_SLOTS);
        CardQueueOp(CARD_OP_WRITE_HEADER);
        CardQueueOp(CARD_OP_READ_SAVE);
        mCardSuccessCallback = CardSaveLoaded;
        break;
    }
}

/* Message box: X pressed. */
static void TitleMessageConfirm(void) {
    s32 item;
    void (*cb)(s32);

    if (mMessageType != DLG_BUSY) {
        item = mCurItem;
        TitlePopMode();
        cb = mMessageCallback;
        mMessageType = DLG_NONE;
        if (cb != NULL) {
            mMessageCallback = NULL;
            cb(item);
        }
    }
}

/* Save prompt: X pressed. */
static void TitleSaveConfirm(void) {
    mCardMessagesOff = 0;
    switch (mCurItem) {
    case 0:
    default:
        TitleClose();
        mTitleMode = TITLE_MODE_DONE;
        break;
    case 1:
        if (mCardState != CARD_NOT_FOUND) {
            if (mCardState != CARD_OK) {
                CardQueueOp(CARD_OP_WRITE_HEADER);
            }
            CardQueueOp(CARD_OP_SLOTS);
            CardQueueOp(CARD_OP_SAVE);
        } else {
            CardHandleResult(McErrCardNotExist);
        }
        break;
    }
}

/* Attract mode: next movie, back to the menu after the last. */
static void TitleAttractNext(void) {
    if (gSystemTick >= mMovieInterruptTime && (mCurItem != 0 || !gMovieOpenFlag)) {
        SysStopMovie();
        if (++mCurItem < ARRAY_COUNT(mAttractMovies)) {
            UnpauseTerrainStream();
            SysPlayMovie(&mAttractMovies[mCurItem]);
            mMovieInterruptTime = gSystemTick + 20;
        } else {
            TitlePushMode(TITLE_MODE_MAIN);
        }
    }
}

/* Slot menu: X pressed. */
static void TitleSlotsConfirm(void) {
    if (mCurItem < mTitleMenuLines[TITLE_MODE_SLOTS] - 1) {
        mSaveSlot = mCurItem - 1;
        TITLE_ASSERT((u32)mSaveSlot < SAVE_SLOT_COUNT, 0x67F);
        TitlePushMode(TITLE_MODE_SLOT);
    } else {
        CardClearQueue();
        TitlePopMode();
    }
}

static void TitleMainSelect(s32 item) {
    if (item >= mTitleMenuLines[TITLE_MODE_MAIN]) {
        item = 0;
    }
    if (item < 0) {
        item = mTitleMenuLines[TITLE_MODE_MAIN] - 1;
    }
    mCurItem = item;
}

static void TitleMenuSelect(s32 item) {
    TitleMenuEntry *menu;
    s32 count;
    u16 *ids;
    TitleRect *rect;

    if (mTitleMode != TITLE_MODE_MESSAGE || mMessageType == DLG_NO_YES) {
        menu = mTitleMenuTable[mTitleMode];
        count = menu[1].count;
        ids = menu[1].textIds;
        if (item >= count) {
            item = 0;
        }
        if (item < 0) {
            item = count - 1;
        }
        TextSetStringIntensity(ids[mCurItem], TEXT_DIM);
        mCurItem = item;
        TextSetStringIntensity(ids[item], TEXT_LIT);
        rect = TextStringRect(ids[mCurItem], 0);
        rect->x -= 3;
        rect->y -= 2;
        rect->w += 6;
        rect->h += 4;
        TitleSelectionMoveTo(rect->x, rect->y, rect->w, rect->h);
    }
}

static void TitleSlotsSelect(s32 item) {
    TitleMenuEntry *entry;
    TitleRect *rect;

    if (item <= 0) {
        item = mTitleMenuLines[TITLE_MODE_SLOTS] - 1;
    } else if (item >= mTitleMenuLines[TITLE_MODE_SLOTS]) {
        item = 1;
    }
    entry = &mSlotMenu[0];
    TextSetStringIntensity(*entry->textIds, TEXT_LIT);
    entry = &mSlotMenu[mCurItem];
    TextSetStringIntensity(*entry->textIds, TEXT_DIM);
    entry = &mTitleMenuTable[mTitleMode][item];
    mCurItem = item;
    TextSetStringIntensity(*entry->textIds, TEXT_LIT);
    rect = TextStringRect(*entry->textIds, 0);
    rect->x -= 3;
    rect->y -= 2;
    rect->w += 6;
    rect->h += 4;
    TitleSelectionMoveTo(rect->x, rect->y, rect->w, rect->h);
}

/* Main menu shown: title movie behind it. */
static void TitleMainShown(void) {
    MovieInfo movie = { "\\SOL\\TITLE", 320, 240 };

    InterfaceSetMode(IFACE_MODE_NONE);
    InterfaceForceOff();
    InterfaceAnimate();
    RECT_XY(mTitleSelection[SEL_CUR]) = RECT_WH(mTitleSelection[SEL_CUR]) = 0;
    mTitleSelection[SEL_CUR].x = 1;
    {
        EGSSprite *sprites = mTitleScreenSprite;

        if (sprites[0].link == 0) {
            EGSDisplayAddSprite(gTextCamera, &sprites[0]);
            EGSDisplayAddSprite(gTextCamera, &sprites[1]);
        }
    }
    SysPlayMovie(&movie);
    MovieSetLoopFlag(1);
    EGSDisplayTextOverMovies(1);
}

/* Message box / save prompt shown. */
static void TitleMenuShown(void) {
    TitleMenuEntry *menu;
    s32 i;

    menu = mTitleMenuTable[mTitleMode];
    TextSetStringIntensity(*menu[0].textIds, TEXT_LIT);
    menu++;
    if (mTitleMenuLines[mTitleMode] >= 2 && menu->count >= 2) {
        for (i = 0; i < menu->count; i++) {
            if (i == mCurItem) {
                TextSetStringIntensity(menu->textIds[i], TEXT_LIT);
            } else {
                TextSetStringIntensity(menu->textIds[i], TEXT_DIM);
            }
        }
    }
}

/* Attract mode started. */
static void TitleAttractShown(void) {
    if (mCurItem == 0) {
        UnpauseTerrainStream();
        SysPlayMovie(&mAttractMovies[0]);
        mMovieInterruptTime = gSystemTick + 20;
    } else {
        TitleAttractNext();
    }
}

/* Slot menu shown: start on the last used slot. */
static void TitleSlotsShown(void) {
    if (mCardState == CARD_OK) {
        mCurItem = mSyphonHeader.lastSlot + 1;
    } else {
        TitlePopMode();
    }
}

static void TitleMainUpdate(void) {
    TitleRGB c;
    s32 i;

    if (mTitleMode == TITLE_MODE_MAIN) {
        if (mCardState == CARD_OK) {
            if (mTitleMenuLines[TITLE_MODE_MAIN] != 2) {
                mTitleMenuLines[TITLE_MODE_MAIN] = 2;
            }
        } else if (mTitleMenuLines[TITLE_MODE_MAIN] == 2) {
            mTitleMenuLines[TITLE_MODE_MAIN] = 1;
            if (mCurItem > 0) {
                mCurItem = 0;
            }
        }
    }
    for (i = 0; i < 2; i++) {
        SpriteGetRGB(&c, &mTitleScreenSprite[i]);
        if (i >= mTitleMenuLines[TITLE_MODE_MAIN] || mCardState == CARD_UNKNOWN || mTitleMode != TITLE_MODE_MAIN) {
            if (c.r == 0) {
                continue;
            }
            if (c.r > 10) {
                c.r -= 10;
            } else {
                c.r = 0;
            }
            c.g = c.b = c.r;
            SpritePutRGB(&mTitleScreenSprite[i], &c);
            continue;
        } else if (i == mCurItem) {
            if (c.r == 200) {
                continue;
            }
            if (c.r < 190) {
                c.r += 10;
            } else {
                c.r = 200;
            }
            c.g = c.b = c.r;
            SpritePutRGB(&mTitleScreenSprite[i], &c);
            continue;
        } else {
            if (c.r == 70) {
                continue;
            }
            if (c.r > 80) {
                c.r -= 10;
            } else if (c.r < 60) {
                c.r += 10;
            } else {
                c.r = 70;
            }
        }
        c.g = c.b = c.r;
        SpritePutRGB(&mTitleScreenSprite[i], &c);
    }
}

/* Builds the text of the current menu. */
static void TitleBuildMenu(void) {
    TitleMenuEntry *menu;
    s32 i;
    s32 sprites;

    sprites = 0;
    menu = mTitleMenuTable[mTitleMode];
    TitleSelectionMoveTo(0, 0, 0, 0);
    for (i = 7; i >= 0; i--) {
        mTitleString[i] = 0xFFFF;
    }
    if (mTitleWindow != 0xFF) {
        TextRemoveWindowNow(mTitleWindow);
        if (menu != NULL) {
            TextSetWindowJustification(mTitleWindow, mTitleMode == TITLE_MODE_MAIN);
            for (i = 0; i < mTitleMenuLines[mTitleMode]; i++, menu++) {
                if (menu->count != 0) {
                    if (menu->count == 1) {
                        *menu->textIds = TextAddString(mTitleWindow, *menu->strings, -1, &mTitleSprites[sprites]);
                    } else {
                        TextAddStringMulti(mTitleWindow, menu->count, menu->strings, -1, &mTitleSprites[sprites],
                                           menu->textIds);
                    }
                    TITLE_ASSERT(*menu->textIds != 0xFFFF, 0x7F8);
                    TextSetStringIntensity(*menu->textIds, TEXT_DIM);
                    sprites += TextStringLength(*menu->textIds, 1);
                }
            }
        }
    }
    mNewMenu = 0;
    if (mModeShownFuncs[mTitleMode] != NULL) {
        mModeShownFuncs[mTitleMode]();
    }
    if (mModeSelectFuncs[mTitleMode] != NULL) {
        mModeSelectFuncs[mTitleMode](mCurItem);
    }
}

/* Reads the pad and runs the current mode's handlers. */
static void TitleReadPad(void) {
    u8 *pad;
    u32 pressed;
    u16 buttons;
    s32 res;

    EGSDeviceControllerRead(&pad, 0);
    buttons = *(u16 *)(pad + 4);
    pressed = buttons & ~mPadLast;
    mPadLast = buttons;
    if (pad[0] != 0xFF && pressed != 0) {
        TITLE_ASSERT(mModeConfirmFuncs[mTitleMode] != NULL, 0x821);
        res = BitTest(&pressed, PAD_CROSS);
        if (res) {
            mModeConfirmFuncs[mTitleMode]();
        }
        if (mModeSelectFuncs[mTitleMode] != NULL) {
            res = BitTest(&pressed, PAD_DOWN);
            if (!res) {
                res = BitTest(&pressed, PAD_RIGHT);
                if (!res || mCurItem >= mTitleMenuLines[mTitleMode] - 1) {
                    goto up;
                }
            }
            mModeSelectFuncs[mTitleMode](mCurItem + 1);
        up:
            res = BitTest(&pressed, PAD_UP);
            if (!res) {
                res = BitTest(&pressed, PAD_LEFT);
                if (!res || mCurItem <= 0) {
                    goto back;
                }
            }
            mModeSelectFuncs[mTitleMode](mCurItem - 1);
        }
    back:
        if (mTitleMode != TITLE_MODE_MESSAGE) {
            res = BitTest(&pressed, PAD_TRIANGLE);
            if (res) {
                TitlePopMode();
            }
        }
    }
}

/* Fills in the slot menu from the save header. */
static void TitleBuildSlotMenu(void) {
    s32 i;

    if (mCardState == CARD_UNKNOWN) {
        mCardState = CARD_OK;
    }
    for (i = 0; i < SAVE_SLOT_COUNT;) {
        i++;
        mSlotMenu[i].count = 1;
        mSlotMenu[i].textIds = &mTitleString[i];
        if (mSyphonHeader.level[i - 1] > 0) {
            mSlotMenu[i].strings = &gLevelPrettyNames[mSyphonHeader.level[i - 1]];
        } else {
            mSlotMenu[i].strings = &mEmptySlotMsg;
        }
    }
    i++;
    mSlotMenu[i].count = 1;
    mSlotMenu[i].strings = &mCancelMsg;
    mSlotMenu[i].textIds = &mTitleString[i];
    mTitleMenuLines[TITLE_MODE_SLOTS] = i + 1;
}

void TitleExecute(void) {
    s32 type;
    s32 result;
    s32 i;

    InterfaceAnimate();
    if (mTitleMode >= TITLE_MODE_NEW_GAME) {
        if (gInterfaceCurrentMode == IFACE_MODE_NONE) {
            for (i = 0; i < 2; i++) {
                if (&mTitleScreenSprite[i].link != NULL /* always true (original bug) */) {
                    EGSDisplayDeleteSprite(gTextCamera, &mTitleScreenSprite[i]);
                }
            }
            SysStatePop();
            switch ((s32)mTitleMode) {
            case TITLE_MODE_LOAD_GAME:
                SaveMemoryCardLoaded();
                break;
            case TITLE_MODE_NEW_GAME:
                SysChangeLevel(0);
                break;
            case TITLE_MODE_DONE:
                break;
            }
        } else {
            TitleMainUpdate();
        }
        return;
    }
    if (mTitleMode == TITLE_MODE_INIT) {
        TitleOpen();
        TitleLoadMenuSprites();
        mCardMessagesOff = 1;
        if ((u32)gSystemTick < TITLE_BOOT_TICKS) {
            TitlePushMode(TITLE_MODE_ATTRACT);
        } else {
            TitlePushMode(TITLE_MODE_MAIN);
        }
    }
    if (mModeUpdateFuncs[mTitleMode] != NULL) {
        mModeUpdateFuncs[mTitleMode]();
    }
    if (mCardState != CARD_UNKNOWN || mTitleMode == TITLE_MODE_ATTRACT) {
        if (mNewMenu) {
            TitleBuildMenu();
        } else {
            TitleReadPad();
            if (mTitleMode >= TITLE_MODE_INIT) {
                return;
            }
        }
        if (mTitleMode == TITLE_MODE_ATTRACT) {
            if (!gMovieOpenFlag) {
                TitleAttractNext();
            }
            return;
        }
    }
    switch (MemCardSync(1, &type, &result)) {
    case MC_SYNC_BUSY:
        break;
    case MC_SYNC_IDLE:
        if ((mTitleMode != TITLE_MODE_MESSAGE || mMessageType == DLG_BUSY) && mTitleMode != TITLE_MODE_SLOTS &&
            mCardQueueHead < mCardQueueTail) {
            CardStartOp(CardDequeueOp());
        } else {
            CardStartOp(CARD_OP_EXIST);
        }
        break;
    case MC_SYNC_DONE:
        if (mTitleMode == TITLE_MODE_MESSAGE && mMessageType == DLG_BUSY && mCardQueueHead >= mCardQueueTail) {
            TitlePopMode();
        }
        switch ((u32)type) {
        case McFuncExist:
            if (result == McErrNewCard) {
                mCardState = CARD_UNKNOWN;
                CardStartOp(CARD_OP_ACCEPT);
            } else if (result == McErrCardNotExist) {
                if (mCardState != result) {
                    mCardState = result;
                    while (mTitleMode != TITLE_MODE_SAVE && mTitleMode != TITLE_MODE_MAIN) {
                        TitlePopMode();
                    }
                    CardClearQueue();
                }
            } else if (mCardState == CARD_OK) {
                CardHandleResult(result);
            } else if (mCardState == CARD_UNKNOWN) {
                CardStartOp(CARD_OP_READ_HEADER);
            }
            break;
        case McFuncAccept:
            if (CardHandleResult(result) && mCardState == CARD_UNKNOWN) {
                CardStartOp(CARD_OP_READ_HEADER);
            }
            break;
        case McFuncReadFile:
            if (mCardState == CARD_UNKNOWN) {
                mCardFailedCallback = CardClearQueue;
            }
            if (CardHandleResult(result)) {
                TitleBuildSlotMenu();
            }
            break;
        case McFuncWriteFile:
            CardHandleResult(result);
            break;
        }
        break;
    }
    if (RECT_XY(mTitleSelection[SEL_STEP]) != 0 || RECT_WH(mTitleSelection[SEL_STEP]) != 0) {
        TitleSelectionStep();
    }
    TextUpdate();
}

static void TitleSaveDone(void) {
    TitleClose();
    mTitleMode = TITLE_MODE_DONE;
}

/* Save written. */
static void CardSaveWritten(void) {
    TitleShowMessage(mSaveCompleteMsg, DLG_PRESS_X, 0, (void (*)(s32))TitleSaveDone);
}

/* Save loaded: start it, or a new game if the slot was empty. */
static void CardSaveLoaded(void) {
    if (mSyphonHeader.level[mSaveSlot] != 0) {
        TitleClose();
        mTitleMode = TITLE_MODE_LOAD_GAME;
    } else {
        TitleClose();
        mTitleMode = TITLE_MODE_NEW_GAME;
    }
}

void TitleSaveScreen(void) {
    TitleOpen();
    TitlePushMode(TITLE_MODE_SAVE);
    InterfaceSetMode(IFACE_MODE_MEMCARD);
    mCurItem = 1;
    mCardMessagesOff = 1;
}
