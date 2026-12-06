#ifndef TEXT_H
#define TEXT_H

#include "common.h"
#include "egsmisc.h"
#include "egsdisp.h"

struct EGSCamera;

/* One displayed character or icon: an EGSSprite (egstex.h: GsSPRITE + OT depth) plus its list node. */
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
    /* 0x24 */ s32 pri;         /* OT depth */
    /* 0x28 */ EGSListNode *node; /* camera sprite list node, NULL while not displayed */
} TextChar; /* size 0x2C */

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

/* Defined in text.c */
extern EGSCamera *gTextCamera;
void TextInitialize(s32 createCamera);
s32 TextIsStringShowing(u16 id);
void TextSetWindowJustification(u8 id, s32 just);
void TextUpdate(void);
void TextActivateAllWindows(u8 active);
u16 TextAddString(u8 window, char *str, s32 ticks, TextChar *sprites);
u8 TextAddWindow(s16 x, s16 y, s16 w, s16 h);
u8 TextComputeChecksum(u8 *str);
s32 TextRemoveWindow(u8 id);
s32 TextRemoveWindowNow(u8 id);
u16 TextReplaceString(u16 id, char *str);
void TextSetWindowColor(u8 id, u8 r, u8 g, u8 b);
void TextSetWindowMini(u8 id, u8 on);
void TextSpriteInitialize(TextChar *sprites, s32 count);
u16 TextStatusMessage(char *msg, s32 ticks);
RECT *TextStringRect(u16 id, s32 all);

void iTextScheduleUpdate(void);
u16 iTextLayout();
void iTextMove();
u8 iTextSetGlyph(u8 c, TextChar *ch, u8 mini);

void iTextJustify(TextString *s);
u32 iTextUpdateList(TextWindow *w);
void iTextGetWindowOffsets(TextWindow *w, s16 *x, s16 *y);
void iTextExpire(TextString *s); /* also called from hotbox.c */
s32 iTextReveal(TextString *s);
void iTextPlaceMarker(TextString *s, s32 index);
u8 iTextRemoveWindow(TextWindow *w);
void TextRemoveString(); /* (u8 id); old-style: callers pass u16 string ids, the slot is the low byte */
void TextSetStringIntensity(); /* (u8 id, u8 r, u8 g, u8 b); old-style: callers pass u16 string ids, the slot is the low byte */
s32 TextStringLength(); /* (u8 id, s32 all); old-style: callers pass u16 string ids, the slot is the low byte */
void TextMoveString(); /* (u8 id, s32 x, s32 y); old-style: callers pass u16 string ids, the slot is the low byte */
void TextSetStringJustification(); /* (u8 id, s32 just); old-style: callers pass u16 string ids, the slot is the low byte */
u16 TextSetStringSpeed(); /* (u8 id, u16 speed); old-style: callers pass u16 string ids, the slot is the low byte */
u32 TextChangeStringDuration(); /* (u8 id, s32 ticks); old-style: callers pass u16 string ids, the slot is the low byte */
u16 TextAddMarker(u16 marker, char *str, s32 ticks, TextChar *sprites);
u16 TextAddStringMulti(u8 window, s32 n, char **strs, s32 ticks, TextChar *sprites, u16 *ids);
u16 TextAddPersistentString(char *str, TextChar *sprites, s16 x, s16 y);

#endif /* TEXT_H */
