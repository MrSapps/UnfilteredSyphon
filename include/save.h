#ifndef SAVE_H
#define SAVE_H

#include "common.h"
#include "weapon.h"
#include "level.h"

/* Per-weapon inventory entry; slot 0 is not written to the memory card */
typedef struct WeaponSlot {
    /* 0x00 */ u8 data[4];
} WeaponSlot;

/* Memory card save block (gSaveData) */
typedef struct SaveData {
    /* 0x00 */ u16 health;
    /* 0x02 */ u16 armor;
    /* 0x04 */ u8 level : 8;
    /* 0x05 */ u8 weapon : 8;
    /* 0x06 */ u8 radar : 1;
    u8 flightControls : 1;
    u8 highestLevel : 5;
    /* 0x07 */ u8 ambient;
    /* 0x08 */ u8 volume[3];
    /* 0x0B */ u8 joyMap[8];
    /* 0x13 */ u8 pad13;
    /* 0x14 */ u32 weaponsAvailable;
    /* 0x18 */ WeaponSlot weapons[WEAPON_COUNT - 1];
    /* 0x7C */ u16 screenX; /* POSITION: the screen adjust option */
    /* 0x7E */ u16 screenY;
    /* 0x80 */ u8 unused80[0x78]; /* never written (zero .bss), covered by the checksums */
    /* 0xF8 */ u32 xorSum;
    /* 0xFC */ u32 sum;
} SaveData; /* size 0x100 */

/* Defined in save.c */
void SaveInternalTimer(s32 timer);
void SaveObjectivesNTimersClear(void);
void SavePrepareMemoryCardSave(void);
void SaveReturnToSOL(void);
s32 SaveCreateContinue(void);
void SaveGetDataBuffer(SaveData **buf, s32 *size);
u8 SaveIsPlayerVirginal(void);
s32 SaveMemoryCardLoaded(void);
void SaveObjectivesNTimersReinit(LevelObjectives *objectives, s32 *timer);
s32 SavePlayerPreserve(void);
s32 SavePlayerRestore(void);
s32 SaveRestoreContinue(void);
extern u8 gContinueLevel;

void SaveStoreContinue(void);

#endif /* SAVE_H */
