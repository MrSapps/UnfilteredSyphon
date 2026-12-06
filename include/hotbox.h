#ifndef HOTBOX_H
#define HOTBOX_H

#include "common.h"

/* Hot box types and what data holds */
#define HOTBOX_NPC_TRIGGER 0x10 /* object id to message, or NPC generator id | 0x80000000 */
#define HOTBOX_CLIMB 0x11
#define HOTBOX_CAMERA 0x12      /* self-relative offset of the fixed camera, made absolute by HotboxInit */
#define HOTBOX_FENCE 0x14       /* electric fence: damage per hit */
#define HOTBOX_CLIMB_UP 0x18    /* climb without the way down */

#define HOTBOX_FLAG_INSIDE 0x200 /* the player is inside */

/* Hot box (trigger box): a rotated box of a display sector (0x48 bytes). Cobj calls
 * HotboxCallback each time the player enters or leaves one. */
typedef struct Hotbox {
    /* 0x00 */ union {
        u8 type;   /* HOTBOX_* */
        u32 flags; /* low byte: type; HOTBOX_FLAG_INSIDE */
    } hdr;
    /* 0x04 */ VECTOR center; /* rotated box geometry, read by cobj.c (CobjHotBox*) */
    /* 0x14 */ MATRIX mtx;    /* world to box (cobj.c HB_GET_INV_MATRIX) */
    /* 0x34 */ VECTOR size;
    /* 0x44 */ s32 data; /* per type, see below */
} Hotbox;

/* Defined in hotbox.c */
s32 HotboxCallback(Hotbox **event);
void HotboxInit(void *sector);

#endif /* HOTBOX_H */
