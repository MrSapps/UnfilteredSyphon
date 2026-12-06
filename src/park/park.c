/* Washington Park: the level hooks of park.ovl. */
#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "level.h"
#include "system.h"
#include "egsdisp.h"
#include "interface.h"
#include "joystick.h"
#include "npc.h"
#include "particle.h"
#include "sound.h"
#include "strings.h"

/* Object types */
#define TYPE_TERRORIST 0x01   /* enemy NPC; one holds a CBDC agent hostage */
#define TYPE_COMM_ARRAY 0x04  /* terrorist comm. array */
#define TYPE_EOL_TRIGGER 0x0E /* Freedom Memorial: end of level */
#define TYPE_CBDC GOBJ_TYPE_COP /* CBDC agent (strike team) */

/* Objectives */
enum {
    OBJ_DISARM_BOMBS,
    OBJ_RESCUE_HOSTAGES,
    OBJ_SECURE_COMM_ARRAY,
    OBJ_KILL_MARCOS,
    OBJ_FREEDOM_MEMORIAL
};
/* Mission parameters */
enum {
    PARAM_STRIKE_TEAM,
    PARAM_BOMBS_UNDAMAGED,
    PARAM_BOMB_TIMER,
    PARAM_COMM_ARRAY
};
#define OBJ_BIT(n) (1 << (n))

/* LevelMissionFailed(): what failed */
#define FAILED_PARAM 0
#define FAILED_OBJECTIVE 1

/* XA speech */
#define XA_BOMBS_DETONATED 0x54
#define XA_HOSTAGES_RESCUED 0x56
#define XA_HOSTAGE_KILLED 0x58
#define XA_CBDC_GO 0x59 /* a CBDC agent heads for a beaconed bomb */
#define XA_BOMB_DISARMED 0x5A
#define XA_QUIP_COMM_ARRAY 0x5D /* quip about the comm. array */
#define XA_COMM_ARRAY_HIT 0x5E
#define XA_COMM_ARRAY_DESTROYED 0x5F
#define XA_COMM_ARRAY_SECURED 0x60
#define XA_MARCOS_KILLED 0x62
#define XA_PARK_DONE 0x63
#define XA_PARK_INCOMPLETE 0x64
#define XA_LAST_BOMB_DISARMED 0x6B
#define XA_BOMB_DESTROYED 0x82

/* Game object flags */
#define GOBJ_FLAG0_USED 0x20    /* flags0: used (bomb beaconed by the player) */
#define GOBJ_FLAG1_DEFUSED 0x80 /* flags1 of a bomb: disarmed by the CBDC */
#define GOBJ_FLAG23_INACTIVE 2
#define GOBJ_FLAG23_DISABLE_OFFSCREEN 8
#define GOBJ_NPC_STATE_NPC 2 /* GameObjectRuntime.unk20[2] of a live NPC */
/* the runtime's first word: flags0 | flags1 << 8 | id << 16 */
#define GOBJ_FLAGS_WORD(rt) (*(u32 *)(rt))

#define LEVEL_MODE_RESTART 3
#define USE_KIND_COMPUTER 1
#define CAS_ACTION_RADIO 0x5B
#define CATEGORY_NPC 2 /* ObjectMatchToRefIDByCatID */
#define SONG_PARK 0x16
#define SONG_PARK_PERIODIC 0x17
#define DMGFX_DEFAULT 11
#define BOMB_SECONDS 1200
#define NAME_MSG_MARCOS 0xB

#define GOBJ_IS_TYPE(id, t) ((id) != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == (t))

/* Mission briefing shown while the level loads (init.ovl reads it through gBriefings). */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **text;
} Briefing;

typedef struct FogScrimColor {
    u8 r, g, b, code; /* code 0x3A: POLY_G4 */
} FogScrimColor;

typedef struct FogScrimQuad {
    u8 v[4]; /* vertex indices */
} FogScrimQuad;

/* Fog scrim mesh handed to EGSDisplayRegisterFogScrim (egsdisp.c's EGSFogInfo). */
typedef struct FogScrim {
    /* 0x00 */ SVECTOR *verts;
    /* 0x04 */ FogScrimColor *colors;
    /* 0x08 */ FogScrimQuad *quads;
    /* 0x0C */ s16 quadCount;
    /* 0x0E */ s16 vertCount;
    /* 0x10 */ s32 abr;    /* semi-transparency mode, 4: no scrim tile */
    /* 0x14 */ u8 r, g, b; /* scrim tile colour */
} FogScrim;

/* First .rdata word of every level overlay; being 0 it doubles as "". */

static char *mParkBriefingText[2] = {
    "INCOMING FROM BENTON:\n\nYour new orders are to find the viral bombs in Washington Park, set "
    "beacons on them, and then protect the CBDC when they come to disarm them.  Your primary "
    "objective remains eliminating Rhoemer's team.  Rhoemer is nowhere to be found, but Girdeux is "
    "nearby, probably guarding the final bomb.  \n",
    "Intel indicates there may be other key terrorists in the park as well.  Eliminate any you "
    "encounter.  According to our CBDC contact, the viral bombs in the park are set to detonate "
    "within the hour, so speed is essential.",
};
Briefing parkBriefings = {
    {"Washington DC", "Washington Park", "08:24 00:45\n"}, 2, mParkBriefingText,
};
static char *mObjectiveTexts[5] = {
    (char *)mEmptyString, /* replaced by mBombsObjectiveText */
    "Rescue CBDC hostages",
    "Secure terrorist comm. array",
    "Eliminate trigger man Marcos",
    "Reach Freedom Memorial",
};
static char *mParamTexts[4] = {
    "Do not kill any member of the strike team",
    "Do not damage any bomb",
    "All bombs must be defused in under 20 minutes",
    "Do not damage the comm. array",
};
static char *mBombsObjectiveFmt = "Locate and disarm %d%s viral bomb%s";
static char *mThemStr = "them"; /* spare %s argument of mBombsObjectiveFmt */
static char *mItStr = "it";
static char *mBombsLeftFmt = "%d Bomb%s Remaining";
static char *mCommArrayDamagedStr = "Communications array damaged";
static char *mMarcosStr = "Marcos";
/* psylink padded the odd-sized .rdata with a garbage byte; reproduced as data */
static const char mRdataPadding = 0x8F;
LevelObjectives parkObjectives = {5, mObjectiveTexts, 4, mParamTexts};
static SVECTOR mFogScrimVerts[121] = {
    {-34, -4095, 60, 0}, {489, -3809, -1423, 0}, {422, -2940, -2820, 0}, {-124, -1620, -3760, 0},
    {-867, -51, -4003, 0}, {-1452, 1529, -3513, 0}, {-1567, 2874, -2464, 0}, {-1055, 3776, -1187, 0},
    {34, 4095, -60, 0}, {-78, -3805, -1512, 0}, {-638, -2931, -2788, 0}, {-1478, -1605, -3467, 0},
    {-2250, -31, -3423, 0}, {-2609, 1549, -2753, 0}, {-2331, 2891, -1728, 0}, {-1389, 3786, -720, 0},
    {-639, -3799, -1390, 0}, {-1615, -2917, -2379, 0}, {-2635, -1584, -2707, 0}, {-3331, -6, -2384, 0},
    {-3416, 1573, -1627, 0}, {-2781, 2909, -769, 0}, {-1533, 3795, -165, 0}, {-1118, -3790, -1076, 0},
    {-2379, -2900, -1644, 0}, {-3442, -1561, -1581, 0}, {-3966, 19, -1027, 0}, {-3763, 1595, -285, 0},
    {-2854, 2925, 289, 0}, {-1467, 3803, 405, 0}, {-1452, -3780, -609, 0}, {-2829, -2882, -684, 0},
    {-3789, -1538, -239, 0}, {-4069, 42, 469, 0}, {-3603, 1614, 1090, 0}, {-2541, 2937, 1302, 0},
    {-1200, 3808, 912, 0}, {-1596, -3771, -54, 0}, {-2902, -2866, 373, 0}, {-3630, -1519, 1136, 0},
    {-3627, 59, 1902, 0}, {-2960, 1626, 2316, 0}, {-1884, 2944, 2134, 0}, {-769, 3810, 1291, 0},
    {-1530, -3763, 516, 0}, {-2589, -2854, 1387, 0}, {-2986, -1507, 2362, 0}, {-2699, 68, 3079, 0},
    {-1918, 1631, 3230, 0}, {-974, 2944, 2674, 0}, {-230, 3808, 1488, 0}, {-1262, -3758, 1023, 0},
    {-1933, -2847, 2219, 0}, {-1944, -1502, 3276, 0}, {-1410, 68, 3844, 0}, {-617, 1627, 3706, 0},
    {73, 2938, 2851, 0}, {343, 3803, 1478, 0}, {-832, -3756, 1402, 0}, {-1022, -2847, 2759, 0},
    {-643, -1506, 3752, 0}, {69, 60, 4094, 0}, {768, 1615, 3682, 0}, {1111, 2926, 2640, 0},
    {876, 3796, 1263, 0}, {-293, -3758, 1598, 0}, {25, -2853, 2936, 0}, {742, -1518, 3728, 0},
    {1538, 43, 3795, 0}, {2052, 1596, 3163, 0}, {2004, 2910, 2069, 0}, {1294, 3786, 871, 0},
    {280, -3763, 1589, 0}, {1063, -2865, 2725, 0}, {2026, -1537, 3209, 0}, {2801, 21, 2987, 0},
    {3062, 1574, 2215, 0}, {2632, 2892, 1215, 0}, {1543, 3777, 354, 0}, {813, -3770, 1374, 0},
    {1956, -2881, 2153, 0}, {3036, -1559, 2261, 0}, {3688, -5, 1779, 0}, {3664, 1551, 969, 0},
    {2910, 2875, 192, 0}, {1590, 3768, -217, 0}, {1231, -3780, 982, 0}, {2583, -2898, 1300, 0},
    {3638, -1582, 1015, 0}, {4082, -29, 333, 0}, {3777, 1530, -411, 0}, {2800, 2860, -863, 0},
    {1427, 3761, -767, 0}, {1480, -3789, 465, 0}, {2862, -2916, 277, 0}, {3751, -1603, -365, 0},
    {3928, -49, -1159, 0}, {3384, 1514, -1740, 0}, {2319, 2851, -1807, 0}, {1077, 3758, -1222, 0},
    {1527, -3798, -106, 0}, {2752, -2930, -778, 0}, {3358, -1620, -1694, 0}, {3247, -63, -2495, 0},
    {2540, 1505, -2838, 0}, {1532, 2847, -2515, 0}, {588, 3757, -1521, 0}, {1364, -3805, -656, 0},
    {2271, -2940, -1722, 0}, {2514, -1628, -2792, 0}, {2132, -68, -3496, 0}, {1357, 1504, -3559, 0},
    {541, 2850, -2893, 0}, {24, 3761, -1623, 0}, {1014, -3808, -1111, 0}, {1484, -2944, -2430, 0},
    {1331, -1629, -3514, 0}, {731, -64, -4030, 0}, {-4, 1512, -3807, 0}, {-519, 2859, -2888, 0},
    {-540, 3767, -1515, 0},
};
static FogScrimColor mFogScrimColors[121] = {
    {0x85, 0x9C, 0x86, 0x3A}, {0x82, 0x99, 0x83, 0x3A}, {0x81, 0x98, 0x82, 0x3A}, {0x63, 0x75, 0x63, 0x3A},
    {0x19, 0x1F, 0x1A, 0x3A}, {0x0A, 0x0C, 0x0A, 0x3A}, {0x06, 0x07, 0x06, 0x3A}, {0x05, 0x06, 0x05, 0x3A},
    {0x04, 0x04, 0x04, 0x3A}, {0x82, 0x99, 0x83, 0x3A}, {0x77, 0x8C, 0x78, 0x3A}, {0x5F, 0x70, 0x5F, 0x3A},
    {0x18, 0x1C, 0x19, 0x3A}, {0x0A, 0x0C, 0x0A, 0x3A}, {0x07, 0x08, 0x07, 0x3A}, {0x05, 0x06, 0x05, 0x3A},
    {0x82, 0x99, 0x83, 0x3A}, {0x76, 0x8B, 0x77, 0x3A}, {0x64, 0x75, 0x64, 0x3A}, {0x18, 0x1D, 0x19, 0x3A},
    {0x0A, 0x0C, 0x0A, 0x3A}, {0x06, 0x07, 0x06, 0x3A}, {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A},
    {0x81, 0x98, 0x82, 0x3A}, {0x65, 0x77, 0x65, 0x3A}, {0x19, 0x1E, 0x1A, 0x3A}, {0x0B, 0x0D, 0x0B, 0x3A},
    {0x07, 0x08, 0x07, 0x3A}, {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A}, {0x75, 0x8A, 0x76, 0x3A},
    {0x60, 0x70, 0x60, 0x3A}, {0x19, 0x1E, 0x1A, 0x3A}, {0x0B, 0x0D, 0x0B, 0x3A}, {0x06, 0x07, 0x06, 0x3A},
    {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A}, {0x80, 0x97, 0x81, 0x3A}, {0x5F, 0x6F, 0x5F, 0x3A},
    {0x18, 0x1D, 0x19, 0x3A}, {0x0B, 0x0D, 0x0B, 0x3A}, {0x07, 0x08, 0x07, 0x3A}, {0x05, 0x06, 0x05, 0x3A},
    {0x82, 0x99, 0x83, 0x3A}, {0x78, 0x8D, 0x79, 0x3A}, {0x5D, 0x6E, 0x5D, 0x3A}, {0x19, 0x1E, 0x1A, 0x3A},
    {0x0B, 0x0D, 0x0B, 0x3A}, {0x07, 0x08, 0x07, 0x3A}, {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A},
    {0x7D, 0x93, 0x7E, 0x3A}, {0x5F, 0x6F, 0x5F, 0x3A}, {0x19, 0x1E, 0x1A, 0x3A}, {0x0A, 0x0C, 0x0A, 0x3A},
    {0x07, 0x08, 0x07, 0x3A}, {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A}, {0x7D, 0x93, 0x7E, 0x3A},
    {0x5D, 0x6D, 0x5D, 0x3A}, {0x18, 0x1D, 0x19, 0x3A}, {0x0B, 0x0D, 0x0B, 0x3A}, {0x06, 0x07, 0x06, 0x3A},
    {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A}, {0x7F, 0x96, 0x80, 0x3A}, {0x66, 0x78, 0x66, 0x3A},
    {0x18, 0x1D, 0x19, 0x3A}, {0x0A, 0x0C, 0x0A, 0x3A}, {0x07, 0x08, 0x07, 0x3A}, {0x05, 0x06, 0x05, 0x3A},
    {0x82, 0x99, 0x83, 0x3A}, {0x7B, 0x91, 0x7C, 0x3A}, {0x5F, 0x6F, 0x5F, 0x3A}, {0x18, 0x1D, 0x19, 0x3A},
    {0x0B, 0x0D, 0x0B, 0x3A}, {0x07, 0x08, 0x07, 0x3A}, {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A},
    {0x80, 0x96, 0x81, 0x3A}, {0x65, 0x76, 0x65, 0x3A}, {0x18, 0x1C, 0x19, 0x3A}, {0x0A, 0x0C, 0x0A, 0x3A},
    {0x07, 0x08, 0x07, 0x3A}, {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A}, {0x78, 0x8D, 0x79, 0x3A},
    {0x62, 0x73, 0x62, 0x3A}, {0x19, 0x1E, 0x1A, 0x3A}, {0x0A, 0x0C, 0x0A, 0x3A}, {0x06, 0x07, 0x06, 0x3A},
    {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A}, {0x7F, 0x96, 0x80, 0x3A}, {0x64, 0x76, 0x64, 0x3A},
    {0x1A, 0x1F, 0x1B, 0x3A}, {0x0B, 0x0D, 0x0B, 0x3A}, {0x06, 0x07, 0x06, 0x3A}, {0x05, 0x06, 0x05, 0x3A},
    {0x82, 0x99, 0x83, 0x3A}, {0x7D, 0x93, 0x7E, 0x3A}, {0x63, 0x74, 0x63, 0x3A}, {0x19, 0x1E, 0x1A, 0x3A},
    {0x0A, 0x0C, 0x0A, 0x3A}, {0x07, 0x08, 0x07, 0x3A}, {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A},
    {0x7A, 0x8F, 0x7B, 0x3A}, {0x5E, 0x6F, 0x5E, 0x3A}, {0x18, 0x1D, 0x19, 0x3A}, {0x0B, 0x0D, 0x0B, 0x3A},
    {0x07, 0x08, 0x07, 0x3A}, {0x05, 0x06, 0x05, 0x3A}, {0x82, 0x99, 0x83, 0x3A}, {0x78, 0x8D, 0x79, 0x3A},
    {0x63, 0x74, 0x63, 0x3A}, {0x19, 0x1E, 0x1A, 0x3A}, {0x0B, 0x0D, 0x0B, 0x3A}, {0x06, 0x07, 0x06, 0x3A},
    {0x05, 0x06, 0x05, 0x3A},
};
static FogScrimQuad mFogScrimQuads[136] = {
    {0, 0, 1, 9}, {1, 9, 2, 10}, {2, 10, 3, 11}, {3, 11, 4, 12}, {4, 12, 5, 13}, {5, 13, 6, 14},
    {6, 14, 7, 15}, {7, 15, 8, 8}, {0, 0, 9, 16}, {9, 16, 10, 17}, {10, 17, 11, 18}, {11, 18, 12, 19},
    {12, 19, 13, 20}, {13, 20, 14, 21}, {14, 21, 15, 22}, {15, 22, 8, 8}, {0, 0, 16, 23}, {16, 23, 17, 24},
    {17, 24, 18, 25}, {18, 25, 19, 26}, {19, 26, 20, 27}, {20, 27, 21, 28}, {21, 28, 22, 29}, {22, 29, 8, 8},
    {0, 0, 23, 30}, {23, 30, 24, 31}, {24, 31, 25, 32}, {25, 32, 26, 33}, {26, 33, 27, 34}, {27, 34, 28, 35},
    {28, 35, 29, 36}, {29, 36, 8, 8}, {0, 0, 30, 37}, {30, 37, 31, 38}, {31, 38, 32, 39}, {32, 39, 33, 40},
    {33, 40, 34, 41}, {34, 41, 35, 42}, {35, 42, 36, 43}, {36, 43, 8, 8}, {0, 0, 37, 44}, {37, 44, 38, 45},
    {38, 45, 39, 46}, {39, 46, 40, 47}, {40, 47, 41, 48}, {41, 48, 42, 49}, {42, 49, 43, 50}, {43, 50, 8, 8},
    {0, 0, 44, 51}, {44, 51, 45, 52}, {45, 52, 46, 53}, {46, 53, 47, 54}, {47, 54, 48, 55}, {48, 55, 49, 56},
    {49, 56, 50, 57}, {50, 57, 8, 8}, {0, 0, 51, 58}, {51, 58, 52, 59}, {52, 59, 53, 60}, {53, 60, 54, 61},
    {54, 61, 55, 62}, {55, 62, 56, 63}, {56, 63, 57, 64}, {57, 64, 8, 8}, {0, 0, 58, 65}, {58, 65, 59, 66},
    {59, 66, 60, 67}, {60, 67, 61, 68}, {61, 68, 62, 69}, {62, 69, 63, 70}, {63, 70, 64, 71}, {64, 71, 8, 8},
    {0, 0, 65, 72}, {65, 72, 66, 73}, {66, 73, 67, 74}, {67, 74, 68, 75}, {68, 75, 69, 76}, {69, 76, 70, 77},
    {70, 77, 71, 78}, {71, 78, 8, 8}, {0, 0, 72, 79}, {72, 79, 73, 80}, {73, 80, 74, 81}, {74, 81, 75, 82},
    {75, 82, 76, 83}, {76, 83, 77, 84}, {77, 84, 78, 85}, {78, 85, 8, 8}, {0, 0, 79, 86}, {79, 86, 80, 87},
    {80, 87, 81, 88}, {81, 88, 82, 89}, {82, 89, 83, 90}, {83, 90, 84, 91}, {84, 91, 85, 92}, {85, 92, 8, 8},
    {0, 0, 86, 93}, {86, 93, 87, 94}, {87, 94, 88, 95}, {88, 95, 89, 96}, {89, 96, 90, 97}, {90, 97, 91, 98},
    {91, 98, 92, 99}, {92, 99, 8, 8}, {0, 0, 93, 100}, {93, 100, 94, 101}, {94, 101, 95, 102}, {95, 102, 96, 103},
    {96, 103, 97, 104}, {97, 104, 98, 105}, {98, 105, 99, 106}, {99, 106, 8, 8}, {0, 0, 100, 107}, {100, 107, 101, 108},
    {101, 108, 102, 109}, {102, 109, 103, 110}, {103, 110, 104, 111}, {104, 111, 105, 112}, {105, 112, 106, 113}, {106, 113, 8, 8},
    {0, 0, 107, 114}, {107, 114, 108, 115}, {108, 115, 109, 116}, {109, 116, 110, 117}, {110, 117, 111, 118}, {111, 118, 112, 119},
    {112, 119, 113, 120}, {113, 120, 8, 8}, {0, 0, 114, 1}, {114, 1, 115, 2}, {115, 2, 116, 3}, {116, 3, 117, 4},
    {117, 4, 118, 5}, {118, 5, 119, 6}, {119, 6, 120, 7}, {120, 7, 8, 8},
};
static FogScrim mFogScrim = {mFogScrimVerts, mFogScrimColors, mFogScrimQuads, 136, 121, 0, 0x2F, 0x70, 0x4D};

static char mBombsObjectiveText[0x60];
static GameObjectRuntime *mHostageTaker; /* terrorist holding the CBDC hostage */
static u8 mBombCount;
static u8 mBombsDefused;
static u8 mUnused; /* only ever cleared */
static u8 mCommArrayHitWarned;
static u8 mHostageLost;

extern void *gHitNPCCallback;

/* The camera's display and the anims in it (egsdisp.c). */
typedef struct DisplayCamera {
    /* 0x00 */ u8 unk00[0x8C];
    /* 0x8C */ EGSListNode *objects;
} DisplayCamera;

typedef struct DisplayAnim {
    /* 0x00 */ u8 unk00[0x14];
    /* 0x14 */ u16 id; /* low 10 bits object id, 0x2000: a game object */
} DisplayAnim;

void LevelSetDirectionPointerFlag(s32 flag);
void ObjectDetonateBomb(GameObjectRuntime *rt);
void NPCCombatModeCallback(void (*cb)());
void NPCShootHostage(s16 id);
void SysSoundQueueXA(s32 level, s32 track);
void StringContactMeiXingMsg(void);
void InterfaceStartCountdownAfterGameCam(s16 seconds, s32 arg1, void (*done)());
GameObjectRuntime *ObjectMatchToRefIDByCatID(s16 id, s32 cat);

/* Written as separate tests so cc1 doesn't merge the bit checks into one mask. */
#define OBJECTIVE_DONE(n) (gObjectives != NULL && (gObjectives->completed & OBJ_BIT(n)))
#define PARAM_FAILED(n) (gObjectives != NULL ? (gObjectives->unk20 & OBJ_BIT(n)) : 0)

/* ObjectBombDeath really takes three arguments (level.h has a fourth, unused one; $a3 is left unset here). */
#define ObjectBombDeath3 ((void (*)(s32, s32, s32))ObjectBombDeath)

static void ParkUpdateBombsText(void);
static void ParkPointToExit(void);
static void ParkHostageTakerKilled(void);
static void ParkStartMusic(void);

/* Rebuild the "N bombs remaining" objective text. */
static void ParkUpdateBombsText(void) {
    StringObjectiveObjectsRemaining2(mBombsObjectiveText, mBombsObjectiveFmt, gRemainingMsg,
                                     mBombsDefused == mBombCount - 1 ? mItStr : mThemStr, mBombsDefused,
                                     mBombCount);
}

/* Once the bombs, hostages and Marcos are done, point the player at the Freedom Memorial. */
static void ParkPointToExit(void) {
    int i;

    if (!gMissionFailed && OBJECTIVE_DONE(OBJ_DISARM_BOMBS) && OBJECTIVE_DONE(OBJ_RESCUE_HOSTAGES) &&
        OBJECTIVE_DONE(OBJ_KILL_MARCOS)) {
        for (i = 0; i < gLevelGameObjCount; i++) {
            if (GOBJ_IS_TYPE(i, TYPE_EOL_TRIGGER)) {
                LevelSetDirectionPointerFlag(1);
                LevelSetPointer(i);
                return;
            }
        }
    }
}

/* Countdown expired: every visible armed bomb goes off. */
static void ParkCountdownEndCallback(void) {
    EGSListNode *node;
    int id;
    GameObjectRuntime *rt;

    if (gObjectives == NULL || !(gObjectives->unk20 & OBJ_BIT(PARAM_BOMBS_UNDAMAGED))) {
        for (node = ((DisplayCamera *)*gCamera)->objects; node != NULL; node = node->next) {
            id = ((DisplayAnim *)node->data)->id;
            if ((id & 0x2000) && (id &= 0x3FF) != GOBJ_ID_666) {
                if (gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == GOBJ_TYPE_BOMB) {
                    rt = gameObjectsInfo[id].runtime;
                    if (!(rt->flags1 & GOBJ_FLAG1_DEFUSED) && rt->healthInfo->health > 0) {
                        ObjectDetonateBomb(rt);
                    }
                }
            }
        }
        ObjectBombDeath3(PARAM_BOMB_TIMER, XA_BOMBS_DETONATED, FAILED_PARAM);
    }
}

static void ParkDamagedCallback(s16 id, s16 by) {
    if (by == gPlayerOffset) {
        if (GOBJ_IS_TYPE(id, TYPE_COMM_ARRAY)) {
            if (!mCommArrayHitWarned &&
                (gObjectives == NULL || !(gObjectives->completed & OBJ_BIT(OBJ_SECURE_COMM_ARRAY)))) {
                mCommArrayHitWarned = 1;
                SysPlayXA(XA_COMM_ARRAY_HIT, 0, 1);
            }
        } else {
            NPCCopDamagedCallback(id, by);
            ObjectBombDamagedCallback(id, by);
        }
    }
}

static void ParkHostageRescued(void) {
    mHostageTaker->flags23 |= GOBJ_FLAG23_DISABLE_OFFSCREEN;
    LevelObjectiveComplete(OBJ_RESCUE_HOSTAGES);
    ParkPointToExit();
}

/* The hostage taker is dead: the hostage is free. */
static void ParkHostageTakerKilled(void) {
    NPCCombatModeCallback(NULL);
    gHitNPCCallback = NULL;
    NPCInitHostageTaker(mHostageTaker->id);
    if (!mHostageLost && (gObjectives == NULL || !(gObjectives->completed & OBJ_BIT(OBJ_RESCUE_HOSTAGES)))) {
        SysSoundQueueXA(-1, XA_HOSTAGES_RESCUED);
        GameSysSetLetterBoxMode(1);
        JoystickDeactivate();
        CASRequestAction(gPlayerOffset, CAS_ACTION_RADIO);
        ParkHostageRescued();
    }
}

static void ParkDestroyedCallback(s16 id, s16 by) {
    int type;
    s32 ref;

    type = GOBJ_TYPE((s16)id);
    if (type == TYPE_TERRORIST) {
        if (!gDeviceDetonated) {
            if ((s16)id == gLevelSpecificNpcID) {
                SysSoundQueueXA(-1, XA_MARCOS_KILLED);
                StringContactMeiXingMsg();
                LevelObjectiveComplete(OBJ_KILL_MARCOS);
                ParkPointToExit();
            } else if ((s16)id == mHostageTaker->id) {
                ParkHostageTakerKilled();
            }
        }
    } else if (type == TYPE_CBDC) {
        if (!gDeviceDetonated) {
            ref = gameObjectsInfo[(s16)id].refId;
            if (ref != -1 && GOBJ_IS_TYPE(ref, GOBJ_TYPE_BOMB)) {
                NPCCopKilledWashington(id, by, ref, 0, 0);
            } else if (!mHostageLost) {
                mHostageLost = 1;
                LevelMissionFailed(OBJ_RESCUE_HOSTAGES, XA_HOSTAGE_KILLED, FAILED_OBJECTIVE);
            }
        }
    } else if (type == GOBJ_TYPE_BOMB) {
        if (!PARAM_FAILED(PARAM_BOMBS_UNDAMAGED) && !PARAM_FAILED(PARAM_BOMB_TIMER) &&
            !(gameObjectsInfo[(s16)id].runtime->flags1 & GOBJ_FLAG1_DEFUSED)) {
            InterfaceCountdownReset(0);
            ObjectBombDeath3(PARAM_BOMBS_UNDAMAGED, XA_BOMB_DESTROYED, FAILED_PARAM);
        }
    } else if (type == TYPE_COMM_ARRAY) {
        if (gObjectives == NULL || (!(gObjectives->completed & OBJ_BIT(OBJ_SECURE_COMM_ARRAY)) &&
                                    !(gObjectives->unk20 & OBJ_BIT(PARAM_COMM_ARRAY)))) {
            SysSoundQueueXA(-1, XA_COMM_ARRAY_DESTROYED);
            StringContactMeiXingMsg();
            LevelMissionFailed(PARAM_COMM_ARRAY, -1, FAILED_PARAM);
        }
    }
}

static s32 ParkEOLCallback(void) {
    if (!gMissionFailed && OBJECTIVE_DONE(OBJ_DISARM_BOMBS) && OBJECTIVE_DONE(OBJ_RESCUE_HOSTAGES) &&
        OBJECTIVE_DONE(OBJ_KILL_MARCOS)) {
        SysPlayXA(XA_PARK_DONE, 0, 1);
        return 1;
    }
    if (gMissionFailed) {
        StringMissionFailedMsg();
    } else {
        SysPlayXA(XA_PARK_INCOMPLETE, 0, 1);
        LevelObjectivesIncomplete(gObjectivesIncompleteMsg);
    }
    return 0;
}

/* The hostage taker went into combat: he shoots his hostage. */
static void ParkCombatModeCallback(s16 id) {
    if (!mHostageLost && id == mHostageTaker->id) {
        NPCCombatModeCallback(NULL);
        NPCShootHostage(mHostageTaker->id);
    }
}

/* A bomb was used: beaconed by the player (a CBDC agent goes for it), or disarmed by the CBDC. */
static void ParkBombCallback(s16 id, s16 by) {
    GameObjectRuntime *cbdc;
    s16 linked;
    u8 defused;

    cbdc = ObjectMatchToRefID(id, TYPE_CBDC);
    if (by == gPlayerOffset) {
        linked = cbdc->id;
        if (linked != id && GOBJ_IS_TYPE(linked, TYPE_CBDC)) {
            SysPlayXA(XA_CBDC_GO, 0, 1);
            NPCHazmatStart(cbdc->id);
            return;
        }
    }
    defused = ++mBombsDefused;
    if (gObjectives == NULL || !(gObjectives->unk20 & OBJ_BIT(PARAM_BOMB_TIMER))) {
        if (defused < mBombCount) {
            StringInteractObjectsRemaining(mBombsLeftFmt, mBombCount - defused);
            ParkUpdateBombsText();
            SysPlayXA(XA_BOMB_DISARMED, 0, 1);
            if (!gMissionFailed) {
                LevelMissionCtrMsg(gCheckpointMsg, 0);
                SaveCreateContinue();
            }
        } else {
            InterfaceCountdownAbort();
            ParkUpdateBombsText();
            SysPlayXA(XA_LAST_BOMB_DISARMED, 0, 1);
            LevelObjectiveComplete(OBJ_DISARM_BOMBS);
            ParkPointToExit();
        }
    }
}

/* Comm. array computer: secures it and reveals Marcos. */
static s32 ParkComputerCallback(void) {
    if (gObjectives == NULL || !(gObjectives->unk20 & OBJ_BIT(PARAM_COMM_ARRAY))) {
        LevelObjectiveAdd(OBJ_KILL_MARCOS, -1);
        gameObjectsInfo[gLevelSpecificNpcID].runtime->flags23 &= ~GOBJ_FLAG23_INACTIVE;
        SysSoundQueueXA(-1, XA_COMM_ARRAY_SECURED);
        GameSysSetLetterBoxMode(1);
        JoystickDeactivate();
        CASRequestAction(gPlayerOffset, CAS_ACTION_RADIO);
        LevelObjectiveComplete(OBJ_SECURE_COMM_ARRAY);
    } else {
        TextStatusMessage(mCommArrayDamagedStr, 0);
    }
    return 1;
}

/* Quip object: the comm. array quip marks that objective as new. */
static s32 ParkQuipCallback(s16 id) {
    s32 xa;

    xa = gameObjectsInfo[id].pathStart; /* a quip object's XA */
    if (xa >= 100) {
        xa -= 100;
    }
    if (XA_QUIP_COMM_ARRAY - xaLevelStartIndex[gSysInfo.level] == xa && gObjectives != NULL) {
        gObjectives->unk1C |= OBJ_BIT(OBJ_SECURE_COMM_ARRAY);
    }
    return 1;
}

/* Special objects add objectives (by quip): the comm. array, or the hostages. */
static void ParkSpecialObjectCallback(s16 id) {
    s16 ref;
    s16 type;

    ref = gameObjectsInfo[id].refId;
    if (ref != -1) {
        type = GOBJ_TYPE(ref);
        if (type == TYPE_COMM_ARRAY) {
            LevelObjectiveAdd(OBJ_SECURE_COMM_ARRAY, id);
            if (gObjectives != NULL) {
                gObjectives->unk24 |= OBJ_BIT(PARAM_COMM_ARRAY);
                gObjectives->unk1C &= ~OBJ_BIT(OBJ_SECURE_COMM_ARRAY);
            }
        }
    } else {
        LevelObjectiveAdd(OBJ_RESCUE_HOSTAGES, id);
    }
}

static void *ParkUseStringCallback(s16 id, s16 kind) {
    if (kind == USE_KIND_COMPUTER) {
        return gCommArrayMsg;
    }
    return NULL;
}

static void ParkStartMusic(void) {
    SysPlaySong(0, SONG_PARK, 0, 0);
    SysSoundPlayPeriodicSong(0, SONG_PARK_PERIODIC);
}

/*
 * The original keeps `move v1,v0` after ObjectMatchToRefIDByCatID: something stopped combine from
 * folding the copy into the healthInfo load. A named label, asm_input("") and duplicated call arms
 * don't reproduce it; a volatile insn between the copy and the load does (can_combine_p). The asm
 * below is FAKE.
 */
void iParkInit(s32 mode) {
    int i;
    int type;
    int refType;
    s32 ref;
    GameObjectRuntime *npc; /* hostage taker, or the NPC holding a CBDC agent */
    GameObjectRuntime *rt;
    GameObjectRuntime *cbdc;

    EGSDisplayRegisterFogScrim(&mFogScrim);
    mHostageTaker = NULL;
    mBombCount = 0;
    mBombsDefused = 0;
    mUnused = 0;
    mCommArrayHitWarned = 0;
    mHostageLost = 0;
    InterfaceViralRadarInit();
    ParticleStartRain();
    parkObjectives.primaryTexts[OBJ_DISARM_BOMBS] = mBombsObjectiveText;
    SaveObjectivesNTimersReinit(&parkObjectives, 0);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_DISARM_BOMBS, -1);
        LevelObjectiveAdd(OBJ_FREEDOM_MEMORIAL, -1);
        if (gObjectives != NULL) {
            gObjectives->unk24 |=
                OBJ_BIT(PARAM_STRIKE_TEAM) | OBJ_BIT(PARAM_BOMBS_UNDAMAGED) | OBJ_BIT(PARAM_BOMB_TIMER);
        }
        InterfaceStartCountdownAfterGameCam(BOMB_SECONDS, 0, ParkCountdownEndCallback);
    } else if (gObjectives == NULL || !(gObjectives->completed & OBJ_BIT(OBJ_DISARM_BOMBS))) {
        InterfaceStartCountdownAfterGameCam(InterfaceCountdownGet() / 20, 0, ParkCountdownEndCallback);
    }
    if (mode == LEVEL_MODE_RESTART) {
        ParkStartMusic();
    } else {
        gSysMovieDoneCallback = ParkStartMusic;
    }
    DamageSetDamagedCallback(ParkDamagedCallback);
    DamageSetDestroyedCallback(ParkDestroyedCallback);
    LevelSetEOLCallback(ParkEOLCallback);
    if (gObjectives == NULL || !(gObjectives->completed & OBJ_BIT(OBJ_RESCUE_HOSTAGES))) {
        NPCCombatModeCallback(ParkCombatModeCallback);
    }
    UseSetBombCallback(ParkBombCallback);
    UseSetComputerCallback(ParkComputerCallback);
    ObjectSetQuipObjectCallback(ParkQuipCallback);
    ObjectSetSpecialObjectCallback(ParkSpecialObjectCallback);
    SetUseStringCallback(ParkUseStringCallback);

    for (i = 0; i < gLevelGameObjCount; i++) {
        type = GOBJ_TYPE(i);
        if (type == TYPE_TERRORIST) {
            ref = gameObjectsInfo[i].refId;
            if (ref != -1 && GOBJ_TYPE(ref) == TYPE_CBDC) {
                npc = gameObjectsInfo[i].runtime;
                mHostageTaker = npc;
                if (gObjectives == NULL || !(gObjectives->completed & OBJ_BIT(OBJ_RESCUE_HOSTAGES))) {
                    NPCInitHostageTaker(npc->id);
                } else {
                    do {
                        do { refType = GOBJ_TYPE(ref); } while (0);
                        if (refType == TYPE_CBDC) {
                            gameObjectsInfo[ref].runtime->flags23 |= GOBJ_FLAG23_INACTIVE;
                        }
                        ref = gameObjectsInfo[ref].refId;
                    } while (ref != -1);
                }
            }
        } else if (type == TYPE_CBDC) {
            ref = gameObjectsInfo[i].refId;
            if (ref == -1 || GOBJ_TYPE(ref) == TYPE_CBDC) {
                npc = ObjectMatchToRefIDByCatID(i, CATEGORY_NPC);
                __asm__ volatile("" : : : "memory"); /* FAKE: keeps the result copy (combine stops at a volatile insn) */
                if (npc->healthInfo->health <= 0) {
                    mHostageLost = 1;
                }
            }
        } else if (type == GOBJ_TYPE_BOMB) {
            rt = gameObjectsInfo[i].runtime;
            mBombCount++;
            if (rt->flags1 & GOBJ_FLAG1_DEFUSED) {
                mBombsDefused++;
            }
            cbdc = ObjectMatchToRefID(i, TYPE_CBDC);
            refType = GOBJ_TYPE(cbdc->id);
            /* a beaconed bomb not yet disarmed: its CBDC agent waits */
            if (cbdc->id != i && refType == TYPE_CBDC &&
                (GOBJ_FLAGS_WORD(rt) & ((GOBJ_FLAG1_DEFUSED << 8) | GOBJ_FLAG0_USED)) != GOBJ_FLAG0_USED) {
                cbdc->flags23 |= GOBJ_FLAG23_INACTIVE;
            }
            if (cbdc->healthInfo->health <= 0) {
                gLevelInnocentsKilled++;
            }
        }
    }
    mBombCount--;
    ParkUpdateBombsText();
    if (gLevelSpecificNpcID != -1) {
        if (gameObjectsInfo[gLevelSpecificNpcID].runtime->unk20[2] == GOBJ_NPC_STATE_NPC) {
            gLevelSpecificNpcName = mMarcosStr;
            gameObjectsInfo[gLevelSpecificNpcID].runtime->npc->nameMsgId = NAME_MSG_MARCOS;
            if (gObjectives == NULL || !(gObjectives->completed & OBJ_BIT(OBJ_SECURE_COMM_ARRAY))) {
                gameObjectsInfo[gLevelSpecificNpcID].runtime->flags23 |= GOBJ_FLAG23_INACTIVE;
            }
        }
    }
    gDefaultLevelDmgFX = DMGFX_DEFAULT;
}
