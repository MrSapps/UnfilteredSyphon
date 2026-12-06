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

/* object.c's data, defined in original order (docs/data_migration.md). */

typedef void (*ObjectCallback)();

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
extern u8 gUsingSndBigFire;

ObjectCallback ObjectSetMovieDoneCallback(ObjectCallback cb);
ObjectCallback ObjectSetQuipObjectCallback(ObjectCallback cb);
ObjectCallback ObjectSetSpecialObjectCallback(ObjectCallback cb);
ObjectCallback ObjectSetSpecialAmbientCallback(ObjectCallback cb);
ObjectCallback ObjectSetAmbientSndIdxCallback(ObjectCallback cb);
void SysStopSong(s32 arg0, s32 song);
s32 SysPlaySong(s32 arg0, s32 song, void *arg2, s32 arg3);
void SysExeTickQueueTimer(void (*cb)(s32), s32 ticks, s32 arg);
void ParticleSmoke(s32 id, VECTOR *pos, void *dir, s32 size, s32 arg4);
void EGSAnimShowDetailDef(GameObjectAnim *anim);
void EGSDisplayRemoveDamage();
void ParticleFireHide(); /* (s16 id); unprototyped: EFFECTSObjDispatch passes extra args */
void MatrixNormal_0(void *in, void *out);
void SysSoundQueueXA(s16 level, s32 xa);
void SysSoundPlayQueuedXA(s32 arg0, s32 arg1);
u16 StringContactMeiXingMsg(void);
void CobjAddBulletCollisionBoxGobj(Gobj *gobj, s32 arg1, s32 arg2, s32 arg3);
void CobjAddCollisionBoxGobj(Gobj *gobj, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void CobjRemoveBulletCollisionBoxGobj(Gobj *gobj);
void CobjRemoveCollisionBoxGobj(Gobj *gobj);
void GENObjInit(Gobj *gobj);
s32 EGSMathFIXMul(s32 a, s32 b);
void ParticleFireShow(s16 id, VECTOR *pos, s32 arg2, s32 arg3);
s32 TerrainGetOriginalId(s32 sector);

typedef struct ActivationList {
    /* 0x00 */ s32 count;
    /* 0x04 */ GameObjectInfo **infos;
} ActivationList;

typedef struct LevelSectorInfo {
    /* 0x00 */ u8 unk00[0x14];
    /* 0x14 */ u8 links[1][15]; /* per sector: linked sectors, 0xFF = self, 0xFE = none */
} LevelSectorInfo;

typedef struct LevelData {
    /* 0x00 */ u8 unk00[0x6C];
    /* 0x6C */ LevelSectorInfo sectors;
} LevelData;

extern s32 gPlayerOffset;

void ParticleExplosion(s16 id, VECTOR *pos, void *dir, s32 size, s32 arg4);
void GameCameraShakeStart(void *state, s32 ticks, s32 arg2, void *vec, s32 arg4, void *pos);
void MovementAddGobj(Gobj *gobj);
void MovementRemoveGobj(Gobj *gobj);
void ROTATINGObjInit(Gobj *gobj);
void ObjectSetLightState(Gobj *gobj, s32 state);
GameObjectRuntime *ObjectMatchToRefIDByCatID(s16 id, s16 category);
void EGSFrameTransformPoint(VECTOR *in, EGSFrame *frame, EGSFrame *ref, VECTOR *out);
void TerrainZoomAndOrient(VECTOR *pos, VECTOR *dir, s32 sector, s32 arg3);
void TerrainZoom(VECTOR *pos, s32 sector);
void DamageExplosion(s32 from, VECTOR *pos, s32 arg2);
int rand(void);

/* Animated model as listed in a display */
typedef struct ObjectDisplayAnim {
    /* 0x00 */ u8 unk00[0xC];
    /* 0x0C */ EGSFrame *frame;
    /* 0x10 */ u8 unk10[4];
    /* 0x14 */ u16 id; /* 0x2000: game object, gameObjectsInfo index in the low 10 bits */
} ObjectDisplayAnim;

typedef struct ObjectDisplayNode {
    /* 0x00 */ ObjectDisplayAnim *anim;
    /* 0x04 */ u8 unk04[4];
    /* 0x08 */ struct ObjectDisplayNode *next;
} ObjectDisplayNode;

typedef struct ObjectDisplay {
    /* 0x00 */ u8 unk00[0x8C];
    /* 0x8C */ ObjectDisplayNode *anims;
} ObjectDisplay;

void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR *a, VECTOR *b, s32 *dist);

void SysSetSongVolPan(s32 arg0, s32 song, Gobj *gobj, s32 vol, s32 pan);
void ParticleSparkShower(VECTOR *pos, s32 count, s32 color);
void EFFECTS2ObjInit(Gobj *gobj, SysMsg *msg);

u8 PathHandleEx(Gobj *gobj, s32 scale, s32 orient, u8 pingPong, s16 first, s16 last, u8 *reachedEnd);
void LASERObjInit(Gobj *gobj);
static const char mObjectFileName[11]; /* "s/object.c", defined below */

extern u8 gPlayerOnFireFlag;
void FIREObjInit(Gobj *gobj, s16 type);

void CobjAddWindowGobj(Gobj *gobj, s32 arg1, s32 arg2, s32 arg3);
void CobjRemoveWindowGobj(Gobj *gobj);
void DamageGasCloud(s32 from, VECTOR *pos, s32 arg2);
void GLASSObjInit(Gobj *gobj, s16 type);

extern u8 gAddingObjectiveViaQuip;
u8 LevelDoEOL(u8 force);
u8 LevelGetDirectionPointerFlag(void);
void LevelSetPointer(s32 id);
void GameCameraSetScrimOnFlag(u8 on);
u16 ObjectDoQuip(s32 id);
void ObjectUpdateAmbientObjectSetting(s32 id, s32 type);
void ObjectUpdateAmbientSndObjectSetting(s32 id, s32 type);

/* MoveInfo velocities */
typedef struct ObjectMove {
    /* 0x00 */ u8 unk00[0x70];
    /* 0x70 */ VECTOR vel;
    /* 0x80 */ u8 unk80[0x70];
    /* 0xF0 */ VECTOR rotVel;
} ObjectMove;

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

/* GameObjectHealth with the fields used here */
typedef struct GobjHealth {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ s16 lastAttacker;
    /* 0x06 */ s16 armor;
    /* 0x08 */ s16 health;
    /* 0x0A */ u8 unk0A[2];
    /* 0x0C */ s16 unk0C;
} GobjHealth;
#define GOBJ_HEALTH(g) ((GobjHealth *)(g)->healthInfo)

void GameCameraSetScrimScrollRate(u8 rate);
void EFFECTSObjInit(Gobj *gobj);
void DamageGOBJ(s32 arg0, s16 from, s16 to, s16 amount, s32 type);

typedef struct TerrSectorDisplay {
    /* 0x00 */ u8 unk00[0x20];
    /* 0x20 */ s32 lightSector;
} TerrSectorDisplay;

typedef struct TerrSectorModel {
    /* 0x00 */ u8 unk00[0x10];
    /* 0x10 */ TerrSectorDisplay *display;
} TerrSectorModel;

typedef struct TerrSector {
    /* 0x00 */ TerrSectorModel *model;
    /* 0x04 */ u8 unk04[0x38];
} TerrSector; /* size 0x3C */

extern TerrSector *gTerrSector;

s32 EGSDisplayGetSectorLightArray(s32 sector);
void EGSDisplaySectorLight(s32 sector, s32 id, u8 on);
s32 EGSDisplayFindSectorWithLight(TerrSectorModel *model, s32 id);
void EGSAnimHideDetailDef(GameObjectAnim *anim);
void EGSDisplayKillAnimatedLight(s32 sector, s32 id);

/* MoveInfo fields only used here */
typedef struct MoveInfoRot {
    /* 0x00 */ u8 unk00[0xE0];
    /* 0xE0 */ VECTOR rotVel;
} MoveInfoRot;
extern s16 gGabeSector;
extern LevelData *gLevData;
extern ActivationList *objActivationList;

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
    gObjectMovieInfo.halfSize = 0x28;
    gObjectMovieInfo.width = 320;
    gObjectMovieInfo.height = 240;
    gObjectMovieInfo.unk84 = 0;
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
        EGSDisplayRemoveDamage();
    }
}

void ObjectReplaceSector(Gobj *gobj) {
    s32 sector;
    s32 j;
    s32 i = 0;
    ActivationList *list;
    LevelSectorInfo *sectors = &gLevData->sectors;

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
        player = gObjPlayer->move->pos;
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
        TerrainZoomAndOrient(&pos, &dir, sector, sector);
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

void ObjectElectronicDestruction(Gobj *gobj) {
    VECTOR pos;

    pos.vx = gobj->anim->frame->matrix.t[0];
    pos.vy = gobj->anim->frame->matrix.t[1];
    pos.vz = gobj->anim->frame->matrix.t[2];
    pos.vy = -pos.vy;
    ParticleSmoke(-1, &pos, &gExploDir, 0x599, 1);
    if (gobj->anim->unk00[0xA] & 8) {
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
        if (gobj != NULL && gobj->healthInfo->health > 0 && gobj->kind == GOBJ_KIND_LIGHT && type != 0x14 &&
            type != 0x28 && type != 0x6D && type != 0x34) {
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
    TerrSectorModel *model;
    s16 type;

    if (on && (gobj->flags0 & GOBJ_FLAG0_ON)) {
        return;
    }
    if (!on && !(gobj->flags0 & GOBJ_FLAG0_ON)) {
        return;
    }
    if (on) {
        gobj->flags0 |= GOBJ_FLAG0_ON;
        gobj->anim->frames = NULL;
        gobj->anim->unk00[9] = 0x17;
        if (gobj->anim->unk00[0xA] & 8) {
            EGSAnimHideDetailDef(gobj->anim);
        }
    } else {
        gobj->flags0 &= ~GOBJ_FLAG0_ON;
        gobj->anim->unk00[9] = 0x40;
        if (gobj->anim->unk00[0xA] & 8) {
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
        model = ts->model;
        if (EGSDisplayFindSectorWithLight(model, ref) == 0) {
            type = GOBJ_TYPE(gobj->id);
            if (type != 0x14 && type != 0x28 && type != 0x6D && type != 0x34) {
                EGSDisplaySectorLight(model->display->lightSector, ref, on);
            } else {
                EGSDisplayKillAnimatedLight(model->display->lightSector, ref);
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
    lightSector = ts->model->display->lightSector;
    if (EGSDisplayGetSectorLightArray(lightSector)) {
        for (i = 0; i < gLevelGameObjCount; i++) {
            gobj = gameObjectsInfo[i].runtime;
            if (gobj != NULL && gobj->kind == GOBJ_KIND_LIGHT && !(gobj->flags0 & GOBJ_FLAG0_ON)) {
                type = GOBJ_TYPE(i);
                ref = gameObjectsInfo[gobj->id].refId;
                if (type != 0x14 && type != 0x28 && type != 0x6D && type != 0x34) {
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
    ObjectDisplay *display;
    s32 dist;
    ObjectDisplayNode *node;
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
        id = node->anim->id;
        frame = node->anim->frame;
        if (id & 0x2000) {
            idx = id & 0x3FF;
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

/* Ambient sound objects come in pairs (0x68/0x69): the ones on the path switch on, the others off. */
void ObjectUpdateAmbientSndObjectSetting(s32 id, s32 type) {
    s32 i;
    s32 other = 0x68;
    s32 path = gameObjectsInfo[id].pathStart;

    if (type == 0x68) {
        other = 0x69;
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
    if (type == 0x3D || type == 0x66) {
        gobj->flags0 |= GOBJ_FLAG0_MOVING;
        MovementAddGobj(gobj);
        vel.vz = 0;
        vel.vx = 0;
        vel.vy = ((rand() % 10) * 327 + 0xCCC) << 5;
        ((ObjectMove *)gobj->move)->vel.vx += vel.vx;
        ((ObjectMove *)gobj->move)->vel.vy += vel.vy;
        ((ObjectMove *)gobj->move)->vel.vz += vel.vz;
        vel.vx = (((rand() % 15) << 12) / 360) << 12;
        vel.vy = 0;
        vel.vz = (((rand() % 15) << 12) / 360) << 12;
        ((ObjectMove *)gobj->move)->rotVel.vx += vel.vx;
        ((ObjectMove *)gobj->move)->rotVel.vy += vel.vy;
        ((ObjectMove *)gobj->move)->rotVel.vz += vel.vz;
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
    GameObjectAnim *anim = gobj->anim;
    s32 ref = gameObjectsInfo[gobj->id].refId;
    Gobj *target;

    GOBJ_STATE(gobj) = state;
    if (anim->unk00[0xA] & 8) {
        EGSAnimShowDetailDef(anim);
    }
    if (ref != -1) {
        target = gameObjectsInfo[ref].runtime;
        if (target->flags0 & GOBJ_FLAG0_ON) {
            SysPostMessage(MSG_TOGGLE, 5, gobj->id, ref, 0, 0, 0, 0);
        }
        if (GOBJ_STATE(target) < state) {
            GOBJ_STATE(target) = state;
            if (GOBJ_TYPE(ref) == 0x34 && state == 0) {
                if (target->anim->unk00[0xA] & 8) {
                    EGSAnimShowDetailDef(target->anim);
                }
                target->flags0 |= GOBJ_FLAG0_DEAD;
                GOBJ_HEALTH(target)->health = 0;
            }
            GOBJ_HEALTH(target)->unk0C = 0;
            GOBJ_HEALTH(target)->lastAttacker = gobj->id;
            DamageGOBJ(-1, gobj->id, target->id, GOBJ_HEALTH(target)->health, 0xF);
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
    if (type == 0x2C) {
        main = gobj;
        part = ObjectMatchToRefID(main->id, 0x38);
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

typedef struct ObjectKick {
    s32 up;
    s32 unk04;
    s32 spin;
} ObjectKick;

/* Destroy a two-part object (type 0x2C with its 0x38 part): explosions at both ends,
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
    if (type == 0x2C) {
        main = gobj;
        part = ObjectMatchToRefID(main->id, 0x38);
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

        i = (rand() & 7) * sizeof(ObjectKick);
        kick = (ObjectKick *)((u8 *)kicks + i);
        v.vz = 0;
        v.vx = 0;
        v.vy = kick->up * 0x1EB80;
        ((ObjectMove *)main->move)->vel.vx += v.vx;
        ((ObjectMove *)main->move)->vel.vy += v.vy;
        ((ObjectMove *)main->move)->vel.vz += v.vz;
        v.vx = 0;
        v.vy = 0;
        v.vz = kick->spin;
        ((ObjectMove *)main->move)->rotVel.vx += v.vx;
        ((ObjectMove *)main->move)->rotVel.vy += v.vy;
        ((ObjectMove *)main->move)->rotVel.vz += v.vz;
    }
    SysPostMessage(MSG_UPDATE, 4, main->id, main->id, 0, 0, 0, 0);
}

void iObjectClearTilt(Gobj *gobj) {
    s16 *m = (s16 *)gobj->anim->frame;

    m[1] = 0;
    m[7] = 0;
    m[3] = 0;
    m[5] = 0;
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
        if (type != 0x75) {
            pos.vx = gobj->anim->frame->matrix.t[0];
            pos.vy = gobj->anim->frame->matrix.t[1];
            pos.vz = gobj->anim->frame->matrix.t[2];
            pos.vy = -pos.vy;
            if (type == 0x36) {
                ParticleFireShow(gobj->id, &pos, 0xC00, 1);
            } else if (type == 0x53) {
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
        if (type != 0x75) {
            ParticleFireHide(gobj->id, type, gobj); /* extra args only match register use */
        } else if (--mScrimEffectCount <= 0) {
            GameCameraSetScrimScrollRate(0);
            mScrimEffectCount = 0;
        }
        break;
    case MSG_INIT:
        EFFECTSObjInit(gobj);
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
        EFFECTS2ObjInit(gobj, msg);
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
        case 0x30:
            size = 0x999;
            break;
        case 0x25:
            size = 0x800;
            break;
        case 0x27:
            size = 0x4CC;
            break;
        case 0x5A:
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
        if (type == 0x30 || type == 0x25 || type == 0x27 || type == 0x5A) {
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
        if (!(gobj->anim->unk00[0xA] & 8) && type != 0x56) {
            CobjAddWindowGobj(gobj, 1, 0, 0);
        } else {
            CobjAddBulletCollisionBoxGobj(gobj, 1, 0, 0);
        }
        if (!(gobj->flags0 & 1)) {
            CobjAddCollisionBoxGobj(gobj, 1, 0, type != 0x56 || gSysInfo.level != 6, 1);
        }
        break;
    case MSG_DEACTIVATE:
        if (!(gobj->anim->unk00[0xA] & 8) && type != 0x56) {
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
            if (type == 0x20) {
                SysPostMessage(MSG_TOUCH, 4, gobj->id, gPlayerOffset, 0, 0, 0, 0);
            } else if (type != 0x55) {
                pos.vx = gobj->anim->frame->matrix.t[0];
                pos.vy = gobj->anim->frame->matrix.t[1];
                pos.vz = gobj->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
                player.vx = gObjPlayer->anim->frame->matrix.t[0];
                player.vy = gObjPlayer->anim->frame->matrix.t[1];
                player.vz = gObjPlayer->anim->frame->matrix.t[2];
                player.vy = -player.vy;
                if (type == 0x2D ||
                    ((type == 0x37 || pos.vy < player.vy + 0x69) &&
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
            if (!(gobj->anim->unk00[0xA] & 8)) {
                gobj->flags23 |= GOBJ_FLAG23_DISABLED;
            } else {
                EGSAnimShowDetailDef(gobj->anim);
            }
            if (type == 0x70) {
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
            if (PathHandleEx(gobj, (s32)&gObjPathScaleVector, 1, 1, -1, -1, &done) != 1) {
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
        if (!(gobj->anim->unk00[0xA] & 8)) {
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

/* MoveInfo velocity as seen by the falling light */
typedef struct LightMoveView {
    /* 0x00 */ u8 unk00[0x20];
    /* 0x20 */ VECTOR vel;
} LightMoveView;

void ParticleGlassPoint(s16 id, s16 gobjId, VECTOR *pos);
void ParticleFire(s16 id, VECTOR *pos, s32 arg2, s32 color, s32 arg4, s32 arg5, s32 arg6);
s32 DamageRadius(s16 id, VECTOR *pos, s32 damage, s32 inner, s32 outer, s32 kind, u8 self);
s32 PathGetNumPoints(Gobj *gobj);
void PathGetPoint(Gobj *gobj, s32 index, VECTOR *out);
s32 EGSDisplayGetAnimSector(GameObjectAnim *anim);
void LIGHTObjInit(Gobj *gobj, s16 type);

static inline u8 LightHasLanded(MoveInfo *move) {
    if (!((move->unk100[8] != 0 && (move->collFlags & 0x100000)) || move->unk100[1] == 0)) {
        return 0;
    }
    if (((LightMoveView *)move)->vel.vx < -0x2000 || ((LightMoveView *)move)->vel.vx > 0x2000) {
        return 0;
    }
    if (((LightMoveView *)move)->vel.vy < -0x2000 || ((LightMoveView *)move)->vel.vy > 0x2000) {
        return 0;
    }
    if (((LightMoveView *)move)->vel.vz < -0x2000 || ((LightMoveView *)move)->vel.vz > 0x2000) {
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
        if (type == 0x6B || type == 0x6F) {
            if ((*(u32 *)gobj & 0xC8) == 0x48 && gobj->healthInfo->health > 0) {
                if (--gobj->flags1 == 0) {
                    gobj->flags1 = gobj->typeData;
                    ObjectSetLightState(gobj, ((gobj->flags0 >> 1) ^ 1) & 1);
                    if (gobj->anim->unk00[0xA] & 8) {
                        if (!(gobj->flags0 & GOBJ_FLAG0_ON)) {
                            EGSAnimShowDetailDef(gobj->anim);
                        } else {
                            EGSAnimHideDetailDef(gobj->anim);
                        }
                    }
                }
                SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
            }
        } else if (type == 0x6D) {
            done = 0;
            pos = gobj->move->pos;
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
        if (type != 0x6F) {
            if (type != 0x34) {
                CobjAddWindowGobj(gobj, 1, 0, 0);
            } else {
                CobjAddBulletCollisionBoxGobj(gobj, 1, 0, 0);
            }
            if (type == 0x5E) {
                CobjAddCollisionBoxGobj(gobj, 1, 0, 1, 1);
            }
        }
        if ((type == 0x6B || type == 0x6F) && (*(u32 *)gobj & 0xC8) == 0x48 && gobj->healthInfo->health > 0) {
            SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        }
        break;
    case MSG_DEACTIVATE:
        gobj->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        if (type != 0x6F) {
            if (type != 0x34) {
                CobjRemoveWindowGobj(gobj);
            } else {
                CobjRemoveBulletCollisionBoxGobj(gobj);
            }
            if (type == 0x5E) {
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
            if (type != 0x6F) {
                if (!(gobj->flags0 & GOBJ_FLAG0_ON)) {
                    DamageGOBJ(-1, msg->from, gobj->id, gobj->healthInfo->health, 0xF);
                }
            } else {
                gobj->flags0 &= ~GOBJ_FLAG0_MOVING;
                if (gobj->anim->unk00[0xA] & 8) {
                    EGSAnimShowDetailDef(gobj->anim);
                }
            }
        }
        break;
    case MSG_TOUCH:
        if (gobj->healthInfo->health > 0 && type == 0x5E) {
            DamageGOBJ(-1, msg->from, gobj->id, gobj->healthInfo->health, 0xF);
        }
        break;
    case MSG_SAVE_STATE:
        if (gobj->healthInfo->health > 0 && type == 0x6B) {
            *(s32 *)msg->data[0] = gobj->flags0 & GOBJ_FLAG0_MOVING;
        }
        break;
    case MSG_RESTORE_STATE:
        if (gobj->healthInfo->health > 0) {
            if (type == 0x6B) {
                if (*(s32 *)msg->data[0] != 0) {
                    gobj->flags0 |= GOBJ_FLAG0_MOVING;
                } else if (gobj->anim->unk00[0xA] & 8) {
                    ObjectSetLightState(gobj, 0);
                    EGSAnimShowDetailDef(gobj->anim);
                }
            }
            break;
        }
        gobj->flags1 |= 0x80;
    case MSG_DAMAGED:
        if (gobj->healthInfo->health <= 0 && !(gobj->flags0 & GOBJ_FLAG0_DEAD)) {
            if (type != 0x34) {
                gobj->flags0 |= GOBJ_FLAG0_DEAD;
                if (type != 0x6D || msg->id != MSG_DAMAGED) {
                    if (gobj->flags0 & GOBJ_FLAG0_ON) {
                        ObjectSetLightState(gobj, 0);
                    }
                }
                if (type == 0x6B) {
                    gobj->flags0 &= ~GOBJ_FLAG0_MOVING;
                }
                if (type == 0x6D && msg->id != MSG_RESTORE_STATE) {
                    if (!(gobj->flags0 & GOBJ_FLAG0_MOVING)) {
                        VECTOR at;

                        gobj->flags0 |= GOBJ_FLAG0_MOVING;
                        MovementAddGobj(gobj);
                        PathGetPoint(gobj, PathGetNumPoints(gobj) - 1, &at);
                        gobj->move->unk12C = at.vy;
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
                    if (gobj->anim->unk00[0xA] & 8) {
                        EGSAnimShowDetailDef(gobj->anim);
                    }
                    if (gobj->typeData == 0) {
                        GOBJ_HEALTH(gobj)->health = GOBJ_HEALTH(gobj)->armor;
                    } else {
                        gobj->flags0 |= GOBJ_FLAG0_DEAD;
                    }
                }
            } else {
                if (gobj->flags0 & GOBJ_FLAG0_ON) {
                    ObjectSetLightState(gobj, 0);
                }
                gobj->flags0 |= GOBJ_FLAG0_DEAD;
                if (gobj->anim->unk00[0xA] & 8) {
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
        ((MoveInfoRot *)gobj->move)->rotVel = rotVel;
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
        case 0x5D:
            if (!(info->flags24 & GOBJ_INFO_USED) && (mQuipObjectCallback == NULL || ((u8(*)())mQuipObjectCallback)((s16)id, msg))) {
                gAddingObjectiveViaQuip = 0;
                info->flags24 |= GOBJ_INFO_USED;
                ObjectDoQuip(id);
            }
            break;
        case 0x5F:
        case 0x22:
            if (!(info->flags24 & GOBJ_INFO_USED)) {
                info->flags24 |= GOBJ_INFO_USED;
                if (mSpecialObjectCallback != NULL) {
                    mSpecialObjectCallback((s16)id);
                }
            }
            break;
        case 0x69:
            song = gameObjectsInfo[id].pathStart - 1;
            if (song < 0 && mAmbientSndIdxCallback != NULL) {
                song = ((s32(*)())mAmbientSndIdxCallback)((s16)id, msg);
            }
            if (song >= 0) {
                ObjectUpdateAmbientSndObjectSetting(id, type);
                SysStopSong(0, song);
            }
            break;
        case 0x68:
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
        case 0xE:
            if (!(info->flags24 & GOBJ_INFO_USED) && LevelDoEOL(0)) {
                info->flags24 |= GOBJ_INFO_USED;
            }
            break;
        case 0x73:
            ObjectUpdateAmbientObjectSetting(id, 0x73);
            if (mSpecialAmbientCallback != NULL) {
                mSpecialAmbientCallback((s16)id, 0x73);
            }
            break;
        case 0x18:
            if (LevelGetDirectionPointerFlag()) {
                LevelSetPointer(id);
            }
            break;
        case 0x74:
            path = gameObjectsInfo[id].pathStart;
            ObjectUpdateAmbientObjectSetting(id, 0x74);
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
        if ((kind == 0x5F || kind == 0x22) && gObjectMovieDoneCallback != NULL && (info->flags24 & GOBJ_INFO_USED)) {
            gObjectMovieDoneCallback((s16)id, msg);
        }
        break;
    case MSG_SAVE_STATE:
        *(s32 *)msg->data[0] = (s16)info->flags24;
        break;
    case MSG_RESTORE_STATE:
        kind = GOBJ_TYPE(id);
        info->flags24 = *(u8 *)msg->data[0];
        if ((info->flags24 & GOBJ_INFO_USED) && ((u32)(kind - 0x68) < 2 || kind == 0x74)) {
            SysPostMessage(MSG_TRIGGER, 3, id, id, 0, 0, 0, 0);
        }
        break;
    case MSG_INIT:
        info->flags24 &= ~GOBJ_INFO_USED;
        break;
    }
}

void TGTObjInit(Gobj *gobj, s16 type);
void EGSGeometry_GetFuzzyXZDistancePoint2Point(VECTOR *a, VECTOR *b, s32 *dist);
extern Gobj *gObjPlayer;

static inline u8 TGTHasSettled(MoveInfo *move) {
    if (!((move->unk100[8] != 0 && (move->collFlags & 0x100000)) || move->unk100[1] == 0)) {
        return 0;
    }
    if (((LightMoveView *)move)->vel.vx < -0x2000 || ((LightMoveView *)move)->vel.vx > 0x2000) {
        return 0;
    }
    if (((LightMoveView *)move)->vel.vy < -0x2000 || ((LightMoveView *)move)->vel.vy > 0x2000) {
        return 0;
    }
    if (((LightMoveView *)move)->vel.vz < -0x2000 || ((LightMoveView *)move)->vel.vz > 0x2000) {
        return 0;
    }
    if (move->unkA0.vx < -0x2000 || move->unkA0.vx > 0x2000) {
        return 0;
    }
    if (move->unkA0.vy < -0x2000 || move->unkA0.vy > 0x2000) {
        return 0;
    }
    if (move->unkA0.vz < -0x2000 || move->unkA0.vz > 0x2000) {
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
        if (!gUsingSndBigFire && (*(u32 *)gobj & 0x48) == 0x40 && type == 0x2C) {
            pos.vx = gobj->anim->frame->matrix.t[0];
            pos.vy = gobj->anim->frame->matrix.t[1];
            pos.vz = gobj->anim->frame->matrix.t[2];
            pos.vy = -pos.vy;
            SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        } else if (gobj->move != NULL && (gobj->flags0 & GOBJ_FLAG0_MOVING)) {
            done = 0;
            if (type == 0x3D || type == 0x66) {
                if ((gExeTick & 3) == (gobj->id & 3)) {
                    at.vx = gobj->anim->frame->matrix.t[0];
                    at.vy = gobj->anim->frame->matrix.t[1];
                    at.vz = gobj->anim->frame->matrix.t[2];
                    at.vy = -at.vy;
                    ParticleExplosion(-1, &at, &gExploDir, 0x800, 0);
                }
                pos = ((LightMoveView *)gobj->move)->vel;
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
            } else if (type == 0x2C) {
                pos.vx = gobj->anim->frame->matrix.t[0];
                pos.vy = gobj->anim->frame->matrix.t[1];
                pos.vz = gobj->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
                if ((gExeTick & 3) == (gobj->id & 3)) {
                    ParticleExplosion(-1, &pos, &gExploDir, 0x1000, 0);
                }
                at = gObjPlayer->move->pos;
                EGSGeometry_GetFuzzyXZDistancePoint2Point(&pos, &at, &dist);
                if ((u32)dist < 0x100 && gObjPlayer->healthInfo->health > 0 && !gPlayerOnFireFlag) {
                    SysPostMessage(MSG_DAMAGED, 4, GOBJ_ID_666, gPlayerOffset, 0, 0, 0, 0);
                }
                if (TGTHasSettled(gobj->move)) {
                    ref = ObjectMatchToRefID(gobj->id, 0x38);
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
        if ((*(u32 *)gobj & 0x88) == 0x80 && type == 0x2C) {
            iObjectUpdateBurning(gobj);
            SysPostMessage(MSG_UPDATE, 4, gobj->id, gobj->id, 0, 0, 0, 0);
        }
        CobjAddBulletCollisionBoxGobj(gobj, 1, 0, 0);
        CobjAddCollisionBoxGobj(gobj, 1, 0, 1, type == 0x2C);
        break;
    case MSG_DEACTIVATE:
        gobj->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        if ((*(u32 *)gobj & 0x88) == 0x80 && type == 0x2C) {
            iObjectStopBurning(gobj);
        }
        CobjRemoveBulletCollisionBoxGobj(gobj);
        CobjRemoveCollisionBoxGobj(gobj);
        break;
    case MSG_TOUCH:
        if ((gobj->flags0 & GOBJ_FLAG0_MOVING) && type == 0x2C && gNotKilledByFallingObject) {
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
                if (type == 0x45) {
                    intact = 0;
                    ((void (*)())ObjectElectronicDestruction)(gobj, msg->from);
                } else if (type == 0x21 || type == 0x66 || type == 0x67 || type == 0x3D) {
                    iObjectBlowUp(gobj, type, msg->from, &intact);
                } else if (type == 0x2C || type == 0x38) {
                    intact = 0;
                    iObjectDestroyTwoPart(gobj, type, msg->from);
                } else if (type == 0x44) {
                    rid = gameObjectsInfo[gobj->id].refId;
                    if (rid != -1) {
                        gameObjectsInfo[rid].runtime->flags1 &= ~7;
                        gameObjectsInfo[rid].runtime->flags1 |= 1;
                        SysPostMessage(MSG_UPDATE, 4, gobj->id, rid, 0, 0, 0, 0);
                    }
                    intact = 0;
                } else {
                    if (type == 0x42) {
                        gameObjectsInfo[(s16)gameObjectsInfo[gobj->id].refId].runtime->healthInfo->health = 1;
                    }
                    DamageGOBJHierarchy(gobj->id, msg->from);
                }
                if (intact) {
                    if (!(gobj->anim->unk00[0xA] & 8)) {
                        gobj->flags23 |= GOBJ_FLAG23_DISABLED;
                        ObjectRemoveAndIgnoreBulletHoles(gobj);
                    } else {
                        EGSAnimShowDetailDef(gobj->anim);
                    }
                }
            }
        } else if (type == 0x2C || type == 0x38) {
            iObjectUpdateTwoPartDamage(gobj, type);
        } else if (type != 0x21 && !(type == 0x66 || type == 0x67)) {
            DamageGOBJHierarchy(gobj->id, msg->from);
        }
        break;
    case MSG_RESTORE_STATE:
        if (gobj->healthInfo->health <= 0) {
            gobj->flags0 |= GOBJ_FLAG0_DEAD;
            if (!(gobj->anim->unk00[0xA] & 8)) {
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
