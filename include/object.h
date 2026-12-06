#ifndef OBJECT_H
#define OBJECT_H

#include "common.h"
#include "gobj.h"

typedef void (*ObjectCallback)();

/* Defined in object.c */
extern VECTOR gExploShakeVector;
extern u8 gNotKilledByFallingObject;
void ObjectInitData(void);
void ObjectRemoveAndIgnoreBulletHoles(Gobj *gobj);
void ObjectTextureAnimationsHack(void);
void ANIMATEDObjDispatch(void);
void EFFECTS2ObjDispatch(SysMsg *msg);
void EFFECTSObjDispatch(SysMsg *msg);
void FIREObjDispatch(SysMsg *msg);
void GENObjDispatch(SysMsg *msg);
void GLASSObjDispatch(SysMsg *msg);
void LASERObjDispatch(SysMsg *msg);
void LIGHTObjDispatch(SysMsg *msg);
void ObjectBigExplosionFX(s16 id, VECTOR *pos, s32 radius, s32 shakeTicks, s32 flashTicks);
void ObjectDoMovieEx(char *name, s32 doneMsgId, s32 doneMsgTo, s32 doneMsgFrom);
void ObjectElectronicDestruction(Gobj *gobj, s32 from); /* from: the MSG_DAMAGED sender, unused */
s32 ObjectInvisibleMatchToRefID(s16 id, s16 type);
GameObjectRuntime *ObjectMatchToRefID(s16 id, s16 type);
GameObjectRuntime *ObjectMatchToRefIDByCatID(s16 id, s16 category);
void ObjectRefMultiSYSPOSTMSG0(s32 id, s32 msg, s32 priority);
ObjectCallback ObjectSetAmbientSndIdxCallback(ObjectCallback cb);
ObjectCallback ObjectSetMovieDoneCallback(ObjectCallback cb);
ObjectCallback ObjectSetQuipObjectCallback(ObjectCallback cb);
s32 ObjectSetSectorLighting(s32 sector);
ObjectCallback ObjectSetSpecialAmbientCallback(ObjectCallback cb);
ObjectCallback ObjectSetSpecialObjectCallback(ObjectCallback cb);
u16 ObjectDoQuip(s32 id); /* queues the object's XA quip (GameObjectInfo.pathStart); 0xFFFF or the contact message */
void ObjectTeleportPlayer(s16 id, s32 sector);
void ObjectUpdateAmbientObjectSetting(s32 id, s32 type);
void ROTATINGObjDispatch(SysMsg *msg);
void SPECIALObjDispatch(SysMsg *msg);
void TGTObjDispatch(SysMsg *msg);
extern ObjectCallback gObjectMovieDoneCallback;
Gobj *iObjectFindNearbyLight(Gobj *gobj, s32 type);
extern VECTOR gExploDir;
extern VECTOR gObjPathScaleVector;

void ObjectSetLightState(Gobj *gobj, s32 state);
void ObjectUpdateAmbientSndObjectSetting(s32 id, s32 type);

#endif /* OBJECT_H */
