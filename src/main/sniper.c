#include "common.h"
#include "onevector.h"
#include "gameobj.h"
#include "gobj.h"
#include "cobj.h"
#include "gamecam.h"
#include "interface.h"
#include "player.h"
#include "strings.h"
#include "system.h"
#include "target.h"
#include "text.h"
#include "weapon.h"
#include "sniper.h"
#include "egsdisp.h"
#include "camera.h"
#include "animate.h"
#include "damage.h"
#include "egsgeom.h"
#include "level.h"
#include "los.h"
#include "npc.h"
#include "particle.h"
#include "sprite.h"

/* sniper.c's data, defined in original order (docs/data_layout.md). */


/* GameCameraCheckMode mode of the sniper/scope view */
#define GAMECAM_MODE_SNIPER 16

/* Camera move slots (CameraAccessMoveInfo index) */

#define SNIPER_FOV_DEFAULT 0x33B
#define SNIPER_FOV_WIDE 0xB5

typedef enum AimMode {
    AIM_NONE = -1,
    AIM_GRENADE,
    AIM_GUN,
    AIM_SCOPE
} AimMode;

/* Hit id of a LOS intersection: the object index, or -1 when it is not an object */
#define LOS_HIT_ID(hit) ((hit) != NULL && (hit)->type == LOS_HIT_GOBJ ? (hit)->owner->owner & EGS_ANIM_OWNER_INDEX : -1)

#define SNIPER_LOS_DISTANCE 0x1900

/* .sdata */
s32 gSniperMode = SNIPER_MODE_OFF;
SniperView gSniperView = { 0xC0, 0x78, 0, 0 }; /* interface.c places it */
u8 mCameraIsActive = 0;
s32 gSniperBonesHit = 0;
s16 gSniperGobjHit = 0;
s16 gSniperGobjBoxHit = 0;
static u16 mHeadShotString = 0xFFFF; /* "Head Shot" marker text, 0xFFFF when none */
static s32 mSniperRifleFov = SNIPER_FOV_DEFAULT;      /* scope camera fov, kept between uses */
static s32 mNightvisionRifleFov = SNIPER_FOV_DEFAULT; /* game camera fov in nightvision mode */
s32 sWindowCount = 0;

/* .sbss */
static s32 mSniperUnused0;   /* only SniperInit touches these three */
static s32 mSniperUnusedId;
static s32 mSniperUnused1;
static s32 mAimModeMask; /* bit n: AimMode n active */
static s32 mHitDmgFX;    /* surface damage fx of what the LOS hit */
static u8 mLOSNoHit;     /* the aim LOS hit nothing */
static u8 mLOSWindowHit;

/* the game camera (system.h declares gCamera as void **) */
/* Line-of-sight result (.bss) */
static VECTOR mTargetPos;
static VECTOR mTargetNormal;
static LOSHit mTargetHit;
static CobjInfo mLOSWindowInfo; /* sector info of the window the LOS hit */
s32 SniperCamModeInit(Camera *cam);
s32 SniperCamModePreUpdate(Camera *cam);
s32 SniperCamModeUpdate(Camera *cam);

/* .data */
static CameraModeFuncs mCameraModeFuncs = {
    SniperCamModeInit,
    SniperCamModePreUpdate,
    SniperCamModeUpdate,
    {
        { 0, 1, 0, -1, -1, -1, -1 },
        { 0, 1, 2, -1, -1, -1, -1 },
        { 0, 1, 0, -1, -1, -1, -1 },
        { 0, 1, 0, -1, -1, -1, -1 },
        { 0, 2, 2, -1, -1, -1, -1 },
        { 0, 0, -1, -1, -1, -1, -1 },
        { 0, 2, 2, -1, -1, -1, -1 },
        { 0, 2, 2, -1, -1, -1, -1 },
        { 1, 0, -1, -1, -1, -1, -1 },
    },
};
static CameraModeParams mCameraModeParams = {
    0,
    SNIPER_FOV_WIDE,
    {
        { { 0xA0000, 0xA0000, 0xA0000 }, { 0x3320, 0x1980, 0x3320 }, { 0x400, 0x100, 0x400 } },
        { { 0xA0000, 0xA0000, 0xA0000 }, { 0x3320, 0x3320, 0x3320 }, { 0x100, 0x100, 0x100 } },
        { { 0xA0000, 0xA0000, 0xA0000 }, { 0x3320, 0x3320, 0x3320 }, { 0x100, 0x100, 0x100 } },
        { { 0xA0000, 0xA0000, 0xA0000 }, { 0x3320, 0x1980, 0x3320 }, { 0x400, 0x100, 0x400 } },
        { { 0x1000000, 0x1000000, 0x1000000 }, { 0x2466, 0x2466, 0x2466 }, { 0x200, 0x200, 0x200 } },
        { { 0xA0000, 0, 0 }, { 0x9980, 0, 0 }, { 0x400, 0, 0 } },
        { { 0x1000000, 0x1000000, 0x1000000 }, { 0x122D, 0x122D, 0x122D }, { 0x100, 0x100, 0x100 } },
        { { -0xB000, -0xB000, -0xB000 }, { -0xB60B, -0xB60B, -0xB60B }, { 0x1000, 0x1000, 0x1000 } },
        { { 0x2D82D, 0, 0 }, { 0x5B05B, 0, 0 }, { 0x800, 0, 0 } },
    },
};

extern void (*gHitNPCCallback)(s16 id, s32 bones);

/* gSniperBonesHit bits (HMDLOSLoop) */
#define BONE_HEAD 1
#define BONES_HANDS 0x6000
#define BONE_ARMOR 0x8000

/* Damage action of a body-armor hit (DamageGOBJ) */
#define DAMAGE_ACTION_ARMOR 0x892
#define DAMAGE_ACTION_KILL 0x58
#define NEAR_DISTANCE 0x3C0


s32 HMDLOSLoop(EGSAnim *anim);

void SniperCheckLOS(GameObjectRuntime *rt);
static int SniperGetAimMode(void);
static void SniperAimModeOn(int mode);
static void SniperAimModeOff(void);

void SniperInit(void) {
    mSniperUnusedId = -1;
    mSniperUnused0 = 0;
    mSniperUnused1 = 0;
    mHeadShotString = 0xFFFF;
    mAimModeMask = 0;
}

/* Highest active aim mode, AIM_NONE for none. */
static int SniperGetAimMode(void) {
    int flags = mAimModeMask;
    int i = AIM_SCOPE;

    while (!((flags >> i) & 1)) {
        if (--i < 0) {
            break;
        }
    }
    return i;
}

static void SniperAimModeOn(int mode) {
    if (SniperGetAimMode() < mode) {
        switch (mode) {
        case AIM_GRENADE:
            GameCameraSetModeGrenade(1, 0, 0);
            gSniperMode = SNIPER_MODE_AIM;
            break;
        case AIM_GUN:
            GameCameraSetModeAim(1, 0, 0);
            gSniperMode = mode;
            EGSDisplayDeleteAnim(gCamera->display, gObjPlayer->anim);
            break;
        case AIM_SCOPE:
            GameCameraSetModeSniper(1, 0, 0);
            if (gCurrentWeapon == WEAPON_NIGHTVISION_RIFLE) {
                gSniperMode = SNIPER_MODE_NIGHTVISION;
                InterfaceSetMode(IFACE_MODE_NIGHTVISION);
                gCamera->access.vec.vx = mNightvisionRifleFov;
                gCamera->access.apply = 1;
                CameraAccessMoveInfo(gCamera, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_GOAL);
            } else if (gCurrentWeapon == WEAPON_SNIPER_RIFLE) {
                gSniperMode = mode;
                InterfaceSetMode(IFACE_MODE_SCOPE);
                gSniperCam.access.vec.vx = mSniperRifleFov;
                gSniperCam.access.apply = 1;
                CameraAccessMoveInfo(&gSniperCam, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_GOAL);
            } else if (gCurrentWeapon == WEAPON_VIRAL_SCANNER) {
                gSniperMode = SNIPER_MODE_SCANNER;
                InterfaceSetMode(IFACE_MODE_SCANNER);
            }
            EGSDisplayDeleteAnim(gCamera->display, gObjPlayer->anim);
            break;
        case AIM_NONE:
        default:
            return;
        }
    }
    if (mode >= 0 && mode < 3) {
        mAimModeMask |= 1 << mode;
    }
}

/* A camera parameter's target: the first word only for a scalar, else the vector
 * (which overruns a scalar destination, as the original did) */
/* CAMERA_MOVE_GOAL into a scalar */
#define CAMERA_PARAM_TARGET(m, dst)            \
    if ((m).type == CAMERA_VALUE_SCALAR) {     \
        (dst) = (m).goal.vx;                   \
    } else {                                   \
        *(VECTOR *)&(dst) = (m).goal;          \
    }

static void SniperAimModeOff(void) {
    int mode = SniperGetAimMode();

    switch (mode) {
    case AIM_GRENADE:
        GameCameraSetModeGrenade(0, 0, 0);
        break;
    case AIM_GUN:
        GameCameraSetModeAim(0, 0, 0);
        goto add_anim;
    case AIM_SCOPE:
        if (GameCameraCheckMode(GAMECAM_MODE_SNIPER)) {
            if (gCurrentWeapon == WEAPON_NIGHTVISION_RIFLE) {
                CAMERA_PARAM_TARGET(gCamera->move[CAMERA_MOVE_FOV], mNightvisionRifleFov);
            } else if (gCurrentWeapon == WEAPON_SNIPER_RIFLE) {
                CAMERA_PARAM_TARGET(gSniperCam.move[CAMERA_MOVE_FOV], mSniperRifleFov);
            }
        }
        GameCameraSetModeSniper(0, 0, 0);
    add_anim:
        EGSDisplayAddAnim(gCamera->display, gObjPlayer->anim);
        gObjPlayer->anim->flags &= ~EGS_ANIM_UNPOSED;
        break;
    case AIM_NONE:
    default:
        return;
    }
    gSniperMode = SNIPER_MODE_OFF;
    if (gInterfaceCurrentMode) {
        InterfaceSetMode(IFACE_MODE_NORMAL);
    }
    mAimModeMask &= ~(1 << mode);
    mode = SniperGetAimMode();
    if (mode >= 0) {
        mAimModeMask &= ~(1 << mode);
        SniperAimModeOn(mode);
    }
}

u8 SniperSetMode(u8 on) {
    int mode;

    if (on == 1) {
        if ((gCurrentWeapon == WEAPON_NIGHTVISION_RIFLE || gCurrentWeapon == WEAPON_SNIPER_RIFLE ||
             gCurrentWeapon == WEAPON_VIRAL_SCANNER) &&
            gObjPlayer->cas->active != 8) {
            mode = AIM_SCOPE;
        } else {
            mode = AIM_GUN;
            if (gCurrentWeapon == WEAPON_GRENADE || gCurrentWeapon == WEAPON_GAS_GRENADE) {
                mode = AIM_GRENADE;
            }
        }
        SniperAimModeOn(mode);
    } else {
        SniperAimModeOff();
    }
    return gSniperMode != SNIPER_MODE_OFF;
}

u8 SniperToggleMode(void) {
    return SniperSetMode(gSniperMode == SNIPER_MODE_OFF);
}

s32 SniperSetupCamera(void) {
    CameraInit(&gSniperCam, 0, 0, 0, SNIPER_FOV_DEFAULT, &gSniperView, 2, 1000, &mCameraModeFuncs,
               &mCameraModeParams, 0, 0);
    CameraSetParent(&gSniperCam, gCamera);
    gSniperCam.access.vec.vx = SNIPER_FOV_WIDE;
    gSniperCam.access.apply = 1;
    CameraAccessMoveInfo(&gSniperCam, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_MIN);
    gSniperCam.access.vec.vx = SNIPER_FOV_DEFAULT;
    gSniperCam.access.apply = 1;
    CameraAccessMoveInfo(&gSniperCam, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_MAX);
    mSniperRifleFov = SNIPER_FOV_DEFAULT;
    mNightvisionRifleFov = SNIPER_FOV_DEFAULT;
    return 1;
}

Camera *SniperGetCam(void) {
    switch ((u32)gSniperMode) {
    case SNIPER_MODE_SCOPE:
        return &gSniperCam;
    case SNIPER_MODE_NIGHTVISION:
    case SNIPER_MODE_SCANNER:
        return gCamera;
    }
    return NULL;
}

/* Where the aim LOS ends; *outId gets the NPC whose bones it hit, else -1. */
VECTOR *SniperGetTarget(s32 *outId) {
    s32 id;
    s32 result;

    result = -1;
    if (outId != NULL) {
        if (mTargetHit.type == LOS_HIT_GOBJ) {
            id = LOS_HIT_ID(&mTargetHit);
            if (id >= 0 && id < gLevelGameObjCount &&
                gameObjectsInfo[id].runtime->kind == GOBJ_KIND_NPC && gSniperBonesHit) {
                result = id;
            }
        }
        *outId = result;
    }
    return &mTargetPos;
}

void TextChangeStringDuration(u16 str, s32 ticks);
u16 TextAddMarker(u16 id, void *msg, s32 duration, s32 arg3);
void SniperCheckHits(s32 weapon) {
    s32 count = losSortedCount;
    s32 i;
    s32 id;
    LOSHit *hit;
    GameObjectRuntime *obj;
    s32 bones;

    gSniperBonesHit = 0;
    gSniperGobjHit = -1;
    gSniperGobjBoxHit = -1;
    for (i = 0; i < count; i++) {
        hit = losHitsSorted[i];
        id = LOS_HIT_ID(hit);
        if (hit->type != LOS_HIT_WINDOW) {
            losBlocker = hit;
        }
        if (id == -1) {
            if (hit->type == LOS_HIT_WINDOW) {
                continue;
            }
            return;
        }
        obj = gameObjectsInfo[id].runtime;
        if (obj->kind != GOBJ_KIND_NPC) {
            return;
        }
        bones = HMDLOSLoop(obj->anim);
        if (bones != 0) {
            gSniperBonesHit = bones;
            gSniperGobjHit = id;
            /* head shot on a live NPC */
            if (!(bones & BONE_HEAD) || obj->healthInfo->health <= 0 || gSniperMode != SNIPER_MODE_AIM) {
                return;
            }
            if (weapon != WEAPON_TASER && gWeaponInfo[weapon].clipSize * (gWeaponInfo[weapon].spareClips + 1) == 0) {
                return;
            }
            if (gSysInfo.level == LEVEL_PARK2) {
                return;
            }
            if (mHeadShotString == 0xFFFF) {
                mHeadShotString = TextAddMarker(id, gHeadShotMsg, 40, 0);
            } else {
                TextChangeStringDuration(mHeadShotString, 40);
            }
            return;
        }
        gSniperGobjBoxHit = id;
    }
}

/* Camera parameter: a scalar (first word only) or a full vector */
#define CAMERA_FRAME() (gCamera->display->frame)

#define LOS_REQUEST_INIT(req, fromv, field, dirv)   \
    (req).from = &(fromv);                          \
    (req).fromObj = rt;                             \
    (req).toObj = NULL;                             \
    (req).field = &(dirv);                          \
    (req).distance = SNIPER_LOS_DISTANCE;           \
    (req).noHit = &mLOSNoHit;                       \
    (req).hitPos = &mTargetPos;                     \
    (req).hitNormal = &mTargetNormal;               \
    (req).hitInfo = NULL;                           \
    (req).windowHit = &mLOSWindowHit;               \
    (req).windowInfo = &mLOSWindowInfo;

void TextRemoveString(u16 str);
void SniperCheckLOS(GameObjectRuntime *rt) {
    s32 weapon = gCurrentWeapon;
    u32 i;
    LOSHit *blocker;
    VECTOR dir;
    VECTOR pos;
    VECTOR unused; /* unused; keeps the original stack layout */

    if (gSniperMode == SNIPER_MODE_AIM) {
        if (weapon == WEAPON_GRENADE || weapon == WEAPON_GAS_GRENADE) {
            CAMERA_MOVE_GOAL(gCamera->move[CAMERA_MOVE_ANGLE], dir);
            CameraAccessFrameInfo(gCamera, CAMERA_ACCESS_GET, CAMERA_FRAME_LEAD, CAMERA_FRAME_FIELD_POS);
            pos = gCamera->access.vec;
        } else {
            VECTOR a;
            VECTOR b;
            s32 unused[2]; /* unused; keeps the original stack layout */

            CAMERA_MOVE_GOAL(gCamera->move[CAMERA_MOVE_ANGLE], a);
            CAMERA_MOVE_GOAL(gCamera->move[CAMERA_MOVE_VIEW_ANGLE], b);
            dir.vx = a.vx - b.vx;
            dir.vy = a.vy - b.vy;
            dir.vz = a.vz - b.vz;
            pos.vx = CAMERA_FRAME()->matrix.t[0];
            pos.vy = CAMERA_FRAME()->matrix.t[1];
            pos.vz = CAMERA_FRAME()->matrix.t[2];
            pos.vy = -pos.vy;
        }
        {
            LOSRequest req;

            LOS_REQUEST_INIT(req, pos, angles, dir);
            _LOSPointAlongAngleDirectionYXZ(&req);
        }
        AnimateGobjRequestAim(rt, &mTargetPos, 0, 0);
    } else {
        VECTOR eye;
        VECTOR fwd;
        LOSRequest req;

        eye.vx = CAMERA_FRAME()->matrix.t[0];
        eye.vy = CAMERA_FRAME()->matrix.t[1];
        eye.vz = CAMERA_FRAME()->matrix.t[2];
        eye.vy = -eye.vy;
        fwd.vx = CAMERA_FRAME()->matrix.m[0][2];
        fwd.vy = CAMERA_FRAME()->matrix.m[1][2];
        fwd.vz = CAMERA_FRAME()->matrix.m[2][2];
        fwd.vy = -fwd.vy;
        LOS_REQUEST_INIT(req, eye, dir, fwd);
        _LOSPointAlongDirection(&req);
    }
    SniperCheckHits(weapon);
    if (mHeadShotString != 0xFFFF) {
        if (!TextIsStringShowing(mHeadShotString)) {
            mHeadShotString = 0xFFFF;
        } else if (gSniperGobjHit == -1 || !(gSniperBonesHit & BONE_HEAD)) {
            TextRemoveString(mHeadShotString);
            mHeadShotString = 0xFFFF;
        }
    }
    blocker = losBlocker;
    if (blocker != NULL) {
        mTargetPos = blocker->point;
        mTargetNormal = blocker->normal;
        mTargetHit = *blocker;
        mHitDmgFX = losBlocker->u.face->hdr.half.material;
        mHitDmgFX &= 0x3F;
    } else {
        mLOSNoHit = 1;
    }
    for (i = 0; i < losWindowCount; i++) {
        sWindowArray[i] = losWindowArray[i];
    }
    sWindowCount = losWindowCount;
}

void SniperUpdate(void) {
    if (gSniperMode) {
        SniperCheckLOS(gameObjectsInfo[gPlayerOffset].runtime);
    }
    if (!mCameraIsActive && gSniperView.h && gSniperView.w) {
        mCameraIsActive = 1;
        CameraActivateAndDisplay(&gSniperCam, 1);
    } else if (mCameraIsActive && (!gSniperView.h || !gSniperView.w)) {
        gSniperCam.access.vec.vx = SNIPER_FOV_DEFAULT;
        CameraAccessMoveInfo(&gSniperCam, CAMERA_ACCESS_SET, CAMERA_MOVE_FOV, CAMERA_MOVE_FIELD_CURRENT);
        mCameraIsActive = 0;
        CameraActivateAndDisplay(&gSniperCam, 0);
    }
}

/* Fires the sniper shot at mTargetPos: damages the hit NPC or the terrain, or spawns the
 * grenade/tracer. Levers that matched it: do-while(0) loop-depth weights (type == 1 body, the at.vy load, `who`),
 * at.vy stored before the at.vz load then negated, ParticleTracer's 3rd arg (a2 = 0 in the bne slot),
 * and the terrain arm's own copy of the miss-counter update: its lw/sw in the DamageTerrain block
 * give sched1 a memory-unit potential hazard, so the stack-arg store goes last (into the jal slot);
 * jump2 then cross-jumps that copy with the shared one at the end. */
void SniperShoot(void) {
    VECTOR from;
    VECTOR at;
    s32 dist;
    s32 weapon;
    s32 damage = 0;
    u32 i;
    GameObjectRuntime *rt;
    s32 bones;

    from = gObjPlayer->move->translation.cur.pos;
    weapon = gCurrentWeapon;
    gObjPlayer->target->targetPos = mTargetPos;
    gObjPlayer->target->targetNormal = mTargetNormal;
    if (sWindowCount != 0) {
        for (i = 0; i < sWindowCount; i++) {
            DamageGOBJ(gPlayerOffset, gPlayerOffset, sWindowArray[i]->id,
                       gWeaponInfo[weapon].damageNear, DAMAGE_ACTION_ARMOR);
        }
    }
    if (mLOSNoHit == 0) {
        if (weapon == WEAPON_GRENADE) {
            DamageExplosion(gPlayerOffset, &mTargetPos, 1);
            return;
        }
        if (weapon == WEAPON_GAS_GRENADE) {
            DamageGasCloud(gPlayerOffset, &mTargetPos, 1);
            return;
        }
        if (mTargetHit.type == LOS_HIT_GOBJ) {
            do {
                rt = gameObjectsInfo[LOS_HIT_ID(&mTargetHit)].runtime;
                if (rt->kind == GOBJ_KIND_NPC) {
                    if (gSniperBonesHit) {
                        if (rt->healthInfo->health != 0x7FFF) {
                            gObjPlayer->target->targetPos = *SniperGetTarget(NULL);
                            if (gHitNPCCallback != NULL) {
                                gHitNPCCallback(rt->id, gSniperBonesHit);
                            }
                            bones = gSniperBonesHit;
                            if (bones & BONE_HEAD) {
                                damage = gWeaponInfo[weapon].damageNear * 32;
                            } else if (bones & BONES_HANDS) {
                                damage = gWeaponInfo[weapon].damageNear;
                                if (rt->id == gPlayerOffset || (GOBJ_INFO_WORD(&gameObjectsInfo[rt->id]) & GOBJ_INFO_FLAK_JACKET)) {
                                    damage = -damage;
                                }
                            } else if (bones & BONE_ARMOR) {
                                damage = 0;
                                ParticleHitWall(gPlayerOffset, &mTargetPos, &mTargetNormal, 0xC0FFFF);
                            } else {
                                damage = gWeaponInfo[weapon].damageFar;
                            }
                        } else {
                            damage = 0;
                        }
                    } else if (gSniperGobjBoxHit >= 0) {
                        NPCSoundGobj(1, gPlayerOffset, gameObjectsInfo[gSniperGobjBoxHit].runtime->move, 0x1E0);
                    }
                } else {
                    at.vx = rt->anim->frame->matrix.t[0];
                    do { at.vy = rt->anim->frame->matrix.t[1]; } while (0);
                    at.vz = rt->anim->frame->matrix.t[2];
                    at.vy = -at.vy;
                    EGSGeometry_GetFuzzyDistancePoint2Point(&from, &at, &dist);
                    if (dist <= NEAR_DISTANCE) {
                        damage = gWeaponInfo[weapon].damageNear;
                    } else {
                        damage = gWeaponInfo[weapon].damageFar;
                    }
                }
                if (damage == 0) {
                    return;
                }
                if (gWeaponInfo[weapon].damageNear < damage) {
                    DamageGOBJ(gPlayerOffset, gPlayerOffset, rt->id, 0x7FFF, DAMAGE_ACTION_KILL);
                } else {
                    DamageGOBJ(gPlayerOffset, gPlayerOffset, rt->id, damage, WeaponGetDeathAction(weapon));
                }
                if (rt->kind != GOBJ_KIND_NPC) {
                    return;
                }
                gPlayerNumConsecutiveHits = gPlayerNumConsecutiveHits < 0 ? 1 : gPlayerNumConsecutiveHits + 1;
            } while (0);
            return;
        } else {
            VECTOR dir;
            s32 fx;
            s32 who;
            s32 tex;
            s32 w;

            dir.vx = from.vx - mTargetPos.vx;
            dir.vy = from.vy - mTargetPos.vy;
            dir.vz = from.vz - mTargetPos.vz;
            w = gCurrentWeapon;
            if (mHitDmgFX == 0) {
                mHitDmgFX = gDefaultLevelDmgFX;
            }
            gObjPlayer->target->dmgFX = mHitDmgFX;
            if (w == WEAPON_SHOTGUN_BENELLI || w == WEAPON_SHOTGUN_ITHACA) {
                s32 dist2;
                s32 radius;

                EGSGeometry_GetFuzzyDistancePoint2Point(&from, &at, &dist2);
                if (dist2 <= NEAR_DISTANCE) {
                    radius = gWeaponInfo[w].damageNear;
                } else {
                    radius = gWeaponInfo[w].damageFar;
                }
                DamageRadius(gPlayerOffset, &mTargetPos, radius, 0x60, 0x20, 0x11, 0);
            }
            fx = mHitDmgFX;
            do { do { who = gPlayerOffset; } while (0); } while (0);
            tex = BulletTextureGet(fx);
            if (tex != 0) {
                EGSDisplayRegisterDamage(&mTargetPos, &mTargetNormal, &dir, tex, 0);
            }
            DamageTerrain(who, &mTargetPos, &mTargetNormal, &dir, fx);
            gPlayerNumConsecutiveHits = gPlayerNumConsecutiveHits > 0 ? -1 : gPlayerNumConsecutiveHits - 1;
            return;
        }
    } else if (weapon == WEAPON_M79) {
        ParticleGrenadeLauncher(gObjPlayer->id, &mTargetPos);
    } else {
        gObjPlayer->target->dmgFX = 0x19;
        ParticleTracer(gObjPlayer, &mTargetPos, 0);
    }
    gPlayerNumConsecutiveHits = gPlayerNumConsecutiveHits > 0 ? -1 : gPlayerNumConsecutiveHits - 1;
}

/* Scope camera mode hooks (mCameraModeFuncs) */
s32 SniperCamModeInit(Camera *cam) {
    return 1;
}

s32 SniperCamModePreUpdate(Camera *cam) {
    return 1;
}

s32 SniperCamModeUpdate(Camera *cam) {
    /* Only 8 bytes, but the full vector is copied into it (overrunning into the
     * saved registers) when the fov is a vector parameter. */
    s32 proj[2];

    if (cam->move[CAMERA_MOVE_FOV].type == CAMERA_VALUE_SCALAR) {
        proj[0] = cam->move[CAMERA_MOVE_FOV].current.value.vx;
    } else {
        *(VECTOR *)proj = cam->move[CAMERA_MOVE_FOV].current.value;
    }
    EGSCameraSetProjectionAngle(cam->display, proj[0]);
    CameraAccessFrameInfo(cam, CAMERA_ACCESS_GET, CAMERA_FRAME_SELF, CAMERA_FRAME_FIELD_PARENT);
    proj[1] = (s32)cam->access.frame;
    if (proj[1]) {
        *cam->display->frame = *(EGSFrame *)proj[1];
    }
    return 1;
}

/* The target scoring actions after this (target.c's TargetScore*) are target.c's: its
 * .sbss (8-aligned in psylink) starts with mPlayerWasMoving, which they use. */
