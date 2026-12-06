#ifndef SNDDRV_H
#define SNDDRV_H

#include "common.h"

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

/* Defined in snddrv.c */
u8 GetGlobalExcite(void);
void PauseMusicUnderscore(s32 pause);
s32 PlayingXA(void);
void ReverbOff(void);
void ReverbOn(void);
void SetGlobalExcite(u8 level);
void SetMasterVolume(s32 which, s16 vol);
void SetStereoMode(); /* (s16 mode) 1: stereo, else mono; old-style: sound.c passes an unextended int */
s16 SoundRegisterVABComplete(void);
void StopMusicUnderscore(void);
void StopXA(void);
void UnprepareXA(void);
s32 CDPosToLong(CdlLOC *loc);
s16 GetSoundNote(SoundBlock *block, s16 snd, s16 which);
s16 GetSoundVol(SoundBlock *block, s16 snd, s16 which);
void PauseAllLoops(s32 pause);
s32 PlayXADirect(XABlock *xa, s16 track, s16 vol, s16 pan, s16 allowCue, s32 arg5);
void PrepareMovieSound(void);
void ReleaseMIDI(MIDIDesc *midi);
void ReleaseOneSoundBlock(SoundBlock *block);
void ReleaseXA(XABlock *xa);
void SetMIDIRegister(s32 reg, s16 value);
void SetSoundNote(SoundBlock *block, s16 snd, s16 note, s16 time, s16 mode);
void SetSoundPan(SoundBlock *block, s16 snd, s16 pan, s16 dir, s16 time);
void SetSoundVol(SoundBlock *block, s16 snd, s16 vol, s16 time, s16 mode);
void SetupAllLoaded(s16 revType, s16 revDepth);
s32 SetupSound(s32 hasCD);
s32 SoundRegisterMIDI(MIDIDesc *midi);
SoundBlock *SoundRegisterVAB(SoundBlock *vh, u8 *vb);
XABlock *SoundRegisterXA(XABlock *xa);
void StopAllSoundsInBlock(SoundBlock *block);
void StopSound(SoundBlock *block, s16 snd);

SoundBlock *FindSoundBlockByID(s32 id);
SoundBlock *SoundRegisterVABPartly(SoundBlock *vh, u8 *vb, s32 size);
void ReleaseAllSoundBlocks(void);
void ClearMIDIMuteStatus(void);
s32 SoundSeqCallback(s16 acc, s16 seq, s16 data);
CdlLOC *CDLongToPos(u32 pos, CdlLOC *loc);
s16 AddPan(s16 pan, s16 add);
s32 GetXAPos(void);
MIDIDesc *FindMIDIDesc(s32 id);
SoundBlock *FindSoundBlockByNum(s32 num);
void ReverbSet(s16 type, s16 depth);
void SetLoopingVolume(SoundEntry *s, s16 vol, s16 pan);
s16 GetPanChange(s16 flags, s16 from, s16 to);
void ResetMIDICallback(void);
void PlayXA(s32 pos, s32 chan, s32 force, s32 arg3);
void PrepareXA(void);
void AdjustRunningMusicVol(void);
s32 FindMIDIByID(s16 id);
s32 NextFreeMIDI(void);
void GetVolumesFromPan(s16 vol, s16 pan, s16 *left, s16 *right, s16 which);
void SetMIDIVolPan(s16 vol, s16 pan);
XABlock *FindXAByID(s32 id);
s32 NextFreeXA(void);
void KillAllEventsForSound(SoundBlock *block, s16 snd);
void GetVoiceVolume(SoundBlock *block, s16 prog, s16 tone, s16 vol, s16 pan, s16 *left, s16 *right);
s16 GetVoiceFromField(s32 field, s16 n);

SoundEvent *GetUnusedEvent(void);
SoundEvent *FindSoundEvent(s16 kind, SoundBlock *block, s16 id);
SoundEvent *NewSoundEvent(s16 kind, SoundBlock *block, s16 id);
SoundEvent *RemoveSoundEvent(SoundEvent *ev);
void PlayMusicUnderscoreVolPan(SoundBlock *block, s16 snd, s16 vol, s16 pan);

#endif /* SNDDRV_H */
