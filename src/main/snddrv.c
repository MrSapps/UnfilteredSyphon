#include "common.h"
#include "snddrv.h"
#include "sound.h"
#include "egsfile.h"

/*
 * snddrv.c: the game's sound driver, on top of libsnd/libspu/libcd.
 * Sound banks are VABs with a custom header and a table of SoundEntry records;
 * MIDI underscores are SEQ/SEP data; XA streams are played straight off the CD.
 */

/* The original was built with gcc's builtin abs() (inline bgez/negu); this build passes -fno-builtin. */
#define abs(x) __builtin_abs(x)

/* snddrv.c's data is defined below its types */

/* One sound in a bank (0x18 bytes) */
typedef struct SoundEntry {
    /* 0x00 */ u16 flags; /* low 5 bits: SND_TYPE_* */
    /* 0x02 */ u8 vab;
    /* 0x03 */ u8 seq;    /* SEQ/SEP access number (SND_TYPE_SEQ) */
    /* 0x04 */ s8 sepNum; /* -1: a SEQ */
    /* 0x05 */ u8 prog;   /* group: member count */
    /* 0x06 */ u8 firstTone;
    /* 0x07 */ u8 tone;
    /* 0x08 */ u8 note;
    /* 0x09 */ u8 vol;
    /* 0x0A */ s16 pan;
    /* 0x0C */ u8 defVol;
    /* 0x0D */ u8 pad0D;
    /* 0x0E */ s16 defPan;
    /* 0x10 */ s8 numVoices; /* -1: not playing */
    /* 0x11 */ u8 playTone; /* tone keyed on */
    /* 0x12 */ u8 channel; /* volume channel: mSndMasterVol index */
    /* 0x13 */ u8 pad13;
    /* 0x14 */ s32 voices; /* bit field of SPU voices */
} SoundEntry;

#define SND_TYPE_ONESHOT 0
#define SND_TYPE_LOOP 1
#define SND_TYPE_SEQ 2
#define SND_TYPE_GROUP 0xB
#define SND_TYPE_VOICED 0xE

/* A registered sound bank (the head of the loaded .VH) */
typedef struct SoundBlock {
    /* 0x00 */ s32 id;
    /* 0x04 */ SoundEntry *sounds; /* an offset from the block until registered */
    /* 0x08 */ s32 vabId;
    /* 0x0C */ u32 numSounds; /* low byte: count; bit 31: resolved */
} SoundBlock;

/* A registered XA stream */
typedef struct XABlock {
    /* 0x00 */ s32 id;
    /* 0x04 */ char name[0x80];
    /* 0x84 */ s32 pos; /* CD sector of the file */
    /* 0x88 */ s32 offsets[1]; /* sector offsets of the later sub-files */
} XABlock;

/* A registered MIDI underscore */
typedef struct MIDIDesc {
    /* 0x00 */ s32 id;
    /* 0x04 */ s16 type; /* 0: SEQ, else SEP */
    /* 0x06 */ s16 numSeqs;
    /* 0x08 */ s32 blockId; /* the sound block holding its VAB */
    /* 0x0C */ s16 seq;     /* libsnd access number */
    /* 0x0E */ s16 pad0E;
    /* 0x10 */ u8 data[1];
} MIDIDesc;

/* A pending sound event (0x1C bytes) */
typedef struct SoundEvent {
    /* 0x00 */ s16 kind; /* SND_EV_* */
    /* 0x02 */ s16 id;   /* sound, -1: unused */
    /* 0x04 */ struct SoundBlock *block;
    /* 0x08 */ u16 interval; /* ticks between steps (when delayed) */
    /* 0x0A */ s16 step;
    /* 0x0C */ u16 countdown;
    /* 0x0E */ s16 delayed;   /* 1: step once every interval ticks, 0: every tick */
    /* 0x10 */ s16 value;     /* target */
    /* 0x12 */ s16 panLeft;   /* pan fades: the change still to go, negated */
    /* 0x14 */ s16 stopAfter; /* stop the underscore when the fade ends */
    /* 0x16 */ s16 pad16;
    /* 0x18 */ struct SoundEvent *next;
} SoundEvent;

/* SoundEvent.kind */
#define SND_EV_NOTE 0        /* note slide */
#define SND_EV_NONE 1
#define SND_EV_SEQ_PAN 2     /* pan fade of a SEQ */
#define SND_EV_PAN 3         /* pan fade of a playing sound */
#define SND_EV_VOL 4         /* volume fade */
#define SND_EV_STOP 9        /* stop once the crescendo is done */
#define SND_EV_MUSIC_VOL 10  /* music underscore volume fade */
#define SND_EV_MOVIE_FADE 11 /* movie sound fade down */
#define SND_EV_MOVIE_ID 100  /* the id of the SND_EV_MOVIE_FADE event */

/* A MIDI channel group (0x34 bytes): channels muted by level (SoundSeqCallback marks) */
typedef struct SoundGroup {
    /* 0x00 */ u8 num;
    /* 0x01 */ u8 reg;      /* level source: 0 = global excite, else MIDI register reg - 1 */
    /* 0x02 */ u8 chan[16]; /* 1-based MIDI channel */
    /* 0x12 */ u8 lo[16];   /* audible while lo <= level <= hi */
    /* 0x22 */ u8 hi[16];
    /* 0x32 */ u8 state[2]; /* only cleared on reset */
} SoundGroup;

/* A recorded mark macro (0x14 bytes) */
typedef struct MIDIMacro {
    /* 0x00 */ s32 count;
    /* 0x04 */ u8 data[16];
} MIDIMacro;

#define XA_QUEUE_MAX 8
#define XA_MAX_ERRORS 6
#define XA_SECTORS_DEFAULT 0x40 /* length until the sector header is read */

/* An XA play request (0xC bytes) */
typedef struct XAQueue {
    /* 0x00 */ s32 pos;
    /* 0x04 */ s32 chan;
    /* 0x08 */ s32 arg;
} XAQueue;

/* libsnd VAB header; a SoundBlock overlays its first 0x10 bytes */
typedef struct VabHdr {
    /* 0x00 */ s32 form;
    /* 0x04 */ u32 ver;
    /* 0x08 */ u32 id;
    /* 0x0C */ u32 fsize;
    /* 0x10 */ u16 reserved0;
    /* 0x12 */ u16 ps;
    /* 0x14 */ u16 ts;
    /* 0x16 */ u16 vs;
    /* 0x18 */ u8 mvol;
    /* 0x19 */ u8 pan;
    /* 0x1A */ u8 attr1;
    /* 0x1B */ u8 attr2;
    /* 0x1C */ u32 reserved1;
} VabHdr;

typedef struct ProgAtr {
    /* 0x00 */ u8 tones;
    /* 0x01 */ u8 mvol;
    /* 0x02 */ u8 prior;
    /* 0x03 */ u8 mode;
    /* 0x04 */ u8 mpan;
    /* 0x05 */ s8 reserved0;
    /* 0x06 */ s16 attr;
    /* 0x08 */ u32 reserved1; /* index of the program's tone block */
    /* 0x0C */ u32 reserved2;
} ProgAtr;

typedef struct VagAtr {
    /* 0x00 */ u8 prior;
    /* 0x01 */ u8 mode;
    /* 0x02 */ u8 vol;
    /* 0x03 */ u8 pan;
    /* 0x04 */ u8 pad[0x1C];
} VagAtr;

extern SoundBlock *gVabBlock[16];
extern XABlock *gXABlock[6];
extern MIDIDesc *gMIDIDesc[6];
extern SoundEvent gEventQue[8];
extern MIDIMacro gMIDIMacro[4];

/* .sdata */
static s32 mSndDrvUnusedHead = 0; /* unreferenced; between save.c's and snddrv.c's .sdata */
s16 gStereoMode = 1;
u16 gCurrentMovieVol = 0;
SoundEntry *gPlayingMIDIUnderscore = NULL; /* the underscore's sound table */
SoundBlock *gPlayingMIDIUnderscoreBlock = NULL;
s16 gUnderscoreID = 0;
s32 gMusicPaused = 0;
s32 gMusicNumPaused = 0;
s16 gLoopsPaused = 0;
void (*gVABDoneCallback)() = NULL;
s32 gVABDoneCallbackData_1 = 0;
s32 gVABDoneCallbackData_2 = 0;
s32 gXferingVAB = -1;
SoundBlock *gXferingVABPtr = NULL;
SoundEvent *gSEvent = NULL;
s16 gRevType = -1;
s16 gRevDepth = 0;
s16 gReverbOn = 0;
s32 gReverbVoices = 0;
s16 gReverbWaiting = 0;
s32 gHasCD = 0;
s16 gLastXAVol = 0;
s16 gLastXAPan = 0;
void (*gUserXACallback)() = NULL;
s32 gAllowCueAfter = 0;
static s32 mGlobalExcite = 0; /* global excite */
static s16 mMIDIVol = 0; /* MIDI vol */
static s16 mMIDIPan = 0; /* MIDI pan */
static s16 mMarkMacroRunning = 0; /* a mark macro is running */
static u8 mSEPQueueCount = 0; /* queued SEP count (two u8s: a struct would be word-aligned) */
static u8 mSEPNumHigh = 0; /* high nibble of the next SEP number */
static u32 mXASectorsPlayed = 0; /* XA position (sectors played) */
static s32 mXAPrepared = 0; /* XA prepared */
static s32 mXAPlaying = 0; /* XA playing */
static s32 mXAPaused = 0; /* XA paused */
static s32 mXAHeaderRead = 0;
static s16 mXAErrors = 0; /* XA error count */
s32 oldreadycallback = 0;

/* .sbss */
static s16 mSndMasterVol[3]; /* master volumes */
static u8 mSEPQueue[8];  /* queued SEP numbers */
static u8 mMIDIRegs[8];  /* MIDI registers */
static XAQueue *mXAQueueHead;
static XAQueue *mXAQueueTail;
static s32 mXAStart; /* XA: start position */
static u32 mXALength; /* XA length (sectors) */
static s32 mXAChannel; /* XA: channel */

/* .bss */
static SoundGroup mSoundGroups[16];
static XAQueue mXAQueue[XA_QUEUE_MAX];
static s16 mXASectorHeader[32]; /* XA sector header buffer */

/* commons this TU reaches through $gp */
s32 gUserXACallbackFrame;
s32 gUserXACallbackData;

/* .data */
s32 gSndMemPtr[16] = { 0x1040, 0x31D80, 0, 0x505C0, 0, 0x7A000, 0, 0, 0, 0x6D2C0 };
static s32 mSeqChannelMute[32] = { 0 }; /* per-SEQ MIDI channel mute masks */
static u8 mMarkSkip[32] = { 0 };  /* per-SEQ mark state: skipping (1 = if-false, 2 = else) */
static u8 mMarkArgsLeft[32] = { 0 };  /* per-SEQ mark state: argument bytes still expected */
static u8 mMarkOp[32] = { 0 };  /* per-SEQ mark state: pending opcode */
static u8 mMarkOperand[32] = { 0 };  /* per-SEQ mark state: operand */

/* libsnd / libspu / libcd / libapi */
void SsInit(void);
void SsSetTableSize(void *table, s16 s_max, s16 t_max);
void SsSetMVol(s16 left, s16 right);
void SsSetSerialAttr(s8 s_num, s8 attr, s8 mode);
void SsSetSerialVol(s8 s_num, s16 left, s16 right);
void SsUtReverbOff(void);
s16 SsUtSetReverbType(s16 type);
void SsUtSetReverbDepth(s16 ldepth, s16 rdepth);
void SsSetTickMode(s32 mode);
void SsStart(void);
void SsEnd(void);
void SsQuit(void);
void SsSetStereo(void);
void SsSetMono(void);
void SsVabClose(s16 vab);
s16 SsVabTransCompleted(s16 mode);
s16 SsVabTransBodyPartly(u8 *addr, u32 bufsize, s16 vab);
void SpuClearReverbWorkArea(s32 mode);
s32 CdControlF(u8 com, u8 *param);
s32 CdControlB(u8 com, u8 *param, u8 *result);
s32 CdReadyCallback(s32 func);

SoundBlock *FindSoundBlockByID(s32 id);
SoundBlock *SoundRegisterVABPartly(SoundBlock *vh, u8 *vb, s32 size);
s16 PlaySoundVolPan(SoundBlock *block, s16 snd, s16 vol, s16 pan);
void StopSound(SoundBlock *block, s16 snd);
void StopAllSoundsInBlock(SoundBlock *block);
void ReleaseAllSoundBlocks(void);
void ClearMIDIMuteStatus(void);
void SetStereoMode(s16 mode);
s32 SoundSeqCallback(s16 acc, s16 seq, s16 data);
static void iXAQueueClear(void);
static void iXASeek(s32 com, s32 pos);
CdlLOC *CDLongToPos(u32 pos, CdlLOC *loc);
s16 GetSoundVol(SoundBlock *block, s16 snd, s16 which);
s16 GetSoundNote(SoundBlock *block, s16 snd, s16 which);
static void iXACdReadyCB(s32 status);
extern u8 gSeqTable[];
s16 AddPan(s16 pan, s16 add);
s32 GetXAPos(void);
s16 SsVoiceCheck(s32 voice, s32 vab_pro, s16 note);
s32 SsVoKeyOn(s32 vab_pro, s32 pitch, u16 volL, u16 volR);
void SsUtChangeADSR(s16 vc, s16 vab, s16 prog, s16 old_note, u16 adsr1, u16 adsr2);
void SsUtKeyOffV(s16 voice);
void SsSeqSetVol(s16 access_num, s16 voll, s16 volr);
void SsSeqPlay(s16 access_num, s8 play_mode, s16 l_count);
void SsSepPlay(s16 access_num, s16 seq_num, s8 play_mode, s16 l_count);
MIDIDesc *FindMIDIDesc(s32 id);
SoundBlock *FindSoundBlockByNum(s32 num);
void ReverbSet(s16 type, s16 depth);
void SsSeqSetCrescendo(s16 access_num, s16 vol, s32 v_time);
void SsSepSetCrescendo(s16 access_num, s16 seq_num, s16 vol, s32 v_time);
void SetLoopingVolume(SoundEntry *s, s16 vol, s16 pan);
void SsUtChangePitch(s16 voice, s16 vab, s16 prog, s16 old_note, s16 old_fine, s16 new_note, s16 new_fine);
s16 GetPanChange(s16 flags, s16 from, s16 to);
SoundEvent *GetUnusedEvent(void);
void ResetMIDICallback(void);
s16 SsIsEos(s16 access_num, s16 seq_num);
void SsSepPause(s16 access_num, s16 seq_num);
void SsSepReplay(s16 access_num, s16 seq_num);
s32 EnterCriticalSection(void);
void ExitCriticalSection(void);
extern u8 gMusicPID[]; /* SEPs paused by PauseMusicUnderscore */
void PlayXA(s32 pos, s32 chan, s32 force, s32 arg3);
void PrepareXA(void);
s32 CdGetSector(void *madr, s32 size);
void AdjustRunningMusicVol(void);
void SsSeqClose(s16 access_num);
void SsSepClose(s16 access_num);
void SsUtAllKeyOff(s16 mode);
s32 FindMIDIByID(s16 id);
s32 NextFreeMIDI(void);
s16 SsSeqOpen(u8 *addr, s16 vab);
s16 SsSepOpen(u8 *addr, s16 vab, s16 seq_num);
void SsSetMarkCallback(s16 access_num, s16 seq_num, void (*func)());
void SsSepSetVol(s16 access_num, s16 seq_num, s16 voll, s16 volr);
void GetVolumesFromPan(s16 vol, s16 pan, s16 *left, s16 *right, s16 which);
void SetMIDIVolPan(s16 vol, s16 pan);
XABlock *FindXAByID(s32 id);
s32 NextFreeXA(void);
s32 PlayXADirect(XABlock *xa, s16 vol, s16 pan, s16 a3, s16 arg4, s32 arg5);
void PlayMusicUnderscoreVolPan(SoundBlock *block, s16 snd, s16 vol, s16 pan);
void SetSoundVol(SoundBlock *block, s16 snd, s16 vol, s16 a3, s16 arg4);
void SetSoundPan(SoundBlock *block, s16 snd, s16 pan, s16 a3, s16 arg4);
void SetSoundNote(SoundBlock *block, s16 snd, s16 note, s16 a3, s16 arg4);
void KillAllEventsForSound(SoundBlock *block, s16 snd);
SoundEvent *FindSoundEvent(s16 kind, SoundBlock *block, s16 id);
SoundEvent *NewSoundEvent(s16 kind, SoundBlock *block, s16 id);
SoundEvent *RemoveSoundEvent(SoundEvent *ev);
void GetVoiceVolume(SoundBlock *block, s16 prog, s16 tone, s16 vol, s16 pan, s16 *left, s16 *right);
s16 GetVoiceFromField(s32 field, s16 n);
void SsVoKeyOff(s32 vab_pro, s32 pitch);
void SsSeqStop(s16 access_num);
void SsSepStop(s16 access_num, s16 seq_num);
void SsUtReverbOn(void);
void SsUtSetDetVVol(s16 vc, s16 voll, s16 volr);
s16 SsVabTransBody(u8 *addr, s16 vab);
s16 SsVabOpenHeadSticky(u8 *addr, s16 vab, u32 sbaddr);

s32 SetupSound(s32 hasCD) {
    s16 i;

    SsInit();
    gHasCD = hasCD;
    SsSetTableSize(gSeqTable, 1, 0x12);
    for (i = 0; i < 8; i++) {
        gEventQue[i].id = -1;
    }
    for (i = 0; i < 16; i++) {
        gVabBlock[i] = NULL;
    }
    for (i = 0; i < 6; i++) {
        gMIDIDesc[i] = NULL;
    }
    for (i = 0; i < 3; i++) {
        mSndMasterVol[i] = 0x7F;
    }
    SsSetMVol(0x7F, 0x7F);
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialVol(0, 0x7F, 0x7F);
    gReverbOn = 0;
    SsUtReverbOff();
    SsUtSetReverbType(0);
    SsUtSetReverbDepth(0, 0);
    ClearMIDIMuteStatus();
    SsSetTickMode(3);
    SsStart();
    SetStereoMode(1);
    return 1;
}

SoundBlock *SoundRegisterVAB(SoundBlock *vh, u8 *vb) {
    return SoundRegisterVABPartly(vh, vb, 0);
}

SoundBlock *SoundRegisterVABContinue(SoundBlock *block, u8 *vb, s32 size) {
    s16 ret = SsVabTransBodyPartly(vb, size, block->vabId);

    if (ret == -1) {
        gXferingVAB = ret;
        gXferingVABPtr = NULL;
        return NULL;
    }
    gXferingVABPtr = block;
    gXferingVAB = block->vabId;
    if (ret == block->vabId) {
        return block;
    }
    return NULL;
}

SoundBlock *SoundRegisterVABPartly(SoundBlock *vh, u8 *vb, s32 size) {
    SoundEntry saved[69]; /* the sound table, saved while libsnd parses the header */
    s32 i;
    s32 vab;
    s32 offset;
    s32 id;
    SoundEntry *sounds;
    s32 n;
    s32 ret;
    s32 type;

    if (vh->vabId == -1) {
        for (ret = 8; ret < 16; ret++) {
            if (gVabBlock[ret] == NULL) {
                break;
            }
        }
        if (ret == 16) {
            return NULL;
        }
        vh->vabId = ret;
    }
    vab = vh->vabId;
    if (gSndMemPtr[vab] == 0) {
        return NULL;
    }
    offset = (s32)vh->sounds;
    n = (u8)vh->numSounds;
    id = vh->id;
    sounds = (SoundEntry *)((u8 *)vh + offset);
    for (i = 0; i < n; i++) {
        saved[i] = sounds[i];
    }
    vh->id = 0x56414270; /* "pBAV" */
    vh->sounds = (SoundEntry *)7;
    ret = SsVabOpenHeadSticky((u8 *)vh, vh->vabId, gSndMemPtr[vh->vabId]);
    if (ret == -1) {
        return NULL;
    }
    vh->vabId = ret;
    if (size == 0) {
        ret = SsVabTransBody(vb, ret);
    } else {
        ret = SsVabTransBodyPartly(vb, size, ret);
    }
    gXferingVABPtr = vh;
    vh->id = id;
    vh->sounds = sounds;
    gXferingVAB = vh->vabId;
    for (i = 0; i < n; i++) {
        sounds[i] = saved[i];
        type = sounds[i].flags & 0x1F;
        if (!(type == 7 || type == 8) && !(type == 9 || type == 10)) {
            sounds[i].vab = vab;
            if (type != SND_TYPE_SEQ) {
                sounds[i].seq = sounds[i].tone;
            }
        }
    }
    if (ret == -1) {
        vh->sounds = (SoundEntry *)offset;
        gXferingVAB = ret;
        gXferingVABPtr = NULL;
        return NULL;
    }
    if (size == 0 || ret >= 0) {
        return vh;
    }
    return NULL;
}

s16 SoundRegisterVABComplete(void) {
    s16 done = SsVabTransCompleted(0);

    if (done != 0) {
        s32 vab = gXferingVAB;
        if (vab != -1) {
            gXferingVAB = -1;
            gVabBlock[vab] = gXferingVABPtr;
        }
    }
    return done;
}

void SoundRegisterVABCompleteCallback(void (*cb)(), s32 data1, s32 data2) {
    gVABDoneCallback = cb;
    gVABDoneCallbackData_1 = data1;
    gVABDoneCallbackData_2 = data2;
}

XABlock *SoundRegisterXA(XABlock *xa) {
    s16 i;

    if (gHasCD != 0) {
        i = NextFreeXA();
        if (i != -1) {
            gXABlock[i] = xa;
            xa->pos = WhereIsThisFilePlease(xa->name);
            return xa;
        }
    }
    return NULL;
}

void ReleaseXA(XABlock *xa) {
    s32 i;

    for (i = 0; i < 6; i++) {
        if (gXABlock[i] == xa) {
            gXABlock[i] = NULL;
            return;
        }
    }
}

void SetXACallbackFunction(void (*cb)(), s32 frame, s32 data) {
    gUserXACallback = cb;
    gUserXACallbackFrame = frame;
    gUserXACallbackData = data;
}

s32 SoundRegisterMIDI(MIDIDesc *midi) {
    SoundBlock *block = FindSoundBlockByID(midi->blockId);
    s32 vab;
    s16 slot;
    s32 i;

    if (block == NULL) {
        return 0;
    }
    vab = block->vabId;
    slot = NextFreeMIDI();
    if (slot == -1) {
        return 0;
    }
    gMIDIDesc[slot] = midi;
    if (midi->type == 0) {
        gMIDIDesc[slot]->seq = SsSeqOpen(midi->data, vab);
        SsSetMarkCallback(gMIDIDesc[slot]->seq, 0, SoundSeqCallback);
        return 1;
    }
    gMIDIDesc[slot]->seq = SsSepOpen(midi->data, vab, midi->numSeqs);
    for (i = 0; i < midi->numSeqs; i++) {
        SsSetMarkCallback(gMIDIDesc[slot]->seq, i, SoundSeqCallback);
    }
    return 1;
}

void ClearVABsResolvedFlag(SoundBlock *block) {
    block->numSounds &= 0x7FFFFFFF;
}

/* Matching notes: loop 2 reuses `n` for the sound count (fixes the s4/s5 swap).  byID comes
 * from an inline (its return pseudo keeps type-7 out of byID) and t is a copy of type for the
 * 7/9/10 tests.  Both are initialised at their declarations: cse's make_regs_eqv only makes a
 * copy the head of its equivalence class if it lives past the cse block (or starts before it),
 * and the dead `= 0` puts their first use before the block, so the jump tests byID itself and
 * the a3 copy of type survives cse2.  flow deletes the dead inits. */
static inline s32 SndTypeByID(s32 type) {
    return type == 7 || type == 8;
}

void SetupAllLoaded(s16 revType, s16 revDepth) {
    s32 n;
    s32 i;
    s16 j;
    MIDIDesc *m;
    SoundBlock *other;
    s32 type;
    u8 idx;
    s32 byID = 0;
    s32 t = 0;

    for (i = 0; i < 16; i++) {
        if (gVabBlock[i] != NULL && !(gVabBlock[i]->numSounds & 0x80000000)) {
            n = gVabBlock[i]->numSounds & 0xFF;
            for (j = 0; j < n; j++) {
                if ((gVabBlock[i]->sounds[j].flags & 0x1F) == SND_TYPE_SEQ) {
                    m = FindMIDIDesc(gVabBlock[i]->sounds[j].voices);
                    if (m != NULL) {
                        gVabBlock[i]->sounds[j].seq = m->seq;
                    } else {
                        gVabBlock[i]->sounds[j].seq = 0xFF;
                    }
                }
            }
        }
    }
    for (i = 0; i < 16; i++) {
        if (gVabBlock[i] != NULL) {
            n = (u8)gVabBlock[i]->numSounds;
            for (j = 0; j < n; j++) {
                type = gVabBlock[i]->sounds[j].flags & 0x1F;
                if ((s32)gVabBlock[i]->numSounds < 0 && ((s16)gVabBlock[i]->sounds[j].flags >> 5) != 0) {
                    type = 9;
                    if ((s16)gVabBlock[i]->sounds[j].flags & 0x8000) {
                        type = 10;
                    }
                    gVabBlock[i]->sounds[j].voices = ((s16)gVabBlock[i]->sounds[j].flags >> 11) & 0xF;
                    gVabBlock[i]->sounds[j].vab = (gVabBlock[i]->sounds[j].flags >> 5) & 0x3F;
                }
                if ((byID = SndTypeByID(type)) || type == 9 || type == 10) {
                    idx = gVabBlock[i]->sounds[j].vab;
                    if (byID) {
                        other = FindSoundBlockByID(gVabBlock[i]->sounds[j].voices);
                    } else {
                        other = FindSoundBlockByNum(gVabBlock[i]->sounds[j].voices);
                    }
                    if (other != NULL) {
                        t = type;
                        gVabBlock[i]->sounds[j].vab = other->vabId;
                        gVabBlock[i]->sounds[j].seq = other->sounds[idx].seq;
                        gVabBlock[i]->sounds[j].sepNum = other->sounds[idx].sepNum;
                        gVabBlock[i]->sounds[j].prog = other->sounds[idx].prog;
                        gVabBlock[i]->sounds[j].firstTone = other->sounds[idx].firstTone;
                        if (t == 7 || t == 9) {
                            gVabBlock[i]->sounds[j].tone = other->sounds[idx].tone;
                            gVabBlock[i]->sounds[j].note = other->sounds[idx].note;
                            gVabBlock[i]->sounds[j].vol = other->sounds[idx].vol;
                            gVabBlock[i]->sounds[j].pan = other->sounds[idx].pan;
                            gVabBlock[i]->sounds[j].defVol = other->sounds[idx].defVol;
                            gVabBlock[i]->sounds[j].defPan = other->sounds[idx].defPan;
                            gVabBlock[i]->sounds[j].channel = other->sounds[idx].channel;
                            if (t == 9) {
                                gVabBlock[i]->sounds[j].flags = (other->sounds[idx].flags & 0x1F) | (idx << 5) |
                                                                (gVabBlock[i]->sounds[j].voices << 11);
                            } else {
                                gVabBlock[i]->sounds[j].flags = other->sounds[idx].flags;
                            }
                        } else if (t == 10) {
                            gVabBlock[i]->sounds[j].flags = (other->sounds[idx].flags & 0x1F) | (idx << 5) |
                                                            (gVabBlock[i]->sounds[j].voices << 11) | 0x8000;
                        } else {
                            gVabBlock[i]->sounds[j].flags = other->sounds[idx].flags;
                        }
                    }
                } else {
                    gVabBlock[i]->sounds[j].vab = gVabBlock[i]->vabId;
                }
                if ((gVabBlock[i]->sounds[j].flags & 0x1F) != SND_TYPE_SEQ && (s32)gVabBlock[i]->numSounds >= 0) {
                    gVabBlock[i]->sounds[j].seq = gVabBlock[i]->sounds[j].tone;
                }
            }
            gVabBlock[i]->numSounds |= 0x80000000;
        }
    }
    ReverbSet(revType, revDepth);
}

void ReleaseAllSoundBlocks(void) {
    s16 j;
    s32 i;

    if (gPlayingMIDIUnderscore != NULL) {
        StopMusicUnderscore();
    }
    for (i = 0; i < 16; i++) {
        if (gVabBlock[i] != NULL) {
            StopAllSoundsInBlock(gVabBlock[i]);
        }
    }
    i = 0;
    while (gMIDIDesc[i] != NULL) {
        if (gMIDIDesc[i]->type == 0) {
            SsSeqStop(gMIDIDesc[i]->seq);
            SsSetMarkCallback(gMIDIDesc[i]->seq, 0, NULL);
            SsSeqClose(gMIDIDesc[i]->seq);
        } else {
            for (j = 0; j < gMIDIDesc[i]->numSeqs; j++) {
                SsSepStop(gMIDIDesc[i]->seq, j);
                SsSetMarkCallback(gMIDIDesc[i]->seq, j, NULL);
            }
            SsSepClose(gMIDIDesc[i]->seq);
        }
        gMIDIDesc[i] = NULL;
    }
    SsUtAllKeyOff(0);
    for (i = 0; i < 16; i++) {
        if (gVabBlock[i] != NULL) {
            SsVabClose(gVabBlock[i]->vabId);
            gVabBlock[i] = NULL;
        }
    }
    SsEnd();
    SsStart();
}

void ReleaseOneSoundBlock(SoundBlock *block) {
    StopAllSoundsInBlock(block);
    SsVabClose(block->vabId);
    gVabBlock[block->vabId] = NULL;
}

void ReleaseMIDI(MIDIDesc *midi) {
    s16 i = 0;
    s16 j;

    while (gMIDIDesc[i] != midi && i < 6) {
        i++;
    }
    if (i == 6) {
        return;
    }
    if (gMIDIDesc[i]->type == 0) {
        SsSeqStop(gMIDIDesc[i]->seq);
        SsSeqClose(gMIDIDesc[i]->seq);
    } else {
        for (j = 0; j < gMIDIDesc[i]->numSeqs; j++) {
            SsSepStop(gMIDIDesc[i]->seq, j);
            SsSetMarkCallback(gMIDIDesc[i]->seq, j, NULL);
        }
        SsSepClose(gMIDIDesc[i]->seq);
    }
    for (; i < 5; i++) {
        gMIDIDesc[i] = gMIDIDesc[i + 1];
    }
    gMIDIDesc[i] = NULL;
}

void ShutdownSound(void) {
    gReverbOn = 0;
    gRevType = 0;
    gRevDepth = 0;
    SsUtReverbOff();
    SsUtSetReverbType(0);
    SsUtSetReverbDepth(0, 0);
    SpuClearReverbWorkArea(gRevType);
    ReleaseAllSoundBlocks();
    UnprepareXA();
    SsEnd();
    SsQuit();
}

s16 PlaySoundVolPan(SoundBlock *block, s16 snd, s16 vol, s16 pan) {
    SoundEntry *sounds = block->sounds;
    s16 left, right;
    s16 i;
    s16 ret = snd;

    if (snd == -1) {
        return -1;
    }
    if ((u8)block->numSounds - 1 < snd) {
        return -1;
    }
    if (gVabBlock[block->vabId] == NULL) {
        return -1;
    }
    if (gVabBlock[sounds[snd].vab] == NULL) {
        return -1;
    }
    if ((sounds[snd].flags & 0x1F) == SND_TYPE_GROUP) {
        for (i = 0; i < sounds[snd].prog; i++) {
            if (sounds[i + snd + 1].numVoices == -1) {
                return PlaySoundVolPan(block, snd + (s16)(i + 1), vol, pan);
            }
            if ((sounds[i + snd + 1].flags & 0x1F) == SND_TYPE_VOICED &&
                SsVoiceCheck(GetVoiceFromField(sounds[snd].voices, i), (sounds[snd].vab << 8) | sounds[snd].prog, sounds[snd].tone) != 0) {
                return PlaySoundVolPan(block, snd + (s16)(i + 1), vol, pan);
            }
        }
        return -1;
    }
    if (vol != -2) {
        if (vol == -1) {
            sounds[snd].vol = sounds[snd].defVol;
        } else {
            sounds[snd].vol = vol;
        }
    }
    if (pan != -2) {
        if (pan == -1) {
            sounds[snd].pan = sounds[snd].defPan;
        } else {
            sounds[snd].pan = pan;
        }
    }
    if (gReverbWaiting != 0) {
        ReverbOn();
    }
    switch (sounds[snd].flags & 0x1F) {
    case SND_TYPE_ONESHOT:
        GetVolumesFromPan(sounds[snd].vol, sounds[snd].pan, &left, &right, sounds[snd].channel);
        if (left != 0 || right != 0) {
            EnterCriticalSection();
            SsVoKeyOn((sounds[snd].vab << 8) | sounds[snd].prog, (sounds[snd].tone << 8) | sounds[snd].note, left, right);
            ExitCriticalSection();
        }
        break;
    case SND_TYPE_VOICED:
        GetVolumesFromPan(sounds[snd].vol, sounds[snd].pan, &left, &right, sounds[snd].channel);
        if (left != 0 || right != 0) {
            if (sounds[snd].numVoices != -1) {
                for (i = 0; i < sounds[snd].numVoices; i++) {
                    if (SsVoiceCheck(GetVoiceFromField(sounds[snd].voices, i), (sounds[snd].vab << 8) | sounds[snd].prog, sounds[snd].tone) == 0) {
                        SsUtChangeADSR(GetVoiceFromField(sounds[snd].voices, i), sounds[snd].vab, sounds[snd].prog, sounds[snd].tone, 0, 0);
                        SsUtKeyOffV(GetVoiceFromField(sounds[snd].voices, i));
                    }
                }
            }
            EnterCriticalSection();
                sounds[snd].voices = SsVoKeyOn((sounds[snd].vab << 8) | sounds[snd].prog, (sounds[snd].tone << 8) | sounds[snd].note, left, right);
            ExitCriticalSection();
            sounds[snd].numVoices = 0;
            for (i = 0; i < 24; i++) {
                if ((sounds[snd].voices >> i) & 1) {
                    sounds[snd].numVoices++;
                }
            }
            if (sounds[snd].numVoices == 0) {
                sounds[snd].numVoices = -1;
            }
        }
        break;
    case SND_TYPE_LOOP:
        gLoopsPaused = 0;
        if (sounds[snd].numVoices != -1) {
            return -1;
        }
        GetVolumesFromPan(sounds[snd].vol, sounds[snd].pan, &left, &right, sounds[snd].channel);
        EnterCriticalSection();
        sounds[snd].voices = SsVoKeyOn((sounds[snd].vab << 8) | sounds[snd].prog, (sounds[snd].tone << 8) | sounds[snd].note, 1, 1);
        ExitCriticalSection();
        sounds[snd].numVoices = 0;
        sounds[snd].playTone = sounds[snd].tone;
        for (i = 0; i < 24; i++) {
            if ((sounds[snd].voices >> i) & 1) {
                sounds[snd].numVoices++;
            }
        }
        if (sounds[snd].numVoices == 0) {
            sounds[snd].numVoices = -1;
        }
        SetLoopingVolume(&sounds[snd], left, right);
        break;
    case SND_TYPE_SEQ:
        GetVolumesFromPan(sounds[snd].vol, sounds[snd].pan, &left, &right, sounds[snd].channel);
        if (left != 0 || right != 0) {
            if (sounds[snd].sepNum == -1) {
                SsSeqSetVol(sounds[snd].seq, left, right);
                SsSeqPlay(sounds[snd].seq, 1, sounds[snd].prog);
            } else {
                SsSepSetVol(sounds[snd].seq, sounds[snd].sepNum, left, right);
                SsSepPlay(sounds[snd].seq, sounds[snd].sepNum, 1, sounds[snd].prog);
            }
            break;
        }
    case 7:
    case 8:
    case 9:
    case 10:
        ret = -1;
        break;
    }
    return ret;
}

s16 PlaySoundVolPanByID(s32 id, s16 snd, s16 vol, s16 pan) {
    SoundBlock *block = FindSoundBlockByID(id);

    if (block == NULL) {
        return -1;
    }
    return PlaySoundVolPan(block, snd, vol, pan);
}

s16 PlaySoundVolPanByNum(u32 num, s16 snd, s16 vol, s16 pan) {
    if (num < 16 && gVabBlock[num] != NULL) {
        return PlaySoundVolPan(gVabBlock[num], snd, vol, pan);
    }
    return -1;
}

s32 PlayXADirect(XABlock *xa, s16 track, s16 vol, s16 pan, s16 allowCue, s32 arg5) {
    s16 left, right;
    s16 file = track / 15;
    s16 chan = track - file * 15;
    s32 *offsets;
    s32 pos;
    s32 v;

    if (file != 0) {
        offsets = xa->offsets;
        pos = xa->pos + offsets[file];
    } else {
        pos = xa->pos;
    }
    if (gHasCD != 0 && CanIHaveTheCDPlease(pos, track, arg5) != 0) {
        gLastXAVol = vol;
        gLastXAPan = pan;
        v = vol * 60 / 100;
        if (v >= 0x80) {
            v = 0x7F;
        }
        GetVolumesFromPan(v, pan, &left, &right, 2);
        if (left != 0 || right != 0) {
            SsSetSerialVol(0, left, right);
            PrepareXA();
            PlayXA(pos, chan, gAllowCueAfter, arg5);
            gAllowCueAfter = allowCue;
            if (gReverbWaiting != 0) {
                ReverbOn();
            }
        }
        return 1;
    }
    return 0;
}

s32 PlayXADirectwCB(XABlock *xa, s16 vol, s16 pan, s16 a3, s16 arg4, s32 arg5, void (*cb)()) {
    if (PlayXADirect(xa, vol, pan, a3, arg4, arg5) != 0) {
        gUserXACallback = cb;
        gUserXACallbackFrame = -1;
        return 1;
    }
    return 0;
}

s32 PlayXADirectByID(s32 id, s16 vol, s16 pan, s16 a3, s16 arg4, s32 arg5) {
    XABlock *xa = FindXAByID(id);

    if (xa == NULL) {
        return 0;
    }
    return PlayXADirect(xa, vol, pan, a3, arg4, arg5);
}

s32 PlayXADirectByIDwCB(s32 id, s16 vol, s16 pan, s16 a3, s16 arg4, s32 arg5, void (*cb)()) {
    if (PlayXADirectByID(id, vol, pan, a3, arg4, arg5) != 0) {
        gUserXACallback = cb;
        gUserXACallbackFrame = -1;
        return 1;
    }
    return 0;
}

void PlayMusicUnderscoreVolPan(SoundBlock *block, s16 snd, s16 vol, s16 pan) {
    SoundEntry *sounds;

    if (gPlayingMIDIUnderscore != NULL) {
        StopMusicUnderscore();
    }
    sounds = block->sounds;
    if (vol != -2) {
        if (vol == -1) {
            sounds[snd].vol = sounds[snd].defVol;
        } else {
            sounds[snd].vol = vol;
        }
    }
    if (pan != -2) {
        if (pan == -1) {
            sounds[snd].pan = sounds[snd].defPan;
        } else {
            sounds[snd].pan = pan;
        }
    }
    ResetMIDICallback();
    SetMIDIVolPan(sounds[snd].vol, sounds[snd].pan);
    gPlayingMIDIUnderscore = sounds;
    gPlayingMIDIUnderscoreBlock = block;
    gUnderscoreID = snd;
    gMusicPaused = 0;
    gMusicNumPaused = 0;
    if (PlaySoundVolPan(block, snd, sounds[snd].vol, sounds[snd].pan) == -1) {
        gMusicPaused = 1;
    }
}

void PlayMusicUnderscoreVolPanByID(s32 id, s16 snd, s16 vol, s16 pan) {
    SoundBlock *block = FindSoundBlockByID(id);

    if (block != NULL) {
        PlayMusicUnderscoreVolPan(block, snd, vol, pan);
    }
}

void PauseMusicUnderscore(s32 pause) {
    s32 idx;
    s32 i;

    if (gPlayingMIDIUnderscore != NULL) {
        if (gPlayingMIDIUnderscore[gUnderscoreID].sepNum != -1 && gMusicPaused != pause) {
            if (pause) {
                gMusicNumPaused = 0;
                idx = FindMIDIByID(gPlayingMIDIUnderscore[gUnderscoreID].seq);
                for (i = 0; i < gMIDIDesc[idx]->numSeqs; i++) {
                    if (SsIsEos(gPlayingMIDIUnderscore[gUnderscoreID].seq, i)) {
                        gMusicPaused = 1;
                        gMusicPID[gMusicNumPaused] = i;
                        gMusicNumPaused++;
                        SsSepPause(gPlayingMIDIUnderscore[gUnderscoreID].seq, i);
                    }
                }
            } else {
                gMusicPaused = 0;
                if (gMusicNumPaused != 0) {
                    EnterCriticalSection();
                    for (i = 0; i < gMusicNumPaused; i++) {
                        SsSepReplay(gPlayingMIDIUnderscore[gUnderscoreID].seq, gMusicPID[i]);
                    }
                    gMusicNumPaused = 0;
                    ExitCriticalSection();
                } else if (PlaySoundVolPan(gPlayingMIDIUnderscoreBlock, gUnderscoreID, gPlayingMIDIUnderscore[gUnderscoreID].vol,
                                           gPlayingMIDIUnderscore[gUnderscoreID].pan) == -1) {
                    gMusicPaused = 1;
                }
            }
        }
    }
}

void StopMusicUnderscore(void) {
    s32 i;
    s32 idx;

    if (gPlayingMIDIUnderscore != NULL) {
        if (gPlayingMIDIUnderscore[gUnderscoreID].sepNum != -1) {
            i = 0;
            idx = FindMIDIByID(gPlayingMIDIUnderscore[gUnderscoreID].seq);
            for (; i < gMIDIDesc[idx]->numSeqs; i++) {
                SsSepStop(gPlayingMIDIUnderscore[gUnderscoreID].seq, i);
            }
            gPlayingMIDIUnderscore = NULL;
        }
    }
}

void AdjustRunningMusicVol(void) {
    s16 left, right;
    s32 idx;
    s32 i;

    if (gPlayingMIDIUnderscore != NULL) {
        SetMIDIVolPan(gPlayingMIDIUnderscore[gUnderscoreID].vol, gPlayingMIDIUnderscore[gUnderscoreID].pan);
        GetVolumesFromPan(gPlayingMIDIUnderscore[gUnderscoreID].vol, gPlayingMIDIUnderscore[gUnderscoreID].pan, &left, &right,
                          gPlayingMIDIUnderscore[gUnderscoreID].channel);
        idx = FindMIDIByID(gPlayingMIDIUnderscore[gUnderscoreID].seq);
        if (idx != -1) {
            for (i = 0; i < gMIDIDesc[idx]->numSeqs; i++) {
                SsSepSetVol(gPlayingMIDIUnderscore[gUnderscoreID].seq, i, left, right);
            }
        }
        if (left == 0 && right == 0) {
            PauseMusicUnderscore(1);
        } else {
            PauseMusicUnderscore(0);
        }
    }
}

void SetMusicUnderscoreVol(SoundBlock *block, s16 snd, s16 vol, s16 time, s16 mode) {
    SoundEntry *sounds;
    s16 diff;
    s16 stop;
    s16 d;
    SoundEvent *ev;

    if (snd != -1 && block != NULL) {
        sounds = block->sounds;
        if (vol == -1) {
            vol = sounds[snd].defVol;
        }
        stop = (vol == -3);
        if (stop) {
            vol = 0;
        }
        if (gPlayingMIDIUnderscore == NULL) {
            sounds[snd].vol = vol;
            return;
        }
        if (time == 0) {
            RemoveSoundEvent(FindSoundEvent(SND_EV_MUSIC_VOL, block, snd));
            sounds[snd].vol = vol;
            AdjustRunningMusicVol();
            if (stop) {
                StopMusicUnderscore();
            }
            return;
        }
        diff = vol - sounds[snd].vol;
        if (diff != 0) {
            ev = FindSoundEvent(SND_EV_MUSIC_VOL, block, snd);
            if (mode == 3 && ev != NULL) {
                d = vol - ev->value;
                if (d == 0) {
                    sounds[snd].vol = vol;
                    AdjustRunningMusicVol();
                    if (stop) {
                        StopMusicUnderscore();
                    }
                    RemoveSoundEvent(ev);
                    return;
                }
                time = abs(diff * time / d);
                if (time <= 0) {
                    time = 1;
                }
            }
            if (ev == NULL) {
                ev = NewSoundEvent(SND_EV_MUSIC_VOL, block, snd);
            }
            if (time > abs(diff)) {
                ev->interval = abs(time / diff);
                ev->delayed = 1;
                ev->countdown = ev->interval;
                if (vol >= sounds[snd].vol) {
                    ev->step = 1;
                } else {
                    ev->step = -1;
                }
            } else {
                ev->step = diff / time;
                ev->delayed = 0;
            }
            ev->value = vol;
            if (stop) {
                ev->stopAfter = 1;
            } else {
                ev->stopAfter = 0;
            }
        }
    }
}

void SetSoundVol(SoundBlock *block, s16 snd, s16 vol, s16 time, s16 mode) {
    SoundEntry *sounds;
    SoundEvent *ev = NULL;
    s16 left, right;
    s16 diff;
    s16 stop;
    s16 d;
    s16 i;
    s32 t;
    s32 type;
    s32 master;
    s32 newVol, oldVol;

    if (snd != -1 && (u8)block->numSounds - 1 >= snd) {
        sounds = block->sounds;
        if (vol == -1) {
            vol = sounds[snd].defVol;
        }
        stop = (vol == -3);
        if (stop) {
            vol = 0;
        }
        type = sounds[snd].flags & 0x1F;
        if (type == SND_TYPE_GROUP) {
            for (i = 0; i < sounds[snd].prog; i++) {
                if (sounds[i + snd + 1].numVoices == -1) {
                    SetSoundVol(block, snd + (s16)(i + 1), vol, 0, 2);
                }
            }
            return;
        }
        switch (type) {
        case SND_TYPE_ONESHOT:
        case SND_TYPE_VOICED:
            sounds[snd].vol = vol;
            break;
        case SND_TYPE_LOOP:
            gLoopsPaused = 0;
            if (sounds[snd].numVoices == -1) {
                sounds[snd].vol = vol;
                return;
            }
            if (time == 0) {
                RemoveSoundEvent(FindSoundEvent(SND_EV_VOL, block, snd));
                sounds[snd].vol = vol;
                GetVolumesFromPan(sounds[snd].vol, sounds[snd].pan, &left, &right, sounds[snd].channel);
                SetLoopingVolume(&sounds[snd], left, right);
                if (stop) {
                    StopSound(block, snd);
                }
                return;
            } else {
                diff = vol - sounds[snd].vol;
                if (diff == 0) {
                    return;
                }
                ev = FindSoundEvent(SND_EV_VOL, block, snd);
                if (mode == 3) {
                    if (ev != NULL) {
                        d = vol - ev->value;
                        if (d == 0) {
                            sounds[snd].vol = vol;
                            GetVolumesFromPan(sounds[snd].vol, sounds[snd].pan, &left, &right, sounds[snd].channel);
                            SetLoopingVolume(&sounds[snd], left, right);
                            RemoveSoundEvent(ev);
                            if (stop) {
                                StopSound(block, snd);
                            }
                            return;
                        }
                        time = abs(diff * time / d);
                        if (time <= 0) {
                            time = 1;
                        }
                    }
                }
                if (ev == NULL) {
                    ev = NewSoundEvent(SND_EV_VOL, block, snd);
                }
                if (time > abs(diff)) {
                    ev->interval = abs(time / diff);
                    ev->delayed = 1;
                    ev->countdown = ev->interval;
                    if (vol >= sounds[snd].vol) {
                        ev->step = 1;
                    } else {
                        ev->step = -1;
                    }
                } else {
                    ev->step = diff / time;
                    ev->delayed = 0;
                }
                ev->value = vol;
                if (stop) {
                    ev->stopAfter = 1;
                } else {
                    ev->stopAfter = 0;
                }
                return;
            }
            break;
        case SND_TYPE_SEQ:
            master = mSndMasterVol[sounds[snd].channel];
            newVol = vol * master / 127;
            oldVol = sounds[snd].vol * master / 127;
            if (newVol != oldVol) {
                if (sounds[snd].sepNum == -1) {
                    SsSeqSetCrescendo(sounds[snd].seq, newVol - oldVol, time);
                } else {
                    SsSepSetCrescendo(sounds[snd].seq, sounds[snd].sepNum, newVol - oldVol, time);
                }
                sounds[snd].vol = vol;
                if (stop) {
                    ev = NewSoundEvent(SND_EV_STOP, block, snd);
                    do { /* block weight for ev (alloc order ev > i > address); likely a macro */
                        ev->delayed = 1;
                        ev->countdown = time;
                    } while (0);
                }
            }
            break;
        }
    }
}

void SetSoundVolByID(s32 id, s16 snd, s16 vol, s16 a3, s16 arg4) {
    SoundBlock *block = FindSoundBlockByID(id);

    if (block != NULL) {
        SetSoundVol(block, snd, vol, a3, arg4);
    }
}

void SetSoundVolByNum(u32 num, s16 snd, s16 vol, s16 a3, s16 arg4) {
    if (num < 16 && gVabBlock[num] != NULL) {
        SetSoundVol(gVabBlock[num], snd, vol, a3, arg4);
    }
}

s16 GetSoundVol(SoundBlock *block, s16 snd, s16 which) {
    SoundEntry *s;

    if (snd == -1) {
        return -1;
    }
    if ((u8)block->numSounds - 1 >= snd) {
        s = block->sounds;
        if ((s[snd].flags & 0x1F) == SND_TYPE_GROUP) {
            snd++;
            which = -1;
        }
        if (which != -2) {
            if (which == -1) {
                return s[snd].defVol;
            }
            return 0;
        }
        return s[snd].vol;
    }
    return 0;
}

s16 GetSoundVolByID(s32 id, s16 snd, s16 which) {
    SoundBlock *block = FindSoundBlockByID(id);

    if (block == NULL) {
        return 0;
    }
    return GetSoundVol(block, snd, which);
}

s16 GetSoundVolByNum(u32 num, s16 snd, s16 which) {
    if (num < 16 && gVabBlock[num] != NULL) {
        return GetSoundVol(gVabBlock[num], snd, which);
    }
    return -1;
}

void PauseAllLoops(s32 pause) {
    u16 saved[3];
    SoundEntry *sounds;
    s32 i, j;
    s32 type;
    u8 n;

    if (pause != gLoopsPaused) {
        if (pause) {
            for (i = 0; i < 3; i++) {
                saved[i] = mSndMasterVol[i];
                mSndMasterVol[i] = 0;
            }
        }
        for (i = 0; i < 16; i++) {
            if (gVabBlock[i] != NULL) {
                n = gVabBlock[i]->numSounds;
                sounds = gVabBlock[i]->sounds;
                for (j = 0; j < n; j++) {
                    type = sounds[j].flags & 0x1F;
                    if ((type == SND_TYPE_LOOP || type == 3) && sounds[j].numVoices != -1) {
                        SetSoundVol(gVabBlock[i], j, sounds[j].vol, 0, 2);
                    }
                }
            }
        }
        if (pause) {
            for (i = 0; i < 3; i++) {
                mSndMasterVol[i] = saved[i];
            }
        }
        gLoopsPaused = pause;
    }
}

void SetSoundPan(SoundBlock *block, s16 snd, s16 pan, s16 dir, s16 time) {
    SoundEntry *sounds;
    SoundEvent *ev;
    s16 left, right;
    s16 vl, vr;
    s16 i;
    s16 change;
    s16 voice;
    s32 t;
    s32 type;

    if (snd != -1 && (u8)block->numSounds - 1 >= snd) {
        sounds = block->sounds;
        if (pan == -1) {
            pan = sounds[snd].defPan;
        }
        type = sounds[snd].flags & 0x1F;
        if (type == SND_TYPE_GROUP) {
            for (i = 0; i < sounds[snd].prog; i++) {
                if (sounds[i + snd + 1].numVoices == -1) {
                    SetSoundPan(block, snd + (s16)(i + 1), pan, 1, 0);
                }
            }
        } else {
            switch (type) {
            case SND_TYPE_ONESHOT:
            case SND_TYPE_VOICED:
                sounds[snd].pan = pan;
                break;
            case SND_TYPE_LOOP:
                if (sounds[snd].numVoices == -1) {
                    sounds[snd].pan = pan;
                    return;
                }
                if (time == 0) {
                    sounds[snd].pan = pan;
                    GetVolumesFromPan(sounds[snd].vol, pan, &left, &right, sounds[snd].channel);
                    for (i = 0; i < sounds[snd].numVoices; i++) {
                        voice = GetVoiceFromField(sounds[snd].voices, i);
                        GetVoiceVolume(gVabBlock[sounds[snd].vab], sounds[snd].prog, i, left, right, &vl, &vr);
                        SsUtSetDetVVol(voice, vl, vr);
                    }
                } else {
                    change = GetPanChange(dir, sounds[snd].pan, pan);
                    if (change != 0) {
                        ev = NewSoundEvent(SND_EV_PAN, block, snd);
                        if (abs(change) < time) {
                            ev->step = dir;
                            ev->interval = abs(time / change);
                            ev->delayed = 1;
                            ev->countdown = ev->interval;
                        } else {
                            ev->step = change / time;
                            ev->delayed = 0;
                        }
                        ev->value = pan;
                        ev->panLeft = -change;
                    }
                }
                break;
            case SND_TYPE_SEQ:
                if (pan != sounds[snd].pan) {
                    change = GetPanChange(dir, sounds[snd].pan, pan);
                    ev = NewSoundEvent(SND_EV_SEQ_PAN, block, snd);
                    if (time > abs(change)) {
                        ev->step = dir;
                        ev->interval = abs(time / change);
                        ev->delayed = 1;
                        ev->countdown = ev->interval;
                    } else {
                        ev->step = change / time;
                        ev->delayed = 0;
                    }
                    ev->value = pan;
                    ev->panLeft = -change;
                }
                break;
            }
        }
    }
}

void SetSoundPanByID(s32 id, s16 snd, s16 pan, s16 a3, s16 arg4) {
    SoundBlock *block = FindSoundBlockByID(id);

    if (block != NULL) {
        SetSoundPan(block, snd, pan, a3, arg4);
    }
}

void SetSoundPanByNum(u32 num, s16 snd, s16 pan, s16 a3, s16 arg4) {
    if (num < 16 && gVabBlock[num] != NULL) {
        SetSoundPan(gVabBlock[num], snd, pan, a3, arg4);
    }
}

void SetSoundNote(SoundBlock *block, s16 snd, s16 note, s16 time, s16 mode) {
    SoundEntry *sounds;
    SoundEvent *ev;
    s32 i;
    s32 diff;
    s32 target;
    s32 d;
    s32 t;
    s32 type;

    if (snd != -1 && (u8)block->numSounds - 1 >= snd) {
        sounds = block->sounds;
        type = sounds[snd].flags & 0x1F;
        if (type == SND_TYPE_GROUP) {
            for (i = 0; i < sounds[snd].prog; i++) {
                if (sounds[i + snd + 1].numVoices == -1) {
                    SetSoundNote(block, snd + (s16)(i + 1), note, 0, 2);
                }
            }
            return;
        }
        if (note == -1) {
            note = sounds[snd].seq;
        }
        if (note >= 0x80) {
            note = 0x7F;
        }
        switch (type) {
        case SND_TYPE_ONESHOT:
        case SND_TYPE_VOICED:
            sounds[snd].tone = note;
            break;
        case SND_TYPE_LOOP:
            if (sounds[snd].numVoices == -1) {
                sounds[snd].tone = note;
                return;
            }
            ev = FindSoundEvent(SND_EV_NOTE, block, snd);
            if (time == 0) {
                RemoveSoundEvent(ev);
                sounds[snd].tone = note;
                for (i = 0; i < sounds[snd].numVoices; i++) {
                    SsUtChangePitch(GetVoiceFromField(sounds[snd].voices, i), sounds[snd].vab, sounds[snd].prog, sounds[snd].playTone, 0, sounds[snd].tone, sounds[snd].note);
                }
            } else {
                target = note * 127;
                diff = target - (sounds[snd].tone * 127 + sounds[snd].note);
                if (diff == 0) {
                    RemoveSoundEvent(ev);
                    return;
                }
                if (mode == 3 && ev != NULL) {
                    d = target - ((ev->value >> 8) * 127 + (ev->value & 0xFF));
                    if (d != 0) {
                        time = abs(diff * time / d);
                        if (time <= 0) {
                            time = 1;
                        }
                    } else {
                        time = 1;
                    }
                }
                if (ev == NULL) {
                    ev = NewSoundEvent(SND_EV_NOTE, block, snd);
                }
                if (time > abs(diff)) {
                    ev->interval = abs(time / diff);
                    ev->delayed = 1;
                    ev->countdown = ev->interval;
                    if (note >= sounds[snd].tone) {
                        ev->step = 1;
                    } else {
                        ev->step = -1;
                    }
                } else {
                    ev->step = diff / time;
                    ev->delayed = 0;
                }
                ev->value = sounds[snd].note | (note << 8);
            }
            break;
        case SND_TYPE_SEQ:
            break;
        }
    }
}

void SetSoundNoteByID(s32 id, s16 snd, s16 note, s16 a3, s16 arg4) {
    SoundBlock *block = FindSoundBlockByID(id);

    if (block != NULL) {
        SetSoundNote(block, snd, note, a3, arg4);
    }
}

void SetSoundNoteByNum(u32 num, s16 snd, s16 note, s16 a3, s16 arg4) {
    if (num < 16 && gVabBlock[num] != NULL) {
        SetSoundNote(gVabBlock[num], snd, note, a3, arg4);
    }
}

s16 GetSoundNote(SoundBlock *block, s16 snd, s16 which) {
    SoundEntry *s;

    if (snd == -1) {
        return -1;
    }
    if ((u8)block->numSounds - 1 >= snd) {
        s = block->sounds;
        if ((s[snd].flags & 0x1F) == SND_TYPE_GROUP) {
            snd++;
            which = -1;
        }
        if (which != -2) {
            if (which == -1) {
                return s[snd].seq;
            }
            return 0;
        }
        return s[snd].tone;
    }
    return 0;
}

s16 GetSoundNoteByID(s32 id, s16 snd, s16 which) {
    SoundBlock *block = FindSoundBlockByID(id);

    if (block == NULL) {
        return 0;
    }
    return GetSoundNote(block, snd, which);
}

s16 GetSoundNoteByNum(u32 num, s16 snd, s16 which) {
    if (num < 16 && gVabBlock[num] != NULL) {
        return GetSoundNote(gVabBlock[num], snd, which);
    }
    return -1;
}

void StopSound(SoundBlock *block, s16 snd) {
    SoundEntry *sounds;

    if (snd != -1 && (u8)block->numSounds - 1 >= snd) {
        sounds = block->sounds;
        switch (sounds[snd].flags & 0x1F) {
        case SND_TYPE_ONESHOT:
            break;
        case SND_TYPE_LOOP:
            if (sounds[snd].numVoices != -1) {
                SsVoKeyOff((sounds[snd].vab << 8) | sounds[snd].prog, (sounds[snd].playTone << 8) | sounds[snd].note);
                sounds[snd].numVoices = -1;
                KillAllEventsForSound(block, snd);
            }
            break;
        case SND_TYPE_SEQ:
            if (sounds[snd].sepNum == -1) {
                SsSeqStop(sounds[snd].seq);
            } else {
                SsSepStop(sounds[snd].seq, sounds[snd].sepNum);
            }
            break;
        }
    }
}

void StopSoundByID(s32 id, s16 snd) {
    SoundBlock *block = FindSoundBlockByID(id);

    if (block != NULL) {
        StopSound(block, snd);
    }
}

void StopSoundByNum(u32 num, s16 snd) {
    if (num < 16 && gVabBlock[num] != NULL) {
        StopSound(gVabBlock[num], snd);
    }
}

void StopAllSoundsInBlock(SoundBlock *block) {
    s16 i;
    s32 n = (u8)block->numSounds;

    for (i = 0; i < n; i++) {
        StopSound(block, i);
    }
}

void StopAllSoundsInBlockByID(s32 id) {
    SoundBlock *block = FindSoundBlockByID(id);

    if (block != NULL) {
        StopAllSoundsInBlock(block);
    }
}

void StopAllSoundsInBlockByNum(s32 num) {
    if (gVabBlock[num] != NULL) {
        StopAllSoundsInBlock(gVabBlock[num]);
    }
}

void ReverbOn(void) {
    gReverbOn = 1;
    gReverbWaiting = 0;
    SsUtSetReverbDepth(gRevDepth, gRevDepth);
}

void ReverbOff(void) {
    gReverbOn = 0;
    gReverbWaiting = 0;
    SsUtSetReverbDepth(0, 0);
}

void ReverbSet(s16 type, s16 depth) {
    if (type != -1) {
        if (type != gRevType) {
            SsUtReverbOff();
            SsUtSetReverbDepth(0, 0);
            SsUtSetReverbType(type);
            SpuClearReverbWorkArea(type);
            gReverbWaiting = 1;
            SsUtReverbOn();
            gRevType = type;
        }
        gRevDepth = depth;
        if (gReverbWaiting == 0) {
            ReverbOn();
        }
    } else {
        ReverbOff();
    }
}

void PrepareMovieSound(void) {
    RemoveSoundEvent(FindSoundEvent(SND_EV_MOVIE_FADE, NULL, SND_EV_MOVIE_ID));
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialVol(0, 0x7F, 0x7F);
    gCurrentMovieVol = 0x7F;
}

void FadeDownMovieSound(s32 rate) {
    SoundEvent *ev = FindSoundEvent(SND_EV_MOVIE_FADE, NULL, SND_EV_MOVIE_ID);
    s32 min;
    s32 step;

    if (rate == 0) {
        RemoveSoundEvent(ev);
        SsSetSerialVol(0, 0, 0);
        return;
    }
    min = -0x7F;
    if (ev == NULL) {
        ev = NewSoundEvent(SND_EV_MOVIE_FADE, NULL, SND_EV_MOVIE_ID);
    }
    if (rate > -min) {
        step = rate / min;
        ev->delayed = 1;
        ev->interval = abs(step);
        ev->step = -1;
        ev->countdown = ev->interval;
    } else {
        ev->delayed = 0;
        ev->step = min / rate;
    }
    ev->value = 0;
}

SoundBlock *FindSoundBlockByID(s32 id) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (gVabBlock[i] != NULL && gVabBlock[i]->id == id) {
            return gVabBlock[i];
        }
    }
    return NULL;
}

SoundBlock *FindSoundBlockByNum(s32 num) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (gVabBlock[i] != NULL && gVabBlock[i]->vabId == num) {
            return gVabBlock[i];
        }
    }
    return NULL;
}

s32 NextFreeVAB(void) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (gVabBlock[i] == NULL) {
            return i;
        }
    }
    return -1;
}

MIDIDesc *FindMIDIDesc(s32 id) {
    MIDIDesc **p = gMIDIDesc;

    while (*p != NULL) {
        if ((*p)->id == id) {
            return *p;
        }
        p++;
    }
    return NULL;
}

s32 NextFreeMIDI(void) {
    s32 i;

    for (i = 0; i < 6; i++) {
        if (gMIDIDesc[i] == NULL) {
            return i;
        }
    }
    return -1;
}

s32 FindMIDIByID(s16 id) {
    s32 i;

    for (i = 0; i < 6; i++) {
        if (gMIDIDesc[i]->seq == id) {
            return i;
        }
    }
    return -1;
}

s32 NextFreeXA(void) {
    s32 i;

    for (i = 0; i < 6; i++) {
        if (gXABlock[i] == NULL) {
            return i;
        }
    }
    return -1;
}

XABlock *FindXAByID(s32 id) {
    s32 i;

    for (i = 0; i < 6; i++) {
        if (gXABlock[i]->id == id) {
            return gXABlock[i];
        }
    }
    return NULL;
}

void SetLoopingVolume(SoundEntry *s, s16 vol, s16 pan) {
    s16 voice;
    s16 left, right;
    s16 i;

    for (i = 0; i < s->numVoices; i++) {
        voice = GetVoiceFromField(s->voices, i);
        GetVoiceVolume(gVabBlock[s->vab], s->prog, s->firstTone + i, vol, pan, &left, &right);
        SsUtSetDetVVol(voice, left, right);
    }
}

/* block is read through a cast, not a local copy (a VabHdr * local takes a different register) */
#define hdr ((VabHdr *)block)
void GetVoiceVolume(SoundBlock *block, s16 prog, s16 tone, s16 vol, s16 pan, s16 *left, s16 *right) {
    s16 level;
    s16 pos;
    ProgAtr *progs;
    VagAtr *tones;
    u32 v, l, r;

    if (pan < vol) {
        level = vol;
        if (vol == 0) {
            vol = 1;
        }
        pos = (pan << 6) / vol;
    } else {
        level = pan;
        if (pan == 0) {
            pan = 1;
        }
        pos = 0x7F - vol * 63 / pan;
    }
    progs = (ProgAtr *)(hdr + 1);
    tones = (VagAtr *)((u8 *)progs + (progs[prog].reserved1 * 0x200 + 0x800));
    v = (hdr->mvol << 7) + hdr->mvol;
    v = (u32)(v * progs[prog].mvol) / 127;
    v = (u32)(v * tones[tone].vol) / 127;
    v = (u32)(v * level) / 127;
    if (hdr->pan <= 64) {
        l = v;
        r = v * hdr->pan >> 6;
    } else {
        l = v * (0x7F - hdr->pan) >> 6;
        r = v;
    }
    if (progs[prog].mpan <= 64) {
        r = r * progs[prog].mpan >> 6;
    } else {
        l = l * (0x7F - progs[prog].mpan) >> 6;
    }
    if (tones[tone].pan <= 64) {
        r = r * tones[tone].pan >> 6;
    } else {
        l = l * (0x7F - tones[tone].pan) >> 6;
    }
    if (pos <= 64) {
        r = r * pos >> 6;
    } else {
        l = l * (0x7F - pos) >> 6;
    }
    *left = l;
    *right = r;
}
#undef hdr

s16 GetVoiceFromField(s32 field, s16 n) {
    s32 count = -1;
    s32 i;

    for (i = 0; i < 24; i++) {
        if ((field >> i) & 1) {
            count++;
            if (count == n) {
                return i;
            }
        }
    }
    return -1;
}

void GetVolumesFromPan(s16 vol, s16 pan, s16 *left, s16 *right, s16 which) {
    s16 v = vol * mSndMasterVol[which] / 127;
    s32 rear;
    s16 p;
    s16 lr;

    if (v == 0) {
        *left = *right = 0;
        return;
    }
    p = pan;
    rear = 0;
    if (pan > 90 && pan < 270) {
        rear = 90 - abs(pan - 180);
        pan = 180 - pan;
        p = pan;
        if (pan < 0) {
            p = pan + 360;
        }
    }
    if (p > 90) {
        p -= 360;
    }
    lr = (p + 91) * 127 / 180;
    if (gStereoMode == 0) {
        if (rear != 0) {
            *left = *right = v * 95 / 100;
        } else {
            *left = *right = v;
        }
    } else {
        if (lr == 64) {
            *left = v;
            *right = v;
        } else if (lr < 64) {
            *left = v;
            *right = v * lr / 64;
        } else {
            *left = v * (127 - lr) / 64;
            *right = v;
        }
        if (rear != 0) {
            *left -= *left / 4 * rear / 90;
            *right -= *right / 4 * rear / 90;
        }
    }
    if (*left == 0) {
        *left = 1;
    }
    if (*right == 0) {
        *right = 1;
    }
}

s16 GetPanChange(s16 flags, s16 from, s16 to) {
    s16 d;

    if (flags < 0) {
        s32 t = to;
        s32 f = from;
        if (t > f) {
            d = t - (s16)(f + 360); /* angles wrap as s16 */
        } else {
            d = t - f;
        }
    } else if (to < from) {
        d = (s16)(to + 360) - from;
    } else {
        d = to - from;
    }
    return d;
}

/* Clamps pan + add to 0..0x7F but returns 1: the clamped value is dropped (bug in the original). */
s16 AddPan(s16 pan, s16 add) {
    pan += add;
    if (pan < 0) {
        pan = 0;
    } else if (pan > 0x7F) {
        pan = 0x7F;
    }
    return 1;
}

s16 GetMasterVolume(s32 which) {
    return mSndMasterVol[which];
}

void SetMasterVolume(s32 which, s16 vol) {
    s16 left, right;
    s16 xaVol;
    s32 i;
    s16 j;

    mSndMasterVol[which] = vol;
    if (vol >= 0x80) {
        mSndMasterVol[which] = 0x7F;
    }
    if (gPlayingMIDIUnderscore != NULL && which == gPlayingMIDIUnderscore[gUnderscoreID].channel) {
        AdjustRunningMusicVol();
    }
    if (which == 2) {
        xaVol = gLastXAVol * 60 / 100;
        if (xaVol >= 0x80) {
            xaVol = 0x7F;
        }
        GetVolumesFromPan(xaVol, gLastXAPan, &left, &right, which);
        SsSetSerialVol(0, left, right);
    }
    for (i = 0; i < 16; i++) {
        if (gVabBlock[i] != NULL) {
            s16 n = (u8)gVabBlock[i]->numSounds;
            SoundEntry *sounds = gVabBlock[i]->sounds;

            for (j = 0; j < n; j++) {
                s32 type = sounds[j].flags & 0x1F;
                if ((type == SND_TYPE_LOOP || type == 3) && sounds[j].numVoices != -1) {
                    SetSoundVol(gVabBlock[i], j, sounds[j].vol, 0, 2);
                }
            }
        }
    }
}

void SetStereoMode(s16 mode) {
    gStereoMode = mode;
    if (mode == 1) {
        SsSetStereo();
    } else {
        SsSetMono();
    }
}

s16 GetStereoMode(void) {
    return gStereoMode;
}

void DoSoundTick(void) {
    SoundEvent *ev;
    SoundEntry *sounds;
    s16 left, right;
    s32 tone;
    s32 note;
    s32 target;
    s16 v;
    s16 i;
    void (*cb)();
    s32 frame;
    s32 pos;

    ev = gSEvent;
    if (ev == NULL) {
        goto done;
    }
loop:
    {
        if (ev->delayed == 1) {
            ev->countdown--;
            if ((s16)ev->countdown != -1) {
                goto done;
            }
            if (ev->delayed == 1) {
                ev->countdown = ev->interval;
            }
        }
        sounds = ev->block->sounds;
        switch (ev->kind) {
        case SND_EV_NOTE:
            if (sounds[ev->id].numVoices != -1) {
                tone = sounds[ev->id].tone;
                note = sounds[ev->id].note + ev->step;
                target = (s16)ev->value >> 8;
                if (tone == target) {
                    if ((ev->step < 0 && note < (ev->value & 0xFF)) || (ev->step > 0 && note > (ev->value & 0xFF))) {
                        note = (u8)ev->value;
                    }
                } else {
                    if (note >= 0x80) {
                        tone++;
                        note = 0;
                    }
                    if (note < 0) {
                        tone--;
                        note = (tone != target) ? 0x7F : 0;
                    }
                }
                for (i = 0; i < sounds[ev->id].numVoices; i++) {
                    SsUtChangePitch(GetVoiceFromField(sounds[ev->id].voices, i), sounds[ev->id].vab, sounds[ev->id].prog,
                                    sounds[ev->id].playTone, 0, (s16)tone, (s16)note);
                }
                sounds[ev->id].tone = tone;
                sounds[ev->id].note = note;
            } else {
                sounds[ev->id].tone = (u16)ev->value >> 8;
                sounds[ev->id].note = ev->value;
            }
            if (sounds[ev->id].tone == ((s16)ev->value >> 8) && sounds[ev->id].note == (ev->value & 0xFF)) {
                goto remove;
            }
            goto next;
        case SND_EV_STOP:
            StopSound(ev->block, ev->id);
            goto remove;
        case SND_EV_SEQ_PAN:
            sounds[ev->id].pan = AddPan(sounds[ev->id].pan, ev->step);
            ev->panLeft += ev->step;
            if ((ev->step > 0 && ev->panLeft > 0) || (ev->step < 0 && ev->panLeft < 0)) {
                sounds[ev->id].pan = ev->value;
            }
            GetVolumesFromPan(sounds[ev->id].vol, sounds[ev->id].pan, &left, &right, sounds[ev->id].channel);
            if (sounds[ev->id].sepNum == -1) {
                SsSeqSetVol(sounds[ev->id].seq, left, right);
            } else {
                SsSepSetVol(sounds[ev->id].seq, sounds[ev->id].sepNum, left, right);
            }
        pancheck:
            if (sounds[ev->id].pan == ev->value) {
                goto remove;
            }
            goto next;
        case SND_EV_PAN:
            if (sounds[ev->id].numVoices != -1) {
                sounds[ev->id].pan = AddPan(sounds[ev->id].pan, ev->step);
                ev->panLeft += ev->step;
                if ((ev->step > 0 && ev->panLeft > 0) || (ev->step < 0 && ev->panLeft < 0)) {
                    sounds[ev->id].pan = ev->value;
                }
                GetVolumesFromPan(sounds[ev->id].vol, sounds[ev->id].pan, &left, &right, sounds[ev->id].channel);
                SetLoopingVolume(sounds + ev->id, left, right);
            } else {
                sounds[ev->id].pan = ev->value;
            }
            goto pancheck;
        case SND_EV_VOL:
            if (sounds[ev->id].numVoices != -1) {
                v = sounds[ev->id].vol + ev->step;
                if ((ev->step > 0 && v > ev->value) || (ev->step < 0 && v < ev->value)) {
                    v = ev->value;
                }
                GetVolumesFromPan(v, sounds[ev->id].pan, &left, &right, sounds[ev->id].channel);
                sounds[ev->id].vol = v;
                SetLoopingVolume(sounds + ev->id, left, right);
            } else {
                sounds[ev->id].vol = ev->value;
            }
            if (sounds[ev->id].vol != ev->value) {
                goto next;
            }
            if (ev->stopAfter == 1) {
                StopSound(ev->block, ev->id);
            }
            goto remove;
        case SND_EV_MUSIC_VOL:
            if (gPlayingMIDIUnderscore != NULL) {
                v = sounds[ev->id].vol + ev->step;
                if ((ev->step > 0 && v > ev->value) || (ev->step < 0 && v < ev->value)) {
                    v = ev->value;
                }
                sounds[ev->id].vol = v;
                AdjustRunningMusicVol();
            } else {
                sounds[ev->id].vol = ev->value;
            }
            if (sounds[ev->id].vol != ev->value) {
                goto next;
            }
            if (ev->stopAfter == 1) {
                StopMusicUnderscore();
            }
            goto remove;
        case SND_EV_MOVIE_FADE:
            v = gCurrentMovieVol + ev->step;
            if ((ev->step > 0 && v > ev->value) || (ev->step < 0 && v < ev->value)) {
                v = ev->value;
            }
            gCurrentMovieVol = v;
            SsSetSerialVol(0, v, v);
            if (v != ev->value) {
                goto next;
            }
        remove:
            ev = RemoveSoundEvent(ev);
            break;
        case SND_EV_NONE:
        next:
            ev = ev->next;
            break;
        }
        if (ev != NULL) {
            goto loop;
        }
    }
done:
    if (gXferingVAB != -1 && SoundRegisterVABComplete() != 0 && gVABDoneCallback != NULL) {
        gVABDoneCallback(gVABDoneCallbackData_1, gVABDoneCallbackData_2);
        gVABDoneCallback = NULL;
    }
    if (gUserXACallback != NULL) {
        cb = gUserXACallback;
        frame = gUserXACallbackFrame;
        if (frame == -1) {
            if (!PlayingXA()) {
                goto fire;
            }
            if (gUserXACallbackFrame == frame) {
                return;
            }
        }
        if (PlayingXA()) {
            pos = GetXAPos();
            if (pos >= gUserXACallbackFrame) {
                gUserXACallback = NULL;
                cb(gUserXACallbackFrame, pos, gUserXACallbackData);
            }
        } else {
        fire:
            gUserXACallback = NULL;
            cb(gUserXACallbackFrame, -1, gUserXACallbackData);
        }
    }
}

SoundEvent *NewSoundEvent(s16 kind, SoundBlock *block, s16 id) {
    SoundEvent *ev;

    if (gSEvent == NULL) {
        gSEvent = &gEventQue[0];
        gEventQue[0].next = NULL;
        gEventQue[0].kind = kind;
        gEventQue[0].id = id;
        gEventQue[0].block = block;
        return &gEventQue[0];
    }
    ev = gSEvent;
    if (ev->id == id && ev->kind == kind && ev->block == block) {
        return ev;
    }
    while (ev->next != NULL) {
        ev = ev->next;
        if (ev != NULL && ev->id == id && ev->kind == kind && ev->block == block) {
            return ev;
        }
    }
    ev->next = GetUnusedEvent();
    if (ev->next != NULL) {
        ev->next->next = NULL;
        ev->next->kind = kind;
        ev->next->id = id;
        ev->next->block = block;
    }
    return ev->next;
}

SoundEvent *FindSoundEvent(s16 kind, SoundBlock *block, s16 id) {
    SoundEvent *ev;

    if (gSEvent != NULL) {
        ev = gSEvent;
        if (ev->id == id && ev->kind == kind && ev->block == block) {
            return ev;
        }
        while (ev->next != NULL) {
            ev = ev->next;
            if (ev != NULL && ev->id == id && ev->kind == kind && ev->block == block) {
                return ev;
            }
        }
    }
    return NULL;
}

SoundEvent *GetUnusedEvent(void) {
    s16 i;

    for (i = 0; i < 8; i++) {
        if (gEventQue[i].id == -1) {
            return &gEventQue[i];
        }
    }
    return NULL;
}

SoundEvent *RemoveSoundEvent(SoundEvent *ev) {
    SoundEvent *p;
    SoundEvent *next;

    if (ev == NULL) {
        return NULL;
    }
    if (gSEvent == ev) {
        ev->id = -1;
        gSEvent = ev->next;
        return gSEvent;
    }
    p = gSEvent;
    while ((next = p->next) != ev) {
        p = next;
    }
    p->next = ev->next;
    ev->id = -1;
    return p->next;
}

void KillAllEventsForSound(SoundBlock *block, s16 snd) {
    SoundEntry *sounds = block->sounds;
    SoundEvent *ev;

    if ((sounds[snd].flags & 0x1F) == SND_TYPE_LOOP) {
        ev = FindSoundEvent(SND_EV_VOL, block, snd);
        if (ev != NULL) {
            sounds[snd].vol = ev->value;
            RemoveSoundEvent(ev);
        }
        ev = FindSoundEvent(SND_EV_PAN, block, snd);
        if (ev != NULL) {
            sounds[snd].pan = ev->value;
            RemoveSoundEvent(ev);
        }
        ev = FindSoundEvent(SND_EV_NOTE, block, snd);
        if (ev != NULL) {
            sounds[snd].tone = (u16)ev->value >> 8;
            sounds[snd].note = ev->value;
            RemoveSoundEvent(ev);
        }
    }
}

#define D_801101E0NoGp mMIDIRegs

/*
 * SEP mark callback: the marks embedded in the MIDI underscores form a small
 * per-sequence script (conditions on the excite level / registers, channel
 * groups muted by level, macros, queued SEPs). seq == -1 resets everything.
 * Every case breaks to the single return: per-case `return 0`s give each tail its own v0 set
 * and change the registers and cross-jumping of the shared tails.
 */
s32 SoundSeqCallback(s16 acc, s16 seq, s16 data) {
    s16 left, right;
    s32 i;
    s32 j;
    s32 val;
    u8 k;
    u8 *p;

    if (acc == -1) {
        for (i = 7, p = &mSEPQueue[7]; i >= 0; i--) {
            *p-- = 0;
        }
        for (i = 0; i < 32; i++) {
            mMarkSkip[i] = 0;
            mMarkArgsLeft[i] = 0;
            mMarkOp[i] = 0;
            mMarkOperand[i] = 0;
            mSeqChannelMute[i] = 0;
        }
        for (i = 0; i < 16; i++) {
            mSoundGroups[i].num = 0;
            mSoundGroups[i].reg = 0;
            for (j = 0; j < 16; j++) {
                mSoundGroups[i].chan[j] = 0;
                mSoundGroups[i].lo[j] = 0;
                mSoundGroups[i].hi[j] = 0;
            }
            mSoundGroups[i].state[0] = 0;
            mSoundGroups[i].state[1] = 0;
        }
        mSEPQueueCount = 0;
        return 0;
    }
    if (mMarkArgsLeft[seq] != 0) {
        switch (mMarkOp[seq]) {
        case 3:
            if (mMarkSkip[seq] == 0) {
                mSoundGroups[mMarkOperand[seq]].num = data;
            } else {
                mMarkOperand[seq] = data;
            }
            mMarkArgsLeft[seq] = 1;
            mMarkOp[seq] = 11;
            break;
        case 11:
            if (mMarkSkip[seq] == 0) {
                mSoundGroups[mMarkOperand[seq]].reg = data;
                mMarkArgsLeft[seq] = mSoundGroups[mMarkOperand[seq]].num * 3;
            } else {
                mMarkArgsLeft[seq] = mMarkOperand[seq] * 3;
            }
            mMarkOp[seq] = 4;
            break;
        case 4:
            if (mMarkSkip[seq] == 0) {
                i = (mMarkArgsLeft[seq] - 1) / 3;
                k = mMarkArgsLeft[seq] % 3;
                if (k == 0) {
                    mSoundGroups[mMarkOperand[seq]].chan[i] = data;
                } else if (k == 2) {
                    mSoundGroups[mMarkOperand[seq]].lo[i] = data;
                } else if (k == 1) {
                    mSoundGroups[mMarkOperand[seq]].hi[i] = data;
                }
            }
            if (--mMarkArgsLeft[seq] != 0) {
                break;
            }
            if (mMarkSkip[seq] == 1) {
                mMarkSkip[seq] = 0;
            }
            break;
        case 1:
            if (mMarkSkip[seq] == 0) {
                D_801101E0NoGp[mMarkOperand[seq]] = data;
            } else if (mMarkSkip[seq] == 1) {
                mMarkSkip[seq] = 0;
            }
            mMarkArgsLeft[seq]--;
            break;
        case 2:
            if (mMarkSkip[seq] == 0) {
                if (mMIDIRegs[mMarkOperand[seq]] != data) {
                    mMarkSkip[seq] = 1;
                }
            } else if (mMarkSkip[seq] == 1) {
                mMarkSkip[seq] = 0;
            }
            mMarkArgsLeft[seq]--;
            break;
        case 8:
            if (mMarkSkip[seq] == 0) {
                if (mGlobalExcite < data + 1) {
                    mMarkSkip[seq] = 1;
                }
            } else if (mMarkSkip[seq] == 1) {
                mMarkSkip[seq] = 0;
            }
            mMarkArgsLeft[seq]--;
            break;
        case 9:
            if (mMarkSkip[seq] == 0) {
                if (mGlobalExcite != data) {
                    mMarkSkip[seq] = 1;
                }
            } else if (mMarkSkip[seq] == 1) {
                mMarkSkip[seq] = 0;
            }
            mMarkArgsLeft[seq]--;
            break;
        case 10:
            if (mMarkSkip[seq] == 0) {
                if (data - 1 < mGlobalExcite) {
                    mMarkSkip[seq] = 1;
                }
            } else if (mMarkSkip[seq] == 1) {
                mMarkSkip[seq] = 0;
            }
            mMarkArgsLeft[seq]--;
            break;
        case 12:
            if (mMarkSkip[seq] == 0) {
                if (mMarkArgsLeft[seq] != 2) {
                    if (data - 1 < mMIDIRegs[mMarkOperand[seq]]) {
                        mMarkSkip[seq] = 1;
                    }
                } else {
                    mMarkOperand[seq] = data - 1;
                }
            } else if (mMarkArgsLeft[seq] == 1 && mMarkSkip[seq] == 1) {
                mMarkSkip[seq] = 0;
            }
            mMarkArgsLeft[seq]--;
            break;
        case 13:
            if (mMarkSkip[seq] == 0) {
                if (mMarkArgsLeft[seq] == 2) {
                    mMarkOperand[seq] = data - 1;
                } else if (mMIDIRegs[mMarkOperand[seq]] < data + 1) {
                    mMarkSkip[seq] = 1;
                }
            } else if (mMarkArgsLeft[seq] == 1 && mMarkSkip[seq] == 1) {
                mMarkSkip[seq] = 0;
            }
            mMarkArgsLeft[seq]--;
            break;
        case 14:
            mMarkOperand[seq] = data - 1;
            mMarkArgsLeft[seq] = 1;
            mMarkOp[seq] = 15;
            break;
        case 15:
            mMarkArgsLeft[seq] = 1;
            mMarkOp[seq] = 16;
            gMIDIMacro[mMarkOperand[seq]].count = data;
            break;
        case 16:
            gMIDIMacro[mMarkOperand[seq]].data[mMarkArgsLeft[seq] - 1] = data;
            if (gMIDIMacro[mMarkOperand[seq]].count < ++mMarkArgsLeft[seq]) {
                mMarkArgsLeft[seq] = 0;
            }
            break;
        }
        return 0;
    }
    switch (data) {
    case 0:
    case 1:
    case 2:
        mMarkArgsLeft[seq] = 1;
        mMarkOperand[seq] = 0;
        mMarkOp[seq] = data + 8;
        break;
    case 3:
        if (mMarkSkip[seq] == 0) {
            SsSepStop(acc, seq);
            break;
        }
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 4:
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 2;
        }
        break;
    case 5:
        if (mMarkSkip[seq] == 2) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 6:
        mMarkArgsLeft[seq] = 2;
        mMarkOp[seq] = 12;
        break;
    case 7:
        mMarkArgsLeft[seq] = 2;
        mMarkOp[seq] = 13;
        break;
    case 8:
        if (mMarkSkip[seq] == 0) {
            mSEPNumHigh = 1;
            break;
        }
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 11:
        mMarkArgsLeft[seq] = 1;
        mMarkOp[seq] = 14;
        break;
    case 12:
    case 13:
    case 14:
    case 15:
        if (mMarkSkip[seq] == 0) {
            mMarkMacroRunning = 1;
            for (i = 0; i < gMIDIMacro[data - 12].count; i++) {
                if (mMarkMacroRunning == 0) {
                    break;
                }
                SoundSeqCallback(acc, seq, gMIDIMacro[data - 12].data[i]);
            }
            mMarkMacroRunning = 0;
            break;
        }
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
        if (mMarkSkip[seq] == 0) {
            mMarkMacroRunning = 0;
            SsSepStop(acc, seq);
            GetVolumesFromPan(mMIDIVol, mMIDIPan, &left, &right, 1);
            SsSepSetVol(acc, mMIDIRegs[data - 16] - 1, left, right);
            SsSepPlay(acc, mMIDIRegs[data - 16] - 1, 1, 0);
            if (mSEPQueueCount != 0) {
                for (i = 0; i < mSEPQueueCount; i++) {
                    SsSepSetVol(acc, mSEPQueue[i], left, right);
                    SsSepPlay(acc, mSEPQueue[i], 1, 0);
                }
                mSEPQueueCount = 0;
            }
            break;
        }
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
        if (mMarkSkip[seq] == 0) {
            mSEPQueue[mSEPQueueCount] = mMIDIRegs[data - 24] - 1;
            mSEPQueueCount++;
            break;
        }
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
    case 47:
        mMarkArgsLeft[seq] = 1;
        mMarkOperand[seq] = data - 32;
        mMarkOp[seq] = 3;
        break;
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
    case 56:
    case 57:
    case 58:
    case 59:
    case 60:
    case 61:
    case 62:
    case 63:
        if (mMarkSkip[seq] == 0) {
            mMarkOperand[seq] = data - 48;
            if (mSoundGroups[mMarkOperand[seq]].reg == 0) {
                val = mGlobalExcite;
            } else {
                val = mMIDIRegs[mSoundGroups[mMarkOperand[seq]].reg - 1];
            }
            for (i = 0; i < mSoundGroups[mMarkOperand[seq]].num; i++) {
                if (mSoundGroups[mMarkOperand[seq]].lo[i] - 1 < val && val < mSoundGroups[mMarkOperand[seq]].hi[i] + 1) {
                    mSeqChannelMute[seq] &= ~(1 << (mSoundGroups[mMarkOperand[seq]].chan[i] - 1));
                } else {
                    mSeqChannelMute[seq] |= 1 << (mSoundGroups[mMarkOperand[seq]].chan[i] - 1);
                }
            }
            SsChannelMute(acc, seq, mSeqChannelMute[seq]);
            break;
        }
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 64:
    case 65:
    case 66:
    case 67:
    case 68:
    case 69:
    case 70:
    case 71:
    case 72:
    case 73:
    case 74:
    case 75:
    case 76:
    case 77:
    case 78:
    case 79:
        if (mMarkSkip[seq] == 0) {
            mMarkMacroRunning = 0;
            SsSepStop(acc, seq);
            GetVolumesFromPan(mMIDIVol, mMIDIPan, &left, &right, 1);
            SsSepSetVol(acc, data + (s16)(mSEPNumHigh * 16 - 64), left, right);
            SsSepPlay(acc, data + (s16)(mSEPNumHigh * 16 - 64), 1, 0);
            mSEPNumHigh = 0;
            if (mSEPQueueCount != 0) {
                for (i = 0; i < mSEPQueueCount; i++) {
                    SsSepSetVol(acc, mSEPQueue[i], left, right);
                    SsSepPlay(acc, mSEPQueue[i], 1, 0);
                }
                mSEPQueueCount = 0;
            }
            break;
        }
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 80:
    case 81:
    case 82:
    case 83:
    case 84:
    case 85:
    case 86:
    case 87:
    case 88:
    case 89:
    case 90:
    case 91:
    case 92:
    case 93:
    case 94:
    case 95:
        if (mMarkSkip[seq] == 0) {
            mSEPQueue[mSEPQueueCount] = data - 80 + mSEPNumHigh * 16;
            mSEPNumHigh = 0;
            mSEPQueueCount++;
            break;
        }
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 96:
    case 97:
    case 98:
    case 99:
    case 100:
    case 101:
    case 102:
    case 103:
        mMarkArgsLeft[seq] = 1;
        mMarkOperand[seq] = data - 96;
        mMarkOp[seq] = 1;
        break;
    case 104:
    case 105:
    case 106:
    case 107:
    case 108:
    case 109:
    case 110:
    case 111:
        if (mMarkSkip[seq] == 0) {
            if (mMIDIRegs[data - 104] < 0x7E) {
                mMIDIRegs[data - 104]++;
            }
            break;
        }
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 112:
    case 113:
    case 114:
    case 115:
    case 116:
    case 117:
    case 118:
    case 119:
        if (mMarkSkip[seq] == 0) {
            if (mMIDIRegs[data - 112] != 0) {
                mMIDIRegs[data - 112]--;
            }
            break;
        }
        if (mMarkSkip[seq] == 1) {
            mMarkSkip[seq] = 0;
        }
        break;
    case 120:
    case 121:
    case 122:
    case 123:
    case 124:
    case 125:
    case 126:
    case 127:
        mMarkArgsLeft[seq] = 1;
        mMarkOperand[seq] = data - 120;
        mMarkOp[seq] = 2;
        break;
    }
    return 0;
}

void SetMIDIRegister(s32 reg, s16 value) {
    if (value >= 0x80) {
        value = 0x7F;
    }
    if (value < 0) {
        value = 0;
    }
    mMIDIRegs[reg] = value;
}

u8 GetMIDIRegister(s32 reg) {
    return mMIDIRegs[reg];
}

void SetGlobalExcite(u8 level) {
    if (level >= 0x80) {
        level = 0x7F;
    }
    mGlobalExcite = level;
}

u8 GetGlobalExcite(void) {
    return mGlobalExcite;
}

void ClearMIDIMuteStatus(void) {
    s32 i;

    for (i = 15; i >= 0; i--) {
        mSeqChannelMute[i] = 0;
    }
}

void SetMIDIVolPan(s16 vol, s16 pan) {
    mMIDIVol = vol;
    mMIDIPan = pan;
}

void ResetMIDICallback(void) {
    SoundSeqCallback(-1, 0, 0);
}

void GetGroupMember(s32 group, s32 i, s32 *a, s32 *b, s32 *c) {
    *a = mSoundGroups[group].chan[i];
    *b = mSoundGroups[group].lo[i];
    *c = mSoundGroups[group].hi[i];
}

void SetGroupMember(s32 group, s32 i, u8 a, u8 b, s32 c) {
    mSoundGroups[group].chan[i] = a;
    mSoundGroups[group].lo[i] = b;
    mSoundGroups[group].hi[i] = c;
}

u8 GetNumGroupMembers(s32 group) {
    return mSoundGroups[group].num;
}

void PrepareXA(void) {
    u8 param;
    s32 old;

    if (mXAPrepared == 0) {
        old = CdReadyCallback((s32)iXACdReadyCB);
        if (old != (s32)iXACdReadyCB) {
            oldreadycallback = old;
        }
        param = CdlModeSpeed | CdlModeRT | CdlModeSF;
        CdControlB(CdlSetmode, &param, 0);
        iXAQueueClear();
        mXAPlaying = 0;
        mXAPaused = 0;
        mXAPrepared = 1;
    }
}

void UnprepareXA(void) {
    u8 param;

    if (mXAPrepared != 0) {
        if (mXAPlaying != 0) {
            StopXA();
        }
        CdReadyCallback(oldreadycallback);
        param = CdlModeSpeed;
        CdControlF(CdlSetmode, &param);
        mXAPrepared = 0;
    }
}

void PlayXA(s32 pos, s32 chan, s32 force, s32 arg3) {
    u8 param[2];

    if ((mXAPlaying == 0 && mXAPaused == 0) || force != 0) {
        if (mXAPlaying == 0 && mXAPaused == 0) {
            mXALength = XA_SECTORS_DEFAULT;
            param[0] = 1;
            mXAStart = pos;
            mXASectorsPlayed = 0;
            mXAChannel = param[1] = chan;
            mXAHeaderRead = 0;
            CdControlF(CdlSetfilter, param);
            iXASeek(CdlReadN, mXAStart);
        } else {
            mXAQueueTail->pos = pos;
            mXAQueueTail->chan = chan;
            mXAQueueTail->arg = arg3;
            mXAQueueTail++;
            if (mXAQueueTail > &mXAQueue[XA_QUEUE_MAX - 1]) {
                mXAQueueTail = mXAQueue;
            }
        }
    }
}

void PauseXA(void) {
    if (mXAPlaying != 0) {
        CdControlF(CdlPause, NULL);
        mXAPaused = 1;
        mXAPlaying = 0;
    }
}

void ContinueXA(void) {
    if (mXAPaused != 0) {
        iXASeek(CdlReadN, mXASectorsPlayed);
    }
}

void StopXA(void) {
    mXAPaused = 0;
    mXAPlaying = 0;
    CdControlF(CdlPause, NULL);
    SsSetSerialVol(0, 0, 0);
    iXAQueueClear();
}

s32 PlayingXA(void) {
    return mXAPlaying;
}

s32 GetXAStatus(void) {
    return mXAPrepared;
}

s32 GetXAPos(void) {
    return mXASectorsPlayed;
}

s32 CDPosToLong(CdlLOC *loc) {
    u8 m = loc->minute;
    u8 s = loc->second;
    u8 f = loc->sector;

    return ((((m >> 4) * 10 + (m & 0xF)) * 60 + ((s >> 4) * 10 + (s & 0xF))) * 75 + ((f >> 4) * 10 + (f & 0xF))) - 150;
}

CdlLOC *CDLongToPos(u32 pos, CdlLOC *loc) {
    u32 sec, frame, min;

    pos += 150;
    sec = pos / 75;
    frame = pos % 75;
    min = sec / 60;
    sec = sec % 60;
    loc->sector = ((frame / 10) << 4) + (frame % 10);
    loc->second = ((sec / 10) << 4) + (sec % 10);
    loc->minute = ((min / 10) << 4) + (min % 10);
    return loc;
}

static void iXAQueueClear(void) {
    s32 i;

    for (i = (XA_QUEUE_MAX - 1) * sizeof(XAQueue); i >= 0; i -= sizeof(XAQueue)) {
        *(s32 *)((u8 *)mXAQueue + i) = 0;
    }
    mXAQueueHead = mXAQueue;
    mXAQueueTail = mXAQueue;
}

static void iXACdReadyCB(s32 status) {
    u8 param[2];

    if (status == CdlDataReady) {
        if (mXAPlaying == 0) {
            CdControlF(CdlPause, NULL);
            return;
        }
        mXASectorsPlayed += 0x20;
        if (mXASectorsPlayed > mXALength) {
            if (mXAQueueHead->pos != 0) {
                if (CanIHaveTheCDPlease(mXAQueueHead->pos, mXAQueueHead->chan, mXAQueueHead->arg) == 0) {
                    CdControlF(CdlPause, NULL);
                    mXAPlaying = 0;
                    iXAQueueClear();
                    return;
                }
                mXALength = XA_SECTORS_DEFAULT;
                mXASectorsPlayed = 0;
                mXAHeaderRead = 0;
                mXAStart = mXAQueueHead->pos;
                param[0] = 1;
                mXAChannel = param[1] = mXAQueueHead->chan;
                CdControlF(CdlSetfilter, param);
                iXASeek(CdlReadN, mXAStart);
                mXAQueueHead->pos = 0;
                mXAQueueHead++;
                if (mXAQueueHead > &mXAQueue[XA_QUEUE_MAX - 1]) {
                    mXAQueueHead = mXAQueue;
                }
            } else {
                CdControlF(CdlPause, NULL);
                mXAPlaying = 0;
            }
        } else if (mXAHeaderRead == 0) {
            mXAHeaderRead = status;
            CdGetSector(mXASectorHeader, 0x10);
            mXALength = mXASectorHeader[mXAChannel];
        }
    } else if (status == CdlDiskError) {
        mXAErrors++;
        if (mXAErrors >= XA_MAX_ERRORS) {
            CdControlF(CdlPause, NULL);
            mXAPlaying = 0;
            iXAQueueClear();
            mXAErrors = 0;
        }
    }
}

static void iXASeek(s32 com, s32 pos) {
    CdlLOC loc;

    CDLongToPos(pos, &loc);
    mXASectorsPlayed = 0;
    mXAErrors = 0;
    CdControlF(com, (u8 *)&loc);
    mXAPaused = 0;
    mXAPlaying = 1;
}

