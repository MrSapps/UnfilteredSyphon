#include "common.h"
#include "game.h"
#include "gameobj.h"
#include "gobj.h"
#include "interface.h"
#include "joystick.h"
#include "weapon.h"
#include "save.h"
#include "main.h"

/* .sdata */
static u8 mUnused8010FD1C = 0; /* unreferenced (save.c's because the next byte is) */
u8 gContinueLevel = 0;         /* nonzero once a continue point has been stored */

/* Per-weapon inventory entry; slot 0 is not written to the memory card */
typedef struct WeaponSlot {
    /* 0x00 */ u8 data[4];
} WeaponSlot;

#define WEAPON_SLOTS 26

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
    /* 0x13 */ u8 unk13;
    /* 0x14 */ u32 weaponsAvailable;
    /* 0x18 */ WeaponSlot weapons[WEAPON_SLOTS - 1];
    /* 0x7C */ u16 screenX; /* POSITION: the screen adjust option */
    /* 0x7E */ u16 screenY;
    /* 0x80 */ u8 unk80[0x78];
    /* 0xF8 */ u32 xorSum;
    /* 0xFC */ u32 sum;
} SaveData; /* size 0x100 */

/* Per-object state stored with a continue point */
typedef struct ContinueObject {
    /* 0x00 */ s16 id;
    /* 0x02 */ s16 data0;
    /* 0x04 */ s32 data1;
} ContinueObject;

#define CONTINUE_OBJECTS_MAX 0x82
#define SAVE_NO_COUNTDOWN 0x7FFFFFFF

/* LevelObjectives (level.h) seen as its six bit words; level.h's prototypes of
 * SaveObjectivesNTimersReinit/SaveCreateContinue disagree with this file. */
typedef struct SaveObjectives {
    /* 0x00 */ u8 unk00[0x10];
    /* 0x10 */ u32 bits[6]; /* completed, unk14, unk18, unk1C, unk20, unk24 */
} SaveObjectives;

extern SaveObjectives *gObjectives;

/* Continue point (gContinueData) */
typedef struct ContinueData {
    /* 0x000 */ u8 sector;
    /* 0x002 */ s16 objCount;
    /* 0x004 */ s16 savedObjCount;
    /* 0x006 */ s16 generatorCount;
    /* 0x008 */ s32 weapon;
    /* 0x00C */ u32 weaponsAvailable;
    /* 0x010 */ WeaponSlot weapons[WEAPON_SLOTS];
    /* 0x078 */ u32 objectives[6];
    /* 0x090 */ s32 countdown;
    /* 0x094 */ s32 internalTimer;
    /* 0x098 */ s32 exeTick;
    /* 0x09C */ s32 orient[3];
    /* 0x0A8 */ s32 unkA8;
    /* 0x0AC */ s32 position[4]; /* x, y, z, sector for TerrainZoomAndOrient */
    /* 0x0BC */ u16 health;
    /* 0x0BE */ u16 armor;
    /* 0x0C0 */ u16 generators[100];
    /* 0x188 */ u32 objAlive[20];
    /* 0x1D8 */ ContinueObject objects[CONTINUE_OBJECTS_MAX];
    /* 0x5E8 */ u8 weaponInfo[0xF0];
    /* 0x6D8 */ s32 levelData[1];
} ContinueData;

/* Player state at the start of the level */
typedef struct PlayerSave {
    /* 0x00 */ s32 weapon;
    /* 0x04 */ u32 weaponsAvailable;
    /* 0x08 */ WeaponSlot weapons[WEAPON_SLOTS];
    /* 0x70 */ u16 health;
    /* 0x72 */ u16 armor;
} PlayerSave;

/* Weapon table entry (0x20 bytes) */
typedef struct WeaponDesc {
    /* 0x00 */ u32 unk0 : 3;
    u32 cas : 3;
    /* 0x04 */ u8 unk04[0x1C];
} WeaponDesc;

/* gameObjectsInfo[] entry seen through its flags word at 0x24 */
typedef struct GameObjectWeaponInfo {
    /* 0x00 */ u8 unk00[0x24];
    /* 0x24 */ u32 weapon : 8;
    u32 unk24 : 4;
    u32 kind : 2;
} GameObjectWeaponInfo;

#define GOBJ_WEAPON_INFO(id) ((GameObjectWeaponInfo *)&gameObjectsInfo[id])

/* system.h's SysInfo; that header's gContinueLevel[] clashes with the definition here */
typedef struct SysInfo {
    /* 0x00 */ s16 level;
} SysInfo;

/* .bss */
static SaveData mSaveData;     /* gSaveData */
static ContinueData mContinueData; /* gContinueData */
extern PlayerSave mSOLState;
extern SysInfo gSysInfo;
extern WeaponSlot gWeaponState[WEAPON_SLOTS];
extern WeaponDesc D_80105F58[];
extern GameObjectRuntime *gObjPlayer;
extern u32 gWeaponsAvailable[];
extern s32 gPlayerOffset;
extern s32 gAmbientLight;
/* libgs screen offset */
typedef struct _GsPOSITION {
    u16 offx, offy;
} _GsPOSITION;
extern _GsPOSITION POSITION;

static const s32 mSaveUnitScale[4] = { 1, 1, 1, 0 }; /* starts every game TU's .rdata */

void InterfaceCountdownAbort(void);
void EGSDisplayQueueInterrupt(void (*fn)(void), s32 arg1, s32 arg2);
void WeaponSelect(GameObjectRuntime *obj, s32 weapon, s32 arg2);
void WeaponReplace(GameObjectRuntime *obj);
void PlayerCASInit(GameObjectRuntime *obj, s32 cas);
void JoystickSetFlightControls(s32 on);
s32 SysSoundGetMasterVolume(s32 channel);
void SysSoundSetMasterVolume(s32 channel, s32 vol);
void SysChangeLevel(u32 level);

void SaveObjectivesNTimersClear(void) {
    mContinueData.objectives[0] = 0;
    mContinueData.objectives[1] = 0;
    mContinueData.objectives[2] = 0;
    mContinueData.objectives[3] = 0;
    mContinueData.objectives[4] = 0;
    mContinueData.objectives[5] = 0;
    mContinueData.countdown = SAVE_NO_COUNTDOWN;
    mContinueData.internalTimer = 0;
}

void SaveObjectivesNTimersReinit(SaveObjectives *objectives, s32 *timer) {
    gObjectives = objectives;
    if (objectives != NULL) {
        objectives->bits[0] = mContinueData.objectives[0];
        objectives->bits[1] = mContinueData.objectives[1];
        objectives->bits[2] = mContinueData.objectives[2];
        objectives->bits[3] = mContinueData.objectives[3];
        objectives->bits[4] = mContinueData.objectives[4];
        objectives->bits[5] = mContinueData.objectives[5];
    }
    if (mContinueData.countdown == 0) {
        InterfaceCountdownAbort();
    } else if (mContinueData.countdown != SAVE_NO_COUNTDOWN) {
        InterfaceCountdownReset(mContinueData.countdown);
    }
    if (timer != NULL) {
        *timer = mContinueData.internalTimer;
    }
}

void SaveInternalTimer(s32 timer) {
    mContinueData.internalTimer = timer;
}

void SaveReturnToSOL(void) {
    s32 i;

    mContinueData.health = mSOLState.health;
    mContinueData.armor = mSOLState.armor;
    mContinueData.weapon = mSOLState.weapon;
    mContinueData.weaponsAvailable = mSOLState.weaponsAvailable;
    for (i = 0; i < WEAPON_SLOTS; i++) {
        mContinueData.weapons[i] = mSOLState.weapons[i];
    }
}

s32 SavePlayerPreserve(void) {
    s32 i;

    if (mSaveData.level != gSysInfo.level) {
        mSaveData.level = gSysInfo.level;
        if (mSaveData.highestLevel < mSaveData.level) {
            mSaveData.highestLevel = mSaveData.level;
        }
        mSOLState.health = gObjPlayer->healthInfo->health;
        mSOLState.armor = gObjPlayer->healthInfo->armor;
        mSOLState.weapon = gCurrentWeapon;
        mSOLState.weaponsAvailable = gWeaponsAvailable[0];
        for (i = 0; i < WEAPON_SLOTS; i++) {
            mSOLState.weapons[i] = gWeaponState[i];
        }
    }
    mContinueData.health = gObjPlayer->healthInfo->health;
    mContinueData.armor = gObjPlayer->healthInfo->armor;
    mContinueData.weapon = gCurrentWeapon;
    mContinueData.weaponsAvailable = gWeaponsAvailable[0];
    for (i = 0; i < WEAPON_SLOTS; i++) {
        mContinueData.weapons[i] = gWeaponState[i];
    }
    return 1;
}

s32 SavePlayerRestore(void) {
    s32 i;

    gObjPlayer->healthInfo->health = mContinueData.health;
    gObjPlayer->healthInfo->armor = mContinueData.armor;
    gWeaponsAvailable[0] = mContinueData.weaponsAvailable;
    for (i = 0; i < WEAPON_SLOTS; i++) {
        gWeaponState[i] = mContinueData.weapons[i];
    }
    WeaponSelect(gObjPlayer, mContinueData.weapon, 1);
    WeaponReplace(gObjPlayer);
    /* the player's CAS comes from the weapon of the object it is linked to */
    PlayerCASInit(gObjPlayer,
                  D_80105F58[gObjPlayer->id != gPlayerOffset
                                 ? (GOBJ_WEAPON_INFO(gObjPlayer->id)->weapon
                                        ?: (GOBJ_WEAPON_INFO(gObjPlayer->id)->kind == 1   ? 0x13
                                            : GOBJ_WEAPON_INFO(gObjPlayer->id)->kind == 2 ? 0x14
                                                                                                 : 0))
                                 : gCurrentWeapon]
                      .cas);
    InterfaceWeaponChange();
    return 1;
}

#define SAVE_OBJECT_MAX 0x280
#define SAVE_GENERATOR_MAX 100

/* Bit n of a bit array that may start at any byte (the code allows for an unaligned base). */
#define BITARRAY_SET(base, n)                               \
    {                                                       \
        u8 *p_ = (u8 *)(base);                              \
        s32 b_ = (n);                                       \
        s32 w_;                                             \
        u32 m_;                                             \
        if ((u32)p_ & 3) {                                  \
            b_ = (n) + ((u32)p_ & 3) * 8;                   \
            p_ = (u8 *)((u32)p_ & ~3);                      \
        }                                                   \
        w_ = b_ >> 5;                                       \
        m_ = 1 << (b_ & 0x1F);                              \
        ((u32 *)p_)[w_] |= m_;                              \
    }
#define BITARRAY_CLEAR(base, n)                             \
    {                                                       \
        u8 *p_ = (u8 *)(base);                              \
        s32 b_ = (n);                                       \
        s32 w_;                                             \
        u32 m_;                                             \
        if ((u32)p_ & 3) {                                  \
            b_ = (n) + ((u32)p_ & 3) * 8;                   \
            p_ = (u8 *)((u32)p_ & ~3);                      \
        }                                                   \
        w_ = b_ >> 5;                                       \
        m_ = 1 << (b_ & 0x1F);                              \
        ((u32 *)p_)[w_] &= ~m_;                             \
    }

typedef struct LevData {
    /* 0x00 */ u8 unk00[0x7C];
    /* 0x7C */ s32 sector;
} LevData;

extern u8 gMissionFailed;
extern s16 gGabeSector;
extern LevData *gLevData;
extern s32 gNPCGeneratorCount;
extern u16 *generatorInfo; /* 0x10-byte records, id first */
extern s32 gSaveLevelData[1];
extern s32 gExeTick;

s32 FriendlyGobjGetReferenceY(GameObjectRuntime *obj, s32 arg1);
void WeaponGetSaveInfo(u8 *out);
void SysPostMessage(u8 id, u8 priority, s32 from, s32 to, s32 d0, s32 d1, s32 d2, s32 d3);
void TerrainZoomAndOrient(s32 *pos, s32 *orient, s32 sector);
void GameCameraRequestCutToBehind(void);
void WeaponRestoreSaveInfo(u8 *in);

void SaveStoreContinue(void);

s32 SaveCreateContinue(void) {
    EGSDisplayQueueInterrupt(SaveStoreContinue, 2, 0xE0C00000);
    return 1;
}

/* Store the continue point (run from the display interrupt queue). */
void SaveStoreContinue(void) {
    s16 saved = 0;
    s32 i;
    GameObjectRuntime *obj;
    ContinueObject *entry;

    if (gMissionFailed || gObjPlayer->healthInfo->health <= 0) {
        return;
    }
    SavePlayerPreserve();
#line 310
    ASSERT(gLevelGameObjCount < SAVE_OBJECT_MAX);
#line 311
    ASSERT(gNPCGeneratorCount < SAVE_GENERATOR_MAX);
    gLevData->sector = mContinueData.sector = gGabeSector;
    mContinueData.orient[0] = gObjPlayer->anim->frame->m[0][2];
    mContinueData.orient[1] = gObjPlayer->anim->frame->m[1][2];
    mContinueData.orient[2] = gObjPlayer->anim->frame->m[2][2];
    mContinueData.orient[1] = -mContinueData.orient[1];
    *(VECTOR32 *)mContinueData.position = gObjPlayer->move->pos;
    mContinueData.position[1] = FriendlyGobjGetReferenceY(gObjPlayer, 1) + 0x69;
#line 325
    ASSERT(gObjectives != NULL);
    mContinueData.objectives[0] = gObjectives->bits[0];
    mContinueData.objectives[1] = gObjectives->bits[1];
    mContinueData.objectives[2] = gObjectives->bits[2];
    mContinueData.objectives[3] = gObjectives->bits[3];
    mContinueData.objectives[4] = gObjectives->bits[4];
    mContinueData.objectives[5] = gObjectives->bits[5];
    mContinueData.countdown = InterfaceCountdownGet();
    mContinueData.objects[0].id = -1;
    mContinueData.objects[0].data0 = 0;
    mContinueData.objects[0].data1 = 0;
    mContinueData.exeTick = gExeTick;
    for (i = 0; i < gLevelGameObjCount; i++) {
        obj = gameObjectsInfo[i].runtime;
        entry = &mContinueData.objects[saved];
#line 350
        ASSERT(saved < CONTINUE_OBJECTS_MAX);
        if (obj != NULL) {
            if (obj->healthInfo->health > 0) {
                BITARRAY_SET(mContinueData.objAlive, i);
            } else {
                BITARRAY_CLEAR(mContinueData.objAlive, i);
            }
        }
        SysPostMessage(SYS_MSG_OBJ_SAVE, SYS_MSG_IMMEDIATE, SYS_MSG_LEVEL, i, (s32)&entry->data1, (s32)&entry->data0, 0, 0);
        if (entry->data0 != 0 || entry->data1 != 0) {
            saved++;
            entry->id = i;
            entry = &mContinueData.objects[saved];
            entry->data0 = 0;
            entry->data1 = 0;
        }
    }
    for (i = saved; i < CONTINUE_OBJECTS_MAX && mContinueData.objects[i].id != -1; i++) {
        mContinueData.objects[i].id = -1;
    }
    for (i = 0; i < gNPCGeneratorCount; i++) {
        mContinueData.generators[i] = generatorInfo[i * 8];
    }
    WeaponGetSaveInfo(mContinueData.weaponInfo);
    mContinueData.savedObjCount = saved;
    mContinueData.objCount = gLevelGameObjCount;
    mContinueData.generatorCount = gNPCGeneratorCount;
    for (i = 0; i <= 0; i++) {
        mContinueData.levelData[i] = gSaveLevelData[i];
    }
    gContinueLevel = 1;
}


/* Bit n of a bit array that may start at any byte (see BITARRAY_SET). */
static inline u32 BitArrayTest(void *base, s32 n) {
    u8 *p = base;
    s32 b = n;
    s32 w;
    u32 m;

    if ((u32)p & 3) {
        b = n + ((u32)p & 3) * 8;
        p = (u8 *)((u32)p & ~3);
    }
    w = b >> 5;
    m = 1 << (b & 0x1F);
    return ((u32 *)p)[w] & m;
}

s32 SaveRestoreContinue(void) {
    s32 saved = 0;
    s32 dummy = 0;
    s32 i;
    GameObjectRuntime *obj;
    ContinueObject *entry;

    if (!gContinueLevel) {
        return 0;
    }
    SavePlayerRestore();
#line 466
    ASSERT(mContinueData.objCount == gLevelGameObjCount);
#line 467
    ASSERT(mContinueData.generatorCount == gNPCGeneratorCount);
    gGabeSector = gLevData->sector = mContinueData.sector;
    TerrainZoomAndOrient(mContinueData.position, mContinueData.orient, mContinueData.sector);
    GameCameraRequestCutToBehind();
    WeaponRestoreSaveInfo(mContinueData.weaponInfo);
    gExeTick = mContinueData.exeTick;
    for (i = 0; i < gLevelGameObjCount; i++) {
        obj = gameObjectsInfo[i].runtime;
        if (obj != NULL) {
            if (!BitArrayTest(mContinueData.objAlive, i)) {
                obj->healthInfo->health = -1;
            }
        }
        entry = &mContinueData.objects[saved];
        if (entry->id == i) {
#line 500
            ASSERT(saved < mContinueData.savedObjCount);
            SysPostMessage(SYS_MSG_OBJ_RESTORE, SYS_MSG_IMMEDIATE, SYS_MSG_LEVEL, entry->id, (s32)&entry->data1, (s32)&entry->data0, 0, 0);
            saved++;
        } else {
            SysPostMessage(SYS_MSG_OBJ_RESTORE, SYS_MSG_IMMEDIATE, SYS_MSG_LEVEL, i, (s32)&dummy, (s32)&dummy, 0, 0);
        }
    }
    for (i = 0; i < gNPCGeneratorCount; i++) {
        generatorInfo[i * 8] = mContinueData.generators[i];
    }
    for (i = 0; i <= 0; i++) {
        gSaveLevelData[i] = mContinueData.levelData[i];
    }
    return 1;
}

void SavePrepareMemoryCardSave(void) {
    u32 xorSum = 0;
    u32 sum = 0;
    s32 i;
    u32 *p;

    for (i = 0; i < 8; i++) {
        mSaveData.joyMap[i] = gJoyMap[i];
    }
    mSaveData.weaponsAvailable = mContinueData.weaponsAvailable;
    for (i = 0; i < WEAPON_SLOTS - 1; i++) {
        mSaveData.weapons[i] = mContinueData.weapons[i + 1];
    }
    mSaveData.health = mContinueData.health;
    mSaveData.armor = mContinueData.armor;
    mSaveData.weapon = mContinueData.weapon;
    mSaveData.flightControls = JoystickGetFlightControls() != 0;
    mSaveData.radar = InterfaceRadarIsOn() != 0;
    mSaveData.ambient = gAmbientLight;
    mSaveData.volume[0] = SysSoundGetMasterVolume(0);
    mSaveData.volume[1] = SysSoundGetMasterVolume(1);
    mSaveData.volume[2] = SysSoundGetMasterVolume(2);
    mSaveData.level = gSysInfo.level;
    if (mSaveData.highestLevel < mSaveData.level) {
        mSaveData.highestLevel = mSaveData.level;
    }
    mSaveData.screenX = POSITION.offx;
    mSaveData.screenY = POSITION.offy;
    for (p = (u32 *)&mSaveData; p < &mSaveData.xorSum; p++) {
        sum += *p;
        xorSum ^= *p;
    }
    mSaveData.xorSum = xorSum;
    mSaveData.sum = sum;
}

void SaveGetDataBuffer(SaveData **buf, s32 *size) {
    *buf = &mSaveData;
    *size = sizeof(SaveData);
}

s32 SaveMemoryCardLoaded(void) {
    u32 sum = 0;
    u32 xorSum = 0;
    s32 i;
    u32 *p;

    for (p = (u32 *)&mSaveData; p < &mSaveData.xorSum; p++) {
        sum += *p;
        xorSum ^= *p;
    }
    if (mSaveData.xorSum != xorSum) {
        return 0;
    }
    if (mSaveData.sum != sum) {
        return 0;
    }
    mContinueData.weapon = mSaveData.weapon;
    mContinueData.weaponsAvailable = mSaveData.weaponsAvailable;
    for (i = 0; i < WEAPON_SLOTS - 1; i++) {
        mContinueData.weapons[i + 1] = mSaveData.weapons[i];
    }
    mContinueData.health = mSaveData.health;
    mContinueData.armor = mSaveData.armor;
    for (i = 0; i < 8; i++) {
        gJoyMap[i] = mSaveData.joyMap[i];
    }
    JoystickSetFlightControls(mSaveData.flightControls);
    gAmbientLight = (mSaveData.ambient << 16) + (mSaveData.ambient << 8) + mSaveData.ambient;
    SysSoundSetMasterVolume(0, mSaveData.volume[0]);
    SysSoundSetMasterVolume(1, mSaveData.volume[1]);
    SysSoundSetMasterVolume(2, mSaveData.volume[2]);
    POSITION.offx = mSaveData.screenX;
    POSITION.offy = mSaveData.screenY;
    SysChangeLevel(mSaveData.level);
    return 1;
}

s32 SaveGetHighestLevel(void) {
    if (mSaveData.highestLevel < gSysInfo.level) {
        mSaveData.highestLevel = gSysInfo.level;
    }
    return mSaveData.highestLevel;
}

s32 SaveIsPlayerVirginal(void) {
    return mContinueData.weapon == 0;
}


