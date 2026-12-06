#include "common.h"
#include "system.h"
#include "gameobj.h"
#include "gobj.h"
#include "egsdisp.h"
#include "interface.h"
#include "main.h"
#include "movie.h"
#include "text.h"
#include "egsdev.h"

void ResetCallback(void);
void EGSDeviceSetVideoType(s32 type);
void CheckStreamRequests(s32 arg0);
void EGSDisplaySort(s32 run, s32 tick);
u16 TextReplaceString(u16 id, char *str);
void TextRemoveString(u16 id);
void TextRemoveWindowNow(u8 window);
void TextSetStringIntensity(u16 id, s32 r, s32 g, s32 b);
void TitleExecute(void); /* title.ovl */
void MenuExecute(void);  /* menu.ovl */

extern u16 gLoadingString; /* init.ovl: the "loading"/"loaded" message */

/* .sdata; MainLoop reads the "" with lui/addiu */
static char mMainEmptyString[] = "";
static s32 mSortedState = 0; /* state the display was last sorted in */

/* cc1 inserts the __main() constructor call itself */
int main(void) {
    ResetCallback();
    EGSDeviceSetVideoType(0);
    MainLoop();
    return 0;
}

void MainLoop(void) {
    Controller *pad;
    s32 state;
    s32 blink;
    u8 paused;

    gSystemTick = 0;
    for (;;) {
        do {
            if (gSystemState == SYS_STATE_HALTED) {
                if (gSysHaltState == SYS_HALT_CRASH) {
                    mSystemStateDepth = 1;
                    gSysHaltState = SYS_HALT_CHANGE_LEVEL;
                } else {
                    SysStatePop();
                }
            }
            if (gSysHaltState == SYS_HALT_TITLE) {
                SysStatePush(SYS_STATE_TITLE);
            } else {
                SysInit(gSysHaltState);
            }
        } while (gSystemState == SYS_STATE_HALTED);
        do {
            gSystemTick++;
            EGSDeviceControllerPoll();
            switch (gSystemState) {
            case SYS_STATE_MOVIE:
                if (!gMovieOpenFlag) {
                    SysStopMovie();
                } else {
                    SysPostMessage(MSG_FRAME, SYS_MSG_IMMEDIATE, SYS_MSG_LEVEL, SYS_MSG_LEVEL, 0, 0, 0, 0);
                }
                break;
            case SYS_STATE_GAME:
            case SYS_STATE_EOL:
                SysExecute();
                gObjPlayer->move->unk100[0] = 0;
                break;
            case SYS_STATE_TITLE:
                TitleExecute();
                break;
            case SYS_STATE_MENU:
                MenuExecute();
                state = gSystemState;
                if (state != SYS_STATE_MENU) {
                    gSystemState = SYS_STATE_GAME;
                    StreamSynchronous();
                    gSystemState = state;
                } else {
                    CheckStreamRequests(0);
                }
                break;
            case SYS_STATE_LOADED:
                EGSDeviceControllerRead(&pad, 0);
                if (pad->status != PAD_STATUS_NONE && pad->buttons != 0) {
                    if (!TestBit(BUTTON_BITS(pad), PAD_START)) {
                        if (!TestBit(BUTTON_BITS(pad), PAD_SELECT)) {
                            TextRemoveString(TextReplaceString(gLoadingString, mMainEmptyString));
                            TextRemoveWindowNow(gSpareTextWindow);
                            gLoadingString = 0xFFFF;
                            gSpareTextWindow = 0xFF;
                            EGSDisplayMalloc(EGSMemAvail());
                            SysStatePop();
                            goto blink;
                        }
                    }
                }
                TextUpdate();
            blink:
                if (!(gSystemTick & 0xF) && gLoadingString != 0xFFFF) {
                    blink = (u32)(gSystemTick & 0x10) >> 4;
                    TextSetStringIntensity(gLoadingString, (blink * 200) & 0xF8, (blink * 100) & 0xFF,
                                           (blink * 100) & 0xFF);
                }
                break;
            case SYS_STATE_STALL:
                gObjPlayer->move->unk100[0] = 1;
                CheckStreamRequests(0);
                SysStallCheck();
                break;
            }
            if (mSortedState == gSystemState) {
                paused = SysIsPaused();
                EGSDisplaySort(paused == 0, paused ? 0x29A : gExeTick);
            } else {
                EGSDisplayNoSort();
                if (gSystemState != SYS_STATE_SKIP_SORT) {
                    mSortedState = gSystemState;
                } else {
                    SysStatePop();
                }
                if (gObjPlayer != NULL && gObjPlayer->anim != NULL) {
                    gObjPlayer->anim->faceList = NULL;
                }
            }
        } while (gSystemState != SYS_STATE_HALTED);
    }
}
