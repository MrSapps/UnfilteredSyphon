#include "common.h"
#include "game.h"
#include "egsfile.h"
#include "main.h"
#include "egsdev.h"

#define CALLBACK_FREE 0xCACACACA
#define CALLBACK_COUNT 5

/* Periodic vsync callback, run from ServiceCallbacks (VSync IRQ). */
typedef struct Callback {
    /* 0x0 */ void (*func)(struct Callback *);
    /* 0x4 */ s32 period; /* CALLBACK_FREE when the slot is unused */
    /* 0x8 */ s32 counter;
    /* 0xC */ struct Callback *next;
} Callback;

typedef struct EGSRect {
    s16 x, y, w, h;
} EGSRect;

typedef struct EGSPoint {
    s16 x, y;
} EGSPoint;

/* SPRT used by the crash screen */
typedef struct EmergencySprite {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ s16 x;
    /* 0x0A */ s16 y;
    /* 0x0C */ u8 u;
    /* 0x0D */ u8 v;
    /* 0x0E */ u16 clut;
    /* 0x10 */ s16 w;
    /* 0x12 */ s16 h;
} EmergencySprite;

#define FRAME_TIME_COUNT 100

/* .sbss */
static u8 mPadActuators[4];           /* vibration motor levels: small (on/off), large */
static u8 mVibrationEnabled;
static s16 mScreenWidth;
static s16 mScreenHeight;
static s32 mUnused80110210;           /* unreferenced */
static volatile s32 mSystemClockTick; /* counted in the VSync IRQ */
static Callback *mCallbackList;       /* active periodic callbacks */
static u8 mCallbacksBusy;             /* set while the list is walked or changed */
/* .bss */
static DR_MODE mCrashDrawMode;         /* crash screen draw mode */
static Controller mControllers[CONTROLLER_COUNT];
static u8 mPadBuffers[2][0x22];       /* raw PadInitDirect buffers, one per port */
static s32 mFrameTimes[FRAME_TIME_COUNT]; /* system clock tick of each recent frame */
/* .sdata */
u8 gIndoorsOffset = 0x12; /* unreferenced */
u8 gSectorOffset = 0;     /* unreferenced */
static s32 mEGSDevUnused = 0; /* unreferenced */
static u8 mActuatorAlign[8] = { 0, 1, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0 }; /* PadSetActAlign table */
static s32 mColorMode = 0;            /* 0: 16-bit, 1: 24-bit */
static u8 mSystemClockRunning = 1;
static s32 mFpsSampleTick = 0;        /* system clock tick of the last fps sample */
static s32 mFps = 0;
static s32 mFpsFrameCount = 0;        /* frames since the last sample */
s32 gGlobalFrameCounter = 0;
static s32 mFrameTimeIndex = 0;       /* last written mFrameTimes slot */
static u8 mCallbacksInitialised = 0;
s32 lastCounterTickSort = 0;
s32 lastCounterTick = 0;
s32 HANGpc = 0;
s32 HANGra = 0;
s32 HANGsp = 0;
u8 HANG = 0;
u8 HANGwarn = 0;                      /* unreferenced */
static char mCrashNumFmt[] = "%8lX";
static EGSRect mCrashClearRect = { 0, 0, 384, 512 };
/* .data */
static u8 mCrashDigitUV[10][2] = { /* debug font uv of 0-9 */
    { 0x00, 0x00 }, { 0x08, 0x00 }, { 0x10, 0x00 }, { 0x18, 0x00 }, { 0x00, 0x08 },
    { 0x08, 0x08 }, { 0x10, 0x08 }, { 0x18, 0x08 }, { 0x00, 0x10 }, { 0x08, 0x10 },
};
static u8 mCrashLetterUV[6][2] = { /* debug font uv of A-F */
    { 0x38, 0x10 }, { 0x20, 0x18 }, { 0x28, 0x18 }, { 0x30, 0x18 }, { 0x38, 0x18 }, { 0x20, 0x20 },
};
static EmergencySprite mCrashSprite = { /* hex digit sprite */
    { 0, 0, 0, 0, 0x80, 0x80, 0x80, 0 }, -170, 80, 8, 0x20, 0, 6, 8
};

/* commons and other TUs' data */
extern int gSystemState;
extern u8 gSysHaltState;
extern Callback gCallbackArray[CALLBACK_COUNT];
extern s32 GsDRAWENV;

void ServiceCallbacks(void);
static void EGSDeviceControllerDecode(Controller *c, u8 *buf, s32 port);
Callback *FindFreeCallback(void);
s32 EGSDeviceGraphicsClearScreen(u8 *rgb);
static void EGSDeviceControllerVibrateStop(s32 motor);
void GsInitGraph(u16 w, u16 h, s32 mode, s32 dither, s32 vram);
void GsInitGraph2(u16 w, u16 h, s32 mode, s32 dither, s32 vram);
void GsDefDispBuff(s32 x0, s32 y0, s32 x1, s32 y1);
void GsInit3D(void);
void VSync(s32 mode);
void ClearImage(EGSRect *rect, u8 r, u8 g, u8 b);
void EGSDisplayDraw(void);

void DrawPrim(void *p);
s32 EGSDeviceGraphicsReInit(s32 w, s32 h, u32 mode);
void PadStopCom(void);
void PadStartCom(void);
void PadInitDirect(u8 *a, u8 *b);
s32 GetVideoMode(void);
void SetVideoMode(s16 mode);
void CdInit(void);
void CdControl(s32 com, s32 param, s32 result);
void VSyncCallback(void (*fn)(void));
void ResetGraph();

void MemCardInit(s32 shared); /* movie.ovl */

/* Hand out a free periodic-callback slot (marked with CALLBACK_FREE). */
Callback *FindFreeCallback(void) {
    s32 i;

    if (!mCallbacksInitialised) {
        mCallbacksInitialised = 1;
        for (i = CALLBACK_COUNT - 1; i >= 0; i--) {
            gCallbackArray[i].period = CALLBACK_FREE;
        }
    }
    for (i = 0; i < CALLBACK_COUNT; i++) {
        if (gCallbackArray[i].period == CALLBACK_FREE) {
            gCallbackArray[i].period = 0;
            return &gCallbackArray[i];
        }
    }
    return NULL;
}

void EGSDeviceRender(void) {
    volatile s32 *tick;
    u32 ticks;

    mFpsFrameCount++;
    gGlobalFrameCounter++;
    if (++mFrameTimeIndex == FRAME_TIME_COUNT) {
        mFrameTimeIndex = 0;
    }
    mFrameTimes[mFrameTimeIndex] = mSystemClockTick;
    tick = &mSystemClockTick;
    ticks = *tick - mFpsSampleTick;
    if (GetVideoMode() != 0 ? ticks >= 50 : ticks >= 60) {
        s32 now = *tick;
        s32 frames = mFpsFrameCount;

        mFpsFrameCount = 0;
        mFpsSampleTick = now;
        mFps = frames;
    }
    EGSDisplayDraw();
}

void EGSDeviceSetVideoType(s16 mode) {
    SetVideoMode(mode);
}

s16 EGSDeviceGetVideoType(void) {
    return GetVideoMode();
}

s32 EGSDeviceGraphicsInit(s32 w, s32 h, s32 mode) {
    if (w > 0 && h > 0 && (u32)mode < 2) {
        GsInitGraph((u16)w, (u16)h, 4, 1, mode == 1);
        GsDefDispBuff(0, 0, 0, (u16)h);
        GsInit3D();
        mScreenWidth = w;
        mScreenHeight = h;
        mColorMode = mode;
        EGSDeviceGraphicsClearScreen(NULL);
        return 0;
    }
    return 1;
}

s32 EGSDeviceGraphicsReInit(s32 w, s32 h, u32 mode) {
    if (w <= 0) {
        w = mScreenWidth;
    }
    if (h <= 0) {
        h = mScreenHeight;
    }
    if (mode >= 2) {
        mode = mColorMode;
    }
    GsInitGraph2((u16)w, (u16)h, 4, 1, mode == 1);
    GsDefDispBuff(0, 0, 0, (u16)h);
    POSITION.offx = w >> 1;
    POSITION.offy = h >> 1;
    mScreenWidth = w;
    mScreenHeight = h;
    mColorMode = mode;
    EGSDeviceGraphicsClearScreen(NULL);
    return 0;
}

s32 EGSDeviceGraphicsClearScreen(u8 *rgb) {
    EGSRect rect;

    rect.x = 0;
    rect.y = 0;
    if (mColorMode == 0) {
        rect.w = mScreenWidth;
    } else if (mColorMode == 1) {
        rect.w = mScreenWidth * 3 / 2;
    } else {
        return 1;
    }
    rect.h = mScreenHeight * 2;
    VSync(0);
    ResetGraph(1);
    if (rgb == NULL) {
        ClearImage(&rect, 0, 0, 0);
    } else {
        ClearImage(&rect, rgb[0], rgb[1], rgb[2]);
    }
    return 0;
}

void EGSDeviceGraphicsSetColorMode(s32 mode) {
    EGSDeviceGraphicsReInit(mScreenWidth, mScreenHeight, mode);
}

s32 EGSDeviceGraphicsGetColorMode(s32 *out) {
    *out = mColorMode;
    return 0;
}

void EGSDeviceGraphicsSetResolution(s32 w, s32 h) {
    EGSDeviceGraphicsReInit(w, h, mColorMode);
}

s32 EGSDeviceGraphicsGetResolution(u16 *w, u16 *h) {
    *w = mScreenWidth;
    *h = mScreenHeight;
    return 0;
}

s32 EGSDeviceGraphicsReset(s32 mode) {
    if (mode >= 4 || mode == 2) {
        return 1;
    }
    ResetGraph();
    return 0;
}

s32 EGSDeviceControllerInit(void) {
    MemCardInit(0);
    PadInitDirect(mPadBuffers[0], mPadBuffers[1]);
    PadStartCom();
    mVibrationEnabled = 1;
    return 0;
}

s32 PadGetState(s32 port);
s32 PadInfoMode(s32 port, s32 term, s32 offs);
s32 PadSetActAlign(s32 port, u8 *table);
void PadSetAct(s32 port, u8 *table, s32 len);

#define PAD_ABS(x) ((x) >= 0 ? (x) : -(x))

/* Decode one raw pad packet into a Controller. */
static void EGSDeviceControllerDecode(Controller *c, u8 *buf, s32 port) {
    s32 state;
    s32 v;
    s32 i;
    s32 x;
    s32 z;
    s32 az;

    if (buf[0] == PAD_STATUS_NONE) {
        c->status = PAD_STATUS_NONE;
        c->present = 0;
        return;
    }
    c->status = buf[0];
    c->present = buf[1];
    c->analog = 0;
    c->buttons = ~((buf[2] << 8) | buf[3]);
    c->rx = buf[4];
    c->ry = buf[5];
    c->lx = buf[6];
    c->ly = buf[7];
    state = PadGetState(port);
    if (PadInfoMode(port, 2, 0) != 0 && mVibrationEnabled != 0 && state == 6) {
        if (PadSetActAlign(port, mActuatorAlign) != 0) {
            PadSetAct(port, mPadActuators, 2);
        }
    }
    c->axis[0].vx = 0;
    c->axis[0].vy = 0;
    c->axis[0].vz = 0;
    if (TestBit(BUTTON_BITS(c), PAD_UP)) {
        c->axis[0].vz = 0x7F;
    }
    if (TestBit(BUTTON_BITS(c), PAD_DOWN)) {
        c->axis[0].vz -= 0x7F;
    }
    if (TestBit(BUTTON_BITS(c), PAD_RIGHT)) {
        c->axis[0].vx += 0x7F;
    }
    if (TestBit(BUTTON_BITS(c), PAD_LEFT)) {
        c->axis[0].vx -= 0x7F;
    }
    if (TestBit(BUTTON_BITS(c), PAD_UP) && TestBit(BUTTON_BITS(c), PAD_DOWN)) {
        ClearBit(BUTTON_BITS(c), PAD_UP);
        ClearBit(BUTTON_BITS(c), PAD_DOWN);
    }
    if (TestBit(BUTTON_BITS(c), PAD_RIGHT) && TestBit(BUTTON_BITS(c), PAD_LEFT)) {
        ClearBit(BUTTON_BITS(c), PAD_RIGHT);
        ClearBit(BUTTON_BITS(c), PAD_LEFT);
    }
    if (TestBit(BUTTON_BITS(c), PAD_UP) || TestBit(BUTTON_BITS(c), PAD_DOWN)) {
        ClearBit(BUTTON_BITS(c), PAD_RIGHT);
        ClearBit(BUTTON_BITS(c), PAD_LEFT);
    } else if (TestBit(BUTTON_BITS(c), PAD_RIGHT) || TestBit(BUTTON_BITS(c), PAD_LEFT)) {
        ClearBit(BUTTON_BITS(c), PAD_UP);
        ClearBit(BUTTON_BITS(c), PAD_DOWN);
    }
    if (c->present == PAD_ID_NEGCON || c->present == PAD_ID_ANALOG_JOYSTICK || c->present == PAD_ID_ANALOG) {
        c->analog = 1;
        v = c->lx - 0x7F;
        if (v >= 0x80) {
            v = 0x7F;
        }
        c->axis[1].vx = v;
        c->axis[1].vy = 0;
        c->axis[1].vz = (c->ly - 0x7F < 0x80) ? 0x7F - c->ly : -0x7F;
        v = c->rx - 0x7F;
        if (v >= 0x80) {
            v = 0x7F;
        }
        c->axis[2].vx = v;
        c->axis[2].vy = 0;
        c->axis[2].vz = (c->ry - 0x7F < 0x80) ? 0x7F - c->ry : -0x7F;
        if (c->axis[0].vx == 0 && c->axis[0].vy == 0 && c->axis[0].vz == 0) {
            for (i = 1; i < 3; i++) {
                z = c->axis[i].vz;
                az = PAD_ABS(z);
                if (az > 0x60 || PAD_ABS(c->axis[i].vx) > 0x60) {
                    x = c->axis[i].vx;
                    if (PAD_ABS(x) < az) {
                        if (z > 0x60) {
                            SetBit(BUTTON_BITS(c), PAD_UP);
                        } else if (z < -0x60) {
                            SetBit(BUTTON_BITS(c), PAD_DOWN);
                        }
                    } else if (x > 0x60) {
                        SetBit(BUTTON_BITS(c), PAD_RIGHT);
                    } else if (x < -0x60) {
                        SetBit(BUTTON_BITS(c), PAD_LEFT);
                    }
                    break;
                }
            }
        }
    }
}

/* Parse both ports; a multitap fills four controller records per port. */
s32 EGSDeviceControllerPoll(void) {
    s32 port;

    for (port = 0; port < 2; port++) {
        if (mPadBuffers[port][1] == PAD_ID_MULTITAP) {
            EGSDeviceControllerDecode(&mControllers[port * 4], &mPadBuffers[port][2], port);
            EGSDeviceControllerDecode(&mControllers[port * 4 + 1], &mPadBuffers[port][2 + 8], port);
            EGSDeviceControllerDecode(&mControllers[port * 4 + 2], &mPadBuffers[port][2 + 16], port);
            EGSDeviceControllerDecode(&mControllers[port * 4 + 3], &mPadBuffers[port][2 + 24], port);
        } else {
            EGSDeviceControllerDecode(&mControllers[port * 4], mPadBuffers[port], port);
            mControllers[port * 4 + 1].present = 0;
            mControllers[port * 4 + 2].present = 0;
            mControllers[port * 4 + 3].present = 0;
        }
    }
    return 0;
}

s32 EGSDeviceControllerRead(Controller **out, u32 port) {
    if (port < CONTROLLER_COUNT) {
        *out = &mControllers[port];
        return 0;
    }
    EGSDebugAssert(1, 0, __FILE__, 0x2D5);
    return 1;
}

s32 EGSDeviceControllerGetStatus(u32 port, u8 *out) {
    if (port < CONTROLLER_COUNT) {
        *out = mControllers[port].status;
        return 0;
    }
    EGSDebugAssert(1, 0, __FILE__, 0x2EF);
    return 1;
}

static void EGSDeviceControllerVibrateStop(s32 motor) {
    mPadActuators[motor] = 0;
}

s32 EGSDeviceControllerVibrate(s32 cmd, s32 value, s32 ticks) {
    switch (cmd) {
    case VIBRATE_SMALL:
        if (mVibrationEnabled) {
            if ((u8)value) {
                mPadActuators[cmd] = 1;
            } else {
                mPadActuators[cmd] = 0;
            }
            EGSDisplayQueueInterrupt(EGSDeviceControllerVibrateStop, (u8)ticks, cmd);
        }
        break;
    case VIBRATE_LARGE:
        if (mVibrationEnabled) {
            mPadActuators[cmd] = value;
            EGSDisplayQueueInterrupt(EGSDeviceControllerVibrateStop, (u8)ticks, cmd);
        }
        break;
    case VIBRATE_ENABLE:
        mVibrationEnabled = 1;
        break;
    case VIBRATE_DISABLE:
        mVibrationEnabled = 0;
    case VIBRATE_STOP:
        mPadActuators[0] = 0;
        mPadActuators[1] = 0;
        break;
    }
    return mVibrationEnabled ? 7 : 6;
}

s32 EGSDeviceControllerStop(void) {
    PadStopCom();
    return 0;
}

void EGSDeviceUnhang(void) {
    HANG = 0;
    HANGra = 0;
    HANGsp = 0;
    HANGpc = 0;
    lastCounterTickSort = lastCounterTick;
}

/* Print `digits` hex digits of n with the debug font sprite (crash screen). */
void EmergencyPrintNum(EmergencySprite *sprite, u32 n, s32 digits) {
    char buf[16];
    s32 i;
    s32 j;
    u8 c;

    sprintf(buf, mCrashNumFmt, n);
    for (i = 0; i < digits; i++) {
        c = buf[i];
        if (c >= '0' && c <= '9') {
            j = c - '0';
            sprite->u = mCrashDigitUV[j][0];
            do { sprite->v = mCrashDigitUV[j][1]; } while (0);
        } else {
            j = c - 'A';
            sprite->u = mCrashLetterUV[j][0];
            do { sprite->v = mCrashLetterUV[j][1]; } while (0);
        }
        DrawPrim(sprite);
        DrawSync(0);
        sprite->x += 8;
    }
}

/* BIOS thread control block of the interrupted thread (only the saved registers used) */
typedef struct EGSThreadContext {
    /* 0x00 */ u8 unk00[0x7C];
    /* 0x7C */ u32 sp;
    /* 0x80 */ u32 fp;
    /* 0x84 */ u32 ra;
    /* 0x88 */ u32 epc;
} EGSThreadContext;

/* Current thread's context, kept by the BIOS at 0x110 */
#define CURRENT_THREAD_CONTEXT (*(EGSThreadContext **)0x110)

void GsSwapDispBuff(void);
void SetSprt(void *p);
u16 GetClut(s32 x, s32 y);
u16 GetTPage(s32 tp, s32 abr, s32 x, s32 y);
void SetDrawMode(DR_MODE *p, s32 dfe, s32 dtd, s32 tpage, RECT *tw);

/*
 * VSync IRQ handler: counts the system tick and runs the periodic callbacks. If the
 * main loop stops sorting frames for too long it shows a crash screen, and Select or
 * Start then restarts MainLoop.
 */
void ServiceCallbacks(void) {
    EGSThreadContext *tc = CURRENT_THREAD_CONTEXT;
    u32 elapsed;
    EGSRect rect;
    Controller *ctrl;
    Callback *cb;
    Callback *next;
    u32 sp;
    u32 pc;

    elapsed = lastCounterTick - lastCounterTickSort;
    lastCounterTick++;
    if (gSystemState == SYS_STATE_HALTED) {
        lastCounterTickSort = lastCounterTick;
    }
    if (!HANG && elapsed > 400 && (tc->epc >> 28) != 1) {
        rect = mCrashClearRect;
        if (elapsed < 302) {
            ResetGraph(1);
            GsSwapDispBuff();
            ClearImage(&rect, 20, 20, 40);
            DrawSync(0);
        } else if (elapsed < 304) {
            SetSprt(&mCrashSprite);
            mCrashSprite.clut = GetClut(0x300, 0x1E3);
            mCrashSprite.x = -170;
            mCrashSprite.y = 100;
            ResetGraph(1);
            GsSwapDispBuff();
            SetDrawMode(&mCrashDrawMode, 0, 0, GetTPage(1, 1, 0x340, 0), NULL);
            DrawPrim(&mCrashDrawMode);
            EmergencyPrintNum(&mCrashSprite, tc->epc, 8);
            mCrashSprite.x += 20;
            EmergencyPrintNum(&mCrashSprite, tc->ra, 8);
            mCrashSprite.x += 20;
            EmergencyPrintNum(&mCrashSprite, tc->sp, 8);
        }
        EGSDeviceControllerPoll();
        EGSDeviceControllerRead(&ctrl, 0);
        if (TestBit(BUTTON_BITS(ctrl), PAD_SELECT) || TestBit(BUTTON_BITS(ctrl), PAD_START)) {
            sp = tc->sp;
            pc = tc->epc;
            tc->sp = 0x801FFFF8;
            tc->epc = (u32)MainLoop;
            gSysHaltState = SYS_HALT_CRASH;
            gSystemState = SYS_STATE_HALTED;
            HANG = 1;
            HANGpc = pc;
            HANGra = tc->ra;
            HANGsp = sp;
        }
    }
    if (mSystemClockRunning == 1) {
        mSystemClockTick += 1;
    }
    cb = mCallbackList;
    if (cb != NULL && mCallbacksBusy != 1) {
        mCallbacksBusy = 1;
        do {
            next = cb->next;
            if (cb->counter == 1) {
                cb->counter = cb->period;
                cb->func(cb);
            } else {
                cb->counter--;
            }
            cb = next;
        } while (cb != NULL);
        mCallbacksBusy = 0;
    }
}

s32 EGSDeviceCounterInitSystemClock(void) {
    mSystemClockTick = 0;
    mCallbackList = 0;
    mCallbacksBusy = 0;
    VSyncCallback(ServiceCallbacks);
    return 0;
}

s32 EGSDeviceCounterGetSystemTick(s32 *out) {
    *out = mSystemClockTick;
    return 0;
}

s32 EGSDeviceCounterSetSystemTick(s32 tick) {
    mSystemClockTick = tick;
    return 0;
}

s32 EGSDeviceCounterStopSystemClock(void) {
    mSystemClockRunning = 0;
    return 0;
}

s32 EGSDeviceCounterStartSystemClock(void) {
    mSystemClockRunning = 1;
    return 0;
}

s32 EGSDeviceCounterSetPeriodicCallback(void (*func)(Callback *), s32 period, Callback **out) {
    u8 lock = mCallbacksBusy;
    Callback *cb;

    if (func == NULL || period == 0) {
        return 1;
    }
    mCallbacksBusy = 1;
    cb = FindFreeCallback();
    if (cb == NULL || cb == (Callback *)-1) {
        mCallbacksBusy = lock;
        return 3;
    }
    cb->func = func;
    cb->period = period;
    cb->counter = period;
    cb->next = mCallbackList;
    mCallbackList = cb;
    *out = cb;
    mCallbacksBusy = lock;
    return 0;
}

s32 EGSDeviceCounterUnsetPeriodicCallback(Callback *cb) {
    Callback *cur;
    Callback *prev;
    u8 lock;

    if (cb == NULL) {
        return 1;
    }
    cur = mCallbackList;
    lock = mCallbacksBusy;
    mCallbacksBusy = 1;
    prev = NULL;
    while (cur != NULL && cur != cb) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == NULL) {
        mCallbacksBusy = lock;
        return 1;
    }
    if (prev == NULL) {
        mCallbackList = cur->next;
    } else {
        prev->next = cur->next;
    }
    cur->period = CALLBACK_FREE;
    mCallbacksBusy = lock;
    return 0;
}

s32 EGSDeviceGetFPS(s32 *out) {
    *out = mFps;
    return 0;
}

s32 EGSDeviceFrameRateLastNFrames(s16 frames) {
    s32 then = mFrameTimeIndex - frames;
    s32 now = mFrameTimes[mFrameTimeIndex];
    s32 hz;
    u32 fps;

    if (GetVideoMode() != 0) {
        hz = 50;
    } else {
        hz = 60;
    }
    if (then < 0) {
        then += FRAME_TIME_COUNT;
    }
    fps = (u32)(frames * hz) / (u32)(now - mFrameTimes[then]);
    return (fps > (u32)(hz >> 1)) ? hz >> 1 : fps;
}

s32 EGSDeviceGetFrameCountInfo(s32 *count, s32 *max, s32 **times) {
    *count = mFrameTimeIndex;
    *max = FRAME_TIME_COUNT;
    *times = mFrameTimes;
    return 1;
}

s32 EGSDeviceGetFrameCounter(s32 *out) {
    *out = gGlobalFrameCounter;
    return 0;
}

s32 EGSDeviceGraphicsGetDrawingEnvironment(void **out) {
    *out = &GsDRAWENV;
    return 0;
}

s32 EGSDeviceCdInit(void) {
    CdInit();
    CdControl(0xE, 0x80, 0);
    return 0;
}

s32 EGSDeviceCdIsStreaming(u8 *out) {
    *out = gIsStreamingFlag;
    return 0;
}

s32 EGSDevicePlatformInit(void) {
    return 0;
}
