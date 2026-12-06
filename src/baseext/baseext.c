#include "common.h"
/* overlay .rdata starts with this "" and then onevector.h's mOneVector */
static const char mEmptyString[] = "";
#include "onevector.h"
#include "level.h"
#include "system.h"
#include "gobj.h"
#include "weapon.h"
#include "egsdisp.h"
#include "interface.h"
#include "joystick.h"
#include "particle.h"
#include "save.h"

/*
 * baseext.ovl holds the level code for BASEEXT, BASEEXT2 and BUNKER (iBaseextInit,
 * iBaseext2Init, iBunkerInit), plus the alert light and spotlight dispatchers.
 */

/* Object types (gameObjectsModelInfo[].type) of these levels */
#define BASEEXT_TYPE_GABREK 0x01         /* NPC; the level-specific NPC when present */
#define BASEEXT_TYPE_BUNKER_EXIT 0x0C    /* freight elevator, unlocked once the missiles are cataloged */
#define BASEEXT_TYPE_LASER 0x12          /* bunker motion sensor */
#define BASEEXT_TYPE_SPOTLIGHT 0x16      /* SPOTLIGHTObjDispatch */
#define BASEEXT_TYPE_SWITCH 0x1D
#define BASEEXT_TYPE_ALARM 0x21          /* destroying it alerts the base */
#define BASEEXT_TYPE_ALARM_B 0x3D
#define BASEEXT_TYPE_CHARGE 0x58         /* explosive charge placement point */
#define BASEEXT_TYPE_AMBIENT_ZONE 0x5F   /* unlinked: switches the snow on/off */
#define BASEEXT_TYPE_SENSOR_POWER 0x61   /* motion sensor power box behind a switch */
#define BASEEXT_TYPE_MISSILE 0x64        /* missile to catalog */
#define BASEEXT_TYPE_FUEL_TANK 0x67      /* fuel tank the charge is planted on */
#define BASEEXT_TYPE_SENSOR_LIGHT 0x6B   /* motion sensor lamp next to its power switch */
#define BASEEXT_TYPE_ALERT_LIGHT 0x6E    /* ALERTLIGHTObjDispatch */
#define BASEEXT_TYPE_SWITCH_B 0x7C

/* Object message ids (SysMsg.id), shared by every dispatcher */
#define MSG_INIT 2
#define MSG_DEACTIVATE 5     /* object's sector left the active set */
#define MSG_ACTIVATE 6
#define MSG_UPDATE 10        /* per-tick update, reposted by the object itself */
#define MSG_KILLED 13
#define MSG_TRIGGER 18       /* player in reach / triggered */
#define MSG_TOGGLE 20
#define MSG_UNLOCK 27
#define MSG_RESTORE_STATE 42 /* reloading a continue */

/* GameObjectRuntime.flags0 bits */
#define GOBJ_ON 0x02
#define GOBJ_LIT 0x08     /* sensor light lit; missile moving */
#define GOBJ_USED 0x20    /* charge planted, missile cataloged */
#define GOBJ_ACTIVE 0x40  /* between MSG_ACTIVATE and MSG_DEACTIVATE */
#define GOBJ_DEAD 0x80
/* GameObjectRuntime.flags23 bits */
#define GOBJ_DESTROYED 0x02

/* GameObjectRuntime.npcState */
#define GOBJ_KIND_NPC 2
#define GOBJ_KIND_9 9
#define GOBJ_KIND_LIGHT 0xC

/* BaseextAnim.lightAttr */
#define ANIM_LIGHT_FIXED 0x10 /* low 4 bits: brightness */
/* BaseextAnim.flags */
#define ANIM_HIDDEN 0x08

/* XA tracks */
#define XA_LOCKED_HINT 0x23
#define XA_SENSORS_DISABLED 0x26
#define XA_ALARM 0x27
#define XA_FIRST_CHARGE_PLANTED 0x29
#define XA_ALL_CHARGES_PLANTED 0x2A
#define XA_FIRST_MISSILE_CATALOGED 0x2B
#define XA_ALL_MISSILES_CATALOGED 0x2C
#define XA_DONT_HIT_TANKS 0x2F
#define XA_DONT_HIT_MISSILES 0x30
#define XA_OBJECTIVES_INCOMPLETE 0x64

/* SysPlaySong sounds */
#define SND_ALERT_MUSIC 0x10
#define SND_WIND 0x1C

/* Objectives (baseextObjectiveTexts) and parameters (baseextParameterTexts) */
#define OBJ_PLANT_CHARGES 0
#define OBJ_ELIMINATE_GABREK 1
#define OBJ_DISABLE_SENSORS 2
#define OBJ_REACH_BUNKER 3
#define OBJ_CATALOG_MISSILES 4
#define OBJ_REACH_ROOF 5
#define OBJ_ESCAPE_GATE 6
#define PARAM_CHARGES_INTACT 0
#define PARAM_MISSILES_INTACT 1
#define PARAM_BEAT_TIMER 2

#define LEVEL_BASEEXT2 10 /* gSysInfo.level */
#define AMBIENT_SNOW 2    /* ambient zone setting (GameObjectInfo.pathStart) */
#define XA_SENSORS_TRIPPED 0x25

#define WEAPON_C4 0x18
#define DAMAGE_EXPLOSION 0x11 /* DamageGOBJ kind */
#define CAS_ACTION_WATCH 0x5B /* player stands still while a cut-scene XA plays */

#define ALERT_DELAY_FIRST 0x2EE0 /* ticks from the first suspicious death to the alert */
#define ALERT_DELAY_STEP 0x4B0   /* each further one brings it this much closer */
#define PLAYER_LIT_LEVEL 0xF0B   /* r + g + b of the player's lighting that gets him seen */


/* Mission briefing shown while the level loads (init.ovl reads it through gBriefings). */
typedef struct Briefing {
    /* 0x00 */ char *lines[3];
    /* 0x0C */ s32 count;
    /* 0x10 */ char **objectives;
} Briefing;

/* Fog scrim mesh handed to EGSDisplayRegisterFogScrim (an 11x11 vertex grid). */
typedef struct BaseextFogScrim {
    /* 0x00 */ s16 (*verts)[4];
    /* 0x04 */ u8 (*colors)[4];
    /* 0x08 */ u8 (*faces)[4];
    /* 0x0C */ s16 numFaces;
    /* 0x0E */ s16 numVerts;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ u8 r, g, b, pad; /* fog colour */
} BaseextFogScrim;


static char *baseextBriefingText[2] = {
    "AGENCY DIRECTIVE:\n\nYou're objectives on this mission are threefold:\nplant C4 charges at key "
    "locations for delayed detonation, catalog Rhoemer's missile arsenal for further assessment, and "
    "disable the base's anti-aircraft capability to allow for pick up on the comm. building roof. \n",
    "Additionally, be on the lookout for base CO Gabrek.  You must eliminate him.  Bear in mind, the "
    "explosives you're carrying have short fuses to prevent early discovery.  Once they're primed, you "
    "won't have much time to escape.",
};
Briefing baseextBriefings = {
    {"Rozovka, Kazakhstan", "Rhoemer's Base", "09:01 21:00\n"}, 2, baseextBriefingText,
};
static char *bunkerBriefingText[2] = {
    "INCOMING FROM LIAN:\n\nGabe, all the explosive charges you set are primed and ready for detonation.  "
    "All you have to do now is catalog the SS-23s and get to the roof.  As you check each one, I'll be "
    "transmiting the firing codes to HQ.  So keep your channel open.\n",
    "The base is definitely on alert now, so you're not going to be able to get back to the surface the "
    "way you came.  Satellite photos indicate that there's a frieght elevator on the roof, and it's "
    "likely connected to the bunker.  That's your exit strategy.",
};
Briefing bunkerBriefings = {
    {"Rozovka, Kazakhstan", "Rhoemer's Base", "09:01 21:15\n"}, 2, bunkerBriefingText,
};
static char *baseext2BriefingText[2] = {
    "INCOMING FROM RHOEMER:\n\nSurprise, Logan. I'm sure you wouldn't have thought enough of me to hack "
    "Agency communication codes, but here we are.  I'm sorry about Lian. It was unfortunate that she "
    "had to die...\n",
    "By the way, I've triggered your explosive charges.  Yes, I've known about your plan all along,  "
    "but it was a fool's errand.  I was already through with that base... Syphon Filter is the wave of "
    "the future.  You'd better start running, hero.  The clock is ticking.",
};
Briefing baseext2Briefings = {
    {"Rozovka, Kazakhstan", "Rhoemer's Base", "09:01 21:35\n"}, 2, baseext2BriefingText,
};
static char *baseextObjectiveTexts[7] = {
    mEmptyString, /* replaced by chargesObjectiveText */
    "Eliminate Gabrek and collect keycard",
    "Disable power to motion sensors",
    "Reach missile bunker",
    mEmptyString, /* replaced by missilesObjectiveText */
    "Reach comm. building roof",
    "Escape through front gate",
};
static char *baseextParameterTexts[3] = {
    "Do not damage the explosive charges",
    "Do not damage the missiles",
    "Get out of base before timer runs out on explosives",
};
static char *chargesObjectiveFmt = "Plant C4 charges at %d%s fuel tank%s";
static char *missilesObjectiveFmt = "Catalog %d%s enemy missile%s";
static char *moreText = " more";
static char *gabrekName = "Gabrek";
static char *placeExplosiveText = "Place explosive here";
static char *chargesRemainingFmt = "%d more explosive%s to plant";
static char *motionSensorPowerText = "Motion Sensor Power";
static char *missileAccessControlText = "Missile Access Control";
static char *missileAccessInitiatedText = "Missile Access Initiated";
static char *missileName = "OTR-23 Oka Missile";
static char *missileIndexedFmt = "Missile indexed.\n%d remaining";
/* bunker texture animation: VRAM x, y of the target and of the frames */
static s32 bunkerTexAnimSource[1] = {0x004002F0};
static s32 bunkerTexAnimFrames[6] = {0x005002F0, 0x006002F0, 0x007002F0, 0x008002F0, 0x009002F0, 0x009002F8};
static LevelObjectives baseextObjectives = {7, baseextObjectiveTexts, 3, baseextParameterTexts};
static u8 playerLitOnce = 0; /* the player was brightly lit at the previous check */
static s16 fogScrimVerts[121][4] = {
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
static u8 fogScrimColors[121][4] = {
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
static u8 fogScrimFaces[136][4] = {
    {0, 0, 1, 9}, {1, 9, 2, 10}, {2, 10, 3, 11}, {3, 11, 4, 12},
    {4, 12, 5, 13}, {5, 13, 6, 14}, {6, 14, 7, 15}, {7, 15, 8, 8},
    {0, 0, 9, 16}, {9, 16, 10, 17}, {10, 17, 11, 18}, {11, 18, 12, 19},
    {12, 19, 13, 20}, {13, 20, 14, 21}, {14, 21, 15, 22}, {15, 22, 8, 8},
    {0, 0, 16, 23}, {16, 23, 17, 24}, {17, 24, 18, 25}, {18, 25, 19, 26},
    {19, 26, 20, 27}, {20, 27, 21, 28}, {21, 28, 22, 29}, {22, 29, 8, 8},
    {0, 0, 23, 30}, {23, 30, 24, 31}, {24, 31, 25, 32}, {25, 32, 26, 33},
    {26, 33, 27, 34}, {27, 34, 28, 35}, {28, 35, 29, 36}, {29, 36, 8, 8},
    {0, 0, 30, 37}, {30, 37, 31, 38}, {31, 38, 32, 39}, {32, 39, 33, 40},
    {33, 40, 34, 41}, {34, 41, 35, 42}, {35, 42, 36, 43}, {36, 43, 8, 8},
    {0, 0, 37, 44}, {37, 44, 38, 45}, {38, 45, 39, 46}, {39, 46, 40, 47},
    {40, 47, 41, 48}, {41, 48, 42, 49}, {42, 49, 43, 50}, {43, 50, 8, 8},
    {0, 0, 44, 51}, {44, 51, 45, 52}, {45, 52, 46, 53}, {46, 53, 47, 54},
    {47, 54, 48, 55}, {48, 55, 49, 56}, {49, 56, 50, 57}, {50, 57, 8, 8},
    {0, 0, 51, 58}, {51, 58, 52, 59}, {52, 59, 53, 60}, {53, 60, 54, 61},
    {54, 61, 55, 62}, {55, 62, 56, 63}, {56, 63, 57, 64}, {57, 64, 8, 8},
    {0, 0, 58, 65}, {58, 65, 59, 66}, {59, 66, 60, 67}, {60, 67, 61, 68},
    {61, 68, 62, 69}, {62, 69, 63, 70}, {63, 70, 64, 71}, {64, 71, 8, 8},
    {0, 0, 65, 72}, {65, 72, 66, 73}, {66, 73, 67, 74}, {67, 74, 68, 75},
    {68, 75, 69, 76}, {69, 76, 70, 77}, {70, 77, 71, 78}, {71, 78, 8, 8},
    {0, 0, 72, 79}, {72, 79, 73, 80}, {73, 80, 74, 81}, {74, 81, 75, 82},
    {75, 82, 76, 83}, {76, 83, 77, 84}, {77, 84, 78, 85}, {78, 85, 8, 8},
    {0, 0, 79, 86}, {79, 86, 80, 87}, {80, 87, 81, 88}, {81, 88, 82, 89},
    {82, 89, 83, 90}, {83, 90, 84, 91}, {84, 91, 85, 92}, {85, 92, 8, 8},
    {0, 0, 86, 93}, {86, 93, 87, 94}, {87, 94, 88, 95}, {88, 95, 89, 96},
    {89, 96, 90, 97}, {90, 97, 91, 98}, {91, 98, 92, 99}, {92, 99, 8, 8},
    {0, 0, 93, 100}, {93, 100, 94, 101}, {94, 101, 95, 102}, {95, 102, 96, 103},
    {96, 103, 97, 104}, {97, 104, 98, 105}, {98, 105, 99, 106}, {99, 106, 8, 8},
    {0, 0, 100, 107}, {100, 107, 101, 108}, {101, 108, 102, 109}, {102, 109, 103, 110},
    {103, 110, 104, 111}, {104, 111, 105, 112}, {105, 112, 106, 113}, {106, 113, 8, 8},
    {0, 0, 107, 114}, {107, 114, 108, 115}, {108, 115, 109, 116}, {109, 116, 110, 117},
    {110, 117, 111, 118}, {111, 118, 112, 119}, {112, 119, 113, 120}, {113, 120, 8, 8},
    {0, 0, 114, 1}, {114, 1, 115, 2}, {115, 2, 116, 3}, {116, 3, 117, 4},
    {117, 4, 118, 5}, {118, 5, 119, 6}, {119, 6, 120, 7}, {120, 7, 8, 8},
};
static BaseextFogScrim fogScrim = {fogScrimVerts, fogScrimColors, fogScrimFaces, 136, 121, 0, 0x2F, 0x4D, 0x70, 0};

static char chargesObjectiveText[0x40];
static char missilesObjectiveText[0x40];
static TargetInfo lightTargetInfo; /* shared by every alert light and spotlight */
static u32 alertTime;    /* 0 none, ALERTED, else the tick the alert goes off (saved with the objectives) */
static s32 bunkerExitId; /* opened once the missiles are cataloged */
static s32 missilesTotal;
static s32 missilesIndexed;
static s32 chargesTotal;
static s32 chargesPlanted;
static u8 snowActive;
static u8 tankHitWarned;    /* XA_DONT_HIT_TANKS played */
static u8 missileHitWarned; /* XA_DONT_HIT_MISSILES played */
static u8 skipIntroMovie;   /* restarted from a continue: the alert music may start right away */

#define ALERTED 1 /* alertTime */

/* Written as separate tests so cc1 doesn't merge the bit checks into one mask. */
#define OBJECTIVE_DONE(n) (gObjectives != NULL && (gObjectives->completed & (1 << (n))))

/* main.exe */
void SysExeTickQueueTimer(void (*cb)(s32), s32 ticks, s32 arg);
void SysSoundQueueXA(s32 arg0, s32 track);
void StringContactMeiXingMsg(void);
void DamageKillAllPeople(s32 by, s32 kind);
void DamageGOBJ(s32 arg0, s16 id, s16 by, s16 amount, s32 kind);
GameObjectRuntime *iObjectFindNearbyLight(GameObjectRuntime *rt, s32 type);
void ObjectUpdateAmbientObjectSetting(s16 id, s32 arg1);
void ObjectSetAmbientSndIdxCallback(s32 (*cb)());
void InterfaceStartCountdownAfterGameCam(s32 seconds, s32 arg1, void (*done)());
void LevelSetDirectionPointerFlag(u8 flag);

typedef struct LightColor {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ s16 r;
    /* 0x06 */ s16 g;
    /* 0x08 */ s16 b;
} LightColor;

/* GameObjectRuntime.anim as seen by this overlay. */
typedef struct BaseextAnim {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ u8 flags;
    /* 0x09 */ u8 lightAttr;
    /* 0x0A */ u8 flags2;
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ EGSFrame *frame;
    /* 0x10 */ GameObjectModel *model;
    /* 0x14 */ u8 unk14[4];
    /* 0x18 */ s32 cachedLight; /* recomputed when 0 */
    /* 0x1C */ LightColor *light;
} BaseextAnim;

/* GameObjectRuntime as seen by the alert light and spotlight dispatchers. */
typedef struct LightRuntime {
    /* 0x00 */ u8 flags0;
    /* 0x01 */ u8 flags1; /* spotlight: low 7 bits ticks left to sweep while switched off */
    /* 0x02 */ s16 id;
    /* 0x04 */ u8 unk04[4];
    /* 0x08 */ BaseextAnim *anim;
    /* 0x0C */ MoveInfo *move;
    /* 0x10 */ void *cas;
    /* 0x14 */ void *target;
    /* 0x18 */ GameObjectHealth *healthInfo;
    /* 0x1C */ void *npc;
    /* 0x20 */ u8 flags20;
    /* 0x21 */ u8 drawRange; /* in 32-unit steps */
    /* 0x22 */ u8 kind;
    /* 0x23 */ u8 flags23;
} LightRuntime;

/* Low 7 bits of flags1 (a u8 bitfield would get word accesses from cc1). */
#define LIGHT_TIMER(rt) ((rt)->flags1 & 0x7F)
#define LIGHT_SET_TIMER(rt, t) ((rt)->flags1 = ((rt)->flags1 & 0x80) | ((t) & 0x7F))

typedef struct BaseextTexAnim {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ u8 w; /* VRAM rect copied each frame */
    /* 0x09 */ u8 h;
} BaseextTexAnim;

/* EGSFlashlight (egsdisp.c), 0x40 bytes. */
typedef struct BaseextFlashlight {
    /* 0x00 */ u8 unk00[0x1C];
    /* 0x1C */ s32 color; /* 0xBBGGRR */
} BaseextFlashlight;

typedef struct BaseextCamera {
    /* 0x00 */ u8 unk00[0x8C];
    /* 0x8C */ EGSListNode *objects; /* BaseextDisplayObj in view */
} BaseextCamera;

typedef struct BaseextDisplayObj {
    /* 0x00 */ u8 unk00[0x14];
    /* 0x14 */ u16 id; /* low 10 bits object id, 0x2000 = game object */
} BaseextDisplayObj;

s32 PathGetNumPoints(GameObjectRuntime *rt);
u8 PathObjectIsAtPoint(GameObjectRuntime *rt, s32 point);
void PathHandleEx(void *rt, void *scale, s32 b, s32 c, s32 d, s32 e, u8 *done);
void PathSetupEX(LightRuntime *rt, s32 arg1);
void PathGetPoint(LightRuntime *rt, s32 index, VECTOR32 *out);
u8 UseObjectAlreadyInList(s16 id);
void MovementAddGobj(LightRuntime *rt);
void MovementRemoveGobj(LightRuntime *rt);
void MovementGobjInit(LightRuntime *rt, s32 a, s32 b, s32 c, s32 d);
void PhysicsGobjBasicInit(LightRuntime *rt, s32 a, s32 b);
void CollisionGobjBasicInit(LightRuntime *rt, s32 a, s32 b, s32 c, s32 d, s32 e);
void CobjAddBulletCollisionBoxGobj(LightRuntime *rt, s32 a, s32 b, s32 c);
void CobjRemoveBulletCollisionBoxGobj(LightRuntime *rt);
void TargetInitGobj(LightRuntime *rt, void *profile, s32 a, s32 b);
void EGSAnimHideDetailDef(BaseextAnim *anim);
void EGSAnimShowDetailDef(BaseextAnim *anim);
void EGSFrameLookAtPoint(EGSFrame *frame, s32 arg1, VECTOR32 *point, s32 arg3);
BaseextTexAnim *EGSDisplayInitTextureAnimation(void *a, void *b, s32 c, s32 d, s32 e);
void EGSDisplayFlashlightInit(BaseextFlashlight *light);
void EGSDisplayFlashlightParams(BaseextFlashlight *light, s32 a, s32 b, s32 c);
void EGSDisplayFlashlightFrame(BaseextFlashlight *light, EGSFrame *frame, s32 arg2);
void EGSDisplayFlashlightOn(s32 light);
void EGSDisplayFlashlightOff(s32 light);
void LevelCreateGOBJ(s16 id, s32 hmd); /* init.ovl */
extern u8 gObjPathScaleVector[];

void iBaseextDetonateExplosives(GameObjectRuntime *rt);
void iBaseextExplosivesDeath(s16 reason);
void BaseextAlert(void);
static void BaseextUpdateChargesText(void);
static u8 BaseextCheckChargeDestroyed(s16 id, s16 by, s16 reason);
static void BaseextCheckPlayerLit(BaseextAnim *anim);
static void BaseextPlayAlertMusic(void);
static void BaseextSetAlert(s32 quiet);

/* Rebuild the "N charges remaining" objective text. */
static void BaseextUpdateChargesText(void) {
    StringObjectiveObjectsRemaining2(chargesObjectiveText, chargesObjectiveFmt, moreText, mEmptyString, chargesPlanted, chargesTotal);
}

static void BaseextDamagedCallback(s16 id, s16 by) {
    int type;

    if (by == gPlayerOffset && !tankHitWarned && id != GOBJ_ID_666 &&
        ((type = gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type) == BASEEXT_TYPE_FUEL_TANK ||
         type == BASEEXT_TYPE_CHARGE)) {
        tankHitWarned = 1;
        SysPlayXA(XA_DONT_HIT_TANKS, 0, 1);
    }
}

void iBaseextDetonateExplosives(GameObjectRuntime *rt) {
    VECTOR32 pos; /* never filled in */
    GameObjectHealth *health;

    ObjectBigExplosionFX(rt->id, &pos, 0x1000, 5, 10);
    health = rt->healthInfo;
    if (health->health > 0) {
        health->health = -1;
    }
}

void iBaseextExplosivesDeath(s16 reason) {
    if (SysSoundIsXAPlaying()) {
        SysStopXA();
    }
    gDeviceDetonated = 1;
    if (!gMissionFailed) {
        gMissionFailed = 1;
        if (reason != -1) {
            LevelMissionFailed(reason, -1, 0);
        }
    }
    ParticleFireWaveDeath();
    DamageKillAllPeople(gPlayerOffset, DAMAGE_EXPLOSION);
}

static void BaseextDetonateTank(s16 id, s16 reason) {
    iBaseextDetonateExplosives(gameObjectsInfo[id].runtime);
    iBaseextExplosivesDeath(reason);
    if (gSysInfo.level == LEVEL_BASEEXT2) {
        InterfaceCountdownReset(0);
    }
}

/* A planted charge or its fuel tank was destroyed: everything goes up. */
static u8 BaseextCheckChargeDestroyed(s16 id, s16 by, s16 reason) {
    u8 ret;
    s16 type;
    s16 ref;

    ret = 1;
    type = GOBJ_TYPE(id);
    if (type == BASEEXT_TYPE_CHARGE) {
        if (gameObjectsInfo[id].runtime->flags0 & GOBJ_USED) {
            ref = ObjectMatchToRefID(id, BASEEXT_TYPE_FUEL_TANK)->id;
            if (id != ref) {
                BaseextDetonateTank(ref, reason);
            }
        }
    } else if (type == BASEEXT_TYPE_FUEL_TANK && (ref = gameObjectsInfo[id].refId) != -1) {
        if (GOBJ_TYPE(ref) == BASEEXT_TYPE_CHARGE) {
            BaseextDetonateTank(id, reason);
            DamageGOBJ(-1, by, ref, gameObjectsInfo[ref].runtime->healthInfo->health, DAMAGE_EXPLOSION);
        }
    } else {
        ret = 0;
    }
    return ret;
}

static void BaseextDestroyedCallback(s16 id, s16 by) {
    int type;

    if (!BaseextCheckChargeDestroyed(id, by, PARAM_CHARGES_INTACT)) {
        type = GOBJ_TYPE(id);
        if (type == BASEEXT_TYPE_ALARM || type == BASEEXT_TYPE_ALARM_B) {
            BaseextAlert();
            return;
        }
        if (alertTime == 0 || !(alertTime < gSystemTick)) {
            if (gameObjectsInfo[id].runtime->npcState == GOBJ_KIND_NPC || type == BASEEXT_TYPE_SPOTLIGHT) {
                if (alertTime == ALERTED) {
                    alertTime = gSystemTick + ALERT_DELAY_FIRST;
                } else {
                    alertTime = alertTime - ALERT_DELAY_STEP;
                }
                if (alertTime > gSystemTick) {
                    SysExeTickQueueTimer(BaseextSetAlert, alertTime - gSystemTick, 0);
                } else {
                    BaseextSetAlert(0);
                }
            }
        }
    }
}

/* Flash of the alarm light: once it stays bright the base goes on alert. */
static void BaseextCheckPlayerLit(BaseextAnim *anim) {
    LightColor *light;

    light = anim->light;
    if (light->r + light->g + light->b >= PLAYER_LIT_LEVEL) {
        if (playerLitOnce) {
            alertTime = ALERTED;
            SysExeTickQueueTimer(BaseextSetAlert, 0, 0);
            if (SysSoundIsXAPlaying()) {
                SysStopXA();
            }
            SysPlayXA(XA_ALARM, 0, 1);
            BaseextSetAlert(0);
        } else {
            EGSDisplayQueueInterrupt((void (*)(void))BaseextCheckPlayerLit, 2, (s32)anim);
            playerLitOnce = 1;
            return;
        }
    } else {
        EGSDisplayQueueInterrupt((void (*)(void))BaseextCheckPlayerLit, 5, (s32)anim);
    }
    playerLitOnce = 0;
}

static void BaseextPlayAlertMusic(void) {
    SysPlaySong(0, SND_ALERT_MUSIC, 0, 0);
}

/* The base goes on alert. */
static void BaseextSetAlert(s32 quiet) {
    int i;
    int type;

    if (quiet == 0) {
        TextStatusMessage(gLevelAlertedMsg, 0);
    }
    if (skipIntroMovie) {
        BaseextPlayAlertMusic();
    } else {
        gSysMovieDoneCallback = BaseextPlayAlertMusic;
    }
    for (i = 0; i < gLevelGameObjCount; i++) {
        type = GOBJ_TYPE(i);
        if (type == BASEEXT_TYPE_SPOTLIGHT || (type == BASEEXT_TYPE_ALERT_LIGHT && !(gameObjectsInfo[i].runtime->flags0 & GOBJ_ON))) {
            SysPostMessage(MSG_TOGGLE, 2, SYS_MSG_LEVEL, i, 0, 0, 0, 0);
        }
    }
    SysExeTickQueueTimer(BaseextSetAlert, 0, 0);
    EGSDisplayQueueInterrupt((void (*)(void))BaseextCheckPlayerLit, 0,
                             (s32)gameObjectsInfo[gPlayerOffset].runtime->anim);
    gLevelAlerted = 1;
    alertTime = ALERTED;
    npcSetLevelAlert();
}

void BaseextAlert(void) {
    if (alertTime == 0 || !(alertTime < gSystemTick)) {
        BaseextSetAlert(0);
    }
}

/* Weapon fired: an unsilenced shot alerts the base. */
static void BaseextWeaponFiredCallback(s16 id, s16 weapon) {
    if (!((gWeaponInfo[weapon].flags >> 14) & 1) /* WEAPON_FLAG_SILENCED */ && !gLevelAlerted) {
        if (id != gPlayerOffset) {
            if (SysSoundIsXAPlaying()) {
                SysStopXA();
            }
            SysPlayXA(XA_ALARM, 0, 1);
        }
        BaseextAlert();
    }
}

static s32 BaseextEOLCallback(void) {
    if (!gMissionFailed && OBJECTIVE_DONE(OBJ_PLANT_CHARGES) && OBJECTIVE_DONE(OBJ_ELIMINATE_GABREK) &&
        OBJECTIVE_DONE(OBJ_DISABLE_SENSORS)) {
        return 1;
    }
    if (gMissionFailed) {
        StringMissionFailedMsg();
    } else {
        SysPlayXA(XA_OBJECTIVES_INCOMPLETE, 0, 1);
        LevelObjectivesIncomplete(gObjectivesIncompleteMsg);
    }
    return 0;
}

/* A charge was planted. */
static void BaseextChargePlantedCallback(s16 id) {
    if (id != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == BASEEXT_TYPE_CHARGE) {
        chargesPlanted++;
        if (chargesPlanted < chargesTotal) {
            StringInteractObjectsRemaining(chargesRemainingFmt, chargesTotal - chargesPlanted);
            BaseextUpdateChargesText();
            if (chargesPlanted == 1) {
                SysPlayXA(XA_FIRST_CHARGE_PLANTED, 0, 1);
            }
            WeaponSpecialUse(WEAPON_C4);
            if (!gMissionFailed) {
                SaveInternalTimer(alertTime);
            }
            if (!gMissionFailed) {
                LevelMissionCtrMsg(gCheckpointMsg, 0);
                SaveCreateContinue();
            }
        } else {
            BaseextUpdateChargesText();
            WeaponRemove(WEAPON_C4);
            SysPlayXA(XA_ALL_CHARGES_PLANTED, 0, 1);
            LevelObjectiveComplete(OBJ_PLANT_CHARGES);
        }
    }
}

/* Turn off the motion sensor light next to the power switch. */
static void BaseextMotionSensorLightOff(GameObjectRuntime *rt) {
    GameObjectRuntime *light;

    light = iObjectFindNearbyLight(rt, BASEEXT_TYPE_SENSOR_LIGHT);
    if (light != NULL && light->healthInfo->health > 0 && (light->flags0 & GOBJ_LIT)) {
        SysPostMessage(MSG_TOGGLE, SYS_MSG_IMMEDIATE, rt->id, light->id, 0, 0, 0, 0);
    }
}

static s32 BaseextSwitchCallback(s16 id) {
    int type;
    s32 ref;

    type = GOBJ_TYPE(id);
    if (type == BASEEXT_TYPE_SWITCH || type == BASEEXT_TYPE_SWITCH_B) {
        ref = gameObjectsInfo[id].refId;
        if (ref != -1) {
            type = GOBJ_TYPE(ref);
            if (type == BASEEXT_TYPE_SENSOR_POWER) {
                BaseextMotionSensorLightOff(gameObjectsInfo[id].runtime);
                SysPlayXA(XA_SENSORS_DISABLED, 0, 1);
                if (!gMissionFailed) {
                    SaveInternalTimer(alertTime);
                }
                LevelObjectiveComplete(OBJ_DISABLE_SENSORS);
                if (gMissionFailed) {
                    return 0;
                }
            }
        }
        return 1;
    }
    ref = gameObjectsInfo[id].refId;
    if (ref != -1 && gameObjectsInfo[ref].runtime->npcState == GOBJ_KIND_9) {
        return 1;
    }
    return 3;
}

static s32 BaseextQuipObjectCallback(s16 id) {
    s32 ref;
    s32 ok;

    ref = gameObjectsInfo[id].refId;
    ok = 1;
    if (ref != -1) {
        ok = (gameObjectsInfo[ref].runtime->flags0 >> 5) & 1; /* GOBJ_USED */
    }
    return ok;
}

static void BaseextSpecialObjectCallback(s16 id) {
    s32 ref;
    int type;
    s32 setting;

    ref = gameObjectsInfo[id].refId;
    if (ref != -1) {
        type = GOBJ_TYPE(ref);
        if (type == BASEEXT_TYPE_SWITCH) {
            LevelObjectiveAdd(OBJ_DISABLE_SENSORS, id);
        } else if (type == BASEEXT_TYPE_SENSOR_POWER) {
            if (gObjectives == NULL || !(gObjectives->completed & (1 << OBJ_DISABLE_SENSORS))) {
                if (!gMissionFailed) {
                    LevelMissionFailed(OBJ_DISABLE_SENSORS, XA_SENSORS_TRIPPED, 1);
                }
                BaseextAlert();
            }
        }
    } else {
        setting = gameObjectsInfo[id].pathStart;
        ObjectUpdateAmbientObjectSetting(id, BASEEXT_TYPE_AMBIENT_ZONE);
        if (setting == AMBIENT_SNOW) {
            if (!snowActive) {
                snowActive = 1;
                ParticleStartSnow();
            }
        } else if (snowActive) {
            snowActive = 0;
            ParticleStopSnow();
        }
    }
}

static s32 BaseextAmbientSoundIndex(void) {
    return SND_WIND;
}

static void *BaseextLockedString(void) {
    SysSoundQueueXA(-1, XA_LOCKED_HINT);
    StringContactMeiXingMsg();
    return gLockCodeRequiredMsg;
}

static void *BaseextUseString(s16 id) {
    int type;

    type = GOBJ_TYPE(id);
    if (type == BASEEXT_TYPE_CHARGE) {
        return placeExplosiveText;
    }
    if (type == BASEEXT_TYPE_SWITCH || type == BASEEXT_TYPE_SWITCH_B) {
        return motionSensorPowerText;
    }
    return NULL;
}

static void BaseextKeyCallback(void) {
    LevelObjectiveComplete(OBJ_ELIMINATE_GABREK);
}

void iBaseextInit(s32 mode) {
    BaseextAnim *anim;
    GameObjectRuntime *rt;
    GameObjectInfo *info;
    int i;
    int type;
    u8 indexed;
    u32 *words;
    s32 bit;
    s32 misalign;
    s32 word;
    u32 mask;

    anim = (BaseextAnim *)gameObjectsInfo[gPlayerOffset].runtime->anim;
    EGSDisplayRegisterFogScrim(&fogScrim);
    alertTime = 0;
    chargesTotal = 0;
    chargesPlanted = 0;
    tankHitWarned = 0;
    snowActive = 1;
    ParticleStartSnow();
    ParticleInitBreath();
    baseextObjectives.primaryTexts[0] = chargesObjectiveText;
    baseextObjectives.primaryTexts[4] = missilesObjectiveText;
    SaveObjectivesNTimersReinit(&baseextObjectives, (s32)&alertTime);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_PLANT_CHARGES, -1);
        LevelObjectiveAdd(OBJ_ELIMINATE_GABREK, -1);
        LevelObjectiveAdd(OBJ_REACH_BUNKER, -1);
        if (gObjectives != NULL) {
            gObjectives->unk24 |= 1 << PARAM_CHARGES_INTACT;
        }
    }
    skipIntroMovie = mode == 3;
    DamageSetDamagedCallback(BaseextDamagedCallback);
    DamageSetDestroyedCallback(BaseextDestroyedCallback);
    LevelSetEOLCallback(BaseextEOLCallback);
    UseSetLevSpecObjCallback(BaseextChargePlantedCallback);
    UseSetSwitchCallback(BaseextSwitchCallback);
    ObjectSetQuipObjectCallback(BaseextQuipObjectCallback);
    ObjectSetSpecialObjectCallback(BaseextSpecialObjectCallback);
    ObjectSetAmbientSndIdxCallback(BaseextAmbientSoundIndex);
    SetLockedStringCallback(BaseextLockedString);
    SetUseStringCallback(BaseextUseString);
    PickupSetKeyCallback(BaseextKeyCallback);
    WeaponSetWeaponFiredCallback(BaseextWeaponFiredCallback);
    EGSDisplayQueueInterrupt((void (*)(void))BaseextCheckPlayerLit, 0x28, (s32)anim);
    SysStopSong(0, SND_WIND);
    SysStopSong(0, SND_ALERT_MUSIC);
    if (alertTime != 0) {
        if (alertTime != ALERTED) {
            SysExeTickQueueTimer(BaseextSetAlert, alertTime - gSystemTick, 0);
        } else {
            BaseextSetAlert((s32)gObjPlayer);
        }
    }
    for (i = 0; i < gLevelGameObjCount; i++) {
        rt = gameObjectsInfo[i].runtime;
        type = GOBJ_TYPE(i);
        if (!gLevelAlerted && i != GOBJ_ID_666 &&
            gameObjectsModelInfo[gameObjectsInfo[i].modelIndex].type == BASEEXT_TYPE_ALERT_LIGHT) {
            SysPostMessage(MSG_TOGGLE, 2, SYS_MSG_LEVEL, i, 0, 0, 0, 0);
        } else if (type == BASEEXT_TYPE_CHARGE) {
            chargesTotal++;
            if (rt->flags0 & GOBJ_USED) {
                chargesPlanted++;
                ((BaseextAnim *)rt->anim)->flags &= ~ANIM_HIDDEN;
            }
        } else if (type == BASEEXT_TYPE_MISSILE) {
            indexed = (*(u32 *)rt & (GOBJ_LIT | GOBJ_USED)) == GOBJ_USED; /* word load of flags0 */
            missilesTotal++;
            if (indexed) {
                if (rt->move != NULL && !PathObjectIsAtPoint(rt, PathGetNumPoints(rt) - 1)) {
                    indexed = 0;
                }
                if (indexed) {
                    missilesIndexed++;
                }
            }
        } else if (type == BASEEXT_TYPE_AMBIENT_ZONE) {
            if (gameObjectsInfo[i].refId == -1) {
                info = &gameObjectsInfo[(s16)i];
                if (info->flags24 & 0x20) {
                    BaseextSpecialObjectCallback(i);
                }
            }
        }
    }
    if (!OBJECTIVE_DONE(OBJ_PLANT_CHARGES)) {
        /* bit test tolerant of an unaligned base */
        words = gWeaponsAvailable;
        bit = WEAPON_C4;
        misalign = (u32)words & 3;
        if (misalign) {
            bit = misalign * 8 + WEAPON_C4;
            words = (u32 *)((u32)words & ~3);
        }
        word = bit >> 5;
        mask = 1 << (bit & 0x1F);
        if (!(words[word] & mask)) {
            WeaponAdd(WEAPON_C4, chargesTotal);
        }
    }
    BaseextUpdateChargesText();
    if (gLevelSpecificNpcID != -1 && gLevelSpecificNpcID != GOBJ_ID_666 &&
        gameObjectsModelInfo[gameObjectsInfo[gLevelSpecificNpcID].modelIndex].type == BASEEXT_TYPE_GABREK) {
        gLevelSpecificNpcName = gabrekName;
        gameObjectsInfo[gLevelSpecificNpcID].runtime->npc->nameMsgId = 0xB;
    }
    gDefaultLevelDmgFX = 11;
}

/* BASEEXT2 countdown expired: the first visible armed charge goes off and takes the base with it. */
static void Baseext2CountdownExpired(void) {
    EGSListNode *node;
    int id;
    GameObjectRuntime *rt;

    if (!gDeviceDetonated) {
        for (node = ((BaseextCamera *)*gCamera)->objects; node != NULL; node = node->next) {
            id = ((BaseextDisplayObj *)node->data)->id;
            if ((id & 0x2000) && (id &= 0x3FF) != GOBJ_ID_666 &&
                gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == BASEEXT_TYPE_CHARGE) {
                rt = gameObjectsInfo[id].runtime;
                if (rt->healthInfo->health > 0) {
                    iBaseextDetonateExplosives(rt);
                }
                break;
            }
        }
        iBaseextExplosivesDeath(PARAM_BEAT_TIMER);
    }
}

static void Baseext2DestroyedCallback(s16 id, s16 by) {
    BaseextCheckChargeDestroyed(id, by, PARAM_CHARGES_INTACT);
}

void iBaseext2Init(s32 mode) {
    s16 i;
    GameObjectRuntime *rt;

    EGSDisplayRegisterFogScrim(&fogScrim);
    tankHitWarned = 0;
    InterfaceStartCountdownAfterGameCam(0xB4, 0, Baseext2CountdownExpired);
    ParticleStartSnow();
    ParticleInitBreath();
    SaveObjectivesNTimersReinit(&baseextObjectives, 0);
    skipIntroMovie = mode == 3;
    BaseextSetAlert((s32)gObjPlayer);
    LevelObjectiveAdd(OBJ_ESCAPE_GATE, -1);
    if (gObjectives != NULL) {
        gObjectives->unk24 |= (1 << PARAM_CHARGES_INTACT) | (1 << PARAM_BEAT_TIMER);
    }
    DamageSetDamagedCallback(BaseextDamagedCallback);
    DamageSetDestroyedCallback(Baseext2DestroyedCallback);
    ObjectSetAmbientSndIdxCallback(BaseextAmbientSoundIndex);
    LevelSetDirectionPointerFlag(1);
    for (i = 0; i < gLevelGameObjCount; i++) {
        if (i != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[i].modelIndex].type == BASEEXT_TYPE_CHARGE) {
            rt = gameObjectsInfo[i].runtime;
            ((BaseextAnim *)rt->anim)->flags &= ~ANIM_HIDDEN;
            rt->flags0 |= GOBJ_USED;
        }
    }
    gDefaultLevelDmgFX = 11;
}

void BunkerMissileAction(GameObjectRuntime *rt) {
    u8 done;
    s32 ref;
    u8 flags;

    PathHandleEx(rt, 0, 1, 1, -1, -1, &done);
    if (!done) {
        SysPostMessage(MSG_UPDATE, 4, rt->id, rt->id, 0, 0, 0, 0);
    } else {
        flags = rt->flags0;
        rt->flags0 = flags & ~(GOBJ_LIT | GOBJ_USED);
        if ((flags & GOBJ_ACTIVE) && !UseObjectAlreadyInList(rt->id)) {
            SysPostMessage(MSG_TRIGGER, SYS_MSG_IMMEDIATE, rt->id, rt->id, 0, 0, 0, 0);
        }
        ref = gameObjectsInfo[rt->id].refId;
        if (ref != -1) {
            gameObjectsInfo[ref].runtime->flags0 |= GOBJ_LIT;
            SysPostMessage(MSG_UPDATE, 4, rt->id, ref, 0, 0, 0, 0);
        }
    }
}

/* Misnamed in the map: rebuilds the "N missiles remaining" objective text. */
void seq_hans_death(void) {
    StringObjectiveObjectsRemaining2(missilesObjectiveText, missilesObjectiveFmt, moreText, mEmptyString, missilesIndexed, missilesTotal);
}

/* Complete a bunker objective; once the missiles are cataloged the exit opens. */
static void BunkerObjectiveComplete(s16 objective) {
    s32 bit;

    if (gObjectives != NULL) {
        bit = 1 << objective;
        if (!(gObjectives->unk18 & bit)) {
            LevelObjectiveAdd(objective, -1);
        }
        gObjectives->completed |= bit;
    }
    if (!gMissionFailed && OBJECTIVE_DONE(OBJ_CATALOG_MISSILES)) {
        SysPostMessage(MSG_UNLOCK, SYS_MSG_IMMEDIATE, gPlayerOffset, bunkerExitId, 0, 0, 0, 0);
    }
    LevelObjectiveComplete(objective);
}

static void BunkerDamagedCallback(s16 id, s16 by) {
    if (by == gPlayerOffset && !missileHitWarned && id != GOBJ_ID_666 &&
        gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == BASEEXT_TYPE_MISSILE) {
        missileHitWarned = 1;
        SysPlayXA(XA_DONT_HIT_MISSILES, 0, 1);
    }
}

/* A missile was destroyed: the warhead takes out the bunker. */
static void BunkerDestroyedCallback(s16 id) {
    VECTOR32 pos; /* never filled in */

    if (id != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == BASEEXT_TYPE_MISSILE) {
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        }
        gDeviceDetonated = 1;
        LevelMissionFailed(PARAM_MISSILES_INTACT, -1, 0);
        ParticleFireWaveDeath();
        ObjectBigExplosionFX(id, &pos, 0x1000, 5, 10);
        DamageKillAllPeople(gPlayerOffset, DAMAGE_EXPLOSION);
    }
}

/* A missile was cataloged. */
static void BunkerMissileCatalogedCallback(s16 id) {
    if (id != GOBJ_ID_666 && gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == BASEEXT_TYPE_MISSILE) {
        missilesIndexed++;
        if (missilesIndexed < missilesTotal) {
            StringInteractObjectsRemaining(missileIndexedFmt, missilesTotal - missilesIndexed);
            seq_hans_death();
            if (missilesIndexed == 1) {
                SysSoundQueueXA(-1, XA_FIRST_MISSILE_CATALOGED);
                GameSysSetLetterBoxMode(1);
                JoystickDeactivate();
                CASRequestAction(gPlayerOffset, CAS_ACTION_WATCH);
            }
            if (!gMissionFailed) {
                LevelMissionCtrMsg(gCheckpointMsg, 0);
                SaveCreateContinue();
            }
        } else {
            seq_hans_death();
            SysPlayXA(XA_ALL_MISSILES_CATALOGED, 0, 1);
            BunkerObjectiveComplete(OBJ_CATALOG_MISSILES);
        }
    }
}

static s32 BunkerSwitchCallback(s16 id) {
    int type;
    s32 ref;

    type = GOBJ_TYPE(id);
    if (type == BASEEXT_TYPE_SWITCH || type == BASEEXT_TYPE_SWITCH_B) {
        ref = gameObjectsInfo[id].refId;
        if (ref != -1) {
            type = GOBJ_TYPE(ref);
            if (type == BASEEXT_TYPE_LASER) {
                BaseextMotionSensorLightOff(gameObjectsInfo[id].runtime);
            } else if (type == BASEEXT_TYPE_MISSILE) {
                gameObjectsInfo[ref].runtime->flags0 |= GOBJ_LIT;
                SysPostMessage(MSG_UPDATE, 4, id, ref, 0, 0, 0, 0);
                TextStatusMessage(missileAccessInitiatedText, 0);
                return 0;
            }
        }
        return 1;
    }
    return 3;
}

static void *BunkerLockedString(void) {
    SysPlayXA(XA_OBJECTIVES_INCOMPLETE, 0, 1);
    return gObjectivesIncompleteMsg;
}

static void *BunkerUseString(s16 id) {
    int type;
    s32 ref;

    type = GOBJ_TYPE(id);
    if (type == BASEEXT_TYPE_MISSILE) {
        return missileName;
    }
    if (type == BASEEXT_TYPE_SWITCH || type == BASEEXT_TYPE_SWITCH_B) {
        ref = gameObjectsInfo[id].refId;
        if (ref != -1 && ref != GOBJ_ID_666 &&
            gameObjectsModelInfo[gameObjectsInfo[ref].modelIndex].type == BASEEXT_TYPE_MISSILE) {
            return missileAccessControlText;
        }
    }
    return NULL;
}

void iBunkerInit(s32 mode) {
    BaseextTexAnim *texAnim;
    GameObjectRuntime *rt;
    int i;
    int type;
    u8 indexed;

    texAnim = EGSDisplayInitTextureAnimation(bunkerTexAnimSource, bunkerTexAnimFrames, 6, 3, 0);
    texAnim->h = 0x10;
    texAnim->w = 0x10;
    bunkerExitId = -1;
    missilesTotal = 0;
    missilesIndexed = 0;
    missileHitWarned = 0;
    baseextObjectives.primaryTexts[4] = missilesObjectiveText;
    SaveObjectivesNTimersReinit(&baseextObjectives, (s32)&alertTime);
    SysStopSong(0, SND_WIND);
    skipIntroMovie = mode == 3;
    BaseextSetAlert((s32)gObjPlayer);
    if (gObjectives->unk18 == 0) {
        LevelObjectiveAdd(OBJ_CATALOG_MISSILES, -1);
        LevelObjectiveAdd(OBJ_REACH_ROOF, -1);
        if (gObjectives != NULL) {
            gObjectives->unk24 |= 1 << PARAM_MISSILES_INTACT;
        }
    }
    DamageSetDamagedCallback(BunkerDamagedCallback);
    DamageSetDestroyedCallback(BunkerDestroyedCallback);
    UseSetLevSpecObjCallback(BunkerMissileCatalogedCallback);
    UseSetSwitchCallback(BunkerSwitchCallback);
    SetLockedStringCallback(BunkerLockedString);
    SetUseStringCallback(BunkerUseString);
    if (alertTime != 0) {
        if (alertTime != ALERTED) {
            SysExeTickQueueTimer(BaseextSetAlert, alertTime - gSystemTick, 0);
        } else {
            BaseextSetAlert((s32)gObjPlayer);
        }
    }
    for (i = 0; i < gLevelGameObjCount; i++) {
        rt = gameObjectsInfo[i].runtime;
        type = GOBJ_TYPE(i);
        if (type == BASEEXT_TYPE_MISSILE) {
            indexed = (*(u32 *)rt & (GOBJ_LIT | GOBJ_USED)) == GOBJ_USED; /* word load of flags0 */
            missilesTotal++;
            if (indexed) {
                if (rt->move != NULL && !PathObjectIsAtPoint(rt, PathGetNumPoints(rt) - 1)) {
                    indexed = 0;
                }
                if (indexed) {
                    missilesIndexed++;
                }
            }
        } else if (type == BASEEXT_TYPE_BUNKER_EXIT) {
            bunkerExitId = i;
        }
    }
    seq_hans_death();
    gDefaultLevelDmgFX = 11;
}

/* Alert light helpers: the light's flashlight handle is kept in its refId. */
static void AlertLightInitFlashlight(LightRuntime *rt, BaseextFlashlight *light) {
    EGSDisplayFlashlightInit(light);
    EGSDisplayFlashlightParams(light, 0x78, 0xE, 4);
    light->color = 0xFF; /* red */
}

/* Switch on: start spinning. */
static void AlertLightStart(LightRuntime *rt) {
    VECTOR32 spin;

    MovementAddGobj(rt);
    spin.vz = 0;
    spin.vx = 0;
    spin.vy = 0xE38E3;
    rt->move->unkE0 = spin;
    EGSDisplayFlashlightOn(gameObjectsInfo[rt->id].refId);
}

static void AlertLightStop(LightRuntime *rt) {
    MovementRemoveGobj(rt);
    EGSDisplayFlashlightOff(gameObjectsInfo[rt->id].refId);
}

void ALERTLIGHTObjDispatch(SysMsg *msg) {
    LightRuntime *rt;
    BaseextFlashlight *light;

    rt = (LightRuntime *)gameObjectsInfo[msg->to].runtime;
    switch (msg->id) {
    case MSG_ACTIVATE:
        rt->flags0 |= GOBJ_ACTIVE;
        if (rt->healthInfo->health > 0 && (rt->flags0 & GOBJ_ON)) {
            AlertLightStart(rt);
        }
        CobjAddBulletCollisionBoxGobj(rt, 1, 0, 0);
        break;
    case MSG_DEACTIVATE:
        rt->flags0 &= ~GOBJ_ACTIVE;
        if (rt->healthInfo->health > 0 && (rt->flags0 & GOBJ_ON)) {
            AlertLightStop(rt);
        }
        CobjRemoveBulletCollisionBoxGobj(rt);
        break;
    case MSG_KILLED:
    case MSG_RESTORE_STATE:
        if (rt->healthInfo->health <= 0) {
            rt->flags23 |= GOBJ_DESTROYED;
            rt->flags0 &= ~GOBJ_ON;
            AlertLightStop(rt);
        }
        break;
    case MSG_TOGGLE:
        if (rt->healthInfo->health > 0) {
            rt->flags0 ^= GOBJ_ON;
            if (rt->flags0 & GOBJ_ON) {
                EGSAnimHideDetailDef(rt->anim);
                if (rt->flags0 & GOBJ_ACTIVE) {
                    AlertLightStart(rt);
                }
            } else {
                EGSAnimShowDetailDef(rt->anim);
                if (rt->flags0 & GOBJ_ACTIVE) {
                    AlertLightStop(rt);
                }
            }
        }
        break;
    case MSG_INIT:
        LevelCreateGOBJ(rt->id, 0);
        rt->kind = GOBJ_KIND_LIGHT;
        TargetInitGobj(rt, &lightTargetInfo, 0, 0);
        rt->cas = NULL;
        rt->drawRange = 0xA0;
        rt->anim->cachedLight = 0;
        rt->anim->lightAttr = ANIM_LIGHT_FIXED | 7;
        rt->flags0 |= GOBJ_ON;
        rt->flags0 &= ~(GOBJ_ACTIVE | GOBJ_DEAD);
        MovementGobjInit(rt, 0, 0, 0, 0);
        PhysicsGobjBasicInit(rt, 0x2000, 1);
        CollisionGobjBasicInit(rt, rt->move->pos.vy, 0x666, 0x1000, 0x800, 0);
        light = EGSMemMalloc(0x40);
        gameObjectsInfo[rt->id].refId = (s32)light;
        AlertLightInitFlashlight(rt, light);
        EGSDisplayFlashlightFrame(light, rt->anim->frame, 0);
        break;
    }
}

void SPOTLIGHTObjDispatch(SysMsg *msg) {
    LightRuntime *rt;
    BaseextFlashlight *light;
    EGSFrame *frame;
    MoveInfo *move;
    VECTOR32 saved;
    u8 done;
    s32 timer;

    rt = (LightRuntime *)gameObjectsInfo[msg->to].runtime;
    switch (msg->id) {
    case MSG_UPDATE:
        /* Sweep while switched on; once off, keep going until the timer runs out. */
        if ((rt->healthInfo->health > 0 && (rt->flags0 & GOBJ_ON)) ||
            (timer = LIGHT_TIMER(rt) - 1, LIGHT_SET_TIMER(rt, timer), LIGHT_TIMER(rt) != 0)) {
            frame = rt->anim->frame;
            move = rt->move;
            saved.vx = frame->pos.vx;
            saved.vy = frame->pos.vy;
            saved.vz = frame->pos.vz;
            frame->pos.vx = move->pos.vx;
            frame->pos.vy = move->pos.vy;
            frame->pos.vz = move->pos.vz;
            PathHandleEx(rt, gObjPathScaleVector, 1, 0, -1, -1, &done);
            frame->pos.vx += rt->move->pendingMove.vx;
            frame->pos.vy += rt->move->pendingMove.vy;
            frame->pos.vz += rt->move->pendingMove.vz;
            rt->move->pendingMove.vx = 0;
            rt->move->pendingMove.vy = 0;
            rt->move->pendingMove.vz = 0;
            rt->move->pos.vx = frame->pos.vx;
            rt->move->pos.vy = frame->pos.vy;
            rt->move->pos.vz = frame->pos.vz;
            frame->pos.vx = saved.vx;
            frame->pos.vy = saved.vy;
            frame->pos.vz = saved.vz;
            EGSFrameLookAtPoint(frame, 0, &move->pos, 0);
            if (rt->flags0 & GOBJ_ACTIVE) {
                SysPostMessage(MSG_UPDATE, 4, rt->id, rt->id, 0, 0, 0, 0);
            }
        }
        break;
    case MSG_ACTIVATE:
        rt->flags0 |= GOBJ_ACTIVE;
        if (rt->healthInfo->health > 0 && (rt->flags0 & GOBJ_ON)) {
            EGSDisplayFlashlightOn(gameObjectsInfo[rt->id].refId);
            SysPostMessage(MSG_UPDATE, 4, rt->id, rt->id, 0, 0, 0, 0);
        }
        CobjAddBulletCollisionBoxGobj(rt, 1, 0, 0);
        break;
    case MSG_DEACTIVATE:
        rt->flags0 &= ~GOBJ_ACTIVE;
        if (rt->healthInfo->health > 0 && (rt->flags0 & GOBJ_ON)) {
            EGSDisplayFlashlightOff(gameObjectsInfo[rt->id].refId);
        }
        CobjRemoveBulletCollisionBoxGobj(rt);
        break;
    case MSG_KILLED:
    case MSG_RESTORE_STATE:
        if (rt->healthInfo->health <= 0) {
            EGSAnimShowDetailDef(rt->anim);
            rt->anim->cachedLight = 0;
            rt->anim->lightAttr = ANIM_LIGHT_FIXED | 4;
            if (rt->flags0 & GOBJ_ON) {
                rt->flags0 &= ~GOBJ_ON;
                EGSDisplayFlashlightOff(gameObjectsInfo[rt->id].refId);
            }
        }
        break;
    case MSG_TOGGLE:
        if (rt->healthInfo->health > 0) {
            rt->flags0 ^= GOBJ_ON;
            if (rt->flags0 & GOBJ_ON) {
                rt->anim->cachedLight = 0;
                rt->anim->lightAttr = ANIM_LIGHT_FIXED | 0xC;
                if (rt->flags0 & GOBJ_ACTIVE) {
                    EGSDisplayFlashlightOn(gameObjectsInfo[rt->id].refId);
                }
            } else {
                rt->anim->cachedLight = 0;
                rt->anim->lightAttr = ANIM_LIGHT_FIXED | 4;
                if (rt->flags0 & GOBJ_ACTIVE) {
                    EGSDisplayFlashlightOff(gameObjectsInfo[rt->id].refId);
                }
            }
        }
        break;
    case MSG_INIT:
        LevelCreateGOBJ(rt->id, 0);
        rt->kind = GOBJ_KIND_LIGHT;
        TargetInitGobj(rt, &lightTargetInfo, 0, 0);
        rt->cas = NULL;
        rt->drawRange = 0xC8;
        rt->anim->cachedLight = 0;
        rt->anim->lightAttr = ANIM_LIGHT_FIXED | 0xC;
        rt->flags0 |= GOBJ_ON;
        rt->flags0 &= ~(GOBJ_ACTIVE | GOBJ_DEAD);
        if (rt->anim->flags2 & 8) {
            rt->flags20 |= 0x80;
        }
        PathSetupEX(rt, 1);
        if (rt->move != NULL) {
            PathGetPoint(rt, 0, &rt->move->pos);
            rt->move->pos.vy = -rt->move->pos.vy;
        }
        light = EGSMemMalloc(0x40);
        gameObjectsInfo[rt->id].refId = (s32)light;
        EGSDisplayFlashlightInit(light);
        EGSDisplayFlashlightFrame(light, rt->anim->frame, 0);
        EGSDisplayFlashlightParams(light, 0x96, 0xC, 6);
        LIGHT_SET_TIMER(rt, 12);
        break;
    }
}
