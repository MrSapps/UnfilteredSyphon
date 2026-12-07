#include "common.h"
#include "onevector.h"
#include "system.h"
#include "gameobj.h"
#include "gobj.h"
#include "damage.h"
#include "egsdisp.h"
#include "terrain.h"
#include "weapon.h"
#include "camera.h"
#include "gamecam.h"
#include "object.h"
#include "cobj.h"
#include "egsanim.h"
#include "egsframe.h"
#include "egsgeom.h"
#include "egsmath.h"
#include "level.h"
#include "movement.h"
#include "particle.h"
#include "path.h"
#include "sound.h"
#include "strings.h"
#include "egsdebug.h"
#include "interface.h"
#include "init.h"
#include "egshmd.h"

/* object.c's data, defined in original order (docs/data_layout.md). */

/* .sdata */
static ObjectCallback mQuipObjectCallback = NULL; /* quip object callback */
static ObjectCallback mSpecialObjectCallback = NULL; /* special object callback */
static ObjectCallback mSpecialAmbientCallback = NULL; /* special ambient callback */
static ObjectCallback mAmbientSndIdxCallback = NULL; /* ambient sound index callback */
ObjectCallback gObjectMovieDoneCallback = NULL;
u8 gNotKilledByFallingObject = 0;

/* .sbss */
static s32 mSparkSoundCount;
static s32 mSparkSoundHandle;
static s32 mFireSoundCount;
static s32 mFireSoundHandle;
static s32 mTargetFireSoundCount;
static s32 mTargetFireSoundHandle;
static s32 mLaserActiveCount;
static s32 mScrimEffectCount;

/* .data */
static s32 mSparkColors[3] = { 0xFFFF, 0x80FFC0, 0xFF8080 }; /* spark colours */
VECTOR gObjPathScaleVector = { 0x1000, 0x1000, 0x1000, 0 };
VECTOR gExploShakeVector = { 6, 9, 6, 0 };
VECTOR gExploDir = { 0, -0x1000, 0, 0 };

extern MovieInfo gObjectMovieInfo;




static const char mObjectFileName[11]; /* "s/object.c", defined below */

extern u8 gPlayerOnFireFlag;


static inline u8 ObjectIsInactive(s32 id) {
    Gobj *gobj = gameObjectsInfo[(s16)id].runtime;
    s32 ret = 0;

    if (gobj == NULL || gobj->anim == NULL) {
        ret = 1;
    }
    return ret;
}

/* Gobj.typeData as unsigned (damage state of multi-part objects) */
#define GOBJ_STATE(g) (*(u32 *)&(g)->typeData)



extern s16 gGabeSector;

void ObjectTextureAnimationsHack(void) {
}

void ObjectInitData(void) {
    ObjectSetMovieDoneCallback(NULL);
    ObjectSetQuipObjectCallback(NULL);
    ObjectSetSpecialObjectCallback(NULL);
    ObjectSetSpecialAmbientCallback(NULL);
    ObjectSetAmbientSndIdxCallback(NULL);
    gNotKilledByFallingObject = 1;
    mSparkSoundCount = 0;
    mSparkSoundHandle = -1;
    mFireSoundCount = 0;
    mFireSoundHandle = -1;
    mTargetFireSoundCount = 0;
    mTargetFireSoundHandle = -1;
    mLaserActiveCount = 0;
    mScrimEffectCount = 0;
}

void iObjectDoMovieEx(void) {
    InterfaceForceOff();
    EGSDisplayFadeOff();
    SysStatePop();
    SysPlayMovie(&gObjectMovieInfo);
}

void ObjectDoMovieEx(char *name, s32 doneMsgId, s32 doneMsgTo, s32 doneMsgFrom) {
    sprintf(gObjectMovieInfo.name, "\\CUT\\%s", name);
    gObjectMovieInfo.y = 0x28;
    gObjectMovieInfo.width = 320;
    gObjectMovieInfo.height = 240;
    gObjectMovieInfo.x = 0;
    gObjectMovieInfo.doneMsgId = doneMsgId;
    gObjectMovieInfo.doneMsgFrom = doneMsgFrom;
    gObjectMovieInfo.doneMsgTo = doneMsgTo;
    gObjectMovieInfo.trueColor = 1;
    SysStall("MOVIE", 0xE, iObjectDoMovieEx);
}

static char mObjectUnusedString[1] = ""; /* unreferenced .sdata literal after "MOVIE" */

ObjectCallback ObjectSetMovieDoneCallback(ObjectCallback cb) {
    ObjectCallback old = gObjectMovieDoneCallback;
    gObjectMovieDoneCallback = cb;
    return old;
}

void ObjectRemoveAndIgnoreBulletHoles(Gobj *gobj) {
    if (gobj->flags20 & GOBJ_FLAG20_BULLET_HOLES) {
        gobj->flags20 &= 0x7F;
        EGSDisplayRemoveDamage(gobj);
    }
}

void ObjectReplaceSector(Gobj *gobj) {
    s32 sector;
    s32 j;
    s32 i = 0;
    ActivationList *list;
    LevelSectors *sectors = &gLevData->sectors;

    do {
        sector = sectors->links[gGabeSector][i];
        if (sector != 0xFE) {
            if (sector == 0xFF) {
                sector = gGabeSector;
            }
            list = &objActivationList[sector];
            for (j = 0; j < list->count; j++) {
                if (gobj == list->infos[j]->runtime) {
                    TerrainReplaceSector(sector, TerrainGetOriginalId(sector) + 1);
                    return;
                }
            }
        }
        i++;
    } while (sector != gGabeSector);
}

s32 ObjectInvisibleMatchToRefID(s16 id, s16 type) {
    s32 i;

    for (i = 0; i < gLevelGameObjCount; i++) {
        if (ObjectIsInactive(i) && type == GOBJ_TYPE(i) && gameObjectsInfo[i].refId == id) {
            return i;
        }
    }
    return id;
}

GameObjectRuntime *ObjectMatchToRefID(s16 id, s16 type) {
    s32 i;

    for (i = 0; i < gLevelGameObjCount; i++) {
        if (!ObjectIsInactive(i) && type == GOBJ_TYPE(i) && gameObjectsInfo[i].refId == id) {
            return gameObjectsInfo[i].runtime;
        }
    }
    return gameObjectsInfo[id].runtime;
}

GameObjectRuntime *ObjectMatchToRefIDByCatID(s16 id, s16 category) {
    s32 i;
    Gobj *gobj;

    for (i = 0; i < gLevelGameObjCount; i++) {
        if (!ObjectIsInactive(i)) {
            gobj = gameObjectsInfo[i].runtime;
            if (gobj != NULL && category == gobj->kind && gameObjectsInfo[i].refId == id) {
                return gobj;
            }
        }
    }
    return gameObjectsInfo[id].runtime;
}

/* Move the player to a teleport object. sector < 0: through a door (-1: keep the player's
 * side of the door), the player stays in the current sector. */
void ObjectTeleportPlayer(s16 id, s32 sector) {
    VECTOR dir;
    VECTOR doorDir;
    VECTOR pos;
    VECTOR doorPos;
    VECTOR local;
    VECTOR player;
    Gobj *door;
    EGSFrame *frame;
    u8 orient = 1;

    dir.vx = gameObjectsInfo[id].matrix.m[0][2];
    dir.vy = gameObjectsInfo[id].matrix.m[1][2];
    dir.vz = gameObjectsInfo[id].matrix.m[2][2];
    pos.vx = gameObjectsInfo[id].matrix.t[0];
    pos.vy = gameObjectsInfo[id].matrix.t[1];
    pos.vz = gameObjectsInfo[id].matrix.t[2];
    if (sector < 0) {
        player = gObjPlayer->move->translation.cur.pos;
        pos.vy = player.vy;
        if (sector < -1) {
            orient = 0;
        } else {
            door = ObjectMatchToRefIDByCatID(id, 9);
            if (id != door->id) {
                frame = door->anim->frame;
                doorDir.vx = frame->matrix.m[0][2];
                doorDir.vy = frame->matrix.m[1][2];
                doorDir.vz = frame->matrix.m[2][2];
                doorDir.vy = -doorDir.vy;
                doorPos.vx = frame->matrix.t[0];
                doorPos.vy = frame->matrix.t[1];
                doorPos.vz = frame->matrix.t[2];
                doorPos.vy = -doorPos.vy;
                if (((player.vx - doorPos.vx) * doorDir.vx + (player.vz - doorPos.vz) * doorDir.vz > 0) !=
                    ((pos.vx - doorPos.vx) * doorDir.vx + (pos.vz - doorPos.vz) * doorDir.vz > 0)) {
                    EGSFrameTransformPoint(&pos, NULL, door->anim->frame, &local);
                    local.vz = -local.vz;
                    EGSFrameTransformPoint(&local, door->anim->frame, NULL, &pos);
                    dir.vx = -dir.vx;
                    dir.vy = -dir.vy;
                    dir.vz = -dir.vz;
                }
            }
        }
        sector = gGabeSector;
    }
    if (orient) {
        TerrainZoomAndOrient(&pos, &dir, sector);
    } else {
        TerrainZoom(&pos, sector);
    }
}

/* id is an s16 to callers (level.h); taken as s32 here, it is only narrowed where used. */
void ObjectRefMultiSYSPOSTMSG0(s32 id, s32 msg, s32 priority) {
    s16 ref = id;
    u8 more = 1;
    Gobj *gobj;

    do {
        ref = gameObjectsInfo[ref].refId;
        if (ref != -1) {
            gobj = gameObjectsInfo[ref].runtime;
            if (gobj != NULL && gobj->kind == GOBJ_KIND_LIGHT) {
                more = 0;
            }
            SysPostMessage(msg, priority, (s16)id, ref, 0, 0, 0, 0);
        } else {
            more = 0;
        }
    } while (more);
}

void ObjectBigExplosionFX(s16 id, VECTOR *pos, s32 radius, s32 shakeTicks, s32 flashTicks) {
    if (pos != NULL) {
        pos->vx = gameObjectsInfo[id].runtime->anim->frame->matrix.t[0];
        pos->vy = gameObjectsInfo[id].runtime->anim->frame->matrix.t[1];
        pos->vz = gameObjectsInfo[id].runtime->anim->frame->matrix.t[2];
        pos->vy = -pos->vy;
        ParticleExplosion(-1, pos, &gExploDir, radius, 1);
    }
    GameCameraShakeStart(NULL, shakeTicks, 1, &gExploShakeVector, 0, pos);
    EGSDisplaySetFlashTime(flashTicks);
}

void iElectronicStopShockSnd(s32 handle) {
    SysStopSong(1, handle);
}

void ObjectElectronicDestruction(Gobj *gobj, s32 from) {
    VECTOR pos;

    pos.vx = gobj->anim->frame->matrix.t[0];
    pos.vy = gobj->anim->frame->matrix.t[1];
    pos.vz = gobj->anim->frame->matrix.t[2];
    pos.vy = -pos.vy;
    ParticleSmoke(-1, &pos, &gExploDir, 0x599, 1);
    if (gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
        EGSAnimShowDetailDef(gobj->anim);
    }
    SysExeTickQueueTimer(iElectronicStopShockSnd, 10, (s16)SysPlaySong(1, 0x18, gobj, 0));
}

void iObjectFireSoundStart(Gobj *gobj, s32 *count, s32 *handle) {
    VECTOR pos;

    if (!gUsingSndBigFire) {
        pos.vx = gobj->anim->frame->matrix.t[0];
        pos.vy = gobj->anim->frame->matrix.t[1];
        pos.vz = gobj->anim->frame->matrix.t[2];
        pos.vy = -pos.vy;
        (*count)++;
    }
}

void iObjectFireSoundStop(Gobj *gobj, s32 *count, s32 handle) {
    if (!gUsingSndBigFire) {
        if (*count > 0) {
            (*count)--;
        }
    }
}

void ObjectSetLights(s32 state) {
    s32 i;
    Gobj *gobj;
    s16 type;

    for (i = 0; i < gLevelGameObjCount; i++) {
        gobj = gameObjectsInfo[i].runtime;
        type = GOBJ_TYPE(i);
        if (gobj != NULL && gobj->healthInfo->health > 0 && gobj->kind == GOBJ_KIND_LIGHT &&
            type != GOBJ_TYPE_LIGHT_ANIMATED && type != GOBJ_TYPE_LIGHT_GINGER && type != GOBJ_TYPE_LAMP_FALLING &&
            type != GOBJ_TYPE_LAMP) {
            ObjectSetLightState(gobj, state);
        }
    }
}

static inline TerrSector *ObjectGetTerrSector(s32 sector) {
    if (sector < gTerrSectorCount && sector >= 0) {
        return &gTerrSector[sector];
    }
    return NULL;
}

/* Switch a light object on/off and update the lighting of the player's sector and its neighbours. */
void ObjectSetLightState(Gobj *gobj, s32 on) {
    s32 ref = gameObjectsInfo[gobj->id].refId;
    u8 *links = gLevData->sectors.links[gGabeSector];
    s32 i;
    u8 *p;
    TerrSector *ts;
    EGSAnim *anim;
    s16 type;

    if (on && (gobj->flags0 & GOBJ_FLAG0_ON)) {
        return;
    }
    if (!on && !(gobj->flags0 & GOBJ_FLAG0_ON)) {
        return;
    }
    if (on) {
        gobj->flags0 |= GOBJ_FLAG0_ON;
        gobj->anim->data.frames = NULL;
        gobj->anim->lightAttr = EGS_ANIM_LIGHT_FIXED | 7;
        if (gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
            EGSAnimHideDetailDef(gobj->anim);
        }
    } else {
        gobj->flags0 &= ~GOBJ_FLAG0_ON;
        gobj->anim->lightAttr = EGS_ANIM_LIGHT_TERRAIN;
        if (gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
            EGSAnimShowDetailDef(gobj->anim);
        }
    }
    for (i = -1, p = links - 1;; p++, i++) {
        if (i == -1) {
            ts = ObjectGetTerrSector(gGabeSector);
        } else {
            ts = ObjectGetTerrSector(*p);
        }
        if (ts == NULL) {
            break;
        }
        anim = ts->anim;
        if (EGSDisplayFindSectorWithLight(anim, ref) == 0) {
            type = GOBJ_TYPE(gobj->id);
            if (type != GOBJ_TYPE_LIGHT_ANIMATED && type != GOBJ_TYPE_LIGHT_GINGER && type != GOBJ_TYPE_LAMP_FALLING &&
                type != GOBJ_TYPE_LAMP) {
                EGSDisplaySectorLight(anim->master->model.addr, ref, on);
            } else {
                EGSDisplayKillAnimatedLight(anim->master->model.addr, ref);
            }
        }
    }
}

s32 ObjectSetSectorLighting(s32 sector) {
    TerrSector *ts;
    s32 lightSector;
    s32 i;
    Gobj *gobj;
    s32 type;
    s16 ref;

    if (sector < gTerrSectorCount && sector >= 0) {
        ts = &gTerrSector[sector];
    } else {
        ts = NULL;
    }
    lightSector = ts->anim->master->model.addr;
    if (EGSDisplayGetSectorLightArray(lightSector)) {
        for (i = 0; i < gLevelGameObjCount; i++) {
            gobj = gameObjectsInfo[i].runtime;
            if (gobj != NULL && gobj->kind == GOBJ_KIND_LIGHT && !(gobj->flags0 & GOBJ_FLAG0_ON)) {
                type = GOBJ_TYPE(i);
                ref = gameObjectsInfo[gobj->id].refId;
                if (type != GOBJ_TYPE_LIGHT_ANIMATED && type != GOBJ_TYPE_LIGHT_GINGER &&
                    type != GOBJ_TYPE_LAMP_FALLING && type != GOBJ_TYPE_LAMP) {
                    EGSDisplaySectorLight(lightSector, ref, 0);
                } else {
                    EGSDisplayKillAnimatedLight(lightSector, ref);
                }
            }
        }
    }
    return 9;
}

/* An object of the given type within 0x80 of gobj: displayed ones first, then all. */
Gobj *iObjectFindNearbyLight(Gobj *gobj, s32 type) {
    VECTOR pos;
    VECTOR other;
    EGSCamera *display;
    s32 dist;
    EGSListNode *node; /* data: the EGSAnim */
    EGSFrame *frame;
    u16 id;
    Gobj *found;
    s32 i;
    s16 idx;

    pos.vx = gobj->anim->frame->matrix.t[0];
    pos.vy = gobj->anim->frame->matrix.t[1];
    pos.vz = gobj->anim->frame->matrix.t[2];
    pos.vy = -pos.vy;
    CameraGetDisplay(gCamera, &display);
    for (node = display->anims; node != NULL; node = node->next) {
        id = ((EGSAnim *)node->data)->owner;
        frame = ((EGSAnim *)node->data)->frame;
        if (id & EGS_ANIM_OWNER_GOBJ) {
            idx = id & EGS_ANIM_OWNER_INDEX;
            if (gobj->id != idx && GOBJ_TYPE(idx) == type) {
                found = gameObjectsInfo[idx].runtime;
                other.vx = frame->matrix.t[0];
                other.vy = frame->matrix.t[1];
                other.vz = frame->matrix.t[2];
                other.vy = -other.vy;
                EGSGeometry_GetFuzzyDistancePoint2Point(&other, &pos, &dist);
                if (dist < 0x80) {
                    return found;
                }
            }
        }
    }
    for (i = 0; i < gLevelGameObjCount; i++) {
        found = gameObjectsInfo[i].runtime;
        if (found != NULL && i != gobj->id && GOBJ_TYPE(i) == type) {
            other.vx = found->anim->frame->matrix.t[0];
            other.vy = found->anim->frame->matrix.t[1];
            other.vz = found->anim->frame->matrix.t[2];
            other.vy = -other.vy;
            EGSGeometry_GetFuzzyDistancePoint2Point(&other, &pos, &dist);
            if (dist < 0x80) {
                return found;
            }
        }
    }
    return NULL;
}

u16 ObjectDoQuip(s32 id) {
    u16 msg = 0xFFFF;
    s32 xa = gameObjectsInfo[id].pathStart;

    if (xa > 100) {
        SysSoundQueueXA(gSysInfo.level, xa - 100);
        SysSoundPlayQueuedXA(-1, gPlayerOffset);
    } else if (xa > 0) {
        SysSoundQueueXA(gSysInfo.level, xa);
        msg = StringContactMeiXingMsg();
    }
    return msg;
}

ObjectCallback ObjectSetQuipObjectCallback(ObjectCallback cb) {
    ObjectCallback old = mQuipObjectCallback;
    mQuipObjectCallback = cb;
    return old;
}

ObjectCallback ObjectSetSpecialObjectCallback(ObjectCallback cb) {
    ObjectCallback old = mSpecialObjectCallback;
    mSpecialObjectCallback = cb;
    return old;
}

ObjectCallback ObjectSetSpecialAmbientCallback(ObjectCallback cb) {
    ObjectCallback old = mSpecialAmbientCallback;
    mSpecialAmbientCallback = cb;
    return old;
}

static inline void ObjectSetAmbient2(s32 id, s32 path, GameObjectInfo *other) {
    GameObjectInfo *info = &gameObjectsInfo[id];
    GameObjectInfo *info2 = info;

    if (path == other->pathStart) {
        info->flags24 |= GOBJ_INFO_USED;
    } else {
        info2->flags24 &= ~GOBJ_INFO_USED;
    }
}

void ObjectUpdateAmbientObjectSetting(s32 id, s32 type) {
    s32 i;
    s32 path = gameObjectsInfo[id].pathStart;

    for (i = 0; i < gLevelGameObjCount; i++) {
        if (i != GOBJ_ID_666 ? type == gameObjectsModelInfo[gameObjectsInfo[i].modelIndex].type
                             : type == GOBJ_ID_666) {
            ObjectSetAmbient2((s16)i, path, &gameObjectsInfo[i]);
        }
    }
}

static inline void ObjectAmbientSndOn(s32 id, s32 path, GameObjectInfo *other) {
    GameObjectInfo *info = &gameObjectsInfo[id];

    if (path == other->pathStart) {
        info->flags24 |= GOBJ_INFO_USED;
    }
}

static inline void ObjectAmbientSndOff(s32 id, s32 path, GameObjectInfo *other) {
    GameObjectInfo *info = &gameObjectsInfo[id];

    if (path == other->pathStart) {
        info->flags24 &= ~GOBJ_INFO_USED;
    }
}

/* Ambient sound objects come in pairs (GOBJ_TYPE_AMBIENT_SND_ON/OFF): the ones on the path switch on, the others off. */
void ObjectUpdateAmbientSndObjectSetting(s32 id, s32 type) {
    s32 i;
    s32 other = GOBJ_TYPE_AMBIENT_SND_ON;
    s32 path = gameObjectsInfo[id].pathStart;

    if (type == GOBJ_TYPE_AMBIENT_SND_ON) {
        other = GOBJ_TYPE_AMBIENT_SND_OFF;
    }
    for (i = 0; i < gLevelGameObjCount; i++) {
        if (i != GOBJ_ID_666 ? type == gameObjectsModelInfo[gameObjectsInfo[i].modelIndex].type : type == GOBJ_ID_666) {
            ObjectAmbientSndOn((s16)i, path, &gameObjectsInfo[i]);
        } else if (i != GOBJ_ID_666 ? other == gameObjectsModelInfo[gameObjectsInfo[i].modelIndex].type : other == GOBJ_ID_666) {
            ObjectAmbientSndOff((s16)i, path, &gameObjectsInfo[i]);
        }
    }
}

ObjectCallback ObjectSetAmbientSndIdxCallback(ObjectCallback cb) {
    ObjectCallback old = mAmbientSndIdxCallback;
    mAmbientSndIdxCallback = cb;
    return old;
}

/* Blow up a breakable object: explosion damage, then (for falling kinds) knock it into the air. */
void iObjectBlowUp(Gobj *gobj, s16 type, s32 from, u8 *intact) {
    VECTOR pos;
    VECTOR vel;

    pos.vx = gobj->anim->frame->matrix.t[0];
    pos.vy = gobj->anim->frame->matrix.t[1];
    pos.vz = gobj->anim->frame->matrix.t[2];
    pos.vy = -pos.vy;
    DamageExplosion(from, &pos, 0);
    if (type == GOBJ_TYPE_FLYING_BARREL || type == GOBJ_TYPE_FLYING_BARREL_66) {
        gobj->flags0 |= GOBJ_FLAG0_MOVING;
        MovementAddGobj(gobj);
        vel.vz = 0;
        vel.vx = 0;
        vel.vy = ((rand() % 10) * 327 + 0xCCC) << 5;
        gobj->move->translation.next.accel.vx += vel.vx;
        gobj->move->translation.next.accel.vy += vel.vy;
        gobj->move->translation.next.accel.vz += vel.vz;
        vel.vx = (((rand() % 15) << 12) / 360) << 12;
        vel.vy = 0;
        vel.vz = (((rand() % 15) << 12) / 360) << 12;
        gobj->move->rotation.next.accel.vx += vel.vx;
        gobj->move->rotation.next.accel.vy += vel.vy;
        gobj->move->rotation.next.accel.vz += vel.vz;
        ObjectRemoveAndIgnoreBulletHoles(gobj);
        *intact = 0;
        SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
    }
}

void iObjectStartBurning(Gobj *gobj) {
    VECTOR offset;
    VECTOR pos;
    VECTOR firePos;
    VECTOR dir;
    struct EGSFrame *frame = gobj->anim->frame;
    s16 *m = (s16 *)frame;

    pos.vx = frame->matrix.t[0];
    pos.vy = frame->matrix.t[1];
    pos.vz = frame->matrix.t[2];
    pos.vy = -pos.vy;
    dir.vx = m[2];
    dir.vy = m[5];
    dir.vz = m[8];
    dir.vy = -dir.vy;
    offset.vx = EGSMathFIXMul(dir.vx, 0xC0);
    offset.vy = EGSMathFIXMul(dir.vy, 0xC0);
    offset.vz = EGSMathFIXMul(dir.vz, 0xC0);
    firePos.vx = pos.vx - offset.vx;
    firePos.vy = pos.vy - offset.vy;
    firePos.vz = pos.vz - offset.vz;
    ParticleFireShow(gobj->id, &firePos, 0x400, 1);
}

void iObjectUpdateBurning(Gobj *gobj) {
    VECTOR offset;
    VECTOR pos;
    VECTOR firePos;
    VECTOR dir;
    struct EGSFrame *frame;
    s16 *m;
    s32 count;

    if (gobj->flags1 & 0x7F) {
        frame = gobj->anim->frame;
        m = (s16 *)frame;
        pos.vx = frame->matrix.t[0];
        pos.vy = frame->matrix.t[1];
        pos.vz = frame->matrix.t[2];
        pos.vy = -pos.vy;
        dir.vx = m[2];
        dir.vy = m[5];
        dir.vz = m[8];
        dir.vy = -dir.vy;
        offset.vx = EGSMathFIXMul(dir.vx, 0xC0);
        offset.vy = EGSMathFIXMul(dir.vy, 0xC0);
        offset.vz = EGSMathFIXMul(dir.vz, 0xC0);
        firePos.vx = pos.vx - offset.vx;
        firePos.vy = pos.vy - offset.vy;
        firePos.vz = pos.vz - offset.vz;
        ParticleFireShow(gobj->id, &firePos, 0x400, 0);
        iObjectFireSoundStart(gobj, &mTargetFireSoundCount, &mTargetFireSoundHandle);
        count = (gobj->flags1 & 0x7F) - 1;
        gobj->flags1 = (gobj->flags1 & 0x80) | (count & 0x7F);
    }
}

void iObjectStopBurning(Gobj *gobj) {
    if (!(gobj->flags1 & 0x7F)) {
        ParticleFireHide(gobj->id);
        iObjectFireSoundStop(gobj, &mTargetFireSoundCount, mTargetFireSoundHandle);
        gobj->flags1 = (gobj->flags1 & 0x80) | 1;
    }
}

void iObjectSetDamageState(Gobj *gobj, u32 state) {
    EGSAnim *anim = gobj->anim;
    s32 ref = gameObjectsInfo[gobj->id].refId;
    Gobj *target;

    GOBJ_STATE(gobj) = state;
    if (anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
        EGSAnimShowDetailDef(anim);
    }
    if (ref != -1) {
        target = gameObjectsInfo[ref].runtime;
        if (target->flags0 & GOBJ_FLAG0_ON) {
            SysPostMessage(MSG_TOGGLE, 5, gobj->id, ref, 0, 0, 0, 0);
        }
        if (GOBJ_STATE(target) < state) {
            GOBJ_STATE(target) = state;
            if (GOBJ_TYPE(ref) == GOBJ_TYPE_LAMP && state == 0) {
                if (target->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                    EGSAnimShowDetailDef(target->anim);
                }
                target->flags0 |= GOBJ_FLAG0_DEAD;
                target->healthInfo->health = 0;
            }
            target->healthInfo->damage = 0;
            target->healthInfo->lastAttacker = gobj->id;
            DamageGOBJ(-1, gobj->id, target->id, target->healthInfo->health, 0xF);
        }
    }
}

void iObjectUpdateTwoPartDamage(Gobj *gobj, s16 type) {
    GameObjectHealth *armor = gobj->healthInfo;
    s32 state;
    s32 old;
    Gobj *main;
    Gobj *part;
    struct EGSFrame *frame;
    s16 *m;
    VECTOR dir;
    VECTOR pos;
    s32 hp = armor->armor;
    s32 third = hp / 3;
    s32 twoThirds = hp * 2 / 3;

    if (armor->health < third) {
        state = 2;
    } else if (armor->health < twoThirds) {
        state = 1;
    } else {
        state = 0;
    }
    if (type == GOBJ_TYPE_CAR) {
        main = gobj;
        part = ObjectMatchToRefID(main->id, GOBJ_TYPE_CAR_TOP);
        part->healthInfo->health = main->healthInfo->health;
    } else {
        main = gameObjectsInfo[gameObjectsInfo[gobj->id].refId].runtime;
        part = gobj;
        main->healthInfo->health = part->healthInfo->health;
    }
    old = GOBJ_STATE(main);
    if (state != old) {
        frame = main->anim->frame;
        m = (s16 *)frame;
        GOBJ_STATE(part) = state;
        GOBJ_STATE(main) = state;
        pos.vx = frame->matrix.t[0];
        pos.vy = frame->matrix.t[1];
        pos.vz = frame->matrix.t[2];
        pos.vy = -pos.vy;
        dir.vx = m[2];
        dir.vy = m[5];
        dir.vz = m[8];
        dir.vy = -dir.vy;
        if (old == 0) {
            iObjectStartBurning(main);
        }
    }
}

/* Random kick given to a destroyed two-part object */
typedef struct ObjectKick {
    s32 up;   /* x 0x1EB80 */
    s32 side; /* never applied */
    s32 spin; /* rotation impulse around z */
} ObjectKick;

/* Destroy a two-part object (GOBJ_TYPE_CAR with its GOBJ_TYPE_CAR_TOP): explosions at both ends,
 * then throw the main part into the air with a random spin. */
void iObjectDestroyTwoPart(Gobj *gobj, s16 type, s32 from) {
    VECTOR v;
    VECTOR pos;
    VECTOR at;
    VECTOR dir;
    Gobj *main;
    Gobj *part;
    ObjectKick *kick;
    s32 i;
    s16 ref;

    pos.vx = gobj->anim->frame->matrix.t[0];
    pos.vy = gobj->anim->frame->matrix.t[1];
    pos.vz = gobj->anim->frame->matrix.t[2];
    pos.vy = -pos.vy;
    if (type == GOBJ_TYPE_CAR) {
        main = gobj;
        part = ObjectMatchToRefID(main->id, GOBJ_TYPE_CAR_TOP);
        part->healthInfo->health = main->healthInfo->health;
        part->flags0 |= GOBJ_FLAG0_DEAD;
    } else {
        part = gobj;
        main = gameObjectsInfo[gameObjectsInfo[part->id].refId].runtime;
        main->healthInfo->health = part->healthInfo->health;
        main->flags0 |= GOBJ_FLAG0_DEAD;
    }
    if (GOBJ_STATE(main) != 0) {
        ParticleFireHide(main->id);
    }
    GOBJ_STATE(part) = 3;
    iObjectSetDamageState(main, 3);
    dir.vx = main->anim->frame->matrix.m[0][2];
    dir.vy = main->anim->frame->matrix.m[1][2];
    dir.vz = main->anim->frame->matrix.m[2][2];
    dir.vy = -dir.vy;
    v.vx = EGSMathFIXMul(dir.vx, 0xC0);
    v.vy = EGSMathFIXMul(dir.vy, 0xC0);
    v.vz = EGSMathFIXMul(dir.vz, 0xC0);
    at.vx = pos.vx + v.vx;
    at.vy = pos.vy + v.vy;
    at.vz = pos.vz + v.vz;
    ParticleExplosion(-1, &at, &gExploDir, 0x1000, 0);
    at.vx = pos.vx - v.vx;
    at.vy = pos.vy - v.vy;
    at.vz = pos.vz - v.vz;
    ParticleExplosion(-1, &at, &gExploDir, 0x1000, 0);
    DamageExplosion(from, &pos, 0);
    MovementAddGobj(main);
    main->flags0 |= GOBJ_FLAG0_MOVING;
    ObjectRemoveAndIgnoreBulletHoles(main);
    ObjectRemoveAndIgnoreBulletHoles(part);
    ref = gameObjectsInfo[main->id].refId;
    if (ref != -1) {
        ObjectRemoveAndIgnoreBulletHoles(gameObjectsInfo[ref].runtime);
    }
    {
        ObjectKick kicks[8] = {
            { 1, 0, 0x93000 },  { 1, 0, -0x93000 },      { 2, 0, 0xDB000 },  { 2, 0, 0x94000 },
            { 2, -0x4A000, 0x4A000 }, { 2, 0x4A000, -0x4A000 }, { 2, 0, -0x94000 }, { 2, 0, -0xDB000 },
        };

        /* byte offset first: &kicks[rand() & 7] scales after the mask (no match) */
        i = (rand() & 7) * sizeof(ObjectKick);
        kick = (ObjectKick *)((u8 *)kicks + i);
        v.vz = 0;
        v.vx = 0;
        v.vy = kick->up * 0x1EB80;
        main->move->translation.next.accel.vx += v.vx;
        main->move->translation.next.accel.vy += v.vy;
        main->move->translation.next.accel.vz += v.vz;
        v.vx = 0;
        v.vy = 0;
        v.vz = kick->spin;
        main->move->rotation.next.accel.vx += v.vx;
        main->move->rotation.next.accel.vy += v.vy;
        main->move->rotation.next.accel.vz += v.vz;
    }
    SysPostMessage(MSG_UPDATE, 4, main->id, main->id, 0, 0, 0, 0);
}

void iObjectClearTilt(Gobj *gobj) {
    MATRIX *m = &gobj->anim->frame->matrix;

    m->m[0][1] = 0;
    m->m[2][1] = 0;
    m->m[1][0] = 0;
    m->m[1][2] = 0;
    MatrixNormal_0(m, m);
}

void ANIMATEDObjDispatch(void) {
}

void EFFECTSObjDispatch(SysMsg *msg) {
    Gobj *gobj = gameObjectsInfo[msg->to].runtime;
    s32 type = GOBJ_TYPE(gobj->id);
    VECTOR pos;

    switch (msg->id) {
    case MSG_ACTIVATE:
        gobj->flags0 |= GOBJ_FLAG0_ACTIVE;
        if (type != GOBJ_TYPE_SCRIM_SCROLL) {
            pos.vx = gobj->anim->frame->matrix.t[0];
            pos.vy = gobj->anim->frame->matrix.t[1];
            pos.vz = gobj->anim->frame->matrix.t[2];
            pos.vy = -pos.vy;
            if (type == GOBJ_TYPE_SMOKE) {
                ParticleFireShow(gobj->id, &pos, 0xC00, 1);
            } else if (type == GOBJ_TYPE_VAPOR) {
                ParticleFireShow(gobj->id, &pos, 0x1000, 2);
            }
        } else {
            if (mScrimEffectCount == 0) {
                GameCameraSetScrimScrollRate(gobj->flags1);
            }
            mScrimEffectCount++;
        }
        break;
    case MSG_DEACTIVATE:
        gobj->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        if (type != GOBJ_TYPE_SCRIM_SCROLL) {
            ParticleFireHide(gobj->id, type, gobj);
        } else if (--mScrimEffectCount <= 0) {
            GameCameraSetScrimScrollRate(0);
            mScrimEffectCount = 0;
        }
        break;
    case MSG_INIT:
        EFFECTSObjInit(gobj, type);
        break;
    }
}

/* first used by LASERObjDispatch below, but the original emitted it here */
static const char mObjectFileName[11] = "s/object.c";

/* Sparking electrical object: keeps re-posting message 10 to itself while active. */
void EFFECTS2ObjDispatch(SysMsg *msg) {
    Gobj *gobj = gameObjectsInfo[msg->to].runtime;
    VECTOR pos;
    VECTOR at;
    s32 color;

    switch (msg->id) {
    case MSG_UPDATE:
        if (gobj->flags0 & GOBJ_FLAG0_ACTIVE) {
            pos.vx = gobj->anim->frame->matrix.t[0];
            pos.vy = gobj->anim->frame->matrix.t[1];
            pos.vz = gobj->anim->frame->matrix.t[2];
            pos.vy = -pos.vy;
            if (rand() & 1) {
                color = gExeTick ^ 1;
                color &= 1;
                SysSetSongVolPan(1, mSparkSoundHandle, gobj, -1, -1);
                ParticleSparkShower(&pos, 0x10, mSparkColors[color]);
            }
            SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        }
        break;
    case MSG_ACTIVATE:
        gobj->flags0 |= GOBJ_FLAG0_ACTIVE;
        at.vx = gobj->anim->frame->matrix.t[0];
        at.vy = gobj->anim->frame->matrix.t[1];
        at.vz = gobj->anim->frame->matrix.t[2];
        at.vy = -at.vy;
        if (mSparkSoundCount != 0) {
            SysStopSong(1, mSparkSoundHandle);
        }
        mSparkSoundHandle = (s16)SysPlaySong(1, 0x18, gobj, 0);
        mSparkSoundCount++;
        SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        break;
    case MSG_DEACTIVATE:
        gobj->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        if (mSparkSoundCount > 0 && --mSparkSoundCount == 0) {
            SysStopSong(1, mSparkSoundHandle);
        }
        break;
    case MSG_SAVE_STATE:
        *(s32 *)msg->data[0] = gobj->typeData;
        break;
    case MSG_RESTORE_STATE:
        gobj->typeData = *(s32 *)msg->data[0];
        break;
    case MSG_INIT:
        EFFECTS2ObjInit(gobj);
        break;
    }
}

/* Fire objects: show the flames, sets the player on fire on contact (message 26). */
void FIREObjDispatch(SysMsg *msg) {
    Gobj *gobj = gameObjectsInfo[msg->to].runtime;
    s32 type = GOBJ_TYPE(gobj->id);
    VECTOR pos;
    s32 size;
    s32 kind;

    switch (msg->id) {
    case MSG_UPDATE:
        if (!gUsingSndBigFire && (gobj->flags0 & GOBJ_FLAG0_ACTIVE)) {
            pos.vx = gobj->anim->frame->matrix.t[0];
            pos.vy = gobj->anim->frame->matrix.t[1];
            pos.vz = gobj->anim->frame->matrix.t[2];
            pos.vy = -pos.vy;
            SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        }
        break;
    case MSG_ACTIVATE:
        CobjAddCollisionBoxGobj(gobj, 1, 0, 0, 1);
        pos.vx = gobj->anim->frame->matrix.t[0];
        pos.vy = gobj->anim->frame->matrix.t[1];
        pos.vz = gobj->anim->frame->matrix.t[2];
        pos.vy = -pos.vy;
        gobj->flags0 = (gobj->flags0 & 0x7F) | 0x40;
        kind = 0;
        switch (type) {
        case GOBJ_TYPE_FIRE_LARGE:
            size = 0x999;
            break;
        case GOBJ_TYPE_FIRE_MEDIUM:
            size = 0x800;
            break;
        case GOBJ_TYPE_FIRE_SMALL:
            size = 0x4CC;
            break;
        case GOBJ_TYPE_FIRE_TINY:
            size = 0xC8;
            kind = 3;
            break;
        default:
            return;
        }
        ParticleFireShow(gobj->id, &pos, size, kind);
        iObjectFireSoundStart(gobj, &mFireSoundCount, &mFireSoundHandle);
        if (!gUsingSndBigFire) {
            SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        }
        break;
    case MSG_DEACTIVATE:
        CobjRemoveCollisionBoxGobj(gobj);
        gobj->typeData = 0;
        gobj->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        if (type == GOBJ_TYPE_FIRE_LARGE || type == GOBJ_TYPE_FIRE_MEDIUM || type == GOBJ_TYPE_FIRE_SMALL ||
            type == GOBJ_TYPE_FIRE_TINY) {
            ParticleFireHide(gobj->id);
            iObjectFireSoundStop(gobj, &mFireSoundCount, mFireSoundHandle);
        }
        break;
    case MSG_TOUCH:
        if (gObjPlayer->healthInfo->health > 0 && !gPlayerOnFireFlag) {
            SysPostMessage(MSG_DAMAGED, 4, GOBJ_ID_666, gPlayerOffset, 0, 0, 0, 0);
        }
        break;
    case MSG_RESTORE_STATE:
        if (gobj->healthInfo->health > 0) {
            break;
        }
    case MSG_TOGGLE:
        gobj->flags23 |= GOBJ_FLAG23_DISABLED;
        gobj->healthInfo->health = -1;
        break;
    case MSG_INIT:
        FIREObjInit(gobj, type);
        break;
    }
}

void GENObjDispatch(SysMsg *msg) {
    Gobj *gobj = gameObjectsInfo[msg->to].runtime;

    switch (msg->id) {
    case MSG_ACTIVATE:
        CobjAddBulletCollisionBoxGobj(gobj, 1, 0, 0);
        CobjAddCollisionBoxGobj(gobj, 1, 0, 1, 0);
        break;
    case MSG_DEACTIVATE:
        CobjRemoveBulletCollisionBoxGobj(gobj);
        CobjRemoveCollisionBoxGobj(gobj);
        break;
    case MSG_INIT:
        GENObjInit(gobj);
        break;
    }
}

/* Breakable glass and similar objects (windows, gas canisters). */
void GLASSObjDispatch(SysMsg *msg) {
    Gobj *gobj = gameObjectsInfo[msg->to].runtime;
    s32 type = GOBJ_TYPE(gobj->id);
    VECTOR pos;
    VECTOR player;

    switch (msg->id) {
    case MSG_ACTIVATE:
        if (!(gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) && type != GOBJ_TYPE_GLASS_CEILING) {
            CobjAddWindowGobj(gobj, 1, 0, 0);
        } else {
            CobjAddBulletCollisionBoxGobj(gobj, 1, 0, 0);
        }
        if (!(gobj->flags0 & 1)) {
            CobjAddCollisionBoxGobj(gobj, 1, 0, type != GOBJ_TYPE_GLASS_CEILING || gSysInfo.level != LEVEL_MUSEUM2, 1);
        }
        break;
    case MSG_DEACTIVATE:
        if (!(gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) && type != GOBJ_TYPE_GLASS_CEILING) {
            CobjRemoveWindowGobj(gobj);
        } else {
            CobjRemoveBulletCollisionBoxGobj(gobj);
        }
        if (!(gobj->flags0 & 1)) {
            CobjRemoveCollisionBoxGobj(gobj);
        }
        break;
    case MSG_TOUCH:
        if (gobj->healthInfo->health > 0) {
            if (type == GOBJ_TYPE_GLASS) {
                SysPostMessage(MSG_TOUCH, 4, gobj->id, gPlayerOffset, 0, 0, 0, 0);
            } else if (type != GOBJ_TYPE_GLASS_FALLING) {
                pos.vx = gobj->anim->frame->matrix.t[0];
                pos.vy = gobj->anim->frame->matrix.t[1];
                pos.vz = gobj->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
                player.vx = gObjPlayer->anim->frame->matrix.t[0];
                player.vy = gObjPlayer->anim->frame->matrix.t[1];
                player.vz = gObjPlayer->anim->frame->matrix.t[2];
                player.vy = -player.vy;
                if (type == GOBJ_TYPE_GLASS_SKYLIGHT ||
                    ((type == GOBJ_TYPE_GLASS_PANE || pos.vy < player.vy + 0x69) &&
                     ((gObjPlayer->cas->flags & 8) || gObjPlayer->cas->active == 8 || (gObjPlayer->cas->flags & 0x400)))) {
                    DamageGOBJ(-1, msg->from, gobj->id, gobj->healthInfo->health, 0xF);
                }
            }
        }
        break;
    case MSG_RESTORE_STATE:
        if (gobj->healthInfo->health > 0) {
            break;
        }
        gobj->flags1 |= 0x80;
    case MSG_DAMAGED:
        if (gobj->healthInfo->health <= 0 && !(gobj->flags0 & GOBJ_FLAG0_DEAD)) {
            gobj->flags0 |= GOBJ_FLAG0_DEAD;
            if (!(gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
                gobj->flags23 |= GOBJ_FLAG23_DISABLED;
            } else {
                EGSAnimShowDetailDef(gobj->anim);
            }
            if (type == GOBJ_TYPE_GLASS_GAS) {
                pos.vx = gobj->anim->frame->matrix.t[0];
                pos.vy = gobj->anim->frame->matrix.t[1];
                pos.vz = gobj->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
                DamageGasCloud(msg->from, &pos, 0);
            }
        }
        break;
    case MSG_INIT:
        GLASSObjInit(gobj, type);
        break;
    }
}

/* Laser tripwire: moves along its path and hurts the player on contact (message 26). */
void LASERObjDispatch(SysMsg *msg) {
    Gobj *gobj = gameObjectsInfo[msg->to].runtime;
    u8 done;

    switch (msg->id) {
    case MSG_UPDATE:
        if (gobj->move != NULL && (gobj->flags0 & GOBJ_FLAG0_ACTIVE)) {
            if (PathHandleEx(gobj, &gObjPathScaleVector, 1, 1, -1, -1, &done) != 1) {
                EGSDebugAssert(1, 0, mObjectFileName, 0x8BD);
            }
            SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        }
        break;
    case MSG_ACTIVATE:
        if (gobj->healthInfo->health > 0) {
            CobjAddCollisionBoxGobj(gobj, 1, 0, 0, 1);
            gobj->flags0 = (gobj->flags0 & 0x7F) | 0x40;
            if (gobj->move != NULL) {
                SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
            }
            SysPlaySong(0, 0xA, gobj, 0);
            mLaserActiveCount++;
        }
        break;
    case MSG_DEACTIVATE:
        mLaserActiveCount--;
        if (gobj->healthInfo->health > 0) {
            CobjRemoveCollisionBoxGobj(gobj);
            gobj->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        }
        if (mLaserActiveCount <= 0) {
            SysStopSong(0, 0xA);
            mLaserActiveCount = 0;
        }
        break;
    case MSG_TOUCH:
        if (gobj->healthInfo->health > 0 && gObjPlayer->healthInfo->health > 0) {
            DamageGOBJ(-1, gobj->id, gPlayerOffset, gObjPlayer->healthInfo->armor + gObjPlayer->healthInfo->health,
                       0x11);
        }
        break;
    case MSG_RESTORE_STATE:
        if (gobj->healthInfo->health > 0) {
            break;
        }
    case MSG_TOGGLE:
    case MSG_USE_COMPUTER:
        if (!(gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
            gobj->flags23 |= GOBJ_FLAG23_DISABLED;
        } else {
            EGSAnimShowDetailDef(gobj->anim);
        }
        gobj->healthInfo->health = -1;
        break;
    case MSG_INIT:
        LASERObjInit(gobj);
        break;
    }
}


static inline u8 LightHasLanded(MoveInfo *move) {
    if (!((move->moved != 0 && (move->edgeFlags & 0x100000)) || move->gravity == 0)) {
        return 0;
    }
    if (move->translation.cur.vel.vx < -0x2000 || move->translation.cur.vel.vx > 0x2000) {
        return 0;
    }
    if (move->translation.cur.vel.vy < -0x2000 || move->translation.cur.vel.vy > 0x2000) {
        return 0;
    }
    if (move->translation.cur.vel.vz < -0x2000 || move->translation.cur.vel.vz > 0x2000) {
        return 0;
    }
    return 1;
}


/* Lights: flickering lamps (0x6B, 0x6F), shootable lamps, falling lamps (0x6D). */
void LIGHTObjDispatch(SysMsg *msg) {
    Gobj *gobj = gameObjectsInfo[msg->to].runtime;
    s32 type = GOBJ_TYPE(gobj->id);
    VECTOR pos;
    VECTOR other;
    s32 dist;
    ActivationList *list;
    s32 i;
    Gobj *obj;
    u8 done;
    u8 landed;

    switch (msg->id) {
    case MSG_UPDATE:
        if (type == GOBJ_TYPE_LIGHT_BLINKING || type == GOBJ_TYPE_BEACON) {
            if ((*(u32 *)gobj & 0xC8) == 0x48 && gobj->healthInfo->health > 0) {
                if (--gobj->flags1 == 0) {
                    gobj->flags1 = gobj->typeData;
                    ObjectSetLightState(gobj, ((gobj->flags0 >> 1) ^ 1) & 1);
                    if (gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                        if (!(gobj->flags0 & GOBJ_FLAG0_ON)) {
                            EGSAnimShowDetailDef(gobj->anim);
                        } else {
                            EGSAnimHideDetailDef(gobj->anim);
                        }
                    }
                }
                SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
            }
        } else if (type == GOBJ_TYPE_LAMP_FALLING) {
            done = 0;
            pos = gobj->move->translation.cur.pos;
            list = &objActivationList[gobj->typeData];
            for (i = 0; i < list->count; i++) {
                obj = list->infos[i]->runtime;
                if (obj->healthInfo->health > 0) {
                    other.vx = obj->anim->frame->matrix.t[0];
                    other.vy = obj->anim->frame->matrix.t[1];
                    other.vz = obj->anim->frame->matrix.t[2];
                    other.vy = -other.vy;
                    EGSGeometry_GetFuzzyDistancePoint2Point(&pos, &other, &dist);
                    if (dist < 0x60) {
                        DamageGOBJ(-1, msg->from, obj->id, obj->healthInfo->health, 0x11);
                    }
                }
            }
            if ((gExeTick & 3) == (gobj->id & 3)) {
                VECTOR at;
                VECTOR dir = {0, 0, 0, 0};

                at.vx = gobj->anim->frame->matrix.t[0];
                at.vy = gobj->anim->frame->matrix.t[1];
                at.vz = gobj->anim->frame->matrix.t[2];
                at.vy = -at.vy;
                ParticleExplosion(-1, &at, &dir, 0x800, 0);
            }
            landed = LightHasLanded(gobj->move);
            if (landed) {
                VECTOR hit;

                if (gobj->flags0 & GOBJ_FLAG0_ON) {
                    ObjectSetLightState(gobj, 0);
                }
                gobj->flags0 &= ~GOBJ_FLAG0_MOVING;
                MovementRemoveGobj(gobj);
                hit.vx = gobj->anim->frame->matrix.t[0];
                hit.vy = gobj->anim->frame->matrix.t[1];
                hit.vz = gobj->anim->frame->matrix.t[2];
                hit.vy = -hit.vy;
                ParticleGlassPoint(-1, gobj->id, &hit);
                ParticleFire(-1, &hit, 0x1000, -1, 0, 0xA, 0x1E);
                DamageRadius(-1, &hit, WEAPON_BLAST_DAMAGE(WEAPON_GRENADE), 0x140, 0x140, 0x11, 1);
                GameCameraShakeStart(NULL, 5, 1, &gExploShakeVector, 0, &hit);
                gobj->flags23 |= GOBJ_FLAG23_DISABLED;
                done = 1;
            }
            if (!done) {
                SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
            }
        }
        break;
    case MSG_ACTIVATE:
        gobj->flags0 |= GOBJ_FLAG0_ACTIVE;
        if (type != GOBJ_TYPE_BEACON) {
            if (type != GOBJ_TYPE_LAMP) {
                CobjAddWindowGobj(gobj, 1, 0, 0);
            } else {
                CobjAddBulletCollisionBoxGobj(gobj, 1, 0, 0);
            }
            if (type == GOBJ_TYPE_LIGHT_FRAGILE) {
                CobjAddCollisionBoxGobj(gobj, 1, 0, 1, 1);
            }
        }
        if ((type == GOBJ_TYPE_LIGHT_BLINKING || type == GOBJ_TYPE_BEACON) && (*(u32 *)gobj & 0xC8) == 0x48 &&
            gobj->healthInfo->health > 0) {
            SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        }
        break;
    case MSG_DEACTIVATE:
        gobj->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        if (type != GOBJ_TYPE_BEACON) {
            if (type != GOBJ_TYPE_LAMP) {
                CobjRemoveWindowGobj(gobj);
            } else {
                CobjRemoveBulletCollisionBoxGobj(gobj);
            }
            if (type == GOBJ_TYPE_LIGHT_FRAGILE) {
                CobjRemoveCollisionBoxGobj(gobj);
            }
        }
        break;
    case MSG_TOGGLE:
    case MSG_USE_COMPUTER:
        if (gobj->healthInfo->health > 0) {
            if (gobj->flags0 & GOBJ_FLAG0_ON) {
                ObjectSetLightState(gobj, 0);
            }
            if (type != GOBJ_TYPE_BEACON) {
                if (!(gobj->flags0 & GOBJ_FLAG0_ON)) {
                    DamageGOBJ(-1, msg->from, gobj->id, gobj->healthInfo->health, 0xF);
                }
            } else {
                gobj->flags0 &= ~GOBJ_FLAG0_MOVING;
                if (gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                    EGSAnimShowDetailDef(gobj->anim);
                }
            }
        }
        break;
    case MSG_TOUCH:
        if (gobj->healthInfo->health > 0 && type == GOBJ_TYPE_LIGHT_FRAGILE) {
            DamageGOBJ(-1, msg->from, gobj->id, gobj->healthInfo->health, 0xF);
        }
        break;
    case MSG_SAVE_STATE:
        if (gobj->healthInfo->health > 0 && type == GOBJ_TYPE_LIGHT_BLINKING) {
            *(s32 *)msg->data[0] = gobj->flags0 & GOBJ_FLAG0_MOVING;
        }
        break;
    case MSG_RESTORE_STATE:
        if (gobj->healthInfo->health > 0) {
            if (type == GOBJ_TYPE_LIGHT_BLINKING) {
                if (*(s32 *)msg->data[0] != 0) {
                    gobj->flags0 |= GOBJ_FLAG0_MOVING;
                } else if (gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                    ObjectSetLightState(gobj, 0);
                    EGSAnimShowDetailDef(gobj->anim);
                }
            }
            break;
        }
        gobj->flags1 |= 0x80;
    case MSG_DAMAGED:
        if (gobj->healthInfo->health <= 0 && !(gobj->flags0 & GOBJ_FLAG0_DEAD)) {
            if (type != GOBJ_TYPE_LAMP) {
                gobj->flags0 |= GOBJ_FLAG0_DEAD;
                if (type != GOBJ_TYPE_LAMP_FALLING || msg->id != MSG_DAMAGED) {
                    if (gobj->flags0 & GOBJ_FLAG0_ON) {
                        ObjectSetLightState(gobj, 0);
                    }
                }
                if (type == GOBJ_TYPE_LIGHT_BLINKING) {
                    gobj->flags0 &= ~GOBJ_FLAG0_MOVING;
                }
                if (type == GOBJ_TYPE_LAMP_FALLING && msg->id != MSG_RESTORE_STATE) {
                    if (!(gobj->flags0 & GOBJ_FLAG0_MOVING)) {
                        VECTOR at;

                        gobj->flags0 |= GOBJ_FLAG0_MOVING;
                        MovementAddGobj(gobj);
                        PathGetPoint(gobj, PathGetNumPoints(gobj) - 1, &at);
                        gobj->move->height = at.vy;
                        gobj->typeData = EGSDisplayGetAnimSector(gobj->anim);
                        SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
                    }
                } else {
                    gobj->flags23 |= GOBJ_FLAG23_DISABLED;
                }
            } else if (msg->id != MSG_RESTORE_STATE) {
                if (gobj->flags0 & GOBJ_FLAG0_ON) {
                    ObjectSetLightState(gobj, 0);
                }
                if (gobj->typeData == 0) {
                    gobj->typeData = 1;
                    if (gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                        EGSAnimShowDetailDef(gobj->anim);
                    }
                    if (gobj->typeData == 0) {
                        gobj->healthInfo->health = gobj->healthInfo->armor;
                    } else {
                        gobj->flags0 |= GOBJ_FLAG0_DEAD;
                    }
                }
            } else {
                if (gobj->flags0 & GOBJ_FLAG0_ON) {
                    ObjectSetLightState(gobj, 0);
                }
                gobj->flags0 |= GOBJ_FLAG0_DEAD;
                if (gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                    EGSAnimShowDetailDef(gobj->anim);
                }
            }
        } else {
            gobj->flags23 |= GOBJ_FLAG23_DISABLED;
        }
        break;
    case MSG_INIT:
        LIGHTObjInit(gobj, type);
        break;
    }
}

void ROTATINGObjDispatch(SysMsg *msg) {
    Gobj *gobj = gameObjectsInfo[msg->to].runtime;
    VECTOR rotVel;

    switch (msg->id) {
    case MSG_ACTIVATE:
        CobjAddBulletCollisionBoxGobj(gobj, 1, 0, 0);
        gobj->flags0 &= 0x7F;
        MovementAddGobj(gobj);
        rotVel.vy = 0;
        rotVel.vx = 0;
        rotVel.vz = 0x2AAAAA;
        gobj->move->rotation.next.vel = rotVel;
        break;
    case MSG_DEACTIVATE:
        CobjRemoveBulletCollisionBoxGobj(gobj);
        MovementRemoveGobj(gobj);
        break;
    case MSG_INIT:
        ROTATINGObjInit(gobj);
        break;
    }
}


/* Special trigger objects (quips, ambient sounds, end of level, pointers...). Message 18: triggered. */
void SPECIALObjDispatch(SysMsg *msg) {
    s32 id = msg->to;
    GameObjectInfo *info = &gameObjectsInfo[(s16)msg->to];
    s32 type;
    s32 kind;
    s32 song;
    s32 path;
    VECTOR pos;

    switch (msg->id) {
    case MSG_TRIGGER:
        type = GOBJ_TYPE(id);
        switch (type) {
        case GOBJ_TYPE_SCRIPT_XA:
            if (!(info->flags24 & GOBJ_INFO_USED) && (mQuipObjectCallback == NULL || ((u8(*)())mQuipObjectCallback)((s16)id, msg))) {
                gAddingObjectiveViaQuip = 0;
                info->flags24 |= GOBJ_INFO_USED;
                ObjectDoQuip(id);
            }
            break;
        case GOBJ_TYPE_TRIGGER:
        case GOBJ_TYPE_MARKER:
            if (!(info->flags24 & GOBJ_INFO_USED)) {
                info->flags24 |= GOBJ_INFO_USED;
                if (mSpecialObjectCallback != NULL) {
                    mSpecialObjectCallback((s16)id);
                }
            }
            break;
        case GOBJ_TYPE_AMBIENT_SND_OFF:
            song = gameObjectsInfo[id].pathStart - 1;
            if (song < 0 && mAmbientSndIdxCallback != NULL) {
                song = ((s32(*)())mAmbientSndIdxCallback)((s16)id, msg);
            }
            if (song >= 0) {
                ObjectUpdateAmbientSndObjectSetting(id, type);
                SysStopSong(0, song);
            }
            break;
        case GOBJ_TYPE_AMBIENT_SND_ON:
            song = gameObjectsInfo[id].pathStart - 1;
            if (song < 0 && mAmbientSndIdxCallback != NULL) {
                song = ((s32(*)())mAmbientSndIdxCallback)((s16)id, msg);
            }
            if (song >= 0) {
                ObjectUpdateAmbientSndObjectSetting(id, type);
                pos.vx = gameObjectsInfo[(s16)id].matrix.t[0];
                pos.vy = gameObjectsInfo[(s16)id].matrix.t[1];
                pos.vz = gameObjectsInfo[(s16)id].matrix.t[2];
                SysPlaySong(0, song, NULL, (s32)&pos);
            }
            break;
        case GOBJ_TYPE_LEVEL_EXIT:
            if (!(info->flags24 & GOBJ_INFO_USED) && (u8)LevelDoEOL(0)) {
                info->flags24 |= GOBJ_INFO_USED;
            }
            break;
        case GOBJ_TYPE_AMBIENT:
            ObjectUpdateAmbientObjectSetting(id, GOBJ_TYPE_AMBIENT);
            if (mSpecialAmbientCallback != NULL) {
                mSpecialAmbientCallback((s16)id, GOBJ_TYPE_AMBIENT);
            }
            break;
        case GOBJ_TYPE_POINTER:
            if (LevelGetDirectionPointerFlag()) {
                LevelSetPointer(id);
            }
            break;
        case GOBJ_TYPE_SCRIM:
            path = gameObjectsInfo[id].pathStart;
            ObjectUpdateAmbientObjectSetting(id, GOBJ_TYPE_SCRIM);
            if (path != 1) {
                GameCameraSetScrimOnFlag(1);
            } else {
                GameCameraSetScrimOnFlag(0);
            }
            break;
        }
        break;
    case MSG_MOVIE_DONE:
        kind = GOBJ_TYPE(id);
        if ((kind == GOBJ_TYPE_TRIGGER || kind == GOBJ_TYPE_MARKER) && gObjectMovieDoneCallback != NULL &&
            (info->flags24 & GOBJ_INFO_USED)) {
            gObjectMovieDoneCallback((s16)id, msg);
        }
        break;
    case MSG_SAVE_STATE:
        *(s32 *)msg->data[0] = (s16)info->flags24;
        break;
    case MSG_RESTORE_STATE:
        kind = GOBJ_TYPE(id);
        info->flags24 = *(u8 *)msg->data[0];
        if ((info->flags24 & GOBJ_INFO_USED) &&
            ((u32)(kind - GOBJ_TYPE_AMBIENT_SND_ON) < 2 || kind == GOBJ_TYPE_SCRIM)) {
            SysPostMessage(MSG_TRIGGER, 3, id, id, 0, 0, 0, 0);
        }
        break;
    case MSG_INIT:
        info->flags24 &= ~GOBJ_INFO_USED;
        break;
    }
}


static inline u8 TGTHasSettled(MoveInfo *move) {
    if (!((move->moved != 0 && (move->edgeFlags & 0x100000)) || move->gravity == 0)) {
        return 0;
    }
    if (move->translation.cur.vel.vx < -0x2000 || move->translation.cur.vel.vx > 0x2000) {
        return 0;
    }
    if (move->translation.cur.vel.vy < -0x2000 || move->translation.cur.vel.vy > 0x2000) {
        return 0;
    }
    if (move->translation.cur.vel.vz < -0x2000 || move->translation.cur.vel.vz > 0x2000) {
        return 0;
    }
    if (move->rotation.cur.vel.vx < -0x2000 || move->rotation.cur.vel.vx > 0x2000) {
        return 0;
    }
    if (move->rotation.cur.vel.vy < -0x2000 || move->rotation.cur.vel.vy > 0x2000) {
        return 0;
    }
    if (move->rotation.cur.vel.vz < -0x2000 || move->rotation.cur.vel.vz > 0x2000) {
        return 0;
    }
    return 1;
}

/* Targets: falling and breakable objects (0x2C falling, 0x3D/0x66 falling debris, ...). */
void TGTObjDispatch(SysMsg *msg) {
    Gobj *gobj = gameObjectsInfo[msg->to].runtime;
    s16 type = GOBJ_TYPE(gobj->id);
    VECTOR pos;
    VECTOR at;
    VECTOR hit;
    s32 dist;
    u8 intact;
    u8 done;
    Gobj *ref;
    Gobj *other;
    s16 rid;

    switch (msg->id) {
    case MSG_UPDATE:
        if (!gUsingSndBigFire && (*(u32 *)gobj & 0x48) == 0x40 && type == GOBJ_TYPE_CAR) {
            pos.vx = gobj->anim->frame->matrix.t[0];
            pos.vy = gobj->anim->frame->matrix.t[1];
            pos.vz = gobj->anim->frame->matrix.t[2];
            pos.vy = -pos.vy;
            SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        } else if (gobj->move != NULL && (gobj->flags0 & GOBJ_FLAG0_MOVING)) {
            done = 0;
            if (type == GOBJ_TYPE_FLYING_BARREL || type == GOBJ_TYPE_FLYING_BARREL_66) {
                if ((gExeTick & 3) == (gobj->id & 3)) {
                    at.vx = gobj->anim->frame->matrix.t[0];
                    at.vy = gobj->anim->frame->matrix.t[1];
                    at.vz = gobj->anim->frame->matrix.t[2];
                    at.vy = -at.vy;
                    ParticleExplosion(-1, &at, &gExploDir, 0x800, 0);
                }
                pos = gobj->move->translation.cur.vel;
                if (pos.vy <= 0) {
                    hit.vx = gobj->anim->frame->matrix.t[0];
                    hit.vy = gobj->anim->frame->matrix.t[1];
                    hit.vz = gobj->anim->frame->matrix.t[2];
                    hit.vy = -hit.vy;
                    ParticleExplosion(-1, &hit, &gExploDir, 0x1000, 0);
                    done = 1;
                    MovementRemoveGobj(gobj);
                    gobj->flags23 |= GOBJ_FLAG23_DISABLED;
                    gobj->flags0 &= ~GOBJ_FLAG0_MOVING;
                }
            } else if (type == GOBJ_TYPE_CAR) {
                pos.vx = gobj->anim->frame->matrix.t[0];
                pos.vy = gobj->anim->frame->matrix.t[1];
                pos.vz = gobj->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
                if ((gExeTick & 3) == (gobj->id & 3)) {
                    ParticleExplosion(-1, &pos, &gExploDir, 0x1000, 0);
                }
                at = gObjPlayer->move->translation.cur.pos;
                EGSGeometry_GetFuzzyXZDistancePoint2Point(&pos, &at, &dist);
                if ((u32)dist < 0x100 && gObjPlayer->healthInfo->health > 0 && !gPlayerOnFireFlag) {
                    SysPostMessage(MSG_DAMAGED, 4, GOBJ_ID_666, gPlayerOffset, 0, 0, 0, 0);
                }
                if (TGTHasSettled(gobj->move)) {
                    ref = ObjectMatchToRefID(gobj->id, GOBJ_TYPE_CAR_TOP);
                    gobj->flags0 &= ~GOBJ_FLAG0_MOVING;
                    gobj->flags20 |= GOBJ_FLAG20_BULLET_HOLES;
                    ref->flags20 |= GOBJ_FLAG20_BULLET_HOLES;
                    rid = gameObjectsInfo[gobj->id].refId;
                    if (rid != -1) {
                        other = gameObjectsInfo[rid].runtime;
                        other->flags20 |= GOBJ_FLAG20_BULLET_HOLES;
                    } else {
                        other = NULL;
                    }
                    MovementRemoveGobj(gobj);
                    gobj->flags0 &= ~GOBJ_FLAG0_MOVING;
                    iObjectUpdateBurning(gobj);
                    iObjectClearTilt(gobj);
                    done = 1;
                    if (ref->id != gobj->id) {
                        iObjectClearTilt(ref);
                    }
                    if (other != NULL) {
                        iObjectClearTilt(other);
                    }
                }
            }
            if (!done) {
                SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
            }
        }
        break;
    case MSG_ACTIVATE:
        gobj->flags0 |= GOBJ_FLAG0_ACTIVE;
        if ((*(u32 *)gobj & 0x88) == 0x80 && type == GOBJ_TYPE_CAR) {
            iObjectUpdateBurning(gobj);
            SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        }
        CobjAddBulletCollisionBoxGobj(gobj, 1, 0, 0);
        CobjAddCollisionBoxGobj(gobj, 1, 0, 1, type == GOBJ_TYPE_CAR);
        break;
    case MSG_DEACTIVATE:
        gobj->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        if ((*(u32 *)gobj & 0x88) == 0x80 && type == GOBJ_TYPE_CAR) {
            iObjectStopBurning(gobj);
        }
        CobjRemoveBulletCollisionBoxGobj(gobj);
        CobjRemoveCollisionBoxGobj(gobj);
        break;
    case MSG_TOUCH:
        if ((gobj->flags0 & GOBJ_FLAG0_MOVING) && type == GOBJ_TYPE_CAR && gNotKilledByFallingObject) {
            DamageGOBJ(-1, gobj->id, gPlayerOffset, gObjPlayer->healthInfo->armor + gObjPlayer->healthInfo->health,
                       0x11);
            gNotKilledByFallingObject = 0;
        }
        break;
    case MSG_DAMAGED:
        if (gobj->healthInfo->health <= 0) {
            if (!(gobj->flags0 & GOBJ_FLAG0_DEAD)) {
                intact = 1;
                gobj->flags0 |= GOBJ_FLAG0_DEAD;
                if (type == GOBJ_TYPE_ELECTRONIC) {
                    intact = 0;
                    ObjectElectronicDestruction(gobj, msg->from);
                } else if (type == GOBJ_TYPE_EXPLODING_BARREL || type == GOBJ_TYPE_FLYING_BARREL_66 ||
                           type == GOBJ_TYPE_EXPLOSIVE_TANK || type == GOBJ_TYPE_FLYING_BARREL) {
                    iObjectBlowUp(gobj, type, msg->from, &intact);
                } else if (type == GOBJ_TYPE_CAR || type == GOBJ_TYPE_CAR_TOP) {
                    intact = 0;
                    iObjectDestroyTwoPart(gobj, type, msg->from);
                } else if (type == GOBJ_TYPE_CABLE) {
                    rid = gameObjectsInfo[gobj->id].refId;
                    if (rid != -1) {
                        gameObjectsInfo[rid].runtime->flags1 &= ~7;
                        gameObjectsInfo[rid].runtime->flags1 |= 1;
                        SysPostMessage(MSG_UPDATE, 4, gobj->id, rid, 0, 0, 0, 0);
                    }
                    intact = 0;
                } else {
                    if (type == GOBJ_TYPE_BOSS_PACK) {
                        gameObjectsInfo[(s16)gameObjectsInfo[gobj->id].refId].runtime->healthInfo->health = 1;
                    }
                    DamageGOBJHierarchy(gobj->id, msg->from);
                }
                if (intact) {
                    if (!(gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
                        gobj->flags23 |= GOBJ_FLAG23_DISABLED;
                        ObjectRemoveAndIgnoreBulletHoles(gobj);
                    } else {
                        EGSAnimShowDetailDef(gobj->anim);
                    }
                }
            }
        } else if (type == GOBJ_TYPE_CAR || type == GOBJ_TYPE_CAR_TOP) {
            iObjectUpdateTwoPartDamage(gobj, type);
        } else if (type != GOBJ_TYPE_EXPLODING_BARREL &&
                   !(type == GOBJ_TYPE_FLYING_BARREL_66 || type == GOBJ_TYPE_EXPLOSIVE_TANK)) {
            DamageGOBJHierarchy(gobj->id, msg->from);
        }
        break;
    case MSG_RESTORE_STATE:
        if (gobj->healthInfo->health <= 0) {
            gobj->flags0 |= GOBJ_FLAG0_DEAD;
            if (!(gobj->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
                gobj->flags23 |= GOBJ_FLAG23_DISABLED;
                ObjectRemoveAndIgnoreBulletHoles(gobj);
            } else {
                EGSAnimShowDetailDef(gobj->anim);
            }
        }
        break;
    case MSG_INIT:
        TGTObjInit(gobj, type);
        break;
    }
}
