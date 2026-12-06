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

#endif /* TEXT_H */
