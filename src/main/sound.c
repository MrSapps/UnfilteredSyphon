#include "common.h"
#include "gameobj.h"
#include "gobj.h"
#include "egsmem.h"
#include "game.h"
#include "npc.h"
#include "snddrv.h"
#include "sound.h"
#include "egsfile.h"
#include "main.h"
#include "strings.h"

/* Random XA pick list */
typedef struct XARandTable {
    /* 0x00 */ u32 used; /* bit n: tracks[n] already played */
    /* 0x04 */ s16 tracks[1]; /* -1 terminated */
} XARandTable;

#define SURFACE_COUNT 26 /* surface materials (gSoundFootstep) */

/* Sound block types (SysPlaySong & co. `type`, mSound.blocks index) */
#define SND_BLOCK_AMBIENT 0 /* AM.VB */
#define SND_BLOCK_PLAYER 1  /* PL.VB */
#define SND_BLOCK_RC 2      /* RC.VB */
#define SND_BLOCK_MUSIC 3   /* MUSIC.VB: played through the MIDI underscore */
#define SND_BLOCK_XA 4      /* XA voice-overs (no VAB; volume only) */
#define SND_BLOCK_MENU 5    /* BEEPSX.VB, loaded by SysInitMenuSoundBank */
#define SND_BLOCK_COUNT 6

/* Master volume channels (mMasterVolume, SysSoundSetMasterVolume) */
#define SND_VOLUME_CHANNELS 3 /* the third is the XA volume */

/* mSound.xaState */
#define XA_STATE_PLAYING -1 /* iSndXACB polls until it stops */
#define XA_STATE_WAITING -2 /* the CD was busy: retry SysPlayXA */
#define XA_STATE_QUEUED -3  /* SysSoundQueueXA: played by SysSoundPlayQueuedXA */

/* .sbss */
static s32 *mSoundHogData; /* the loaded sound hog: [0] = offset (in words) of the MIDI data */
/* .sdata */
static s32 mUnused8010F98C = 0;
static s32 mSoundHog = (s32)&mSoundHogData; /* hog handle of mSoundHogData */
static s8 mMasterVolume[SND_VOLUME_CHANNELS] = { 0x50, 0x50, 0x7F };
static u8 mStereo = 1;
static u8 mSoundInitialised = 0;
static char mBankNamePL[8] = "PL.VB";
static char mBankNameAM[8] = "AM.VB";
static char mBankNameRC[8] = "RC.VB";
static s32 mUnused8010F9B4 = 0; /* unreferenced (could be cobj's as well) */
static s32 mUnused8010F9B8 = 0;
static s32 mUnused8010F9BC = 0;

/* .sbss */
static s32 mUnused8011018C;
static s32 *mMIDIData;
static u8 mShootingExcite;      /* set for a few ticks after the player shoots */
static u8 mChaseExcite;         /* 1: just started (set the MIDI register), 2: on */
static s32 mPeriodicSongType;   /* SysSoundPlayPeriodicSong */
static s32 mPeriodicSong;
static u8 mPeriodicSongPlaying;

/* .bss (the s16s are 2 apart, so this is one object) */
typedef struct SoundState {
    /* 0x00 */ s32 blocks[SND_BLOCK_COUNT]; /* sound block handles */
    /* 0x18 */ s32 unk18[4];                /* unreferenced */
    /* 0x28 */ s32 xaState;                 /* XA_STATE_* */
    /* 0x2C */ s16 xaDoneMsg;               /* posted to xaDoneTo when the XA ends, -1: none */
    /* 0x2E */ s16 xaDoneTo;                /* object id, -1: none */
    /* 0x30 */ s16 xaTrack;                 /* current / queued XA track */
} SoundState;
static SoundState mSound;

s32 mXABlock; /* common, $gp */
extern u8 gUsingSndBigFire;
extern u8 gSoundFootstep[SURFACE_COUNT];
extern s32 npcList[6];

/* system.h's SysInfo (system.h's sound prototypes disagree with this file) */
typedef struct SoundSysInfo {
    s16 level;
} SoundSysInfo;
extern SoundSysInfo gSysInfo;
extern s32 gPlayerOffset;


s32 EGSFileSearchCD(CdlFILE *file, char *name);
s32 CDPosToLong(CdlFILE *file);
int printf(const char *fmt, ...);
void SetStereoMode(s32 flag);
void ReleaseMIDI(s32 *midi);
void ReleaseXA(s32 block);
void ReleaseOneSoundBlock(s32 block);
void StopSound(s32 block, s16 id);
void StopAllSoundsInBlock(s32 block);
void PauseAllLoops(u8 pause);
void UnpauseTerrainStream(void);
void SetMIDIRegister(s32 reg, s32 value);
void EGSDisplayQueueInterrupt(void (*fn)(), s32 arg1, s32 arg2);
void SysExeTickQueueTimer(void (*fn)(), s32 ticks, s32 arg);
void iSndXACB(void);
void iSndExciteShootCB(void);
static void SysSoundPeriodicSongCB(void);
void SysLoadData(char *name, void **out, s32 arg2);
void EGSMemSetHeap(void *heap);
s32 SoundRegisterVAB(void *vh, void *vb);
void SetupAllLoaded(s32 arg0, s32 arg1);
void EGSHogOpen(s32 name, s32 arg1, void ***hog);
s32 EGSHogGetBlockCount(void **hog);
void EGSHogGetBlock(void **hog, s32 index, void **out);
void EGSHogGetBlockName(void **hog, s32 index, char **out);
void EGSHogGetBlockByName(s32 hog, char *name, void **out);
char *strcpy(char *dst, const char *src);
int strlen(const char *s);
int strcmp(const char *a, const char *b);
s32 SoundRegisterXA(void *xh);
void SoundRegisterMIDI(s32 *midi);
void SoundSetupFootsteps(void);
void SysSetMusicExciteLevel(u8 level);

/* The bank file names; the .VB name is copied over the .VH one in place. */
typedef struct SoundFileName {
    char s[20];
} SoundFileName;
void SysPostMessage(u8 id, u8 priority, s32 from, s32 to, s32 d0, s32 d1, s32 d2, s32 d3);
void SysPlayXA(s32 track, GameObjectRuntime *src, s32 arg2);
void SysSoundPlayRandXA(XARandTable *table);
u8 StreamLock(void);
s32 PlayXADirect(s32 block, s16 track, s16 vol, s16 pan, s32 arg4, s32 arg5);
s32 GetSoundNote(s32 block, s16 id, s32 arg2);
void SetSoundNote(s32 block, s16 id, s16 note, s32 arg3, s32 arg4);
int rand(void);
s32 GetSoundVol(s32 block, s16 id, s32 arg2);
void SetSoundPan(s32 block, s16 id, s16 pan, s32 arg3, s32 arg4);
void SetSoundVol(s32 block, s16 id, s16 vol, s32 arg3, s32 arg4);
s32 PlaySoundVolPan(s32 block, s16 id, s16 vol, s16 pan);
void PlayMusicUnderscoreVolPan(s32 block, s16 id, s32 vol, s32 pan);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR32 *a, VECTOR32 *b, s32 *dist);
void EGSFrameTransformPoint(VECTOR32 *in, s32 arg1, void *frame, VECTOR32 *out);
int ratan2(int y, int x);
void iSndCalcVolPan(s32 type, s32 song, GameObjectRuntime *src, VECTOR32 *pos, s16 *volOut, s16 *panOut);

/* .data */
s32 xaLevelStartIndex[20] = { 118, 118, 118, 83, 83, 52, 52, 34, 34, 34, 34, 20, 20, 0, 157, 166, 8, 8, 111, 118 };
typedef struct XARandTable32 {
    u32 used;
    s16 tracks[32];
} XARandTable32;
#define CAS_EVENT_XA 0x55 /* CAS animation event that may play a random NPC voice-over */
static XARandTable32 mCasAnimXATable = { 0, { 0x285, 0x286, 0x287, -1 } }; /* SoundPlayXACASAnimCB */
/* SoundProcessThreat tuning: a weight per nearest threatening NPC, then: */
#define EXCITE_NEAREST_NPCS 4
#define EXCITE_DIST_DIVISOR 4
#define EXCITE_NO_THREAT 5
#define EXCITE_THREAT_1 6
#define EXCITE_LOW_THREAT 7
#define EXCITE_HIGH_THREAT 8
#define EXCITE_FULL_THREAT 9
#define EXCITE_SHOOTING 10
s8 mExciteLevelModTable[11] = { 10, 6, 6, 6, 10, 0, 1, 25, 25, 75, 25 };


typedef struct SoundCamera {
    void **display; /* *display: the camera frame */
} SoundCamera;
extern SoundCamera *gCamera;


typedef struct SoundNPC {
    /* 0x00 */ u8 unk00[0x51];
    /* 0x51 */ u8 unk51;
} SoundNPC;

static const s32 mSoundUnitScale[4] = { 1, 1, 1, 0 }; /* starts every game TU's .rdata */

s32 WhereIsThisFilePlease(char *name) {
    CdlFILE file;

    s32 pos;

    if (EGSFileSearchCD(&file, name)) {
        pos = CDPosToLong(&file);
    } else {
        printf("WhereIsThisFilePlease: Error finding file ->%s\n", name);
        pos = 0;
    }
    return pos;
}

s32 CanIHaveTheCDPlease(s32 pos, s16 chan, s32 arg) {
    return 1;
}

/* (named arrays: they precede SoundSetupFootsteps' jump table in .rodata) */
static const char mSoundFile[] = "s/sound.c";
static const char mBankNameMusic[] = "MUSIC.VB";
static const char mXAHeaderName[] = "INGAME.XH";
static const char mMenuBankName[] = "\\COMMON\\BEEPSX.VH;1"; /* SysInitMenuSoundBank writes the VB name over it */
static const char mMenuBankVBName[] = "\\COMMON\\BEEPSX.VB;1";

/* Footstep sound per surface material for the current level */
#define FOOTSTEPS_FILL(sound)                  \
    for (i = 0; i < SURFACE_COUNT; i++) {      \
        gSoundFootstep[i] = (sound);           \
    }

void SoundSetupFootsteps(void) {
    s32 i;

    switch (gSysInfo.level) {
    case LEVEL_SUBWAY:
    case LEVEL_SUBWAY2:
    case LEVEL_SUBWAY3:
    case LEVEL_TRANSTUN:
        FOOTSTEPS_FILL(0x2B);
        break;
    case LEVEL_PARK:
        FOOTSTEPS_FILL(0x34);
        gSoundFootstep[12] = 0x34;
        gSoundFootstep[20] = 0x28;
        gSoundFootstep[11] = 0x2B;
        gSoundFootstep[14] = 0x2B;
        break;
    case LEVEL_PARK2:
        FOOTSTEPS_FILL(0x2B);
        break;
    case LEVEL_MUSEUM:
    case LEVEL_MUSEUM2:
        FOOTSTEPS_FILL(0x2B);
        break;
    case LEVEL_BASEEXT:
    case LEVEL_BUNKER:
    case LEVEL_CHOPPER:
    case LEVEL_BASEEXT2:
        FOOTSTEPS_FILL(0x3A);
        break;
    case LEVEL_CHURCH:
    case LEVEL_CHURCH2:
    case LEVEL_CATACOMB:
        FOOTSTEPS_FILL(0x2B);
        break;
    case LEVEL_WHOUSE:
        FOOTSTEPS_FILL(0x2B);
        break;
    case LEVEL_INWHOUSE:
        FOOTSTEPS_FILL(0x2B);
        break;
    case LEVEL_CAVE:
    case LEVEL_CAVE2:
        FOOTSTEPS_FILL(0x28);
        break;
    case LEVEL_SILO:
        FOOTSTEPS_FILL(0x2E);
        break;
    }
}

void SysInitSound(s32 name, s32 arg1) {
    char buf[32];
    void **hog;
    void *vb;
    char *blockName;
    void *vh;
    void *xh;
    s32 count;
    s32 i;
    s32 bank = 0;

    if (name == 0) {
        return;
    }
    EGSHogOpen(name, arg1, &hog);
    mSoundHogData = (s32 *)*hog + *(s32 *)*hog;
    count = EGSHogGetBlockCount(hog);
    if (count >= 10) {
        EGSDebugAssert(1, 0, (char *)mSoundFile, 359);
    }
    for (i = 0; i < count; i++) {
        EGSHogGetBlock(hog, i, &vb);
        EGSHogGetBlockName(hog, i, &blockName);
        strcpy(buf, blockName);
        buf[(u8)strlen(buf) - 1] = 'H';
        EGSHogGetBlockByName(mSoundHog, buf, &vh);
        if (!strcmp(blockName, mBankNamePL)) {
            bank = SND_BLOCK_PLAYER;
        } else if (!strcmp(blockName, mBankNameAM)) {
            bank = SND_BLOCK_AMBIENT;
        } else if (!strcmp(blockName, mBankNameRC)) {
            bank = SND_BLOCK_RC;
        } else if (!strcmp(blockName, mBankNameMusic)) {
            bank = SND_BLOCK_MUSIC;
        }
        mSound.blocks[bank] = SoundRegisterVAB(vh, vb);
        while (!SoundRegisterVABComplete()) {
        }
    }
    EGSHogGetBlockByName(mSoundHog, (char *)mXAHeaderName, &xh);
    mXABlock = SoundRegisterXA(xh);
    EGSMemFree(mSoundHogData);
    if (*mSoundHogData != 0) {
        mMIDIData = mSoundHogData + *mSoundHogData;
        SoundRegisterMIDI(mMIDIData);
    } else {
        mMIDIData = NULL;
    }
    SetupAllLoaded(3, 30);
    ReverbOn();
    mShootingExcite = 0;
    mChaseExcite = 0;
    mSoundInitialised = 1;
    gUsingSndBigFire = 0;
    SoundSetupFootsteps();
    SetMasterVolume(0, mMasterVolume[0]);
    SetMasterVolume(1, mMasterVolume[1]);
    SetMasterVolume(2, mMasterVolume[2]);
    SetStereoMode(mStereo);
    SysSetMusicExciteLevel(1);
}

void SysInitMenuSoundBank(void) {
    void *vh;
    void *vb;
    void *heap;

    SysLoadData((char *)mMenuBankName, &vh, 0);
    heap = EGSMemGetHeap();
    *(SoundFileName *)mMenuBankName = *(SoundFileName *)mMenuBankVBName;
    SysLoadData((char *)mMenuBankName, &vb, 0);
    if (vb != NULL && vh != NULL) {
        mSound.blocks[SND_BLOCK_MENU] = SoundRegisterVAB(vh, vb);
        while (!SoundRegisterVABComplete()) {
        }
    }
    SetupAllLoaded(3, 30);
    EGSMemSetHeap(heap);
}

void SysSoundSetStereoFlag(s32 flag) {
    SetStereoMode(flag);
    mStereo = flag;
}

u8 SysSoundGetStereoFlag(void) {
    return mStereo;
}

void SysSoundSetMasterVolume(s32 which, s32 vol) {
    mMasterVolume[which] = vol;
    SetMasterVolume(which, vol);
}

s8 SysSoundGetMasterVolume(s32 which) {
    return mMasterVolume[which];
}

void SysStopSound(void) {
    s32 i;

    if (mSoundInitialised) {
        ReverbOff();
        if (mMIDIData) {
            ReleaseMIDI(mMIDIData);
        }
        ReleaseXA(mXABlock);
        for (i = 0; i < SND_BLOCK_XA; i++) {
            ReleaseOneSoundBlock(mSound.blocks[i]);
        }
        mSoundInitialised = 0;
    }
}

void iSndCalcVolPan(s32 type, s32 song, GameObjectRuntime *src, VECTOR32 *pos, s16 *volOut, s16 *panOut) {
    VECTOR32 eye;
    VECTOR32 at;
    VECTOR32 local;
    s32 dist;
    s16 vol;
    s16 pan;
    s16 base;
    s32 angle;
    EGSFrame *frame;

    if ((src != NULL && src->id != gPlayerOffset) || pos != NULL) {
        if (pos != NULL) {
            at.vx = pos->vx;
            at.vy = pos->vy;
            at.vz = pos->vz;
        } else {
            frame = src->anim->frame;
            at.vx = frame->pos.vx;
            at.vy = frame->pos.vy;
            at.vz = frame->pos.vz;
            at.vy = -at.vy;
        }
        eye.vx = ((EGSFrame *)*gCamera->display)->pos.vx;
        eye.vy = ((EGSFrame *)*gCamera->display)->pos.vy;
        eye.vz = ((EGSFrame *)*gCamera->display)->pos.vz;
        eye.vy = -eye.vy;
        EGSGeometry_GetFuzzyDistancePoint2Point(&eye, &at, &dist);
        if (type == SND_BLOCK_XA) {
            base = 0x7F;
        } else {
            base = GetSoundVol(mSound.blocks[type], song, -1);
        }
        dist -= 0x280;
        if (dist < 0) {
            dist = 0;
        }
        vol = base - base * dist / 7040;
        if (vol < 0) {
            vol = 0;
        }
        EGSFrameTransformPoint(&at, 0, *gCamera->display, &local);
        angle = ratan2(local.vx, local.vz) * 360;
        pan = angle < 0 ? -(-angle >> 12) : angle >> 12;
        if (pan < 0) {
            pan += 360;
        }
    } else if (type == SND_BLOCK_XA) {
        vol = mMasterVolume[2];
        pan = 0;
    } else {
        vol = -1;
        pan = -1;
    }
    *volOut = vol;
    *panOut = pan;
}

s16 SysPlaySong(s32 type, s32 song, s32 arg2, s32 arg3) {
    s32 handle = -1;
    s16 vol;
    s16 pan;

    if (type == SND_BLOCK_MUSIC) {
        PlayMusicUnderscoreVolPan(mSound.blocks[SND_BLOCK_MUSIC], song, -2, -2);
    } else {
        iSndCalcVolPan(type, song, (GameObjectRuntime *)arg2, (VECTOR32 *)arg3, &vol, &pan);
        if (type == SND_BLOCK_MENU && song == 3) {
            vol = 20;
        }
        handle = PlaySoundVolPan(mSound.blocks[type], song, vol, pan);
    }
    return handle;
}

void SysStopSong(s32 type, s32 song) {
    if (type == SND_BLOCK_MUSIC) {
        StopMusicUnderscore();
    } else {
        StopSound(mSound.blocks[type], song);
    }
    if (song == 7) {
        gUsingSndBigFire = 0;
    }
}

void SysStopAllSongs(void) {
    s32 i;

    if (mSoundInitialised) {
        for (i = 0; i < SND_BLOCK_COUNT; i++) {
            if (i == SND_BLOCK_MUSIC) {
                StopMusicUnderscore();
            } else {
                StopAllSoundsInBlock(mSound.blocks[i]);
            }
        }
        gUsingSndBigFire = 0;
    }
}

void SysSetSongVolPan(s32 type, s32 song, GameObjectRuntime *src, s32 newVol, s32 newPan) {
    s16 vol;
    s16 pan;

    iSndCalcVolPan(type, song, src, NULL, &vol, &pan);
    if (newVol != -1) {
        vol = newVol;
    }
    if (pan != -1) {
        pan = newPan;
    }
    SetSoundPan(mSound.blocks[type], song, pan, 0, 0);
    SetSoundVol(mSound.blocks[type], song, vol, 0, 0);
}

void SysPauseSound(u8 pause) {
    PauseMusicUnderscore(pause);
    PauseAllLoops(pause);
}

u8 SysSoundIsXAPlaying(void) {
    return PlayingXA();
}

void SndSysCheckXADoneCallback(void (*done)(void)) {
    if (SysSoundIsXAPlaying()) {
        SysExeTickQueueTimer(SndSysCheckXADoneCallback, 1, (s32)done);
    } else if (done != NULL) {
        done();
    }
}

void iSndXACB(void) {
    s32 *state = &mSound.xaState;
    GameObjectRuntime *src;

    if (*state == XA_STATE_PLAYING) {
        if (!PlayingXA()) {
            if (mSound.xaDoneMsg != -1 && mSound.xaDoneTo != -1) {
                SysPostMessage(mSound.xaDoneMsg, SYS_MSG_PRIORITY_LOW, SYS_MSG_GLOBAL, mSound.xaDoneTo, 0, 0, 0, 0);
            }
            UnprepareXA();
            UnpauseTerrainStream();
            mSound.xaDoneMsg = -1;
            mSound.xaDoneTo = -1;
            mSound.xaTrack = -1;
        } else {
            *state = XA_STATE_PLAYING;
            EGSDisplayQueueInterrupt(iSndXACB, 1, 0xE0C00000);
        }
    } else if (*state == XA_STATE_WAITING) {
        src = NULL;
        if (mSound.xaDoneTo != -1) {
            src = gameObjectsInfo[mSound.xaDoneTo].runtime;
        }
        SysPlayXA(mSound.xaTrack, src, 1);
    } else if (*state == XA_STATE_QUEUED) {
        *state = XA_STATE_PLAYING;
        mSound.xaDoneMsg = -1;
        mSound.xaDoneTo = -1;
        mSound.xaTrack = -1;
    }
}

void SysPlayXA(s32 track, GameObjectRuntime *src, s32 queue) {
    s16 vol;
    s16 pan;

    iSndCalcVolPan(SND_BLOCK_XA, -1, src, NULL, &vol, &pan);
    mSound.xaTrack = track;
    if (StreamLock() || (PlayingXA() && queue)) {
        if (PlayXADirect(mXABlock, track, vol, pan, 1, 1)) {
            mSound.xaState = XA_STATE_PLAYING;
        }
    } else if (queue) {
        mSound.xaState = XA_STATE_WAITING;
        mSound.xaDoneTo = src != NULL ? src->id : -1;
    }
    EGSDisplayQueueInterrupt(iSndXACB, 5, 0xE0C00000);
}

void SysStopXA(void) {
    StopXA();
    UnprepareXA();
    UnpauseTerrainStream();
    mSound.xaDoneMsg = -1;
    mSound.xaDoneTo = -1;
}

void SysSoundQueueXA(s32 level, s32 index) {
    if (level == -1) {
        mSound.xaTrack = index;
    } else {
        mSound.xaTrack = xaLevelStartIndex[level] + index - 1;
    }
    mSound.xaState = XA_STATE_QUEUED;
    mSound.xaDoneMsg = -1;
    mSound.xaDoneTo = -1;
    EGSDisplayQueueInterrupt(iSndXACB, 100, 0);
}

s32 SysSoundPlayQueuedXA(s32 msg, s32 id) {
    if (mSound.xaState != XA_STATE_QUEUED) {
        if (msg != -1) {
            SysPostMessage(msg, SYS_MSG_PRIORITY_LOW, SYS_MSG_GLOBAL, id, 0, 0, 0, 0);
        }
        mSound.xaDoneMsg = -1;
        mSound.xaDoneTo = -1;
        return 0;
    }
    mSound.xaDoneMsg = msg;
    mSound.xaDoneTo = id;
    SysPlayXA(mSound.xaTrack, gameObjectsInfo[id].runtime, 1);
    return 1;
}

s32 SysSoundIsXAQueued(void) {
    return mSound.xaState == XA_STATE_QUEUED;
}

void SysSoundPlayRandXA(XARandTable *table) {
    s32 avail[32];
    s32 count = 0;
    s32 i;
    s32 pick;

    for (i = 0; table->tracks[i] != -1 && i < 32; i++) {
        if (!(table->used & (1 << i))) {
            avail[count++] = i;
        }
    }
    pick = rand() % count;
    table->used |= 1 << avail[pick];
    SysPlayXA(table->tracks[avail[pick]], NULL, 0);
    if (count == 1) {
        table->used = 0;
    }
}

void SoundPlayXACASAnimCB(s32 id, s32 event) {
    GameObjectRuntime *rt;
    s32 chance;

    if (event == CAS_EVENT_XA) {
        chance = rand() & 0x63;
        rt = gameObjectsInfo[(s16)id].runtime;
        if (chance < 10 && rt->npc != NULL && !((SoundNPC *)rt->npc)->unk51) {
            SysSoundPlayRandXA((XARandTable *)&mCasAnimXATable);
        }
    }
}

void SysPlayWpnSnd(s32 type, s32 song, s32 src, s32 variant) {
    s32 id = song + variant;
    s16 note;
    s32 n;
    s32 m;

    note = GetSoundNote(mSound.blocks[type], id, -1);
    /* m = note between rand() and the % 3: the (single-set, birthing-boosted) ext pair gets a
     * LUID below the div's sra, so sched1 puts it right after the a1/a3 arg moves */
    n = rand();
    m = note;
    {
        s32 d = n % 3 - 1;

        SetSoundNote(mSound.blocks[type], id, m + d, 0, 0);
    }
    SysPlaySong(type, id, src, 0);
    SetSoundNote(mSound.blocks[type], id, -1, 0, 0);
}

void SysSetMusicExciteLevel(u8 level) {
    SetGlobalExcite(level);
}

void SysUpdateMusicExciteLevel(s32 level) {
    s32 cur = GetGlobalExcite();

    if (level < cur) {
        cur -= 5;
        if (cur < level) {
            cur = level;
        }
    } else if (cur < level) {
        cur = level;
    }
    SetGlobalExcite(cur);
}

/* `threat` is reused for the excite base level (one pseudo across the loop and the excite
 * chain: that alone fixed both a0 swaps), plus a block-local frame pointer for `them`. */
/* Next active NPC id from npcList, -1 when done */
#define SOUND_NEXT_NPC(id)                          \
    for ((id) = -1, n = getNPCIndex; n < 6; n++) {  \
        (id) = npcList[n];                          \
        if ((id) >= 0) {                            \
            getNPCIndex = n + 1;                    \
            break;                                  \
        }                                           \
    }

void SoundProcessThreat(GameObjectRuntime *player) {
    VECTOR32 me;
    VECTOR32 them;
    s32 dists[4]; /* nearest first; the fifth entry overruns into dist */
    s32 dist = -1;
    s32 count = 0;
    s32 minDist = 0x5340;
    s32 maxThreat = 0;
    s32 id;
    s32 n;
    s32 m;
    s32 threat;
    s32 level;
    s32 total;
    s32 i;
    s32 v;
    EGSFrame *frame;
    GameObjectRuntime *rt;

    frame = player->anim->frame;
    me.vx = frame->pos.vx;
    me.vy = frame->pos.vy;
    me.vz = frame->pos.vz;
    me.vy = -me.vy;
    getNPCIndex = 0;
    for (id = -1, m = 0; m < 6; m++) {
        id = npcList[m];
        if (id >= 0) {
            getNPCIndex = m + 1;
            break;
        }
    }
    while (id >= 0) {
        rt = gameObjectsInfo[id].runtime;
        {
            EGSFrame *f = rt->anim->frame;
            them.vx = f->pos.vx;
            them.vy = f->pos.vy;
            them.vz = f->pos.vz;
        }
        them.vy = -them.vy;
        threat = rt->target->threat;
        if (maxThreat < threat) {
            maxThreat = threat;
        }
        if (threat > 0 && rt->healthInfo->health > 0) {
            EGSGeometry_GetFuzzyDistancePoint2Point(&me, &them, &dist);
            if (dist < minDist) {
                minDist = dist;
                dists[count] = dists[0];
                dists[0] = dist;
            } else {
                dists[count] = dist;
            }
            if (count < 5) {
                count++;
            }
        }
        SOUND_NEXT_NPC(id);
    }
    threat = 0;
    if (maxThreat == 0) {
        threat = mExciteLevelModTable[EXCITE_NO_THREAT];
    } else if (maxThreat == 1) {
        threat = mExciteLevelModTable[EXCITE_THREAT_1];
    } else if (maxThreat >= 0x547 && maxThreat < 0xAB8) {
        threat = mExciteLevelModTable[EXCITE_LOW_THREAT];
    } else if (maxThreat >= 0xAB8 && maxThreat < 0x1000) {
        threat = mExciteLevelModTable[EXCITE_HIGH_THREAT];
    } else if (maxThreat == 0x1000) {
        threat = mExciteLevelModTable[EXCITE_FULL_THREAT];
    }
    total = 0;
    for (i = 0; i < count; i++) {
        v = ((0xC80 - dists[i]) >> 5) / mExciteLevelModTable[EXCITE_DIST_DIVISOR];
        if (v < 0) {
            v = 0;
        }
        total += mExciteLevelModTable[i] * v / mExciteLevelModTable[EXCITE_DIST_DIVISOR];
    }
    level = threat + total;
    if (mShootingExcite) {
        level += mExciteLevelModTable[EXCITE_SHOOTING];
    }
    if (mChaseExcite == 1) {
        level = 100;
        SetMIDIRegister(5, 1);
        mChaseExcite = 2;
    } else if (mChaseExcite == 2) {
        level = 100;
    }
    if (level > 100) {
        level = 100;
    } else if (level <= 0) {
        level = 1;
    }
    SysUpdateMusicExciteLevel(level);
}

void iSndExciteShootCB(void) {
    mShootingExcite = 0;
}

void SysSoundSetShootingExciteLevel(void) {
    mShootingExcite = 1;
    EGSDisplayQueueInterrupt(iSndExciteShootCB, 10, 0);
}

void SysSoundSetChaseExciteLevel(u8 level) {
    mChaseExcite = level;
    if (level == 0) {
        SetMIDIRegister(5, 0);
    }
}

/* Periodic song timer: alternately plays and stops the song for random times. */
static void SysSoundPeriodicSongCB(void) {
    s32 delay;
    s32 r;

    if (mPeriodicSongPlaying) {
        r = rand() % 360;
    } else {
        r = rand() % 40;
    }
    if (mPeriodicSongPlaying) {
        delay = r + 180;
    } else {
        delay = r + 60;
    }
    if (mPeriodicSongPlaying == 1) {
        SysStopSong(mPeriodicSongType, mPeriodicSong);
    } else {
        SysPlaySong(mPeriodicSongType, mPeriodicSong, 0, 0);
        if (rand() % 10 >= 6) {
            delay = rand() % 20 + 5;
            mPeriodicSongPlaying = 1;
        }
    }
    SysExeTickQueueTimer(SysSoundPeriodicSongCB, delay, 0);
    mPeriodicSongPlaying ^= 1;
}

void SysSoundPlayPeriodicSong(s32 song, s32 arg1) {
    mPeriodicSongType = song;
    mPeriodicSong = arg1;
    mPeriodicSongPlaying = 0;
    SysExeTickQueueTimer(SysSoundPeriodicSongCB, 60, 0);
}

