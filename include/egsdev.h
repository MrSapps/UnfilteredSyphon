#ifndef EGSDEV_H
#define EGSDEV_H

#include "common.h"

#define CONTROLLER_COUNT 8 /* two ports, four multitap slots each */

/* Controller.status when nothing is plugged in */
#define PAD_STATUS_NONE 0xFF

/* Controller.present pad ids that have analog sticks */
#define PAD_ID_NEGCON 0x23
#define PAD_ID_ANALOG_JOYSTICK 0x53
#define PAD_ID_ANALOG 0x73
/* raw port buffer id byte of a multitap */
#define PAD_ID_MULTITAP 0x80

/* Controller.buttons bit numbers (active high after decoding) */
#define PAD_L2 0
#define PAD_R2 1
#define PAD_L1 2
#define PAD_R1 3
#define PAD_TRIANGLE 4
#define PAD_CIRCLE 5
#define PAD_CROSS 6
#define PAD_SQUARE 7
#define PAD_SELECT 8
#define PAD_L3 9
#define PAD_R3 10
#define PAD_START 11
#define PAD_UP 12
#define PAD_RIGHT 13
#define PAD_DOWN 14
#define PAD_LEFT 15

/* Per-controller pad state, decoded from the PadInitDirect buffers. */
typedef struct Controller {
    /* 0x00 */ u8 status;  /* PAD_STATUS_NONE when unplugged */
    /* 0x01 */ u8 present; /* pad id byte (0x41 digital, 0x73 analog...), 0 when absent */
    /* 0x02 */ u8 analog;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ u16 buttons; /* PAD_* bits */
    /* 0x06 */ u8 rx;
    /* 0x07 */ u8 ry;
    /* 0x08 */ u8 lx;
    /* 0x09 */ u8 ly;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ VECTOR axis[3]; /* d-pad, left stick, right stick (-0x7F..0x7F) */
} Controller; /* size 0x3C */

#define BUTTON_BITS(c) ((u8 *)&(c)->buttons)

/* Bit n of a bit array that may start at an unaligned address. */
static inline u8 TestBit(u8 *bits, s32 n) {
    u32 misalign = (u32)bits & 3;
    s32 word;
    s32 bit;

    if (misalign != 0) {
        n += misalign * 8;
        bits = (u8 *)((u32)bits & ~3);
    }
    word = n >> 5;
    bit = 1 << (n & 0x1F);
    return (((u32 *)bits)[word] & bit) != 0;
}

static inline void SetBit(u8 *bits, s32 n) {
    u32 misalign = (u32)bits & 3;
    s32 word;
    s32 bit;

    if (misalign != 0) {
        n += misalign * 8;
        bits = (u8 *)((u32)bits & ~3);
    }
    word = n >> 5;
    bit = 1 << (n & 0x1F);
    ((u32 *)bits)[word] |= bit;
}

static inline void ClearBit(u8 *bits, s32 n) {
    u32 misalign = (u32)bits & 3;
    s32 word;
    s32 bit;

    if (misalign != 0) {
        n += misalign * 8;
        bits = (u8 *)((u32)bits & ~3);
    }
    word = n >> 5;
    bit = 1 << (n & 0x1F);
    ((u32 *)bits)[word] &= ~bit;
}

/* EGSDeviceControllerVibrate commands */
#define VIBRATE_SMALL 0   /* small motor on/off for `ticks` */
#define VIBRATE_LARGE 1   /* large motor at `value` for `ticks` */
#define VIBRATE_STOP 2
#define VIBRATE_ENABLE 3
#define VIBRATE_DISABLE 4 /* also stops both motors */

/* Periodic vsync callback, run from ServiceCallbacks (VSync IRQ). */
typedef struct Callback {
    /* 0x0 */ void (*func)(struct Callback *);
    /* 0x4 */ s32 period; /* CALLBACK_FREE when the slot is unused */
    /* 0x8 */ s32 counter;
    /* 0xC */ struct Callback *next;
} Callback;

/* Defined in egsdev.c */
extern s32 HANGpc;
extern s32 lastCounterTick;
extern s32 lastCounterTickSort;
void EGSDeviceUnhang(void);
s32 EGSDeviceControllerRead(Controller **out, u32 port);
s32 EGSDeviceControllerPoll(void);
s32 EGSDeviceControllerVibrate(s32 cmd, s32 value, s32 ticks);
s32 EGSDeviceCdInit(void);
s32 EGSDeviceControllerInit(void);
s32 EGSDeviceCounterInitSystemClock(void);
s32 EGSDeviceCounterSetPeriodicCallback(void (*func)(Callback *), s32 period, Callback **out);
s32 EGSDeviceCounterUnsetPeriodicCallback(Callback *cb);
s32 EGSDeviceGraphicsGetColorMode(s32 *out);
s32 EGSDeviceGraphicsGetDrawingEnvironment(DRAWENV **out);
s32 EGSDeviceGraphicsGetResolution(u16 *w, u16 *h);
s32 EGSDeviceGraphicsInit(s32 w, s32 h, s32 mode);
void EGSDeviceGraphicsSetColorMode(s32 mode);
void EGSDeviceGraphicsSetResolution(s32 w, s32 h);
void EGSDeviceRender(void);
void EGSDeviceSetVideoType(s16 mode);

void ServiceCallbacks(void);
Callback *FindFreeCallback(void);
s32 EGSDeviceGraphicsClearScreen(u8 *rgb);
s32 EGSDeviceGraphicsReInit(s32 w, s32 h, u32 mode);

#endif /* EGSDEV_H */
