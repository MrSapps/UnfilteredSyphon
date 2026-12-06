#ifndef SOUND_H
#define SOUND_H

#include "common.h"
#include "gameobj.h"

/* XA speech lines (global track numbers, SysPlayXA) named so far */
enum {
    XA_NO_POWER_HINT = 0xC,
    XA_CAVE2_DONE = 0x12,
    XA_LOCKED_HINT = 0x23,
    XA_SENSORS_TRIPPED = 0x25,
    XA_SENSORS_DISABLED = 0x26,
    XA_ALARM = 0x27,
    XA_FIRST_CHARGE_PLANTED = 0x29,
    XA_ALL_CHARGES_PLANTED = 0x2A,
    XA_FIRST_MISSILE_CATALOGED = 0x2B,
    XA_ALL_MISSILES_CATALOGED = 0x2C,
    XA_RADAR_DISABLED = 0x2E,
    XA_DONT_HIT_TANKS = 0x2F,
    XA_DONT_HIT_MISSILES = 0x30,
    XA_BENTON_DOWN = 0x35,
    XA_LOCK_HINT = 0x36,
    XA_CARDKEY_HINT = 0x37,
    XA_ARAMOV_DIED = 0x41,
    XA_PHAGAN_DIED = 0x42,
    XA_MUSEUM2_DONE = 0x43,
    XA_ARAMOV_SURRENDERS = 0x45,
    XA_SPOTTED = 0x47,
    XA_MEETING_OVER = 0x49,
    XA_BOMBS_DETONATED = 0x54,
    XA_HOSTAGES_RESCUED = 0x56,
    XA_HOSTAGE_KILLED = 0x58,
    XA_CBDC_GO = 0x59, /* a CBDC agent heads for a beaconed bomb */
    XA_BOMB_TAGGED = 0x5A,
    XA_QUIP_COMM_ARRAY = 0x5D, /* quip about the comm. array */
    XA_COMM_ARRAY_HIT = 0x5E,
    XA_COMM_ARRAY_DESTROYED = 0x5F,
    XA_COMM_ARRAY_SECURED = 0x60,
    XA_MARCOS_KILLED = 0x62,
    XA_PARK_DONE = 0x63,
    XA_OBJECTIVES_INCOMPLETE = 0x64,
    XA_PLAYER_KILLED = 0x69,
    XA_LAST_BOMB_DISARMED = 0x6B,
    XA_RHOEMER_TAUNT = 0x71,
    XA_LAUNCHED_WITHOUT_CODES = 0x72,
    XA_COMPUTER_TOO_LATE = 0x73,
    XA_COMMAND_COMPUTER = 0x74,
    XA_LAUNCH_WARNING = 0x75,
    XA_SUBWAY_COMM_ARRAY_DONE = 0x78, /* also the line of the comm array's quip trigger */
    XA_SUBWAY_POWER_OFF = 0x7D,
    XA_BOMB_DETONATED = 0x82,
    XA_TERMINAL_BOMB_TAGGED = 0x87,
    XA_SUBWAY_OBJECTIVES_QUIP = 0x8B, /* line of the quip trigger that marks Rhoemer on the map */
    XA_SUBWAY2_PASSAGE_BLOWN = 0x8F,
    XA_SUBWAY2_GAS_MAINS_CLOSED = 0x92,
    XA_SUBWAY2_LEFT_EARLY = 0x97, /* left before the bomb was tagged: the bombs go off */
    XA_SUBWAY2_C4_TAKEN = 0x99,
    XA_FIRST_CACHE_TAGGED = 0x9F,
    XA_ERIKSON_HIT = 0xA1,
    XA_ERIKSON_KILLED = 0xA2,
    XA_ALL_CACHES_TAGGED = 0xA4,
    XA_WHOUSE_DONE = 0xA5,
    XA_WAREHOUSE_COLLAPSE = 0xA8,
    XA_VOICE_TEST = 0xD0,
    XA_ARAMOV_INTRO = 0x120,
    XA_SUBWAY2_DONE = 0x126,
    XA_MISSION_FAILED = 0x16C,
    XA_SUBWAY_DONE = 0x172,
};

/* Random XA pick list */
typedef struct XARandTable {
    /* 0x00 */ u32 used; /* bit n: tracks[n] already played */
    /* 0x04 */ s16 tracks[32]; /* -1 terminated */
} XARandTable;

/* Defined in sound.c */
extern s32 xaLevelStartIndex[];
s32 CanIHaveTheCDPlease(s32 pos, s16 chan, s32 arg);
void SysInitMenuSoundBank(void);
void SysSoundPlayPeriodicSong(s32 song, s32 arg1);
void SysSoundSetShootingExciteLevel(void);
s32 WhereIsThisFilePlease(char *name);
void SndSysCheckXADoneCallback(void (*done)(void));
void SoundPlayXACASAnimCB(s32 id, s32 event);
void SoundProcessThreat(GameObjectRuntime *player);
void SysInitSound(char *path, s32 arg1, void *unused2, s32 unused3);
void SysPauseSound(u8 pause);
s16 SysPlaySong(s32 type, s32 song, s32 arg2, s32 arg3);
void SysPlayWpnSnd(s32 type, s32 song, s32 src, s32 variant);
void SysPlayXA(s32 track, GameObjectRuntime *src, s32 queue);
void SysSetMusicExciteLevel(u8 level);
void SysSetSongVolPan(s32 type, s32 song, GameObjectRuntime *src, s32 newVol, s32 newPan);
s32 SysSoundGetMasterVolume(s32 which);
u8 SysSoundIsXAPlaying(void);
s32 SysSoundPlayQueuedXA(s32 msg, s32 id);
void SysSoundPlayRandXA(XARandTable *table);
void SysSoundQueueXA(s32 level, s32 index);
void SysSoundSetChaseExciteLevel(u8 level);
void SysSoundSetMasterVolume(s32 which, s32 vol);
void SysStopAllSongs(void);
void SysStopSong(s32 type, s32 song);
void SysStopSound(void);
void SysStopXA(void);

void iSndXACB(void);
void iSndExciteShootCB(void);
void SoundSetupFootsteps(void);
void iSndCalcVolPan(s32 type, s32 song, GameObjectRuntime *src, VECTOR *pos, s16 *volOut, s16 *panOut);
u8 SysSoundIsXAQueued(void);

#endif /* SOUND_H */
