#include "common.h"
#include "system.h"
#include "scratch.h"
#include "game.h"

#include "gameobj.h"
#include "text.h"
#include "egsframe.h"
#include "main.h"
#include "egsdisp.h"
#include "camera.h"
#include "gamecam.h"

/*
 * Text windows, strings and floating markers. Its .text starts with the marker and
 * justify helpers (they once ended hotbox.c); its .rdata starts with the font tables
 * at 0x800123C8 (no {1, 1, 1, 0} head).
 */

/* One displayed character: a GsSPRITE plus two words (0x2C bytes). */
typedef struct TextChar {
    /* 0x00 */ u32 attribute;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ u16 w;
    /* 0x0A */ u16 h;
    /* 0x0C */ u16 tpage;
    /* 0x0E */ u8 u;
    /* 0x0F */ u8 v;
    /* 0x10 */ s16 cx;
    /* 0x12 */ s16 cy;
    /* 0x14 */ u8 r;
    /* 0x15 */ u8 g;
    /* 0x16 */ u8 b;
    /* 0x17 */ u8 pad17;
    /* 0x18 */ s16 mx;
    /* 0x1A */ s16 my;
    /* 0x1C */ s16 scalex;
    /* 0x1E */ s16 scaley;
    /* 0x20 */ s32 rotate;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 node; /* gTextCamera sprite list node, 0: not displayed */
} TextChar;

/* A string shown in a text window (0x1C bytes); ids are (serial << 8) | index. */
typedef struct TextString {
    /* 0x00 */ TextChar *chars;
    /* 0x04 */ u32 startTick;
    /* 0x08 */ u32 endTick; /* -1: forever */
    /* 0x0C */ u16 length;
    /* 0x0E */ u16 xOffset;
    /* 0x10 */ u8 r;
    /* 0x11 */ u8 g;
    /* 0x12 */ u8 b;
    /* 0x13 */ u8 lines;
    /* 0x14 */ u8 flags; /* TEXT_STR_* */
    /* 0x15 */ u8 serial;
    /* 0x16 */ u16 speed; /* reveal speed (chars << 12 per tick); markers: the object id */
    /* 0x18 */ struct TextString *next; /* continuation (multi-line) */
} TextString;

/* A text window (0x14 bytes). */
typedef struct TextWindow {
    /* 0x00 */ u32 flags; /* TEXT_WIN_* */
    /* 0x04 */ u8 r;
    /* 0x05 */ u8 g;
    /* 0x06 */ u8 b;
    /* 0x07 */ s8 yAdjust;
    /* 0x08 */ s16 x;
    /* 0x0A */ s16 y;
    /* 0x0C */ s16 w;
    /* 0x0E */ s16 h;
    /* 0x10 */ EGSListNode *strings;
} TextWindow;

/* TextString.flags */
#define TEXT_STR_USED 0x01
#define TEXT_STR_MARKER 0x02 /* floats over a game object (TextAddMarker) */
#define TEXT_STR_NOISE 0x04  /* typing clicks while it appears */
#define TEXT_STR_CENTRE 0x08
#define TEXT_STR_HIDDEN 0x10 /* windows deactivated: blacked out */
#define TEXT_STR_RIGHT 0x40
#define TEXT_STR_MINI 0x80 /* bit 7: also read as a 0/1 */

/* TextWindow.flags */
#define TEXT_WIN_ACTIVE 0x01
#define TEXT_WIN_SHOWN 0x02
#define TEXT_WIN_CENTRE 0x04
#define TEXT_WIN_RIGHT 0x08
#define TEXT_WIN_MINI 0x10

/* TextSetWindowJustification / TextSetStringJustification */
#define TEXT_JUSTIFY_LEFT -1
#define TEXT_JUSTIFY_CENTRE 0
#define TEXT_JUSTIFY_RIGHT 1

#define TEXT_STRING_MAX 50
#define TEXT_WINDOW_MAX 7
#define TEXT_WINDOW_STATUS 6 /* the last window, for TextStatusMessage */
#define TEXT_SPRITE_MAX 100
#define TEXT_MARKER_MAX 4
#define TEXT_MARKER_LINES (TEXT_MARKER_MAX * 2 + 2) /* two per marker */
#define TEXT_ID_NONE 0xFFFF
#define TEXT_TICK_FOREVER 0xFFFFFFFF

#define TEXT_LINE_HEIGHT 8
#define TEXT_MINI_LINE_HEIGHT 6
#define TEXT_SPACE_WIDTH 4
#define TEXT_TAB_WIDTH 25
#define TEXT_FADE_TICKS 8 /* an expired string fades and scrolls away over this */

void *gTextCamera;              /* common, $gp */
/* .sdata (the rest, which the original reaches with lui, is defined at the end) */
static s32 mTextNextSprite = 0;      /* next free sprite */
static u16 mTextNextString = 0;      /* next free string slot */
static EGSListNode *mTextPersistent = NULL; /* persistent strings and markers */
extern s32 mTextLastUpdateTick;
extern s32 mTextLastClickTick;          /* tick of the last typing click */
typedef struct TextRect {
    s16 x, y, w, h;
} TextRect;
static TextRect mTextRect;     /* .sbss: TextStringRect result */
extern u8 mTextCameraParams[];

/* A flat-shaded line primitive built by EGSDisplayBuildLineF (0x18 bytes). */
typedef struct TextLine {
    /* 0x00 */ s32 tag;
    /* 0x04 */ u8 unk04[8];
    /* 0x0C */ u32 color;
    /* 0x10 */ s32 xy0;
    /* 0x14 */ s32 xy1;
} TextLine;
static u32 mTextNextUpdateTick; /* .sbss: tick of the next queued TextUpdate */

/* .bss */
static TextChar mTextSprites[TEXT_SPRITE_MAX];
static TextString mTextStrings[TEXT_STRING_MAX];
static TextWindow mTextWindows[TEXT_WINDOW_MAX];
static TextLine mTextMarkerLines[TEXT_MARKER_LINES];

#define TEXT_GET_STRING(s, id)     \
    if ((id) >= TEXT_STRING_MAX) { \
        s = NULL;                  \
    } else {                       \
        s = &mTextStrings[id];       \
    }
#define TEXT_GET_WINDOW(w, id)     \
    if ((id) >= TEXT_WINDOW_MAX) { \
        w = NULL;                  \
    } else {                       \
        w = &mTextWindows[id];       \
    }

void iTextScheduleUpdate(void);
void iTextJustify(TextString *s);
void EGSTextureSetSpriteTransparency(TextChar *sprite, s32 on);
u16 TextAddString(u8 window, char *str, s32 ticks, TextChar *sprites);
u16 iTextLayout();
u32 iTextUpdateList(TextWindow *w);
void EGSCameraCreate(s32 arg0, void *arg1, s32 arg2, void *arg3, s32 arg4, s32 arg5, s32 arg6, void **out);
void EGSDisplayBuildLineF(TextLine *line, s32 arg1, s32 arg2, s32 arg3);
void iTextGetWindowOffsets(TextWindow *w, s16 *x, s16 *y);
void EGSListAddToEnd(EGSListNode **list, EGSListNode *after, void *data);
void TextSpriteInitialize(TextChar *sprites, s32 n);
TextRect *TextStringRect(u16 id, s32 all);
void iTextMove();
void EGSDisplayDeleteSprite(void *camera, TextChar *sprite);
void iTextExpire(TextString *s); /* also called from hotbox.c */
static void iTextFree(TextString *s);
static void iTextFadeOut(TextString *s);
static void iTextFadeToColor(TextString *s);
s32 iTextReveal(TextString *s);
void iTextPlaceMarker(TextString *s, s32 index);
void EGSDisplaySetupTransformWorldToScreen(void *display);
u8 iTextRemoveWindow(TextWindow *w);
u8 iTextSetGlyph(u8 c, TextChar *ch, u8 mini);

/* .rdata: font glyphs (u, v, width) */
/* (mGlyphPadMisc[1], [2]: unused) */
static const u8 mFontUpper[26][3] = { { 0x38, 0x10, 0x06 }, { 0x20, 0x18, 0x05 }, { 0x28, 0x18, 0x05 }, { 0x30, 0x18, 0x06 }, { 0x38, 0x18, 0x04 }, { 0x20, 0x20, 0x04 }, { 0x28, 0x20, 0x05 }, { 0x30, 0x20, 0x05 }, { 0x38, 0x20, 0x01 }, { 0x20, 0x28, 0x04 }, { 0x28, 0x28, 0x05 }, { 0x30, 0x28, 0x04 }, { 0x38, 0x28, 0x07 }, { 0x20, 0x30, 0x06 }, { 0x28, 0x30, 0x05 }, { 0x30, 0x30, 0x05 }, { 0x38, 0x30, 0x06 }, { 0x20, 0x38, 0x05 }, { 0x28, 0x38, 0x05 }, { 0x30, 0x38, 0x05 }, { 0x38, 0x38, 0x05 }, { 0x40, 0x00, 0x06 }, { 0x48, 0x00, 0x09 }, { 0x58, 0x00, 0x06 }, { 0x60, 0x00, 0x06 }, { 0x40, 0x08, 0x05 } };
static const u8 mFontLower[26][3] = { { 0x08, 0x20, 0x05 }, { 0x10, 0x20, 0x04 }, { 0x18, 0x20, 0x04 }, { 0x00, 0x28, 0x05 }, { 0x08, 0x28, 0x04 }, { 0x10, 0x28, 0x04 }, { 0x18, 0x28, 0x05 }, { 0x00, 0x30, 0x05 }, { 0x08, 0x30, 0x01 }, { 0x10, 0x30, 0x04 }, { 0x18, 0x30, 0x04 }, { 0x00, 0x38, 0x04 }, { 0x08, 0x38, 0x06 }, { 0x10, 0x38, 0x05 }, { 0x18, 0x38, 0x05 }, { 0x20, 0x00, 0x04 }, { 0x28, 0x00, 0x05 }, { 0x30, 0x00, 0x04 }, { 0x38, 0x00, 0x04 }, { 0x20, 0x08, 0x05 }, { 0x28, 0x08, 0x05 }, { 0x30, 0x08, 0x05 }, { 0x38, 0x08, 0x08 }, { 0x20, 0x10, 0x05 }, { 0x28, 0x10, 0x05 }, { 0x30, 0x10, 0x04 } };
static const u8 mFontDigits[10][3] = { { 0x00, 0x00, 0x05 }, { 0x08, 0x00, 0x05 }, { 0x10, 0x00, 0x05 }, { 0x18, 0x00, 0x05 }, { 0x00, 0x08, 0x05 }, { 0x08, 0x08, 0x05 }, { 0x10, 0x08, 0x05 }, { 0x18, 0x08, 0x05 }, { 0x00, 0x10, 0x05 }, { 0x08, 0x10, 0x05 } };
static const u8 mFontMiniLetters[26][3] = { { 0x40, 0x1A, 0x06 }, { 0x48, 0x1A, 0x06 }, { 0x50, 0x1A, 0x06 }, { 0x58, 0x1A, 0x06 }, { 0x40, 0x21, 0x06 }, { 0x48, 0x21, 0x06 }, { 0x50, 0x21, 0x06 }, { 0x58, 0x21, 0x06 }, { 0x60, 0x21, 0x02 }, { 0x40, 0x28, 0x06 }, { 0x48, 0x28, 0x06 }, { 0x50, 0x28, 0x06 }, { 0x58, 0x28, 0x08 }, { 0x40, 0x2F, 0x06 }, { 0x48, 0x2F, 0x06 }, { 0x50, 0x2F, 0x06 }, { 0x58, 0x2F, 0x06 }, { 0x40, 0x36, 0x06 }, { 0x48, 0x36, 0x06 }, { 0x50, 0x36, 0x06 }, { 0x58, 0x36, 0x06 }, { 0x60, 0x36, 0x06 }, { 0x40, 0x3D, 0x08 }, { 0x4A, 0x3D, 0x07 }, { 0x52, 0x3D, 0x06 }, { 0x5A, 0x3D, 0x06 } };
static const u8 mFontMiniDigits[10][3] = { { 0x62, 0x3D, 0x06 }, { 0x40, 0x44, 0x06 }, { 0x48, 0x44, 0x06 }, { 0x50, 0x44, 0x06 }, { 0x58, 0x44, 0x06 }, { 0x60, 0x44, 0x06 }, { 0x40, 0x4B, 0x06 }, { 0x48, 0x4B, 0x06 }, { 0x50, 0x4B, 0x06 }, { 0x58, 0x4B, 0x06 } };
static const u8 mGlyphShoulder[4][3] = { { 0x52, 0xA5, 0x15 }, { 0x52, 0x9C, 0x15 }, { 0x52, 0x93, 0x15 }, { 0x52, 0x8A, 0x15 } };
static const u8 mGlyphFace[4][3] = { { 0x5E, 0xB8, 0x0B }, { 0x52, 0xAF, 0x09 }, { 0x5E, 0xAF, 0x0A }, { 0x52, 0xB8, 0x08 } };
static const u8 mGlyphPadMisc[4][3] = { { 0x52, 0x81, 0x15 }, { 0x00, 0x01, 0x00 }, { 0x00, 0x01, 0x00 }, { 0x52, 0x7C, 0x06 } };

/* Marker and justify helpers */
typedef struct {
    s32 vx, vy, vz;
} TextVector;

/* Bounding box at the start of a model. */
typedef struct TextModelBounds {
    /* 0x00 */ TextVector min;
    /* 0x0C */ s32 pad0C;
    /* 0x10 */ TextVector max;
} TextModelBounds;

typedef struct TextNPC {
    /* 0x00 */ u8 unk00[0x20];
    /* 0x20 */ s32 flags; /* NPC_SHOWS_MARKER */
} TextNPC;
#define NPC_SHOWS_MARKER 0x200

#define HALF(x) ((x) >= 0 ? (x) >> 1 : -(-(x) >> 1))

u8 LevelGameObjectHasModel(s32 id);
void EGSFrameTransformVector(TextVector *in, void *frame, s32 arg2, TextVector *out);
void EGSDisplayTransformWorldToScreen(TextVector *in, TextVector *out);
void EGSDisplayAddPoly(void *camera, void *poly);
void EGSDisplayDeletePoly(void *camera, void *poly);

void iTextScheduleUpdate(void) {
    if (gSystemTick + 1 < mTextNextUpdateTick) {
        if ((u8)SysIsPaused()) { /* u8 in the original */
            return;
        }
        if (mTextNextUpdateTick != -1) {
            EGSDisplayQueueInterrupt(TextUpdate, 0, 0xE0C00000);
        }
        SysPostMessage(MSG_TEXT_UPDATE, SYS_MSG_PRIORITY_LOW, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
        mTextNextUpdateTick = gSystemTick + 1;
    }
}

/* Justify each line (run of glyphs with increasing x) of a string. */
void iTextJustify(TextString *text) {
    TextChar *start = text->chars;
    TextChar *end;
    s32 offset;

    for (end = start; start < &text->chars[text->length]; end++) {
        while (end[1].x > end->x && end < &text->chars[text->length - 1]) {
            end++;
        }
        if (text->flags & TEXT_STR_RIGHT) {
            offset = (s16)text->xOffset - (end->x + end->w);
        } else if (text->flags & TEXT_STR_CENTRE) {
            offset = (s16)text->xOffset - (((end->x + end->w) - start->x) / 2 + start->x);
        } else {
            offset = (s16)text->xOffset - start->x;
        }
        if (offset != 0) {
            for (; start <= end; start++) {
                start->x += offset;
            }
        } else {
            start = end + 1;
        }
    }
}

void iTextMove(TextString *text, s32 x, s32 y) {
    s32 dy;
    s32 i;

    text->xOffset = x;
    dy = y - text->chars[0].y;
    iTextJustify(text);
    text->chars[0].y = y;
    for (; text != NULL; text = text->next) {
        for (i = 1; i < text->length; i++) {
            text->chars[i].y += dy;
        }
    }
}

/*
 * Place marker string s (index-th marker) over the object it labels: project
 * the object (or the top of its model) to the screen, move the string there
 * clamped to the screen edges, and draw the two-line pointer from it to the
 * object while the string is shown. Off-screen markers are parked below.
 */
void iTextPlaceMarker(TextString *s, s32 index) {
    TextVector pos;
    TextVector at;
    TextVector head;
    void *display;
    TextChar *chars;
    GameObjectRuntime *gobj;
    GameObjectInfo *info;
    TextModelBounds *model;
    TextLine *line;
    s32 width;
    s32 arrow;
    s32 x;
    s32 t;
    u32 color;

    model = NULL;
    chars = s->chars;
    gobj = gameObjectsInfo[s->speed].runtime;
    line = &mTextMarkerLines[index * 2];
    if (LevelGameObjectHasModel(gobj->id)) {
        model = (TextModelBounds *)gobj->anim->model;
        pos.vx = gobj->anim->frame->matrix.t[0];
        pos.vy = gobj->anim->frame->matrix.t[1];
        pos.vz = gobj->anim->frame->matrix.t[2];
        pos.vy = -pos.vy;
        if (gobj->kind == GOBJ_KIND_NPC) {
            if (!(((TextNPC *)gobj->npc)->flags & NPC_SHOWS_MARKER)) {
                iTextExpire(s);
                return;
            }
            head.vz = 0;
            head.vy = 0;
            head.vx = 0;
        } else {
            head.vx = model->min.vx + model->max.vx;
            head.vy = model->min.vy + model->max.vy;
            head.vz = model->min.vz + model->max.vz;
            head.vx = HALF(head.vx);
            head.vy = HALF(head.vy);
            head.vz = HALF(head.vz);
            if (head.vx != 0 || head.vy != 0 || head.vz != 0) {
                head.vy = -head.vy;
                EGSFrameTransformVector(&head, gobj->anim->frame, 0, &head);
                CameraGetDisplay(gCamera, &display);
                EGSDisplaySetupTransformWorldToScreen(display);
            }
            gobj = NULL;
            pos.vx = head.vx + pos.vx;
            pos.vy = head.vy + pos.vy;
            pos.vz = head.vz + pos.vz;
        }
    } else {
        info = (GameObjectInfo *)(gobj->id * sizeof(GameObjectInfo) + (u32)gameObjectsInfo);
        pos.vx = info->matrix.t[0];
        pos.vy = info->matrix.t[1];
        gobj = NULL;
        pos.vz = info->matrix.t[2];
    }
    EGSDisplayTransformWorldToScreen(&pos, &pos);
    if (pos.vz > 0) {
        if (gobj != NULL) {
            head.vx = gobj->anim->frame->matrix.t[0];
            head.vy = gobj->anim->frame->matrix.t[1];
            head.vz = gobj->anim->frame->matrix.t[2];
            head.vy = -head.vy;
            head.vy -= model->min.vy;
            EGSDisplayTransformWorldToScreen(&head, &head);
        } else {
            head.vz = pos.vz;
            head.vx = pos.vx;
            head.vy = pos.vy;
        }
        width = chars[s->length - 1].x + chars[s->length - 1].w - chars[0].x;
        if (head.vz < 0) {
            head.vz = 0;
        }
        if (head.vx + (t = width + 8) > 0x98) {
            /* off the right edge: right-justify and shorten the pointer */
            x = 0xA0 - pos.vx;
            arrow = x * 6 / (width + 16);
            at.vx = 0x98;
            if (arrow < 0) {
                arrow = 0;
            }
            x = width * x / (width + 16);
            if (x < 0) {
                x = 0;
            }
            x = 0x98 - x;
            s->flags |= TEXT_STR_RIGHT;
        } else {
            s->flags &= ~TEXT_STR_RIGHT;
            if (head.vx + 8 < -0x98) {
                at.vx = -0x98;
            } else {
                at.vx = head.vx + 8;
            }
            x = at.vx;
            arrow = 6;
        }
        if (head.vy + 8 > 0x5A) {
            at.vy = 0x5A;
        } else if (head.vy + 8 < -0x5A) {
            at.vy = -0x5A;
        } else {
            at.vy = head.vy + 8;
        }
        if (head.vy > 0x52) {
            head.vy = (pos.vy < 0x52) ? 0x52 : pos.vy;
        }
        if (s->endTick > gSystemTick) {
            line[0].xy0 = (u16)head.vx | (-head.vy << 16);
            line[0].xy1 = (x & 0xFFFF) | (-at.vy << 16);
            line[1].xy0 = ((x + arrow) & 0xFFFF) | (-at.vy << 16);
            line[1].xy1 = ((x - (6 - arrow)) & 0xFFFF) | (-at.vy << 16);
            color = ((chars[0].b << 16) + (chars[0].g << 8) + chars[0].r) | 0x40000000;
            line[1].color = color;
            line[0].color = color;
            {
                TextLine *l1 = &line[1];
                if (l1[-1].tag == 0) {
                    EGSDisplayAddPoly(gTextCamera, &line[0]);
                    EGSDisplayAddPoly(gTextCamera, l1);
                }
            }
        } else if (line[0].tag != 0) {
            EGSDisplayDeletePoly(gTextCamera, &line[0]);
            EGSDisplayDeletePoly(gTextCamera, &line[1]);
        }
        at.vy += 8;
    } else {
        if (gSystemTick - s->startTick < 600 && s->endTick < TEXT_TICK_FOREVER) {
            s->endTick++;
        }
        at.vy = 300;
        if (line[0].tag != 0) {
            EGSDisplayDeletePoly(gTextCamera, &line[0]);
            EGSDisplayDeletePoly(gTextCamera, &line[1]);
        }
    }
    iTextMove(s, at.vx, -at.vy);
}

/* keep the original line numbers (ASSERT) */
#line 151
void TextInitialize(s32 createCamera) {
    s32 params[4] = { 0, 0, 0, 0 };
    TextWindow *w;
    TextString *s;
    s32 i;

    w = mTextWindows;
    s = mTextStrings;
    if (createCamera) {
        EGSCameraCreate(0, params, 1, mTextCameraParams, 4, 2, 0, &gTextCamera);
        ((u16 *)gTextCamera)[3] |= 1;
    }
    mTextNextSprite = 0;
    mTextNextString = 0;
    mTextNextUpdateTick = -1;
    for (i = 0; i < TEXT_WINDOW_STATUS; i++, w++) {
        w->y = 0;
        w->x = 0;
        w->h = 0;
        w->w = 0;
        w->strings = NULL;
        w->flags = 0;
        w->b = 0x80;
        w->g = 0x80;
        w->r = 0x80;
        w->yAdjust = 0;
    }
    w->x = -0x7A;
    w->y = 0x50;
    w->w = 0xD2;
    w->h = 0x3C;
    w->strings = NULL;
    w->b = 0x80;
    w->g = 0x80;
    w->r = 0x80;
    w->yAdjust = 0;
    w[1].strings = NULL; /* past the end: lands in mTextMarkerLines[0] */
    w->flags |= TEXT_WIN_CENTRE;
    for (i = 0; i < TEXT_STRING_MAX; i++, s++) {
        s->length = 0;
        s->endTick = 0;
        s->startTick = 0;
        s->chars = NULL;
        s->next = NULL;
        s->flags = 0;
    }
    mTextPersistent = NULL;
    TextSpriteInitialize(mTextSprites, TEXT_SPRITE_MAX);
    for (i = 0; i < TEXT_MARKER_LINES; i++) {
        EGSDisplayBuildLineF(&mTextMarkerLines[i], 0, 0x4000400, 0x4000400);
        mTextMarkerLines[i].tag = 0;
    }
}

void TextSpriteInitialize(TextChar *sprites, s32 count) {
    s32 unused[1]; /* unreferenced; the original frame has a 4-byte local */

    for (count--; count != -1; count--) {
        sprites->attribute = 0x1000000;
        sprites->h = 8;
        sprites->tpage = 0xD;
        sprites->cx = 0x300;
        sprites->mx = 0;
        sprites->my = 0;
        sprites->cy = 0x1E3;
        sprites->r = 0;
        sprites->g = 0;
        sprites->b = 0;
        sprites->rotate = 0;
        sprites->scalex = 0x1000;
        sprites->scaley = 0x1000;
        sprites->unk24 = 0;
        sprites->node = 0;
        EGSTextureSetSpriteTransparency(sprites, 1);
        sprites++;
    }
}

u8 TextAddWindow(s16 x, s16 y, s16 w, s16 h) {
    TextWindow *win;
    EGSListNode *node;
    EGSListNode *next;
    s32 i;

    for (win = mTextWindows, i = 0; i < TEXT_WINDOW_STATUS; i++, win++) {
        if (win->x == x && win->y == y && win->w == w && win->h == h) {
            win->flags |= (TEXT_WIN_ACTIVE | TEXT_WIN_SHOWN);
            if (win->strings != NULL) {
                for (node = win->strings; node != NULL;) {
                    if (gSystemTick >= ((TextString *)node->data)->endTick) {
                        next = node->next;
                        iTextFree(node->data);
                        EGSListRemove(&win->strings, node);
                        node = next;
                    } else {
                        node = node->next;
                    }
                }
            }
            win->yAdjust = 0;
            return i;
        }
    }
    win = mTextWindows;
    i = 0;
    while ((win->flags & TEXT_WIN_ACTIVE) && i < TEXT_WINDOW_STATUS) {
        win++;
        i++;
    }
    if (i >= 6) {
        return 0xFF;
    }
    win->r = win->g = win->b = 0x80;
    win->x = x;
    win->y = y;
    win->w = w;
    win->h = h;
    win->yAdjust = 0;
    win->flags = (TEXT_WIN_ACTIVE | TEXT_WIN_SHOWN);
    return i;
}

u8 iTextRemoveWindow(TextWindow *w) {
    EGSListNode *node;

    if (w >= &mTextWindows[TEXT_WINDOW_STATUS]) {
        return 0;
    }
    if (w->strings != NULL) {
        for (node = w->strings; node != NULL; node = node->next) {
            iTextExpire(node->data);
        }
        iTextScheduleUpdate();
    } else {
        w->flags &= ~TEXT_WIN_ACTIVE;
    }
    return 1;
}

s32 TextRemoveWindow(u8 id) {
    TextWindow *w;
    s32 ret;

    TEXT_GET_WINDOW(w, id);
    ret = 0;
    if (w != NULL) {
        ret = iTextRemoveWindow(w);
    }
    return ret;
}

s32 TextRemoveWindowNow(u8 id) {
    TextWindow *w;

    TEXT_GET_WINDOW(w, id);
    if (w == NULL) {
        return 0;
    }
    while (w->strings != NULL) {
        iTextFree(w->strings->data);
        EGSListRemove(&w->strings, w->strings);
    }
    w->flags = 0;
    return 1;
}

void TextSetWindowJustification(u8 id, s32 just) {
    TextWindow *w;

    TEXT_GET_WINDOW(w, id);
    if (w != NULL) {
        switch (just) {
            case TEXT_JUSTIFY_CENTRE:
                w->flags |= TEXT_WIN_CENTRE;
                w->flags &= ~TEXT_WIN_RIGHT;
                break;
            case TEXT_JUSTIFY_LEFT:
                w->flags &= ~TEXT_WIN_CENTRE;
                w->flags &= ~TEXT_WIN_RIGHT;
                break;
            case TEXT_JUSTIFY_RIGHT:
                w->flags &= ~TEXT_WIN_CENTRE;
                w->flags |= TEXT_WIN_RIGHT;
                break;
        }
    }
}

void TextSetWindowMini(u8 id, u8 on) {
    TextWindow *w;

    TEXT_GET_WINDOW(w, id);
    if (w != NULL) {
        if (on) {
            w->flags |= TEXT_WIN_MINI;
        } else {
            w->flags &= ~TEXT_WIN_MINI;
        }
    }
}

void TextSetWindowColor(u8 id, u8 r, u8 g, u8 b) {
    TextWindow *w;

    TEXT_GET_WINDOW(w, id);
    if (w != NULL) {
        w->r = r;
        w->g = g;
        w->b = b;
    }
}

void TextActivateAllWindows(u8 active) {
    TextWindow *w;
    EGSListNode *node;
    TextString *s;
    TextChar *ch;
    s32 i;

    for (w = mTextWindows, i = 0; i < TEXT_WINDOW_MAX; i++, w++) {
        if (w->flags & TEXT_WIN_ACTIVE) {
            if (active) {
                w->flags |= TEXT_WIN_SHOWN;
            } else {
                w->flags &= ~TEXT_WIN_SHOWN;
                for (node = w->strings; node != NULL; node = node->next) {
                    TextChar *c;

                    s = node->data;
                    c = &s->chars[s->length];
                    while (s->chars < c--) {
                        c->b = 0;
                        c->g = 0;
                        c->r = 0;
                    }
                }
            }
        }
    }
    if (!active) {
        EGSListNode *pnode;
        TextString *ps;
        TextLine *line;

        for (pnode = mTextPersistent; pnode != NULL; pnode = pnode->next) {
            ps = pnode->data;
            ch = &ps->chars[ps->length];
            ps->flags |= TEXT_STR_HIDDEN;
            while (ps->chars < ch--) {
                ch->b = 0;
                ch->g = 0;
                ch->r = 0;
            }
        }
        for (i = 0; i < TEXT_MARKER_LINES; i++) {
            line = &mTextMarkerLines[i];
            line->xy1 = 0x4000400;
            mTextMarkerLines[i].xy0 = 0x4000400;
        }
    } else {
        EGSListNode *mnode;

        for (mnode = mTextPersistent; mnode != NULL; mnode = mnode->next) {
            ((TextString *)mnode->data)->flags &= ~TEXT_STR_HIDDEN;
        }
    }
}

/*
 * Lay out str as a new string, in window w (or free-standing at *x, *y using
 * sprites); advances *x / *y. Returns (checksum << 8) | index, or TEXT_ID_NONE.
 */
u16 iTextLayout(TextWindow *w, char *str, s32 ticks, TextChar *sprites, s16 *x, s16 *y) {
    TextString *s;
    TextChar *ch;
    TextChar *wordStart;
    TextChar *c;
    s32 len;
    s32 i;
    s32 lines;
    s32 startX;
    s32 sum;
    s32 dx;
    s32 rows;
    s32 dy;
    u32 tick;
    u32 end;
    s32 late;
    s32 n; /* first the starting slot, then the character count */
    u8 code;

    lines = 1;
    sum = 0;
    wordStart = NULL;
    startX = *x;
    if (w != NULL && (w->w == 0 || w->h == 0)) {
        return TEXT_ID_NONE;
    }
    if (sprites != NULL && sprites->node != 0) {
        return TEXT_ID_NONE;
    }
    n = mTextNextString;
    s = &mTextStrings[n];
    while (s->flags & TEXT_STR_USED) {
        if (++mTextNextString >= TEXT_STRING_MAX) {
            mTextNextString = 0;
        }
        if (n == mTextNextString) {
            return TEXT_ID_NONE;
        }
        s = &mTextStrings[mTextNextString];
    }
    len = strlen(str);
    if (sprites == NULL) {
        if (len + mTextNextSprite >= TEXT_SPRITE_MAX) {
            mTextNextSprite = 0;
        }
        c = &mTextSprites[mTextNextSprite];
        s->chars = c;
        for (i = 0; i < len; i++, c++) {
            if (c->node != 0) {
                return TEXT_ID_NONE;
            }
        }
    } else {
        s->chars = sprites;
    }
    if (w != NULL) {
        w->flags |= (TEXT_WIN_ACTIVE | TEXT_WIN_SHOWN);
    }
    late = mTextNextUpdateTick != gSystemTick;
    tick = gSystemTick;
    s->startTick = tick + late;
    end = tick + ticks;
    {
        s16 xOffset = *x;

        s->endTick = end;
        s->xOffset = xOffset;
    }
    if (end < tick) {
        s->endTick = -1;
    }
    ch = s->chars;
    n = 0;
    for (i = 0; i < len; i++) {
        code = str[i];
        sum += code;
        switch (code) {
            case ' ':
                wordStart = NULL;
                *x += TEXT_SPACE_WIDTH;
                break;
            case '\r':
                break;
            case '\t':
                if (w != NULL) {
                    *x = w->x + ((*x - w->x) / TEXT_TAB_WIDTH + 1) * TEXT_TAB_WIDTH;
                } else {
                    *x = sprites->x + ((*x - sprites->x) / TEXT_TAB_WIDTH + 1) * TEXT_TAB_WIDTH;
                }
                wordStart = NULL;
                break;
            case '\n':
                *x = startX;
                *y += (w != NULL && (w->flags & TEXT_WIN_MINI)) ? TEXT_MINI_LINE_HEIGHT : TEXT_LINE_HEIGHT;
                wordStart = NULL;
                lines++;
                break;
            default:
                if (w != NULL && w->y + w->h < *y) {
                    s->length = n;
                    iTextFree(s);
                    return TEXT_ID_NONE;
                }
                if (w == NULL || *x < w->x + w->w) {
                    if (wordStart == NULL) {
                        wordStart = ch;
                    }
                    ch->x = *x;
                    ch->y = *y;
                    ch->b = 0;
                    ch->g = 0;
                    ch->r = 0;
                    ch->tpage = 0xD;
                    if (ch->node == 0) {
                        ch->node = (s32)EGSListAdd((EGSListNode **)((u8 *)gTextCamera + 0x90), ch);
                    }
                    if (str[i] == '%') {
                        i++;
                        *x += iTextSetEscapeGlyph(&str[i], ch);
                        if (str[i] == 'r' || str[i] == 'l' || str[i] == 's') {
                            i++;
                        }
                    } else {
                        *x += (u8)iTextSetGlyph(str[i], ch, w != NULL && (w->flags & TEXT_WIN_MINI));
                    }
                    ch++;
                    n++;
                } else {
                    /* wrap: move the current word to the next line */
                    if (wordStart != NULL) {
                        dx = wordStart->x - startX;
                        for (; wordStart != ch; wordStart++) {
                            wordStart->x -= dx;
                            wordStart->y += (w != NULL && (w->flags & TEXT_WIN_MINI)) ? TEXT_MINI_LINE_HEIGHT : TEXT_LINE_HEIGHT;
                        }
                        wordStart = NULL;
                        *x -= dx;
                    } else {
                        *x = startX;
                    }
                    *y += (w != NULL && (w->flags & TEXT_WIN_MINI)) ? TEXT_MINI_LINE_HEIGHT : TEXT_LINE_HEIGHT;
                    i--;
                    lines++;
                }
                break;
        }
    }
    s->length = n;
    sum &= 0xFF;
    s->lines = lines;
    s->serial = sum;
    if (s->length != 0) {
        dy = s->chars[n - 1].y - s->chars[0].y;
        if (w != NULL && (w->flags & TEXT_WIN_MINI)) {
            rows = dy / TEXT_MINI_LINE_HEIGHT;
        } else {
            rows = dy / TEXT_LINE_HEIGHT;
        }
        if (rows < 15) {
            s->speed = (rows + 1) << 12;
        } else {
            s->speed = TEXT_ID_NONE;
        }
    } else {
        s->speed = 0x1000;
    }
    s->r = w->r;
    s->g = w->g;
    s->b = w->b;
    if (w != NULL && (w->flags & TEXT_WIN_MINI)) {
        s->flags |= TEXT_STR_MINI;
    }
    if (sprites == NULL) {
        mTextNextSprite += n;
    }
    s->flags |= TEXT_STR_USED;
    return mTextNextString | (sum << 8);
}

void iTextGetWindowOffsets(TextWindow *w, s16 *x, s16 *y) {
    EGSListNode *node;
    s16 lines;
    s16 scale;

    lines = 0;
    for (node = w->strings; node != NULL; node = node->next) {
        lines += ((TextString *)node->data)->lines;
    }
    scale = TEXT_LINE_HEIGHT;
    if (w != NULL && (w->flags & TEXT_WIN_MINI)) {
        scale = TEXT_MINI_LINE_HEIGHT;
    }
    lines *= scale;
    lines += w->y;
    lines -= w->yAdjust;
    *y = lines;
    *x = w->x;
}

u16 TextAddString(u8 window, char *str, s32 ticks, TextChar *sprites) {
    TextWindow *w;
    TextString *s;
    s16 x;
    s16 y;
    u16 id;

    TEXT_GET_WINDOW(w, window);
    if (w == NULL) {
        return TEXT_ID_NONE;
    }
    iTextGetWindowOffsets(w, &x, &y);
    id = iTextLayout(w, str, ticks, sprites, &x, &y);
    if (id != TEXT_ID_NONE) {
        TEXT_GET_STRING(s, (u8)id);
        s->next = NULL;
        EGSListAddToEnd(&w->strings, NULL, s);
        if (w->flags & TEXT_WIN_CENTRE) {
            s->flags |= TEXT_STR_CENTRE;
            s->xOffset += (s16)w->w / 2;
            iTextJustify(s);
        } else if (w->flags & TEXT_WIN_RIGHT) {
            s->flags |= TEXT_STR_RIGHT;
            s->xOffset += w->w;
            iTextJustify(s);
        }
        iTextScheduleUpdate();
    }
    return id;
}

/*
 * Add n strings to a window as one multi-line string; each line's id goes to
 * ids[i]. Returns the first line's id, or TEXT_ID_NONE (removing any lines added).
 */
u16 TextAddStringMulti(u8 window, s32 n, char **strs, s32 ticks, TextChar *sprites, u16 *ids) {
    TextWindow *w;
    TextString *s;
    TextString *t;
    TextString *head;
    TextString *prev;
    TextChar *ch;
    s16 x;
    s16 y;
    u16 id;
    u16 first;
    u16 last;
    s32 i;
    s32 off;
    s32 right;
    char *str;

    last = TEXT_ID_NONE;
    first = TEXT_ID_NONE;
    TEXT_GET_WINDOW(w, window);
    if (w == NULL) {
        return TEXT_ID_NONE;
    }
    iTextGetWindowOffsets(w, &x, &y);
    for (i = 0; i < n; i++) {
        str = strs[i];
        id = iTextLayout(w, str, ticks, sprites, &x, &y);
        if (id == TEXT_ID_NONE) {
            while (i-- > 0) {
                TEXT_GET_STRING(t, (u8)ids[i]);
                iTextExpire(t);
            }
            for (i = 0; i < n; i++) {
                ids[i] = TEXT_ID_NONE;
            }
            return TEXT_ID_NONE;
        }
        TEXT_GET_STRING(s, (u8)id);
        if (last != TEXT_ID_NONE) {
            TEXT_GET_STRING(prev, (u8)last);
            prev->next = s;
            TEXT_GET_STRING(head, (u8)first);
            head->lines += s->lines - 1;
        } else {
            EGSListAddToEnd(&w->strings, NULL, s);
            first = id;
        }
        if (ids != NULL) {
            ids[i] = id;
        }
        last = id;
        sprites += s->length;
    }
    if (w->flags & TEXT_WIN_CENTRE) {
        right = w->x + w->w;
        TEXT_GET_STRING(s, (u8)last);
        ch = &s->chars[s->length - 1];
        off = ch->x + ch->w;
        off = (right - off) / 2;
        TEXT_GET_STRING(s, (u8)first);
        for (; s != NULL; s = s->next) {
            ch = &s->chars[s->length - 1];
            s->xOffset = ((s16)s->xOffset + ch->x + ch->w) / 2 + off;
            s->flags |= TEXT_STR_CENTRE;
            iTextJustify(s);
        }
    }
    if (w->flags & TEXT_WIN_RIGHT) {
        TEXT_GET_STRING(s, (u8)first);
        off = w->x + w->w;
        TEXT_GET_STRING(prev, (u8)last);
        off -= (s16)prev->xOffset;
        for (; s != NULL; s = s->next) {
            s->xOffset += off;
            s->flags |= TEXT_STR_RIGHT;
            iTextJustify(s);
        }
    }
    return first;
}

u16 TextStatusMessage(char *msg, s32 ticks) {
    TextString *s;
    u16 id;

    id = TextAddString(TEXT_WINDOW_STATUS, msg, TEXT_TICK_FOREVER, NULL);
    TEXT_GET_STRING(s, (u8)id);
    if (s != NULL) {
        if (ticks != 0) {
            s->endTick = gSystemTick + ticks;
        } else {
            u32 t;

            t = gSystemTick + 0x18;
            s->endTick = t + (s->length << 1);
        }
    }
    return id;
}

u16 TextAddPersistentString(char *str, TextChar *sprites, s16 x, s16 y) {
    TextString *s;
    TextString *t;
    u16 id;

    if (sprites == NULL) {
        return TEXT_ID_NONE;
    }
    id = iTextLayout(0, str, TEXT_TICK_FOREVER, sprites, &x, &y);
    if (id != TEXT_ID_NONE) {
        iTextScheduleUpdate();
        TEXT_GET_STRING(s, (u8)id);
        EGSListAdd(&mTextPersistent, s);
        TEXT_GET_STRING(t, (u8)id);
        t->flags &= ~TEXT_STR_MINI;
    }
    return id;
}

u16 TextAddMarker(u16 marker, char *str, s32 ticks, TextChar *sprites) {
    EGSListNode *node;
    TextString *s;
    s16 x;
    s16 y;
    u16 id;

    x = 0;
    y = 300;
    for (node = mTextPersistent; node != NULL; node = node->next) {
        s = node->data;
        if (s->flags & TEXT_STR_MARKER) {
            if (s->speed == marker) {
                return TEXT_ID_NONE;
            }
            x++;
        }
    }
#line 1741
    ASSERT(x < TEXT_MARKER_MAX);
    x = 0;
    id = iTextLayout(NULL, str, ticks, sprites, &x, &y);
    if (id != TEXT_ID_NONE) {
        TEXT_GET_STRING(s, (u8)id);
        iTextScheduleUpdate();
        EGSListAdd(&mTextPersistent, s);
        s->flags = (s->flags & ~TEXT_STR_MINI) | TEXT_STR_MARKER;
        iTextJustify(s);
        s->speed = marker;
        s->r = 0xE0;
        s->g = 0xE0;
        s->b = 0xE0;
    }
    return id;
}

void TextRemoveString(u8 id) {
    TextString *s;

    TEXT_GET_STRING(s, id);
    if (s != NULL) {
        iTextExpire(s);
    }
}

void iTextExpire(TextString *s) {
    for (; s != NULL; s = s->next) {
        s->endTick = gSystemTick;
    }
    iTextScheduleUpdate();
}

s32 TextIsStringShowing(u16 id) {
    TextString *s;
    s32 showing;

    if (id != TEXT_ID_NONE) {
        s = &mTextStrings[(u8)id];
        showing = s->serial == (id >> 8);
        if (s->endTick != -1) {
            showing &= gSystemTick < s->endTick + 8;
        }
    } else {
        showing = 0;
    }
    return showing;
}

u16 TextSetStringSpeed(u8 id, u16 speed) {
    TextString *s;
    u16 old;

    TEXT_GET_STRING(s, id);
    old = 0;
    if (s != NULL) {
        old = s->speed;
        s->speed = speed;
    }
    return old;
}

void TextStringMakeNoise(u8 id, u8 on) {
    TextString *s;

    TEXT_GET_STRING(s, id);
    if (s != NULL) {
        if (on) {
            s->flags |= TEXT_STR_NOISE;
        } else {
            s->flags &= ~TEXT_STR_NOISE;
        }
    }
}

void TextMoveString(u8 id, s32 x, s32 y) {
    TextString *s;

    TEXT_GET_STRING(s, id);
    if (s != NULL) {
        iTextMove(s, x, y);
    }
}

void TextSetStringJustification(u8 id, s32 just) {
    TextString *s;

    TEXT_GET_STRING(s, id);
    if (s != NULL) {
        if (just == TEXT_JUSTIFY_CENTRE) {
            s->flags = (s->flags | TEXT_STR_CENTRE) & ~TEXT_STR_RIGHT;
        } else if (just == TEXT_JUSTIFY_RIGHT) {
            s->flags = (s->flags | TEXT_STR_RIGHT) & ~TEXT_STR_CENTRE;
        } else {
            s->flags &= ~(TEXT_STR_CENTRE | TEXT_STR_RIGHT);
        }
        iTextJustify(s);
    }
}

s32 TextStringLength(u8 id, s32 all) {
    TextString *s;
    s32 len;

    TEXT_GET_STRING(s, id);
    if (all) {
        len = 0;
        for (; s != NULL; s = s->next) {
            len += s->length;
        }
    } else {
        len = s->length;
    }
    return len;
}

TextRect *TextStringRect(u16 id, s32 all) {
    TextString *s;
    TextChar *ch;
    s32 i;
    s32 lineHeight;

    TEXT_GET_STRING(s, (u8)id);
    if (s == NULL) {
        return NULL;
    }
    lineHeight = TEXT_LINE_HEIGHT;
    if (s->flags & TEXT_STR_MINI) {
        lineHeight = TEXT_MINI_LINE_HEIGHT;
    }
    ch = s->chars;
    mTextRect.x = ch->x;
    mTextRect.y = ch->y;
    mTextRect.w = ch->w;
    mTextRect.h = lineHeight;
    if (all && s->next != NULL) {
        TextStringRect((u16)(s->next - mTextStrings), 1);
    }
    for (i = 0; i < s->length; i++, ch++) {
        if (mTextRect.x > ch->x) {
            mTextRect.w += mTextRect.x - ch->x;
            mTextRect.x = ch->x;
        }
        if (mTextRect.y > ch->y) {
            mTextRect.h += mTextRect.y - ch->y;
            mTextRect.y = ch->y;
        }
        if (mTextRect.w + mTextRect.x < ch->x + ch->w) {
            mTextRect.w = ch->x + ch->w - mTextRect.x;
        }
        if (mTextRect.h + mTextRect.y < ch->y + lineHeight) {
            mTextRect.h = ch->y + lineHeight - mTextRect.y;
        }
    }
    return &mTextRect;
}

u32 TextChangeStringDuration(u8 id, s32 ticks) {
    TextString *s;
    u32 end;

    TEXT_GET_STRING(s, id);
    if (s == NULL) {
        return 0;
    }
    end = gSystemTick + ticks;
    if (end < gSystemTick) {
        s->endTick = -1;
    } else {
        s->endTick = end;
    }
    iTextScheduleUpdate();
    return s->endTick;
}

u8 TextComputeChecksum(u8 *str) {
    s32 sum;

    sum = 0;
    while (*str != 0) {
        sum += *str++;
    }
    return sum;
}

u16 TextFindString(s32 checksum) {
    TextString *s;
    s32 i;

    for (i = 0; i < TEXT_STRING_MAX; i++) {
        TEXT_GET_STRING(s, (u8)i);
        if ((s->flags & TEXT_STR_USED) && gSystemTick < s->endTick && s->serial == checksum) {
            return i | (checksum << 8);
        }
    }
    return TEXT_ID_NONE;
}

void TextUpdate(void) {
    u32 next;
    u32 t;
    u8 i;
    TextWindow *w;

    next = -1;
    if (gSystemTick == 0 || mTextLastUpdateTick != gSystemTick) {
        w = mTextWindows;
        i = 0;
        mTextLastUpdateTick = gSystemTick;
        mTextNextUpdateTick = next;
        for (; i < TEXT_WINDOW_MAX; i++, w++) {
            if ((w->flags & TEXT_WIN_SHOWN) && w->flags != 0) {
                SPAD_ENTER();
                t = iTextUpdateList(w);
                SPAD_LEAVE();
                if (t < next) {
                    next = t;
                }
            }
        }
        SPAD_ENTER();
        t = iTextUpdateList(NULL);
        SPAD_LEAVE();
        if (t < next) {
            next = t;
        }
        if (!(u8)SysIsPaused()) {
            if (next == 0) {
                SysPostMessage(MSG_TEXT_UPDATE, SYS_MSG_PRIORITY_LOW, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
                mTextNextUpdateTick = gSystemTick + 1;
            } else if (next < mTextNextUpdateTick) {
                EGSDisplayQueueInterrupt(TextUpdate, next - gSystemTick + 1, 0xE0C00000);
                mTextNextUpdateTick = next;
            }
        }
    }
}

/*
 * Animate the strings of window w (or the persistent strings when w is NULL):
 * reveal and fade them, drop expired ones and scroll the rest up. Returns the
 * tick at which this needs updating again (0: next frame, -1: never).
 */
u32 iTextUpdateList(TextWindow *w) {
    EGSListNode *node;
    EGSListNode *dead;
    TextString *s;
    TextChar *last;
    TextChar *ch;
    void *display;
    u32 next;
    s32 shift;
    s32 count;
    s32 scale;
    s32 lines;
    s32 dt;
    s32 k;
    s32 i;
    s32 speed;
    s32 reveal;

    next = -1;
    count = 0;
    node = (w != NULL) ? w->strings : mTextPersistent;
    shift = 0;
    while (node != NULL) {
        s = node->data;
        if (!(s->flags & TEXT_STR_HIDDEN)) {
            if (w != NULL && shift != 0) {
                for (; s != NULL; s = s->next) {
                    ch = s->chars;
                    for (i = 0; i < s->length; i++, ch++) {
                        ch->y -= shift;
                    }
                }
                s = node->data;
            }
            if (s->flags & TEXT_STR_MARKER) {
                if (count == 0) {
                    CameraGetDisplay(gCamera, &display);
                    EGSDisplaySetupTransformWorldToScreen(display);
                }
                iTextPlaceMarker(s, count);
                count++;
                next = 0;
            }
            if (s->endTick <= gSystemTick) {
                dt = gSystemTick - s->endTick;
                scale = TEXT_LINE_HEIGHT;
                if (s->flags & TEXT_STR_MINI) {
                    scale = TEXT_MINI_LINE_HEIGHT;
                }
                lines = s->lines;
                if (scale > 8) {
                    k = scale / 9 + 1;
                    if (8 - scale / k < dt) {
                        shift += k * lines;
                    }
                } else if (8 - scale < dt) {
                    shift += lines;
                }
                if (dt >= TEXT_FADE_TICKS) {
                    iTextFree(s);
                    dead = node;
                    node = node->next;
                    if (w != NULL) {
                        w->yAdjust -= scale * lines;
                        EGSListRemove(&w->strings, dead);
                        if (w->strings == NULL) {
                            iTextRemoveWindow(w);
                        }
                    } else {
                        EGSListRemove(&mTextPersistent, dead);
                    }
                    continue;
                }
                iTextFadeOut(s);
                next = 0;
            } else {
                for (; s != NULL; s = s->next) {
                    speed = (s->flags & TEXT_STR_MARKER) ? 1 : s->speed;
                    if (gSystemTick <= s->startTick + (reveal = (s->length << 12) / speed + 8)) {
                        if ((u8)iTextReveal(s)) {
                            /* FAKE: a dead use of node, found by the permuter; it raises
                               node's allocation priority so node/w get s3/s4 as in the original */
                            if (s || node) {
                                next = 0;
                            } else {
                                next = 0;
                            }
                        }
                    } else {
                        last = &s->chars[s->length - 1];
                        if ((*(u32 *)&s->r & 0xFFFFFF) != (*(u32 *)&last->r & 0xFFFFFF)) {
                            iTextFadeToColor(s);
                            next = 0;
                        } else if (s->endTick < next) {
                            next = s->endTick;
                        }
                    }
                }
            }
        }
        node = node->next;
    }
    if (w != NULL) {
        w->yAdjust += shift;
        if (w->yAdjust < 0) {
            w->yAdjust = 0;
        }
        if (w->strings == NULL && w->yAdjust != 0) {
            w->yAdjust = 0;
        }
    }
    return next;
}

void TextSetStringIntensity(u8 id, u8 r, u8 g, u8 b) {
    TextString *s;

    TEXT_GET_STRING(s, id);
    if (s != NULL) {
        s->r = r;
        s->g = g;
        s->b = b;
        iTextScheduleUpdate();
    }
}

/* The original stores s->serial between the (u8)sum << 8 and the id & 0xFF with id's reload
 * (lhu 0x10(sp)) ahead of the sb; sched2 cannot produce that order (its QImode sb carries an anti
 * dependence on the insn holding the spilled id's death note; r4G..r15AM). Two empty volatile asms
 * pin it instead: the first takes id (forcing the reload there, which `id & 0xFF` then inherits)
 * and the (u8)sum temp, the second is the sb. */
/* Swap in new text for a live string, keeping its position; returns the new id. */
u16 TextReplaceString(u16 id, char *str) {
    TextString *s;
    TextChar *ch;
    s32 x;
    s32 y;
    s32 x0;
    s32 len;
    s32 i;
    s32 n;
    s32 sum;
    s32 c;

    TEXT_GET_STRING(s, id & 0xFF);
    n = 0;
    sum = 0;
    if (s == NULL || s->endTick <= gSystemTick) {
        return 0;
    }
    ch = s->chars;
    x = ch->x;
    y = ch->y;
    len = strlen(str);
    x0 = x;
    for (i = 0; i < len; i++) {
        sum += str[i];
        switch (str[i]) {
            case ' ':
                x += TEXT_SPACE_WIDTH;
                break;
            case '\t':
                x += TEXT_TAB_WIDTH;
                break;
            case '\n':
                x = x0;
                y += ch->h;
                break;
            default:
                c = str[i];
                ch->x = x;
                ch->y = y;
                if (c == '%') {
                    i++;
                    x += iTextSetEscapeGlyph(&str[i], ch);
                    if (str[i] == 'l' || str[i] == 'r' || str[i] == 's') {
                        i++;
                    }
                } else {
                    x += (u8)iTextSetGlyph(c, ch, s->flags >> 7); /* TEXT_STR_MINI */
                }
                n++;
                ch++;
                break;
        }
    }
    while (n < s->length) {
        EGSDisplayDeleteSprite(gTextCamera, ch);
        s->length--;
        ch++;
    }
    while (s->length < n) {
        ch = &s->chars[s->length];
        if (ch->node == 0) {
            ch->node = (s32)EGSListAdd((EGSListNode **)((u8 *)gTextCamera + 0x90), ch);
        }
        ch->y = y;
        if (s->length != 0) {
            ch->r = ch[-1].r;
            ch->g = ch[-1].g;
            ch->b = ch[-1].b;
        } else {
            ch->r = s->r;
            ch->g = s->g;
            ch->b = s->b;
        }
        ch->scalex = 0x1000;
        ch->scaley = 0x1000;
        s->length++;
    }
    iTextJustify(s);
    {
        s32 t = sum & 0xFF;
        s32 hi;

        __asm__ volatile("" : : "r"(id), "r"(t));
        hi = t << 8;
        __asm__ volatile("sb %0,0x15(%1)" : : "r"(sum), "r"(s));
        return hi | (id & 0xFF);
    }
}

/* Fade a string chain's characters by a quarter. */
static void iTextFadeOut(TextString *s) {
    TextChar *ch;
    s32 n;

    for (; s != NULL; s = s->next) {
        n = s->length;
        ch = s->chars;
        while (n > 0) {
            n--;
            ch->r -= ch->r >> 2;
            ch->g -= ch->g >> 2;
            ch->b -= ch->b >> 2;
            ch++;
        }
    }
}

/* Move a colour channel a quarter of the way to its target (at least one step). */
#define TEXT_FADE(cur, target, d)                 \
    if (d) {                                      \
        cur += d;                                 \
    } else if ((cur) < (target)) {                \
        cur++;                                    \
    } else if ((cur) > (target)) {                \
        cur--;                                    \
    }

/* Typewriter reveal; returns 1 while the string is still appearing. */
s32 iTextReveal(TextString *s) {
    s32 t;
    s32 shown;
    s32 lead;
    s32 count;
    s32 i;
    s32 j;
    u8 dr;
    u8 dg;
    u8 db;
    TextChar *ch;

    t = gSystemTick;
    t -= s->startTick;
    if (!(s->flags & TEXT_STR_MARKER)) {
        t = t * s->speed;
        t = (t >= 0) ? t >> 12 : -(-t >> 12);
    }
    if (s->length < t) {
        shown = s->length;
    } else {
        if (s->length != 0 && gSystemTick != mTextLastClickTick &&
            ((s->flags & TEXT_STR_NOISE) || gSystemState == SYS_STATE_MENU || gSystemState == SYS_STATE_TITLE)) {
            mTextLastClickTick = gSystemTick;
            SysPlaySong(1, 10, 0, 0); /* typing click */
        }
        shown = t;
    }
    lead = s->speed >> 12;
    if (shown + lead >= 0 && shown < s->length) {
        count = (s->flags & TEXT_STR_MARKER) ? 1 : lead;
        for (i = 0; i < count; i++) {
            j = shown + i;
            if (j >= s->length) {
                break;
            }
            if (j >= 0) {
                ch = &s->chars[j];
                ch->r = 0xFF;
                ch->g = 0xFF;
                ch->b = 0xFF;
            }
        }
    }
    ch = s->chars;
    for (i = 0; i < shown; i++, ch++) {
        dr = (s->r - ch->r) / 4;
        dg = (s->g - ch->g) / 4;
        db = (s->b - ch->b) / 4;
        TEXT_FADE(ch->r, s->r, dr)
        TEXT_FADE(ch->g, s->g, dg)
        TEXT_FADE(ch->b, s->b, db)
    }
    ch--;
    /* the original compares b with g and g with b */
    if (shown != s->length || ch->r != s->r || ch->b != s->g || ch->g != s->b) {
        return 1;
    }
    return 0;
}

/* Move each character's colour 1/8 of the way (at least 1) towards the string's. */
static void iTextFadeToColor(TextString *s) {
    TextChar *ch;
    s32 i;
    s32 dr;
    s32 dg;
    s32 db;

    ch = s->chars;
    for (i = 0; i < s->length; i++, ch++) {
        dr = s->r;
        dr -= ch->r;
        dr /= 8;
        dg = s->g;
        dg -= ch->g;
        dg /= 8;
        db = s->b;
        db -= ch->b;
        db /= 8;
        if (dr != 0) {
            ch->r += dr;
        } else if (ch->r < s->r) {
            ch->r++;
        } else if (ch->r > s->r) {
            ch->r--;
        }
        if (dg != 0) {
            ch->g += dg;
        } else if (ch->g < s->g) {
            ch->g++;
        } else if (ch->g > s->g) {
            ch->g--;
        }
        if (db != 0) {
            ch->b += db;
        } else if (ch->b < s->b) {
            ch->b++;
        } else if (ch->b > s->b) {
            ch->b--;
        }
    }
}

static void iTextFree(TextString *s) {
    s32 n;
    TextChar *ch;

    if (s != NULL) {
        n = s->length;
        ch = s->chars;
        if (s->next != NULL) {
            iTextFree(s->next);
        }
        for (; n > 0; n--) {
            ch->b = 0;
            ch->g = 0;
            ch->r = 0;
            EGSDisplayDeleteSprite(gTextCamera, ch++);
        }
        s->chars = NULL;
        s->flags = 0;
        s->next = NULL;
    }
}

/* Punctuation glyphs in .sdata: normal font, then mini font. */
extern u8 mGlyphColon[]; /* : */
extern u8 mGlyphSlash[]; /* / */
extern u8 mGlyphPeriod[]; /* . */
extern u8 mGlyphQuestion[]; /* ? */
extern u8 mGlyphExclaim[]; /* ! */
extern u8 mGlyphApostrophe[]; /* ' */
extern u8 mGlyphQuote[]; /* " */
extern u8 mGlyphComma[]; /* , */
extern u8 mGlyphDash[]; /* - */
extern u8 mGlyphLParen[]; /* ( */
extern u8 mGlyphRParen[]; /* ) */
extern u8 mMiniGlyphColon[]; /* : */
extern u8 mMiniGlyphPeriod[]; /* . */
extern u8 mMiniGlyphQuestion[]; /* ? */
extern u8 mMiniGlyphExclaim[]; /* ! */
extern u8 mMiniGlyphApostrophe[]; /* ' */
extern u8 mMiniGlyphQuote[]; /* " */
extern u8 mMiniGlyphComma[]; /* , */
extern u8 mMiniGlyphDash[]; /* - */

/*
 * Set up ch for character c in the normal or mini font; returns its advance
 * (0 if the font has no glyph for c).
 * ch->h is stored per branch (cross-jumping merges the two sh after regalloc), so the 6/8 is a
 * block-local v0 and glyph (global) is pushed to a3; r = w widens w (andi) before the +1/+2.
 */
u8 iTextSetGlyph(u8 c, TextChar *ch, u8 mini) {
    u8 *glyph;
    u8 u;
    u8 v;
    u8 w;

    if (mini) {
        switch (c) {
            case 'a' ... 'z':
                glyph = (u8 *)mFontMiniLetters[c - 'a'];
                break;
            case 'A' ... 'Z':
                glyph = (u8 *)mFontMiniLetters[c - 'A'];
                break;
            case '0' ... '9':
                glyph = (u8 *)mFontMiniDigits[c - '0'];
                break;
            case ':':
                glyph = mMiniGlyphColon;
                break;
            case '?':
                glyph = mMiniGlyphQuestion;
                break;
            case '!':
                glyph = mMiniGlyphExclaim;
                break;
            case '.':
                glyph = mMiniGlyphPeriod;
                break;
            case ',':
                glyph = mMiniGlyphComma;
                break;
            case '\'':
                glyph = mMiniGlyphApostrophe;
                break;
            case '"':
                glyph = mMiniGlyphQuote;
                break;
            case '-':
                glyph = mMiniGlyphDash;
                break;
            default:
                glyph = NULL;
                break;
        }
        ch->h = TEXT_MINI_LINE_HEIGHT;
    } else {
        switch (c) {
            case 'a' ... 'z':
                glyph = (u8 *)mFontLower[c - 'a'];
                break;
            case 'A' ... 'Z':
                glyph = (u8 *)mFontUpper[c - 'A'];
                break;
            case '0' ... '9':
                glyph = (u8 *)mFontDigits[c - '0'];
                break;
            case ':':
                glyph = mGlyphColon;
                break;
            case '?':
                glyph = mGlyphQuestion;
                break;
            case '!':
                glyph = mGlyphExclaim;
                break;
            case '.':
                glyph = mGlyphPeriod;
                break;
            case '/':
                glyph = mGlyphSlash;
                break;
            case ',':
                glyph = mGlyphComma;
                break;
            case '\'':
                glyph = mGlyphApostrophe;
                break;
            case '"':
                glyph = mGlyphQuote;
                break;
            case '-':
                glyph = mGlyphDash;
                break;
            case '(':
                glyph = mGlyphLParen;
                break;
            case ')':
                glyph = mGlyphRParen;
                break;
            default:
                glyph = NULL;
                break;
        }
        ch->h = TEXT_LINE_HEIGHT;
    }
    if (glyph != NULL) {
        s32 r;
        u = glyph[0];
        v = glyph[1];
        w = glyph[2];
        ch->u = u;
        ch->w = w;
        ch->v = v;
        r = w;
        if (mini) {
            return r + 1;
        }
        return r + 2;
    }
    ch->w = 0;
    return 0;
}

/* Pad button glyphs: indices into mGlyphShoulder, mGlyphFace and mGlyphPadMisc */
#define GLYPH_L2 0
#define GLYPH_R2 1
#define GLYPH_L1 2
#define GLYPH_R1 3
#define GLYPH_TRIANGLE 0
#define GLYPH_CIRCLE 1
#define GLYPH_CROSS 2
#define GLYPH_SQUARE 3
#define GLYPH_SELECT 0
#define GLYPH_START 3

/*
 * Set up ch for the escape code at str; returns its advance, 0 if unknown.
 * Same code except that the original keeps glyph in a1 (moving ch to a2 on entry).
 */
static s32 iTextSetEscapeGlyph(u8 *str, TextChar *ch) {
    u8 *glyph;
    u8 u;
    u8 v;
    u8 w;

    glyph = NULL;
    switch (str[0]) {
        case 'c':
        case 'o':
            glyph = (u8 *)mGlyphFace[GLYPH_CIRCLE];
            break;
        case 's':
            switch (str[1]) {
                case 'q':
                    glyph = (u8 *)mGlyphFace[GLYPH_SQUARE];
                    break;
                case 'e':
                    glyph = (u8 *)mGlyphPadMisc[GLYPH_SELECT];
                    break;
                case 't':
                    glyph = (u8 *)mGlyphPadMisc[GLYPH_START];
                    break;
            }
            break;
        case 'x':
            glyph = (u8 *)mGlyphFace[GLYPH_CROSS];
            break;
        case 't':
            glyph = (u8 *)mGlyphFace[GLYPH_TRIANGLE];
            break;
        case 'l':
            switch (str[1]) {
                case '1':
                    glyph = (u8 *)mGlyphShoulder[GLYPH_L1];
                    break;
                case '2':
                    glyph = (u8 *)mGlyphShoulder[GLYPH_L2];
                    break;
            }
            break;
        case 'r':
            switch (str[1]) {
                case '1':
                    glyph = (u8 *)mGlyphShoulder[GLYPH_R1];
                    break;
                case '2':
                    glyph = (u8 *)mGlyphShoulder[GLYPH_R2];
                    break;
            }
            break;
    }
    if (glyph != NULL) {
        w = glyph[2];
        u = glyph[0];
        v = glyph[1];
        ch->w = w;
        ch->h = TEXT_LINE_HEIGHT;
        ch->u = u;
        ch->v = v;
        return w + 2;
    }
    return 0;
}

/* .sdata, the part the original reaches with lui: defined after its users */
static u8 mGlyphColon[3] = { 0x10, 0x10, 0x02 }; /* : */
static u8 mGlyphSlash[3] = { 0x14, 0x10, 0x05 }; /* / */
static u8 mGlyphPeriod[3] = { 0x1C, 0x10, 0x01 }; /* . */
static u8 mGlyphQuestion[3] = { 0x00, 0x18, 0x04 }; /* ? */
static u8 mGlyphExclaim[3] = { 0x08, 0x18, 0x01 }; /* ! */
static u8 mGlyphApostrophe[3] = { 0x18, 0x18, 0x01 }; /* ' */
static u8 mGlyphQuote[3] = { 0x18, 0x18, 0x03 }; /* " */
static u8 mGlyphComma[3] = { 0x00, 0x20, 0x01 }; /* , */
static u8 mGlyphDash[3] = { 0x04, 0x20, 0x03 }; /* - */
static u8 mGlyphLParen[3] = { 0x58, 0x10, 0x03 }; /* ( */
static u8 mGlyphRParen[3] = { 0x60, 0x10, 0x03 }; /* ) */
static u8 mMiniGlyphColon[3] = { 0x44, 0x52, 0x02 }; /* : (mini) */
static u8 mMiniGlyphPeriod[3] = { 0x60, 0x4B, 0x02 }; /* . (mini) */
static u8 mMiniGlyphQuestion[3] = { 0x64, 0x4B, 0x06 }; /* ? (mini) */
static u8 mMiniGlyphExclaim[3] = { 0x40, 0x52, 0x02 }; /* ! (mini) */
static u8 mMiniGlyphApostrophe[3] = { 0x50, 0x52, 0x02 }; /* ' (mini) */
static u8 mMiniGlyphQuote[3] = { 0x50, 0x52, 0x05 }; /* " (mini) */
static u8 mMiniGlyphComma[3] = { 0x4C, 0x52, 0x02 }; /* , (mini) */
static u8 mMiniGlyphDash[3] = { 0x04, 0x20, 0x03 }; /* - (mini) */
static u8 mTextCameraParams[8] = { 0, 0, 0, 0, 0x80, 0x01, 0xF0, 0x00 }; /* camera parameters */
static s32 mTextLastUpdateTick = -1;
static s32 mTextLastClickTick = 0;
