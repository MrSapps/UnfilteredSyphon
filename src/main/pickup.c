#include "common.h"
#include "onevector.h"
#include "system.h"
#include "level.h"
#include "gameobj.h"
#include "gobj.h"
#include "game.h"
#include "interface.h"
#include "npc.h"
#include "object.h"
#include "pickup.h"
#include "strings.h"
#include "text.h"
#include "weapon.h"

/* pickup.c's data is defined below its types */

/* "Use" prompts shown for objects the player is standing at. */
typedef struct UseMsg {
    /* 0x0 */ u16 textId; /* 0xFFFF when no string is showing */
    /* 0x2 */ s16 msgId;
    /* 0x4 */ s16 objId;
} UseMsg;

/* Pickups the player is standing on, waiting to be taken. */
typedef struct PickupPending {
    /* 0x0 */ s16 objId;
    /* 0x2 */ u8 armor;
    /* 0x3 */ u8 weapon;
    /* 0x4 */ s16 amount;
    /* 0x6 */ s16 showMsg;
} PickupPending;

#define USE_MSG_MAX 4
#define PICKUP_PENDING_MAX 4
#define PICKUP_TAKEN_MSG_COUNT 27 /* one per weapon/item id, 0x1A is the flak jacket */

/* .data */
static VECTOR mDoorPanelZeroVelocity = { 0, 0, 0, 0 };

/* .sdata */
static char mEmptyUseString[1] = "";
static s16 mArmorUseMsgIds[4] = { -1, 0x18, 0x19, 0 }; /* armor pickup message ids */
static char *(*mLockedStringCallback)() = NULL;  /* locked-door string callback */
static char *(*mUseStringCallback)() = NULL;  /* use string callback */
static void (*mKeyCallback)() = NULL;   /* key callback */
static void (*mBombCallback)() = NULL;   /* bomb callback */
static s32 (*mComputerCallback)() = NULL;    /* computer callback */
static s32 (*mSwitchCallback)() = NULL;    /* switch callback */
static s32 mDoorSwingStep = 0xAA;         /* unreferenced */
static s32 mWideDoorSwingStep = 0x44;         /* unreferenced */
void (*gObjectInteractionCallback)() = NULL; /* level specific object callback */

/* .sbss: the original assembler gave every .lcomm 4 bytes (see particle.c) */
static s32 mNextLockedMsgTick;
static s32 mUseMsgCount;                /* UseMsg count */
static s32 mPickupPendingCount;                /* PickupPending count */
static u8 mBombDamagedXAPlayed;
static u8 mBombDeathHandled;

/* .bss */
static UseMsg mUseMsgs[USE_MSG_MAX];
static PickupPending mPickupPending[PICKUP_PENDING_MAX];
static u16 mTakenMsgTextIds[PICKUP_TAKEN_MSG_COUNT]; /* taken-message text ids */
static u8 mTakenMsgChecksums[PICKUP_TAKEN_MSG_COUNT];  /* checksums of those messages */

/* commons */
u8 gDeviceDetonated;
s32 gLevelKeycards;
s32 gLevelKeycardsTaken;
u32 gNextTickAllowMsgLongText;

void TextRemoveString();
u8 TextComputeChecksum(char *str);
void TextChangeStringDuration(u16 str, s32 ticks);
s32 strlen(char *str);
u8 LevelGameObjectHasModel(s32 id);
void EGSDisplayRemoveDamage(Gobj *obj);
void EGSAnimShowDetailDef(EGSAnim *anim);
u16 TextAddMarker(u16 objId, char *str, s32 arg2, s32 arg3);
void DamageKillAllPeople(s32 by, s32 type);
void ParticleSmoke(s32 arg0, VECTOR *pos, void *dir, s32 arg3, s32 arg4);

Gobj *ObjectMatchToRefID(s16 id, s32 type);
void PlayerUseCAS();
Gobj *iObjectFindNearbyLight(Gobj *obj, s32 type);

void iPickupObjectTakenMsg(char *msg, s32 idx);
void MatrixNormal_0(MATRIX *in, MATRIX *out);
void EGSFrameSetPosition(EGSFrame *frame, s32 arg1, VECTOR *pos);
s32 LevelDoEOL(u8 force);
void iElevatorUpdate(Gobj *door, s32 type);
void CobjAddBulletCollisionBoxGobj(Gobj *obj, s32 arg1, s32 arg2, s32 arg3);
void CobjAddCollisionBoxGobj(Gobj *obj, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void CobjRemoveBulletCollisionBoxGobj(Gobj *obj);
void CobjRemoveCollisionBoxGobj(Gobj *obj);
void PICKUPObjInit(Gobj *obj, SysMsg *msg); /* init.ovl */
void SWITCHObjInit(Gobj *obj, s16 type); /* init.ovl */
void BOMBObjInit(Gobj *obj); /* init.ovl */
void DOORObjInit(Gobj *obj, s32 type); /* init.ovl */
void iDoorUpdate(Gobj *door, s32 type);
void PickUpInventory(s16 objId);
s32 IsWideDoor(Gobj *obj);
void EGSFrameRotateLocalYXZ(EGSFrame *frame, VECTOR *rot);
void MovementRemoveGobj(Gobj *obj);
void iDoorPlayOpenSound(Gobj *obj);
void iDoorUpdateOpenerSide(Gobj *obj, s32 openerId);
void MovementAddGobj(Gobj *obj);
void PathSetPositionToPoint(Gobj *obj, s32 point);
void EGSFrameSetRotationYXZ(EGSFrame *frame, s32 arg1, VECTOR *rot);
void ELEVATORObjInit(Gobj *obj, s32 type); /* init.ovl */
u8 PathObjectIsAtClosestPoint(Gobj *obj, Gobj *other, s32 arg2, s32 arg3, s32 arg4);
void BunkerMissileAction(Gobj *obj); /* baseext.ovl */
void SiloMissileAction(Gobj *obj); /* cave.ovl (silo level) */
void SiloMissileStart(s16 id); /* cave.ovl (silo level) */
void INTERACTObjInit(Gobj *obj, s16 type); /* init.ovl */
s32 PathGetNumPoints(Gobj *obj);
u8 PathObjectIsAtPoint(Gobj *obj, s32 point);
void AUTOPICKUPObjInit(Gobj *obj); /* init.ovl */
Gobj *ObjectMatchToRefIDByCatID(s16 id, s32 cat);
void EGSGeometry_GetFuzzyDistancePoint2Point(VECTOR *a, VECTOR *b, s32 *dist);
void EGSFrameSetOrientation(EGSFrame *frame, s32 arg1, VECTOR *dir, s32 arg3);
void iKeyRestore(Gobj *obj);

typedef struct SVECTOR16 {
    s16 vx, vy, vz;
} SVECTOR16;
void COMPUTERObjInit(Gobj *obj, s16 type); /* init.ovl */
void ObjectElectronicDestruction(Gobj *obj, s32 by);

extern void (*gObjectMovieDoneCallback)();
void InterfaceAddBomb(s16 id);
void NPCEnableGenerator(s16 id);
void ObjectDetonateBomb(Gobj *obj);
void UseBeaconUpdate(Gobj *obj);
void SysExeTickQueueTimer(void (*fn)(), s32 ticks, void *arg);
void iSwitchReactivate(Gobj *obj);

u8 PathHandleEx(Gobj *gobj, s32 scale, s32 orient, u8 pingPong, s16 first, s16 last, u8 *reachedEnd);
void SysSetSongVolPan(s32 arg0, s32 song, Gobj *obj, s32 vol, s32 pan);

extern VECTOR gObjPathScaleVector;
u8 WeaponHasMaxAmmo(s32 weapon);

extern s32 gExploDir;

void PickupAddUseMsg(s16 objId, s16 msgId);

/* flags1 bits 0-6: countdown timer */
#define GOBJ_TIMER(obj) ((obj)->flags1 & 0x7F)
#define GOBJ_SET_TIMER(obj, t) ((obj)->flags1 = ((obj)->flags1 & 0x80) | ((t) & 0x7F))
#define GOBJ_WORD20(obj) (*(u32 *)&(obj)->flags20)
#define INFO_PICKUP(info) (*(u8 *)&(info)->flags24) /* bit 7: armor, bits 0-5: weapon id */

void PickupInitData(void) {
    s32 i;

    for (i = 0; i < USE_MSG_MAX; i++) {
        mUseMsgs[i].textId = 0xFFFF;
        mUseMsgs[i].msgId = -1;
        mUseMsgs[i].objId = -1;
        mPickupPending[i].objId = -1;
        mPickupPending[i].armor = 0;
        mPickupPending[i].weapon = 0;
        mPickupPending[i].amount = 0;
        mPickupPending[i].showMsg = 0;
    }
    mUseMsgCount = 0;
    mPickupPendingCount = 0;
    gLevelKeycards = 0;
    gLevelKeycardsTaken = 0;
    gNextTickAllowMsgLongText = gExeTick;
    for (i = 0; i < PICKUP_TAKEN_MSG_COUNT; i++) {
        mTakenMsgTextIds[i] = 0xFFFF;
        mTakenMsgChecksums[i] = 0;
    }
    mNextLockedMsgTick = 0;
    mBombDamagedXAPlayed = 0;
    mBombDeathHandled = 0;
    gDeviceDetonated = 0;
    SetLockedStringCallback(NULL);
    SetUseStringCallback(NULL);
    PickupSetKeyCallback(NULL);
    UseSetBombCallback(NULL);
    UseSetComputerCallback(NULL);
    UseSetLevSpecObjCallback(NULL);
    UseSetSwitchCallback(NULL);
}

void SetNextTickAllowMsgLongText(u32 tick) {
    if (gNextTickAllowMsgLongText < tick) {
        gNextTickAllowMsgLongText = tick;
    }
}

void *SetLockedStringCallback(void (*cb)()) {
    void *old = mLockedStringCallback;
    mLockedStringCallback = cb;
    return old;
}

void *SetUseStringCallback(void (*cb)()) {
    void *old = mUseStringCallback;
    mUseStringCallback = cb;
    return old;
}

s32 UseObjectAlreadyInList(s16 objId) {
    s32 i;

    if (objId == -1) {
        return 0;
    }
    for (i = 0; i < mUseMsgCount; i++) {
        if (objId == mUseMsgs[i].objId) {
            return 1;
        }
    }
    return 0;
}

static void iUseMsgRemoveAt(s32 idx) {
    s32 i;
    s32 j;

    for (mUseMsgCount--, j = idx, i = idx + 1; j < mUseMsgCount; j++, i++) {
        mUseMsgs[j].textId = mUseMsgs[i].textId;
        mUseMsgs[j].msgId = mUseMsgs[i].msgId;
        mUseMsgs[j].objId = mUseMsgs[i].objId;
    }
    mUseMsgs[mUseMsgCount].textId = 0xFFFF;
    mUseMsgs[mUseMsgCount].msgId = -1;
    mUseMsgs[mUseMsgCount].objId = -1;
}

/* global until DOORObjDispatch and ELEVATORObjDispatch are C */
void iPickupPendingRemoveAt(s32 idx) {
    s32 i;
    s32 j;

    mPickupPendingCount--;
    if (idx < mPickupPendingCount) {
        j = idx;
        i = idx + 1;
        do {
            mPickupPending[j].objId = mPickupPending[i].objId;
            mPickupPending[j].armor = mPickupPending[i].armor;
            mPickupPending[j].weapon = mPickupPending[i].weapon;
            mPickupPending[j].amount = mPickupPending[i].amount;
            mPickupPending[j].showMsg = mPickupPending[i].showMsg;
            j++;
            i++;
        } while (j < mPickupPendingCount);
    }
    mPickupPending[mPickupPendingCount].objId = -1;
    mPickupPending[mPickupPendingCount].armor = 0;
    mPickupPending[mPickupPendingCount].weapon = 0;
    mPickupPending[mPickupPendingCount].amount = 0;
    mPickupPending[mPickupPendingCount].showMsg = 0;
}

void PickupAddUseMsg(s16 objId, s16 msgId) {
    char *str = NULL;
    s32 i;
    Gobj *obj;
    s32 type;
    u8 state;

    for (i = 0; i < mUseMsgCount; i++) {
        if (objId == mUseMsgs[i].objId) {
            return;
        }
    }
    if (mUseMsgCount < USE_MSG_MAX) {
        mUseMsgs[mUseMsgCount].objId = objId;
        mUseMsgs[mUseMsgCount].msgId = msgId;
        obj = gameObjectsInfo[objId].runtime;
        type = GOBJ_TYPE(objId);
        state = obj->kind;
        if (state != 0xB) {
            if ((state != 0xD || (*(u32 *)obj & 0xA) != 0xA) &&
                (gPlayerFlashlight ||
                 (type != 0x78 && type != 0x57 && type != 0x79 && type != 0x7A && type != 0x7B && type != 0x7C))) {
                if (state != 9 || !(obj->flags0 & GOBJ_FLAG0_LOCKED)) {
                    if (mUseStringCallback != NULL) {
                        str = mUseStringCallback(objId, msgId, obj);
                    }
                } else if (mLockedStringCallback != NULL) {
                    str = mLockedStringCallback(objId, GOBJ_TYPE(objId), obj);
                }
            } else {
                str = mEmptyUseString;
            }
        } else if (!gPlayerFlashlight && type == 0x4F) {
            str = mEmptyUseString;
        }
        if (str == NULL) {
            str = StringSetUseMsg(msgId);
        }
        mUseMsgs[mUseMsgCount].textId = strlen(str) ? TextAddMarker(objId, str, -1, 0) : 0xFFFF;
        mUseMsgCount++;
    }
}

void PickupRemoveUseMsg(s16 objId) {
    s32 i;
    s16 type;

    for (i = 0; i < mUseMsgCount; i++) {
        if (objId == mUseMsgs[i].objId) {
            if (mUseMsgs[i].textId != 0xFFFF) {
                TextRemoveString(mUseMsgs[i].textId);
            }
            iUseMsgRemoveAt(i);
            break;
        }
    }
    type = GOBJ_TYPE(objId);
    if (type == 0x4F || type == 0x50 || type == 0x2C) {
        for (i = 0; i < mPickupPendingCount; i++) {
            if (objId == mPickupPending[i].objId) {
                iPickupPendingRemoveAt(i);
                return;
            }
        }
    }
}

void UseMsgUpdate4FlashlightChange(void) {
    s32 i;
    s32 type;

    for (i = 0; i < mUseMsgCount; i++) {
        type = GOBJ_TYPE(mUseMsgs[i].objId);
        if (type == 0x4F || type == 0x78 || type == 0x57 || type == 0x79 || type == 0x7A || type == 0x7B ||
            type == 0x7C) {
            s32 objId = mUseMsgs[i].objId;
            s32 msgId = mUseMsgs[i].msgId;
            PickupRemoveUseMsg(objId);
            PickupAddUseMsg(objId, msgId);
        }
    }
}

u8 PickupGetData(Gobj *obj) {
    u8 data = INFO_PICKUP(&gameObjectsInfo[obj->id]);

    if (data == 0) {
        s32 kind = GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_WEAPON_KIND;
        if (kind != 0x1000) {
            data = (kind == 0x2000) ? 0x14 : 0;
        } else {
            data = 0x13;
        }
    }
    if (obj->id == gPlayerOffset || (GOBJ_INFO_WORD(&gameObjectsInfo[obj->id]) & GOBJ_INFO_FLAK_JACKET)) {
        data |= 0x80;
    }
    return data;
}

void PickupSetDataIDs(u8 data, s16 *armor, s16 *weapon) {
    if (data & 0x80) {
        *armor = 1;
    } else {
        *armor = 0;
    }
    *weapon = data & 0x3F;
}

void PickupObjectAddUseMsgs(Gobj *obj, u8 data) {
    s16 armor;
    s16 weapon;
    s32 amount;

    PickupSetDataIDs(data, &armor, &weapon);
    amount = 0;
    if (armor) {
        PickupAddUseMsg(obj->id, mArmorUseMsgIds[armor]);
    }
    if (weapon) {
        PickupAddUseMsg(obj->id, gWeaponInfo[weapon].nameMsg);
        if (weapon != WEAPON_GRENADE && weapon != WEAPON_GAS_GRENADE && weapon != WEAPON_M79) {
            amount = gWeaponInfo[weapon].clipSize * (gWeaponInfo[weapon].spareClips + 1);
        } else {
            amount = gWeaponInfo[weapon].startAmmo;
        }
    }
    PickupObjectSet(obj->id, armor, weapon, amount, 1);
}

void UseObject(s16 objId) {
    u8 found = 0;
    s32 i;

    for (i = mUseMsgCount - 1; i >= 0; i--) {
        if (objId == mUseMsgs[i].objId) {
            found = 1;
            break;
        }
    }
    if (found) {
        for (i = mUseMsgCount - 1; i >= 0; i--) {
            s32 to = mUseMsgs[i].objId;
            u8 msg = 0x27;
            s32 from;
            u8 prio;

            if (objId != (s16)to) {
                prio = 3;
                from = gPlayerOffset;
            } else {
                PickupRemoveUseMsg(objId);
                msg = 0x19;
                prio = 3;
                to = gPlayerOffset;
                from = objId;
            }
            SysPostMessage(msg, prio, from, to, 0, 0, 0, 0);
        }
    }
}

void PickUpInventory(s16 objId) {
    Gobj *obj = gameObjectsInfo[objId].runtime;

    if (!(obj->flags0 & GOBJ_FLAG0_USED)) {
        obj->flags0 |= GOBJ_FLAG0_USED;
        UseObject(objId);
        if (LevelGameObjectHasModel(obj->id) && (obj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) && obj->kind == GOBJ_KIND_PICKUP) {
            EGSDisplayRemoveDamage(obj);
            EGSAnimShowDetailDef(obj->anim);
        }
    }
}

void PickupObjectSet(s16 objId, u8 armor, u8 weapon, s16 amount, u8 showMsg) {
    if (gObjPlayer->healthInfo->health > 0 && mPickupPendingCount < PICKUP_PENDING_MAX) {
        mPickupPending[mPickupPendingCount].objId = objId;
        mPickupPending[mPickupPendingCount].armor = armor;
        mPickupPending[mPickupPendingCount].weapon = weapon;
        mPickupPending[mPickupPendingCount].amount = amount;
        mPickupPending[mPickupPendingCount].showMsg = showMsg;
        mPickupPendingCount++;
    }
}

void iPickupObjectTakenMsg(char *msg, s32 idx) {
    u8 show;

    if (TextIsStringShowing(mTakenMsgTextIds[idx])) {
        if (mTakenMsgChecksums[idx] == TextComputeChecksum(msg)) {
            TextChangeStringDuration(mTakenMsgTextIds[idx], strlen(msg) * 2 + 0x18);
            show = 0;
        } else {
            TextRemoveString(mTakenMsgTextIds[idx]);
            show = 1;
        }
    } else {
        show = 1;
    }
    if (show) {
        mTakenMsgTextIds[idx] = TextStatusMessage(msg, 0);
        mTakenMsgChecksums[idx] = TextComputeChecksum(msg);
    }
}

s32 PickupObjectIsNotMaxed(s32 objId) {
    char flakMsg[0x40];
    char ammoMsg[0x40];
    s16 armor;
    s16 weapon;
    s32 ammoType;
    s32 notMaxed = 1;
    Gobj *obj = gameObjectsInfo[objId].runtime;

    if (gObjPlayer->healthInfo->health <= 0) {
        return 0;
    }
    PickupSetDataIDs(obj->flags1, &armor, &weapon);
    ammoType = 1;
    if (weapon != WEAPON_GLOCK17) {
        ammoType = weapon;
    }
    if (ammoType != 0 && WeaponHasMaxAmmo(ammoType)) {
        StringMaxedAmmoMsg(ammoMsg, gWeaponInfo[weapon].nameMsg, ammoType != 0x13 && ammoType != 0x14,
                           ammoType != 6 && ammoType != 7);
        notMaxed = 0;
        iPickupObjectTakenMsg(ammoMsg, weapon);
    }
    if (armor == 1 && gObjPlayer->healthInfo->armor >= 600) {
        StringUndamagedFlakJacket(flakMsg);
        iPickupObjectTakenMsg(flakMsg, 0x1A);
        notMaxed = 0;
    }
    return notMaxed;
}

/* Bit n of a bit array that may start at any byte. */
static inline u32 PickupBitTest(void *base, s32 n) {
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

/* logic complete; loop induction variables and the manual/auto test layout differ (369 vs 388 insns) */
/* Take the pickups the player is standing on (auto = from walking over them, else on "use"). */
u8 PickupObjectTake(u8 manual) {
    VECTOR pos;
    char flakMsg[0x40];
    char takenMsg[0x40];
    u8 took;
    u8 any;
    char *msg;
    s32 i;
    PickupPending *p;
    s32 type;
    u8 consumed;
    u8 armorTaken;
    s32 weapon;
    s32 added;
    u8 notGrenade;
    u8 notPistol;
    s16 key;
    s32 wpn;

    any = 0;
    if (gObjPlayer->healthInfo->health <= 0) {
        return 0;
    }
    i = mPickupPendingCount - 1;
    if (i >= 0) {
        msg = flakMsg;
        p = &mPickupPending[i];
        do {
            if (!manual ? !mPickupPending[i].showMsg
                        : (p->objId == -1 || !(gameObjectsInfo[p->objId].runtime->flags0 & GOBJ_FLAG0_USED))) {
                armorTaken = 0;
                took = 0;
                type = p->objId != -1 ? GOBJ_TYPE(p->objId) : -1;
                consumed = 0;
                if (type == -1 || gameObjectsInfo[p->objId].runtime->kind == GOBJ_KIND_NPC || type == 0x63) {
                    consumed = 1;
                }
                wpn = mPickupPending[i].weapon;
                weapon = WEAPON_GLOCK_SILENCED;
                if (wpn != 2) {
                    weapon = wpn;
                }
                if (weapon != 0) {
                    if (PickupBitTest(gWeaponsAvailable, weapon)) {
                        notGrenade = weapon != WEAPON_GRENADE && weapon != WEAPON_GAS_GRENADE;
                        notPistol = weapon != WEAPON_SHOTGUN_BENELLI && weapon != WEAPON_SHOTGUN_ITHACA;
                        added = WeaponAddAmmo(weapon, mPickupPending[i].amount);
                        if (added != 0) {
                            StringTakeAmmoMsg(takenMsg, added, gWeaponInfo[wpn].nameMsg, notGrenade,
                                              notPistol);
                            took = 1;
                        } else {
                            StringMaxedAmmoMsg(takenMsg, gWeaponInfo[wpn].nameMsg, notGrenade, notPistol);
                        }
                    } else {
                        took = 1;
                        WeaponAdd(weapon, mPickupPending[i].amount);
                        StringTakeObjectMsg(takenMsg, mPickupPending[i].amount, gWeaponInfo[wpn].nameMsg);
                        if (weapon == WEAPON_VIRAL_SCANNER) {
                            SysPlayXA(0xA3, 0, 1);
                        }
                    }
                    iPickupObjectTakenMsg(takenMsg, wpn);
                }
                if (mPickupPending[i].armor != 0) {
                    switch (mPickupPending[i].armor) {
                    case 1:
                        if (gObjPlayer->healthInfo->armor < 600) {
                            armorTaken = 1;
                            StringTakeObjectMsg(flakMsg, 1, 0x18);
                            if (consumed) {
                                GameObjectHealth *health = gObjPlayer->healthInfo;
                                s32 armor = health->armor;

                                armor += 250;

                                if (armor > 600) {
                                    armor = 600;
                                }
                                health->armor = armor;
                            } else {
                                gObjPlayer->healthInfo->armor = 600;
                            }
                        } else {
                            StringUndamagedFlakJacket(flakMsg);
                        }
                        iPickupObjectTakenMsg(flakMsg, 0x1A);
                        break;
                    case 2:
#line 825
                        ASSERT(mPickupPending[i].objId != -1);
                        key = gameObjectsInfo[gameObjectsInfo[mPickupPending[i].objId].runtime->id].refId;
#line 828
                        ASSERT(key != -1);
                        armorTaken = 1;
                        StringTakeObjectMsg(msg, 1, 0x19);
                        WeaponAdd(0x17, 0);
                        if (key != -1) {
                            SysPostMessage(MSG_UNLOCK, 5, mPickupPending[i].objId, key, 0, 0, 0, 0);
                        }
                        TextStatusMessage(msg, 0);
                        break;
                    }
                }
                if (took || armorTaken) {
                    if (manual && p->objId != -1) {
                        PickUpInventory(p->objId);
                    }
                    any = 1;
                }
                if (consumed) {
                    iPickupPendingRemoveAt(i);
                }
            }
            p--;
        } while (--i >= 0);
    }
    if (any) {
        pos.vx = gObjPlayer->anim->frame->matrix.t[0];
        pos.vy = gObjPlayer->anim->frame->matrix.t[1];
        pos.vz = gObjPlayer->anim->frame->matrix.t[2];
        pos.vy = -pos.vy;
        SysPlaySong(1, 0x14, 0, (s32)&pos);
    }
    return any;
}

void *PickupSetKeyCallback(void (*cb)()) {
    void *old = mKeyCallback;
    mKeyCallback = cb;
    return old;
}

s32 UseKey(void) {
    s32 i;

    for (i = 0; i < mUseMsgCount; i++) {
        if (mUseMsgs[i].msgId == 4 &&
            ObjectMatchToRefID(mUseMsgs[i].objId, 0x63)->id != mUseMsgs[i].objId) {
            PlayerUseCAS((s16)gPlayerOffset, 0x22);
            return 1;
        }
    }
    return 0;
}

void KeyDroppedByNPC(Gobj *npc) {
    VECTOR pos;
    Gobj *key;
    GameObjectInfo *info;
    s32 ref = gameObjectsInfo[npc->id].refId;

    if (ref != -1) {
        key = ObjectMatchToRefID(ref, 0x63);
        if (key->id != npc->id && !(*(u32 *)key & 0x22)) {
            key->flags0 |= GOBJ_FLAG0_ON;
            gameObjectsInfo[key->id].matrix = npc->anim->data.frames[2]->matrix;
            info = &gameObjectsInfo[key->id];
            info->matrix.m[0][0] = 0;
            info->matrix.m[2][0] = 0;
            info->matrix.m[1][1] = 0;
            info->matrix.m[1][2] = 0;
            MatrixNormal_0(&info->matrix, &info->matrix);
            info->matrix.t[1] = -(npc->move->height + 0x28);
            key->anim->frame = (EGSFrame *)&info->matrix;
            pos.vx = info->matrix.t[0];
            pos.vy = -info->matrix.t[1];
            pos.vz = info->matrix.t[2];
            EGSFrameSetPosition(key->anim->frame, 0, &pos);
            key->anim->flags &= ~EGS_ANIM_HIDDEN;
            SysPostMessage(MSG_ACTIVATE, 5, key->id, key->id, 0, 0, 0, 0);
        }
    }
}

void iKeyRestore(Gobj *obj) {
    GameObjectInfo *infos;
    Gobj *key;

    key = obj;
    infos = gameObjectsInfo;
    if (infos[infos[key->id].refId].runtime->flags0 & GOBJ_FLAG0_LOCKED) {
        key->flags0 &= ~GOBJ_FLAG0_USED;
        return;
    }
    key->flags0 |= GOBJ_FLAG0_USED;
    gLevelKeycardsTaken++;
}

void UseBeaconUpdate(Gobj *obj) {
    Gobj *light = iObjectFindNearbyLight(obj, 0x6F);

    if (light != NULL) {
        if (!(GOBJ_WORD20(obj) & 0x0A000000) && (obj->flags0 & GOBJ_FLAG0_USED)) {
            light->flags0 |= 0xA;
            light->healthInfo->health = light->healthInfo->armor;
            light->flags23 &= ~GOBJ_FLAG23_DISABLED;
        } else {
            light->flags0 &= ~0xA;
            light->healthInfo->health = -1;
            light->flags23 |= GOBJ_FLAG23_DISABLED;
        }
    }
}

void ObjectBombDamagedCallback(s16 id, s16 by) {
    if (!mBombDamagedXAPlayed) {
        if (!(gameObjectsInfo[id].runtime->flags1 & 0x80) && id != GOBJ_ID_666 &&
            gameObjectsModelInfo[gameObjectsInfo[id].modelIndex].type == GOBJ_TYPE_BOMB) {
            mBombDamagedXAPlayed = 1;
            SysPlayXA(0x81, 0, 1);
        }
    }
}

void ObjectBombDeath(s32 reason, s32 xa, s32 secondary, s32 id) {
    s32 track = xa;
    s32 r = reason;
    s32 sec = secondary;

    if (!mBombDeathHandled) {
        mBombDeathHandled = 1;
        if (SysSoundIsXAPlaying()) {
            SysStopXA();
        }
    } else {
        track = -1;
    }
    gDeviceDetonated = 1;
    if (!gMissionFailed) {
        gMissionFailed = 1;
        LevelMissionFailed((s16)r, track, sec);
    }
    DamageKillAllPeople(gPlayerOffset, 0x12);
}

void ObjectDetonateBomb(Gobj *obj) {
    VECTOR pos;

    pos.vx = obj->anim->frame->matrix.t[0];
    pos.vy = obj->anim->frame->matrix.t[1];
    pos.vz = obj->anim->frame->matrix.t[2];
    pos.vy = -pos.vy;
    ParticleSmoke(-1, &pos, &gExploDir, 0x1000, 1);
    InterfaceDeleteBomb();
    PickupRemoveUseMsg(obj->id);
    if (obj->healthInfo->health > 0) {
        obj->healthInfo->health = 0;
    }
    if (obj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
        EGSAnimShowDetailDef(obj->anim);
    }
}

void *UseSetBombCallback(void (*cb)()) {
    void *old = mBombCallback;
    mBombCallback = cb;
    return old;
}

void *UseSetComputerCallback(void (*cb)()) {
    void *old = mComputerCallback;
    mComputerCallback = cb;
    return old;
}

s32 IsWideDoor(Gobj *obj) {
    EGSBox *box = &obj->anim->master->box;
    s32 wide = 0;

    if (box->max.vx - box->min.vx > 0xE0 || box->max.vz - box->min.vz > 0xE0) {
        wide = 1;
    }
    return wide;
}

/* Door: set flags0 bit 1 when the player (or the opening NPC) is behind it. */
void iDoorUpdateOpenerSide(Gobj *obj, s32 openerId) {
    VECTOR dir;
    VECTOR pos;
    VECTOR opener;
    EGSFrame *frame = obj->anim->frame;
    Gobj *who;

    dir.vx = frame->matrix.m[0][2];
    dir.vy = frame->matrix.m[1][2];
    dir.vz = frame->matrix.m[2][2];
    dir.vy = -dir.vy;
    pos.vx = frame->matrix.t[0];
    pos.vy = frame->matrix.t[1];
    pos.vz = frame->matrix.t[2];
    pos.vy = -pos.vy;
    who = gameObjectsInfo[openerId].runtime;
    if (who->kind != GOBJ_KIND_PLAYER && who->kind != GOBJ_KIND_NPC) {
        who = gObjPlayer;
    }
    opener = who->move->translation.cur.pos;
    if ((opener.vx - pos.vx) * dir.vx + (opener.vz - pos.vz) * dir.vz > 0) {
        obj->flags0 &= ~GOBJ_FLAG0_ON;
    } else {
        obj->flags0 |= GOBJ_FLAG0_ON;
    }
}

void iDoorPlayOpenSound(Gobj *obj) {
    VECTOR pos;
    s32 type = GOBJ_TYPE(obj->id);

    pos.vx = obj->anim->frame->matrix.t[0];
    pos.vy = obj->anim->frame->matrix.t[1];
    pos.vz = obj->anim->frame->matrix.t[2];
    pos.vy = -pos.vy;
    if (type != 7 && type != 0x3B) {
        if (!(obj->flags1 & 0x80)) {
            SysPlaySong(0, 0x1E, 0, (s32)&pos);
            if (obj->flags0 & GOBJ_FLAG0_ACTIVE) {
                SysPlaySong(0, 0x15, (s32)obj, 0);
            }
        } else {
            SysPlaySong(0, 0x13, 0, (s32)&pos);
        }
    } else {
        SysPlaySong(0, 0x1E, 0, (s32)&pos);
        SysPlaySong(0, 0x15, (s32)obj, 0);
    }
}

void iDoorStopMoveSound(Gobj *obj) {
    s32 type = GOBJ_TYPE(obj->id);

    if (type == 7 || type == 0x3B || (*(u32 *)obj & 0x8040) == 0x40) {
        SysStopSong(0, 0x15);
    }
}

/* Elevator: walk the linked objects for the next floor's object (type 0xE ends the level). */
s32 iElevatorCheckLevelExit(Gobj *obj) {
    s16 floors = 1;
    u16 ref = obj->id;
    Gobj *rt;
    s16 type;

    /* The LevelDoEOL exit sits before the loop: with the call out of the loop body,
     * loop.c can hoist the gameObjectsInfo/gameObjectsModelInfo loads. */
    goto start;
eol:
    LevelDoEOL(0);
    return 1;
start:
    while ((s16)(ref = gameObjectsInfo[(s16)ref].refId) != -1) {
        type = GOBJ_TYPE((s16)ref);
        if (type == 0xE) goto eol;
        if (type != 0x22) {
            if (++floors >= 3) {
                return 0;
            }
            rt = gameObjectsInfo[(s16)ref].runtime;
            if (rt == NULL || rt->kind != obj->kind) {
                return 0;
            }
        }
    }
    return 0;
}

/* Door opens: the position computed here is never used. */
void iElevatorStart(Gobj *obj, s32 type) {
    VECTOR pos;

    pos.vx = obj->anim->frame->matrix.t[0];
    pos.vy = obj->anim->frame->matrix.t[1];
    pos.vz = obj->anim->frame->matrix.t[2];
    pos.vy = -pos.vy;
    SysPlaySong(0, 0x15, (s32)obj, 0);
    SysPlaySong(0, 0x11, (s32)obj, 0);
    obj->flags0 |= GOBJ_FLAG0_MOVING;
    iElevatorUpdate(obj, type);
}

s32 UseLevelSpecificObject(void) {
    s32 data;
    s32 i;
    s32 type;

    if (gObjPlayer->id != gPlayerOffset) {
        GameObjectInfo *info = (GameObjectInfo *)(gObjPlayer->id * sizeof(GameObjectInfo) + (u32)gameObjectsInfo);
        s32 b = INFO_PICKUP(info);

        /* through a u8 temp: cse sees `data = c`, so b stays canonical for the test (v0);
         * combine then folds c's zero_extend of the byte into a plain copy to data (a2) */
        {
            u8 c = b;
            data = c;
        }
        if (b == 0) {
            s32 kind = GOBJ_INFO_WORD(info) & GOBJ_INFO_WEAPON_KIND;
            if (kind != 0x1000) {
                data = (kind == 0x2000) ? 0x14 : 0;
            } else {
                data = 0x13;
            }
        }
    } else {
        data = gCurrentWeapon;
    }
    for (i = 0; i < mUseMsgCount; i++) {
        if (mUseMsgs[i].msgId == 3) {
            type = GOBJ_TYPE(mUseMsgs[i].objId);
            if ((data == 0x19 && type == 0x5C) || (data == 0x18 && type == 0x58)) {
                PlayerUseCAS((s16)gPlayerOffset, 0x22, data);
                return 1;
            }
        }
    }
    return 0;
}

void *UseSetLevSpecObjCallback(void (*cb)()) {
    void *old = gObjectInteractionCallback;
    gObjectInteractionCallback = cb;
    return old;
}

void *UseSetSwitchCallback(void (*cb)()) {
    void *old = mSwitchCallback;
    mSwitchCallback = cb;
    return old;
}

void iSwitchReactivate(Gobj *obj) {
    if (obj != NULL && (obj->flags0 & GOBJ_FLAG0_ACTIVE)) {
        obj->flags0 &= ~GOBJ_FLAG0_USED;
        PickupAddUseMsg(obj->id, 4);
        SysPostMessage(MSG_TOGGLE, 3, obj->id, gPlayerOffset, 0, 0, 0, 0);
    }
}

void AUTOPICKUPObjDispatch(SysMsg *msg) {
    Gobj *key = gameObjectsInfo[msg->to].runtime;
    s32 ref;
    Gobj *npc;

    switch (msg->id) {
    case MSG_UPDATE: {
        VECTOR playerPos;
        VECTOR keyPos;
        s32 dist;

        if ((*(u32 *)key & 0x62) == 0x42) {
            playerPos = gObjPlayer->move->translation.cur.pos;
            keyPos.vx = key->anim->frame->matrix.t[0];
            keyPos.vy = key->anim->frame->matrix.t[1];
            keyPos.vz = key->anim->frame->matrix.t[2];
            keyPos.vy = -keyPos.vy;
            EGSGeometry_GetFuzzyDistancePoint2Point(&playerPos, &keyPos, &dist);
            if (dist <= 0xC0) {
                key->flags0 = (key->flags0 & ~GOBJ_FLAG0_ON) | 0x20;
                key->anim->flags |= EGS_ANIM_HIDDEN;
                PickupObjectSet(key->id, 2, 0, 0, 0);
                PickupObjectTake(0);
                gLevelKeycardsTaken++;
                if (mKeyCallback != NULL) {
                    mKeyCallback(key->id);
                }
            } else {
                SysPostMessage(MSG_UPDATE, 4, key->id, key->id, 0, 0, 0, 0);
            }
        }
        break;
    }
    case MSG_SAVE_STATE: {
        SVECTOR16 saved;
        VECTOR pos;
        VECTOR up;

        ref = gameObjectsInfo[key->id].refId;
        if (ref != -1) {
            npc = ObjectMatchToRefIDByCatID(ref, 2);
            if (key->id != npc->id && !(*(u32 *)key & 0x22) && npc->healthInfo->health <= 0) {
                KeyDroppedByNPC(npc);
            }
        }
        if ((*(u32 *)key & 0x22) == 2) {
            pos.vx = key->anim->frame->matrix.t[0];
            pos.vy = key->anim->frame->matrix.t[1];
            pos.vz = key->anim->frame->matrix.t[2];
            pos.vy = -pos.vy;
            saved.vx = pos.vx;
            saved.vy = pos.vy;
            saved.vz = pos.vz;
        } else {
            saved.vx = 0x7FFF;
            saved.vy = 0x7FFF;
            saved.vz = 0x7FFF;
        }
        *(s32 *)msg->data[0] = (u16)saved.vx | ((u16)saved.vy << 16);
        *(s16 *)msg->data[1] = saved.vz;
        break;
    case 42:
        saved.vx = ((s16 *)msg->data[0])[0];
        saved.vy = ((s16 *)msg->data[0])[1];
        saved.vz = *(s16 *)msg->data[1];
        if (saved.vx == 0x7FFF && saved.vy == saved.vx && saved.vz == saved.vy) {
            key->flags0 &= ~GOBJ_FLAG0_ON;
            if (gameObjectsInfo[key->id].refId != -1) {
                SysExeTickQueueTimer(iKeyRestore, 1, key);
            }
            key->anim->flags |= EGS_ANIM_HIDDEN;
            break;
        }
        up.vx = 0;
        up.vy = 0x1000;
        up.vz = 0;
        EGSFrameSetOrientation(key->anim->frame, 0, &up, 0);
        pos.vx = saved.vx;
        pos.vy = saved.vy;
        pos.vz = saved.vz;
        EGSFrameSetPosition(key->anim->frame, 0, &pos);
        key->flags0 = (key->flags0 | 2) & ~0x20;
        key->anim->flags &= ~EGS_ANIM_HIDDEN;
    }
    case MSG_ACTIVATE:
        key->flags0 |= GOBJ_FLAG0_ACTIVE;
        if ((*(u32 *)key & 0x22) == 2) {
            SysPostMessage(MSG_UPDATE, 4, key->id, key->id, 0, 0, 0, 0);
        }
        break;
    case MSG_DEACTIVATE:
        key->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        break;
    case MSG_INIT:
        AUTOPICKUPObjInit(key);
        break;
    }
}

void BOMBObjDispatch(SysMsg *msg) {
    VECTOR pos;
    Gobj *bomb = gameObjectsInfo[msg->to].runtime;
    u8 byPlayer;
    u8 usable;

    switch (msg->id) {
    case MSG_ACTIVATE:
        CobjAddBulletCollisionBoxGobj(bomb, 1, 0, 0);
        CobjAddCollisionBoxGobj(bomb, 1, 0, 1, 0);
        if (!(bomb->flags1 & 0x80) && bomb->healthInfo->health > 0) {
            InterfaceAddBomb(bomb->id);
        }
        break;
    case MSG_DEACTIVATE:
        CobjRemoveBulletCollisionBoxGobj(bomb);
        CobjRemoveCollisionBoxGobj(bomb);
        if (!(bomb->flags1 & 0x80) && bomb->healthInfo->health > 0) {
            InterfaceDeleteBomb();
        }
        break;
    case MSG_DAMAGED:
        if (!(bomb->flags1 & 0x80) && bomb->healthInfo->health <= 0) {
            ObjectDetonateBomb(bomb);
        }
        break;
    case MSG_TRIGGER:
        if (!(bomb->flags0 & GOBJ_FLAG0_USED) && bomb->healthInfo->health > 0) {
            PickupAddUseMsg(bomb->id, 0);
            SysPostMessage(MSG_USE_DEVICE, 4, bomb->id, gPlayerOffset, 0, 0, 0, 0);
        }
        break;
    case MSG_UNTRIGGER:
        if (!(bomb->flags0 & GOBJ_FLAG0_USED)) {
            PickupRemoveUseMsg(bomb->id);
            SysPostMessage(MSG_USE_CANCEL, 3, bomb->id, gPlayerOffset, 0, 0, 0, 0);
        }
        break;
    case MSG_TOGGLE:
        if (!(bomb->flags1 & 0x80)) {
            s16 ref = gameObjectsInfo[bomb->id].refId;

            if (ref != -1) {
                gameObjectsInfo[ref].runtime->flags23 &= ~GOBJ_FLAG23_ALWAYS_ACTIVE;
                NPCEnableGenerator(ref);
            }
        }
        break;
    case MSG_USE_DEVICE:
    case MSG_USE:
        byPlayer = msg->from == gPlayerOffset;
        if (byPlayer) {
            usable = !(bomb->flags0 & GOBJ_FLAG0_USED);
        } else {
            usable = !(bomb->flags1 & 0x80);
        }
        if (usable) {
            if (byPlayer) {
                bomb->flags0 |= GOBJ_FLAG0_USED;
                UseBeaconUpdate(bomb);
                UseObject(bomb->id);
            } else {
                bomb->flags1 |= 0x80;
                bomb->flags23 |= GOBJ_FLAG23_DISABLE_OFFSCREEN;
                UseBeaconUpdate(bomb);
                NPCHazmatStop(msg->from);
                InterfaceDeleteBomb();
                if (bomb->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                    EGSAnimShowDetailDef(bomb->anim);
                }
            }
            pos.vx = bomb->anim->frame->matrix.t[0];
            pos.vy = bomb->anim->frame->matrix.t[1];
            pos.vz = bomb->anim->frame->matrix.t[2];
            pos.vy = -pos.vy;
            SysPlaySong(1, 0x14, 0, (s32)&pos);
            if (bomb->healthInfo->health > 0 && mBombCallback != NULL) {
                mBombCallback(bomb->id, (s16)msg->from);
            }
        }
        break;
    case MSG_SAVE_STATE:
        *(s32 *)msg->data[0] = (bomb->flags23 >> 1) & 1;
        *(s16 *)msg->data[1] = bomb->flags0 | (bomb->flags1 << 8);
        break;
    case MSG_RESTORE_STATE:
        bomb->flags0 = ((u8 *)msg->data[1])[0];
        bomb->flags1 = ((u8 *)msg->data[1])[1];
        if (bomb->flags1 & 0x80) {
            bomb->flags23 |= GOBJ_FLAG23_DISABLED;
            if ((bomb->flags1 & 0x80) && (bomb->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
                EGSAnimShowDetailDef(bomb->anim);
            }
        }
        break;
    case MSG_INIT:
        BOMBObjInit(bomb);
        break;
    }
}

void COMPUTERObjDispatch(SysMsg *msg) {
    VECTOR pos;
    Gobj *pc = gameObjectsInfo[msg->to].runtime;
    s32 type = GOBJ_TYPE(pc->id);
    u8 result;
    char *str;

    switch (msg->id) {
    case MSG_ACTIVATE:
        pc->flags0 |= GOBJ_FLAG0_ACTIVE;
        CobjAddBulletCollisionBoxGobj(pc, 1, 0, 0);
        if (!(pc->flags0 & 1)) {
            CobjAddCollisionBoxGobj(pc, 1, 0, 1, 1);
        }
        break;
    case MSG_DEACTIVATE:
        pc->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        CobjRemoveBulletCollisionBoxGobj(pc);
        if (!(pc->flags0 & 1)) {
            CobjRemoveCollisionBoxGobj(pc);
        }
        break;
    case MSG_TRIGGER:
        if (!(pc->flags0 & GOBJ_FLAG0_USED)) {
            PickupAddUseMsg(pc->id, 1);
            if (!(pc->flags0 & GOBJ_FLAG0_MOVING)) {
                SysPostMessage(MSG_USE_COMPUTER, 4, pc->id, gPlayerOffset, 0, 0, 0, 0);
            }
        }
        break;
    case MSG_UNTRIGGER:
        if (!(pc->flags0 & GOBJ_FLAG0_USED)) {
            PickupRemoveUseMsg(pc->id);
            if (!(pc->flags0 & GOBJ_FLAG0_MOVING)) {
                SysPostMessage(MSG_USE_CANCEL, 3, pc->id, gPlayerOffset, 0, 0, 0, 0);
            }
        }
        break;
    case MSG_SAVE_STATE:
        *(s32 *)msg->data[0] = pc->flags0;
        break;
    case MSG_RESTORE_STATE:
        pc->flags0 = *(s32 *)msg->data[0];
    case MSG_DAMAGED:
        if (pc->healthInfo->health <= 0) {
            if (!(pc->flags0 & GOBJ_FLAG0_DEAD)) {
                pc->flags0 |= GOBJ_FLAG0_DEAD;
                ObjectElectronicDestruction(pc, msg->from);
            } else if (pc->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                EGSAnimShowDetailDef(pc->anim);
            }
        }
        break;
    case MSG_TOGGLE:
    case MSG_UNLOCK:
        if (pc->flags0 & GOBJ_FLAG0_LOCKED) {
            pc->flags0 &= ~GOBJ_FLAG0_LOCKED;
        }
        break;
    case MSG_USE_COMPUTER:
    case MSG_USE:
        if (!(pc->flags0 & GOBJ_FLAG0_LOCKED)) {
            if (!(pc->flags0 & GOBJ_FLAG0_USED)) {
                pc->flags0 |= GOBJ_FLAG0_USED;
                result = 1;
                if (mComputerCallback != NULL) {
                    result = mComputerCallback(pc->id, type);
                }
                pos.vx = pc->anim->frame->matrix.t[0];
                pos.vy = pc->anim->frame->matrix.t[1];
                pos.vz = pc->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
                SysPlaySong(0, 0xE, 0, (s32)&pos);
                if (result == 1) {
                    ObjectRefMultiSYSPOSTMSG0(pc->id, 0x15, 3);
                }
                UseObject(pc->id);
            }
        } else if (mLockedStringCallback != NULL) {
            str = mLockedStringCallback(pc->id, type);
            if (str != NULL) {
                TextStatusMessage(str, 0);
            }
        }
        break;
    case MSG_MOVIE_DONE:
        if (gObjectMovieDoneCallback != NULL && (pc->flags0 & GOBJ_FLAG0_USED)) {
            gObjectMovieDoneCallback(pc->id, type);
        }
        break;
    case MSG_INIT:
        COMPUTERObjInit(pc, type);
        break;
    }
}

/* Per-tick door movement: sliding/path doors, lifts, and the swinging panel (type 0x3E). */
void iDoorUpdate(Gobj *door, s32 type) {
    switch (type) {
    case 0x60:
    case 0x71:
    case 0x76:
    case 0x49:
    case 0xA:
    case 0x6:
        if (door->move != NULL) {
            u8 done;

            PathHandleEx(door, 0, 1, 1, -1, -1, &done);
            if (!done) {
                break;
            }
            door->flags0 = (door->flags0 ^ 1) & ~8;
            if (!(door->flags1 & 0x80)) {
                door->flags20 |= GOBJ_FLAG20_BULLET_HOLES;
            }
            iDoorStopMoveSound(door);
            iElevatorCheckLevelExit(door);
            return;
        } else {
            VECTOR rot = { 0, !(door->flags0 & GOBJ_FLAG0_ON) ? -0xAA : 0xAA, 0 };
            u8 wide;

            wide = IsWideDoor(door);
            if (wide) {
                rot.vy = !(door->flags0 & GOBJ_FLAG0_ON) ? -0x44 : 0x44;
            }
            EGSFrameRotateLocalYXZ(door->anim->frame, &rot);
            {
                s32 t = GOBJ_TIMER(door) - 1;

                GOBJ_SET_TIMER(door, t);
            }
            if (GOBJ_TIMER(door)) {
                break;
            }
            door->flags0 = (door->flags0 ^ 3) & ~8;
            GOBJ_SET_TIMER(door, 0);
            door->flags1 |= !wide ? 6 : 0xF;
        }
        if (!(door->flags1 & 0x80)) {
            door->flags20 |= GOBJ_FLAG20_BULLET_HOLES;
        }
        iDoorStopMoveSound(door);
        iElevatorCheckLevelExit(door);
        return;
    case 0x7:
    case 0x3B:
        if (door->move != NULL) {
            u8 done;

            if (!GOBJ_TIMER(door)) {
                PathHandleEx(door, 0, 1, 1, -1, -1, &done);
                if (!done) {
                    break;
                }
                door->flags0 ^= 5;
                if (door->flags0 & 1) {
                    done = 0;
                    GOBJ_SET_TIMER(door, 0x48);
                } else {
                    door->flags0 &= ~GOBJ_FLAG0_MOVING;
                    if (!(door->flags1 & 0x80)) {
                        door->flags20 |= GOBJ_FLAG20_BULLET_HOLES;
                    }
                    iElevatorCheckLevelExit(door);
                }
                iDoorStopMoveSound(door);
            } else {
                {
                    s32 t = GOBJ_TIMER(door) - 1;

                    GOBJ_SET_TIMER(door, t);
                }
                if (!GOBJ_TIMER(door)) {
                    iDoorPlayOpenSound(door);
                }
                done = 0;
            }
            if (done) {
                return;
            }
            break;
        }
        return;
    case 0x3E: {
        VECTOR rot = door->move->rotation.cur.pos;
        VECTOR vel;
        u8 done = 0;

        if ((door->flags1 & 7) == 2) {
            if (rot.vx > 0) {
                rot.vy = 0;
                rot.vz = 0;
                rot.vx = 0xAAAAA;
            } else {
                rot.vy = 0;
                rot.vz = 0;
                rot.vx = -0x44444;
                door->move->angularFriction = 0xA66;
                door->move->rotation.next.vel = mDoorPanelZeroVelocity;
                door->flags1 = (door->flags1 & ~7) | 3;
            }
            door->move->rotation.next.accel.vx += rot.vx;
            door->move->rotation.next.accel.vy += rot.vy;
            door->move->rotation.next.accel.vz += rot.vz;
        } else if ((door->flags1 & 7) == 3) {
            if (rot.vx >= 0xE4) {
                vel = door->move->rotation.cur.vel;
                vel.vx = -vel.vx;
                door->move->rotation.next.vel = vel;
                door->flags1 = (door->flags1 & ~7) | 4;
            }
        } else {
            if (rot.vx <= 0) {
                vel = door->move->rotation.cur.vel;
                vel.vx = -vel.vx;
                door->move->rotation.next.vel = vel;
                door->move->angularFriction = 0x1000;
            }
            vel = door->move->rotation.cur.vel;
            if (vel.vx > 0 && rot.vx > 0) {
                door->flags0 ^= 1;
                MovementRemoveGobj(door);
                done = 1;
                iElevatorCheckLevelExit(door);
            }
        }
        if (done) {
            return;
        }
        break;
    }
    default:
        return;
    }
    SysPostMessage(MSG_UPDATE, 4, door->id, door->id, 0, 0, 0, 0);
}

void DOORObjDispatch(SysMsg *msg) {
    VECTOR rot;
    Gobj *door = gameObjectsInfo[msg->to].runtime;
    s32 type = GOBJ_TYPE(door->id);
    s32 ref;
    Gobj *linked;
    s32 state;
    s32 *dst;

    switch (msg->id) {
    case MSG_UPDATE:
        if (!(door->flags0 & GOBJ_FLAG0_LOCKED)) {
            iDoorUpdate(door, type);
        }
        break;
    case MSG_ACTIVATE:
        if (!(door->flags1 & 0x80)) {
            CobjAddBulletCollisionBoxGobj(door, 1, 0, (door->flags20 >> 4) & 1);
        }
        CobjAddCollisionBoxGobj(door, 1, 0, 1, 1);
        break;
    case MSG_DEACTIVATE:
        if (!(door->flags1 & 0x80)) {
            CobjRemoveBulletCollisionBoxGobj(door);
        }
        CobjRemoveCollisionBoxGobj(door);
        break;
    case MSG_TOUCH:
        if ((door->flags1 & 7) != 4) {
            SysPostMessage(MSG_TOUCH, 4, door->id, gPlayerOffset, 0, 0, 0, 0);
        }
        break;
    case MSG_DAMAGED:
        if (door->healthInfo->health <= 0 && (door->flags20 & GOBJ_FLAG20_IGNORE_OBJECT_DAMAGE)) {
            if (door->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                EGSAnimShowDetailDef(door->anim);
                EGSDisplayRemoveDamage(door);
            } else {
                door->flags23 |= GOBJ_FLAG23_DISABLED;
                ObjectRemoveAndIgnoreBulletHoles(door);
            }
        }
        break;
    case MSG_TRIGGER:
        if (!(door->flags0 & GOBJ_FLAG0_LOCKED)) {
            if (!(door->flags0 & GOBJ_FLAG0_USED) && type != 0x61 && type != 0x54) {
                SysPostMessage(MSG_OPEN, 3, door->id, gPlayerOffset, 0, 0, 0, 0);
            }
        } else {
            PickupAddUseMsg(door->id, 3);
        }
        break;
    case MSG_UNTRIGGER:
        if (!(door->flags0 & GOBJ_FLAG0_USED)) {
            if (!(door->flags0 & GOBJ_FLAG0_LOCKED)) {
                if (type != 0x61 && type != 0x54) {
                    SysPostMessage(MSG_USE_CANCEL, 3, door->id, gPlayerOffset, 0, 0, 0, 0);
                }
            } else {
                PickupRemoveUseMsg(door->id);
            }
        }
        break;
    case MSG_TOGGLE:
        if ((door->flags0 & GOBJ_FLAG0_MOVING) && (type == 7 || type == 0x3B)) {
            break;
        }
        if (type == 0x61 || type == 0x54) {
            door->flags0 &= ~GOBJ_FLAG0_LOCKED;
            door->flags23 |= GOBJ_FLAG23_DISABLED;
            door->healthInfo->health = -1;
            break;
        }
    case MSG_USE_COMPUTER:
        door->flags0 |= GOBJ_FLAG0_MOVING;
        if (!(door->flags1 & 0x80)) {
            ObjectRemoveAndIgnoreBulletHoles(door);
        }
        if (type != 0x3E) {
            iDoorPlayOpenSound(door);
            iDoorUpdate(door, type);
            break;
        }
    case MSG_OPEN:
        if (door->flags0 & GOBJ_FLAG0_LOCKED) {
            break;
        }
        iDoorPlayOpenSound(door);
        switch (type) {
        case 0x49:
        case 0x71:
        case 0x76:
        case 0x60:
        case 0xA:
        case 0x6:
            iDoorUpdateOpenerSide(door, msg->from);
            ref = door->id;
            while ((ref = gameObjectsInfo[ref].refId) != -1) {
                linked = gameObjectsInfo[ref].runtime;
                if (linked != NULL && linked->kind == GOBJ_KIND_DOOR) {
                    linked->flags0 |= 0x28;
                    iDoorUpdateOpenerSide(linked, msg->from);
                    if (!(linked->flags1 & 0x80)) {
                        ObjectRemoveAndIgnoreBulletHoles(linked);
                    }
                    SysPostMessage(MSG_UPDATE, 5, door->id, linked->id, 0, 0, 0, 0);
                }
            }
            break;
        case 0x3E:
            if (door->flags0 & GOBJ_FLAG0_USED) {
                return;
            }
            door->flags1 = (door->flags1 & ~7) | 2;
            MovementAddGobj(door);
            rot.vy = 0;
            rot.vz = 0;
            rot.vx = 0x44444;
            door->move->rotation.next.accel.vx += rot.vx;
            door->move->rotation.next.accel.vy += rot.vy;
            door->move->rotation.next.accel.vz += rot.vz;
            break;
        case 0x3B:
        case 0x54:
        case 0x61:
            break;
        }
        door->flags0 |= 0x28;
        if (!(door->flags1 & 0x80)) {
            ObjectRemoveAndIgnoreBulletHoles(door);
        }
        if (msg->id == MSG_OPEN) {
            SysPostMessage(MSG_USE_CANCEL, 3, door->id, gPlayerOffset, 0, 0, 0, 0);
        }
        iDoorUpdate(door, type);
        break;
    case MSG_UNLOCK:
        if (door->flags0 & GOBJ_FLAG0_LOCKED) {
            door->flags0 &= ~GOBJ_FLAG0_LOCKED;
        }
        break;
    case MSG_SAVE_STATE:
        state = (door->flags23 >> 1) & 1;
        dst = (s32 *)msg->data[0];
        if (door->move != NULL) {
            state |= door->move->pathPoint << 16;
        }
        *dst = state;
        if ((door->flags0 & 1) && type != 0x3E) {
            door->flags0 ^= 2;
        }
        *(s16 *)msg->data[1] = door->flags0 | (door->flags1 << 8);
        if ((door->flags0 & 1) && type != 0x3E) {
            door->flags0 ^= 2;
        }
        break;
    case MSG_RESTORE_STATE:
        if (*(s16 *)msg->data[0] != 0) {
            door->flags23 |= GOBJ_FLAG23_DISABLED;
        } else if (door->healthInfo->health <= 0 && (door->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
            EGSAnimShowDetailDef(door->anim);
        }
        door->flags0 = ((u8 *)msg->data[1])[0];
        door->flags1 = ((u8 *)msg->data[1])[1];
        if (type != 0x3E) {
            if (door->move != NULL) {
                door->move->pathPoint = ((s16 *)msg->data[0])[1];
                door->move->pathReverse = door->move->pathPoint != 0;
                PathSetPositionToPoint(door, door->move->pathPoint);
                door->flags0 &= ~GOBJ_FLAG0_MOVING;
            }
            if ((door->flags0 & GOBJ_FLAG0_MOVING) ||
                ((door->flags0 & 1) && (door->move == NULL || type == 7 || type == 0x3B))) {
                SysPostMessage(MSG_UPDATE, 4, door->id, door->id, 0, 0, 0, 0);
            }
        } else if (door->flags0 & 1) {
            door->flags1 = (door->flags1 & ~7) | 4;
            rot = door->move->rotation.cur.pos;
            rot.vx += 0x3F4;
            if (rot.vx > 0x800) {
                rot.vx -= 0x1000;
            } else if (rot.vx < -0x800) {
                rot.vx += 0x1000;
            }
            EGSFrameSetRotationYXZ(door->anim->frame, 0, &rot);
        }
        break;
    case MSG_INIT:
        DOORObjInit(door, type);
        break;
    }
}

/* Door update: run the open/close path and post the open/close messages. */
void iElevatorUpdate(Gobj *door, s32 type) {
    u8 done;
    u8 ok;
    u8 recent; /* used again within a tick of the last use */
    s32 timer;

    if (door->flags0 & GOBJ_FLAG0_MOVING) {
        if (type != 0x40) {
            ok = PathHandleEx(door, (s32)&gObjPathScaleVector, 1, 1, -1, -1, &done);
        } else {
            ok = PathHandleEx(door, (s32)&gObjPathScaleVector, 1, 1, 0,
                              (door->flags0 & GOBJ_FLAG0_DEAD) ? (door->flags1 & 0x7F) - 1 : 1, &done);
        }
#line 2510
        ASSERT(ok == 1);
        if (!done) {
            SysPostMessage(MSG_UPDATE, 4, door->id, door->id, 0, 0, 0, 0);
            recent = (u32)(door->typeData + 1) >= (u32)gExeTick;
            if (recent) {
                if (!(door->flags0 & GOBJ_FLAG0_ON) && (door->flags0 & 1)) {
                    SysPostMessage(MSG_RIDE_START, 5, door->id, gPlayerOffset, 0, 0, 0, 0);
                    door->flags0 |= GOBJ_FLAG0_ON;
                }
            } else if (door->flags0 & GOBJ_FLAG0_ON) {
                SysPostMessage(MSG_RIDE_STOP, 5, door->id, gPlayerOffset, 0, 0, 0, 0);
                door->flags0 &= ~GOBJ_FLAG0_ON;
            }
            SysSetSongVolPan(0, 0x15, door, -1, -1);
            return;
        }
        if (door->flags0 & GOBJ_FLAG0_ON) {
            recent = (u32)(door->typeData + 1) >= (u32)gExeTick;
            if (recent) {
                SysPostMessage(MSG_RIDE_STOP, 5, door->id, gPlayerOffset, 0, 0, 0, 0);
                door->flags0 &= ~GOBJ_FLAG0_ON;
            }
        }
        SysStopSong(0, 0x15);
        SysPlaySong(0, 0x12, (s32)door, 0);
        door->flags0 = (door->flags0 & ~GOBJ_FLAG0_MOVING) | 1;
        if ((door->flags0 & GOBJ_FLAG0_DEAD) && type == 0x40) {
            door->flags0 &= ~GOBJ_FLAG0_DEAD;
            door->move->pathPoint = 0;
            return;
        }
        if (type == 0xD) {
            door->flags0 ^= 4;
            if (door->flags0 & 4) {
                door->flags1 = (door->flags1 & 0x80) | 0x3C;
                SysPostMessage(MSG_UPDATE, 4, door->id, door->id, 0, 0, 0, 0);
            } else {
                recent = (u32)(door->typeData + 1) >= (u32)gExeTick;
                if (recent && gObjPlayer->healthInfo->health > 0) {
                    LevelDoEOL(0);
                }
            }
            door->typeData = gExeTick;
        }
    } else if ((door->flags0 & 4) && type == 0xD) {
        timer = GOBJ_TIMER(door) - 1;
        GOBJ_SET_TIMER(door, timer);
        SysPostMessage(GOBJ_TIMER(door) ? 0xA : 0x23, 4, door->id, door->id, 0, 0, 0, 0);
    }
}

void ELEVATORObjDispatch(SysMsg *msg) {
    VECTOR pos;
    VECTOR riderPos;
    Gobj *lift = gameObjectsInfo[msg->to].runtime;
    s32 type = GOBJ_TYPE(lift->id);
    Gobj *rider;
    char *str;
    s32 ticks;
    u8 recent; /* used again within a tick of the last use */

    switch (msg->id) {
    case MSG_UPDATE:
        if (lift->move != NULL && gObjPlayer->healthInfo->health > 0) {
            iElevatorUpdate(lift, type);
        }
        break;
    case MSG_ACTIVATE:
        CobjAddCollisionBoxGobj(lift, 1, 0, 1, 1);
        break;
    case MSG_DEACTIVATE:
        CobjRemoveCollisionBoxGobj(lift);
        break;
    case MSG_TRIGGER:
        if (PathObjectIsAtClosestPoint(lift, gObjPlayer, 0, 1, 1)) {
            PickupAddUseMsg(lift->id, 2);
            SysPostMessage(MSG_CALL_ELEVATOR, 3, lift->id, gPlayerOffset, 0, 0, 0, 0);
        }
        break;
    case MSG_UNTRIGGER:
        SysPostMessage(MSG_USE_CANCEL, 3, lift->id, gPlayerOffset, 0, 0, 0, 0);
        PickupRemoveUseMsg(lift->id);
        break;
    case MSG_TOUCH:
        lift->typeData = gExeTick;
        if (type != 0xD && (lift->flags0 & GOBJ_FLAG0_MOVING)) {
            rider = gameObjectsInfo[msg->from].runtime;
            if (lift->flags0 & 1) {
                pos.vx = lift->anim->frame->matrix.t[0];
                pos.vy = lift->anim->frame->matrix.t[1];
                pos.vz = lift->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
                riderPos.vx = rider->anim->frame->matrix.t[0];
                riderPos.vy = rider->anim->frame->matrix.t[1];
                riderPos.vz = rider->anim->frame->matrix.t[2];
                riderPos.vy = -riderPos.vy;
                if (riderPos.vy + 0x69 < pos.vy) {
                    MoveInfo *move = lift->move;

                    lift->typeData = 0;
                    lift->flags0 &= ~1;
                    if (move->pathReverse == 0) {
                        move->pathPoint = 0;
                        move->pathReverse = 1;
                    } else {
                        move->pathPoint = 1;
                        move->pathReverse = 0;
                    }
                }
            }
        }
        break;
    case MSG_UNLOCK:
        if (lift->flags0 & GOBJ_FLAG0_LOCKED) {
            lift->flags0 &= ~GOBJ_FLAG0_LOCKED;
        }
        break;
    case MSG_TOGGLE:
        if (type != 0xD) {
            if (lift->flags0 & GOBJ_FLAG0_LOCKED) {
                lift->flags0 &= ~GOBJ_FLAG0_LOCKED;
            }
            if (!(lift->flags0 & GOBJ_FLAG0_MOVING) &&
                !PathObjectIsAtClosestPoint(lift, gameObjectsInfo[msg->from].runtime, 0, 1, 0)) {
                iElevatorStart(lift, type);
            }
        } else if (!(*(u32 *)lift & 0xC)) {
            iElevatorStart(lift, 0xD);
        }
        break;
    case MSG_CALL_ELEVATOR:
    case MSG_USE:
        if (!(lift->flags0 & GOBJ_FLAG0_LOCKED)) {
            if (!(lift->flags0 & GOBJ_FLAG0_MOVING)) {
                UseObject(lift->id);
                if (type == 0x40 && GOBJ_TYPE(msg->from) == 0x41) {
                    lift->flags0 |= GOBJ_FLAG0_DEAD;
                    lift->move->pathReverse = 0;
                    lift->move->pathPoint = (lift->flags1 & 0x7F) - 1;
                }
                recent = (u32)(lift->typeData + 1) >= (u32)gExeTick;
                if (recent) {
                    if (type == 0xD) {
                        SysPlayXA(0xA9, 0, 1);
                    }
                    SysPostMessage(MSG_RIDE_START, 5, lift->id, gPlayerOffset, 0, 0, 0, 0);
                    lift->flags0 |= GOBJ_FLAG0_ON;
                    iElevatorStart(lift, type);
                } else {
                    iElevatorStart(lift, type);
                }
            }
        } else if (mLockedStringCallback != NULL && (u32)gExeTick > (u32)mNextLockedMsgTick) {
            str = mLockedStringCallback(lift->id, type);
            if (str != NULL) {
                ticks = strlen(str) * 2 + 0x18;
                TextStatusMessage(str, ticks);
                ticks += gExeTick;
                if ((u32)mNextLockedMsgTick < (u32)ticks) {
                    mNextLockedMsgTick = ticks;
                }
            }
        }
        break;
    case MSG_SAVE_STATE:
        pos.vx = lift->anim->frame->matrix.t[0];
        pos.vy = lift->anim->frame->matrix.t[1];
        pos.vz = lift->anim->frame->matrix.t[2];
        pos.vy = -pos.vy;
        *(s32 *)msg->data[0] = pos.vy;
        *(s16 *)msg->data[1] = lift->flags0 | (lift->move->pathPoint << 8);
        break;
    case MSG_RESTORE_STATE:
        pos.vx = lift->anim->frame->matrix.t[0];
        pos.vy = lift->anim->frame->matrix.t[1];
        pos.vz = lift->anim->frame->matrix.t[2];
        pos.vy = -pos.vy;
        pos.vy = *(s32 *)msg->data[0];
        EGSFrameSetPosition(lift->anim->frame, 0, &pos);
        lift->flags0 = ((u8 *)msg->data[1])[0];
        lift->move->pathPoint = ((u8 *)msg->data[1])[1];
        lift->move->pathReverse = lift->move->pathPoint != 0;
        if (type == 0x40 && PathObjectIsAtPoint(lift, PathGetNumPoints(lift) - 1)) {
            lift->move->pathReverse = 1;
        }
        if (lift->flags0 & GOBJ_FLAG0_MOVING) {
            SysPostMessage(MSG_UPDATE, 4, lift->id, lift->id, 0, 0, 0, 0);
        }
        break;
    case MSG_INIT:
        ELEVATORObjInit(lift, type);
        break;
    }
}

void INTERACTObjDispatch(SysMsg *msg) {
    VECTOR pos;
    VECTOR other;
    Gobj *obj = gameObjectsInfo[msg->to].runtime;
    s32 type = GOBJ_TYPE(obj->id);
    char *str;
    u16 flags;
    u8 show;

    switch (msg->id) {
    case MSG_UPDATE:
        if (obj->move != NULL) {
            if (type == 0x64) {
                BunkerMissileAction(obj);
            } else {
                SiloMissileAction(obj);
            }
        }
        break;
    case MSG_ACTIVATE:
        if (type == 0x59) {
            InterfaceAddBomb(obj->id);
        } else if (type != 0x58 || (obj->flags0 & GOBJ_FLAG0_USED)) {
            CobjAddBulletCollisionBoxGobj(obj, 1, 0, type == 0x58 || type == 0x64);
            CobjAddCollisionBoxGobj(obj, 1, 0, 1, 0);
        }
        break;
    case MSG_DEACTIVATE:
        if (type == 0x59) {
            InterfaceDeleteBomb();
        } else if (type != 0x58 || (obj->flags0 & GOBJ_FLAG0_USED)) {
            CobjRemoveBulletCollisionBoxGobj(obj);
            CobjRemoveCollisionBoxGobj(obj);
        }
        break;
    case MSG_TRIGGER:
        obj->flags0 |= GOBJ_FLAG0_ACTIVE;
        if (!(obj->flags0 & GOBJ_FLAG0_USED)) {
            PickupAddUseMsg(obj->id, 3);
            if (!(obj->flags0 & GOBJ_FLAG0_LOCKED)) {
                pos.vx = obj->anim->frame->matrix.t[0];
                pos.vy = obj->anim->frame->matrix.t[1];
                pos.vz = obj->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
                other = gObjPlayer->move->lowest;
                SysPostMessage((pos.vy < other.vy + 0x69 && type != 0x6C) ? 0x24 : 0x14, 4, obj->id, gPlayerOffset,
                               0, 0, 0, 0);
            } else if (mLockedStringCallback != NULL && type == 0x58) {
                str = mLockedStringCallback(obj->id, 0x58);
                if (str != NULL) {
                    TextStatusMessage(str, 0);
                }
            }
        }
        break;
    case MSG_UNTRIGGER:
        obj->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        if (!(obj->flags0 & GOBJ_FLAG0_USED)) {
            PickupRemoveUseMsg(obj->id);
            if (!(obj->flags0 & GOBJ_FLAG0_LOCKED)) {
                SysPostMessage(MSG_USE_CANCEL, 3, obj->id, gPlayerOffset, 0, 0, 0, 0);
            }
        }
        break;
    case MSG_TOGGLE:
    case MSG_USE_DEVICE:
    case MSG_USE:
        if (!(obj->flags0 & GOBJ_FLAG0_USED)) {
            obj->flags0 |= GOBJ_FLAG0_USED;
            gObjectInteractionCallback(obj->id);
            pos.vx = obj->anim->frame->matrix.t[0];
            pos.vy = obj->anim->frame->matrix.t[1];
            pos.vz = obj->anim->frame->matrix.t[2];
            pos.vy = -pos.vy;
            SysPlaySong(1, 0x14, 0, (s32)&pos);
            if (type != 0x58) {
                if (obj->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                    EGSAnimShowDetailDef(obj->anim);
                }
                EGSDisplayRemoveDamage(obj);
                if (type == 0x59) {
                    UseBeaconUpdate(obj);
                }
            } else {
                obj->anim->flags &= ~EGS_ANIM_HIDDEN;
                CobjAddBulletCollisionBoxGobj(obj, 1, 0, 1);
                CobjAddCollisionBoxGobj(obj, 1, 0, 1, 0);
            }
            UseObject(obj->id);
        }
        break;
    case MSG_SAVE_STATE:
        if (obj->move != NULL && (type == 0x64 || type == 0x6C)) {
            other.vx = obj->anim->frame->matrix.t[0];
            other.vy = obj->anim->frame->matrix.t[1];
            other.vz = obj->anim->frame->matrix.t[2];
            other.vy = -other.vy;
            *(s32 *)msg->data[0] = other.vy;
        } else {
            *(s32 *)msg->data[0] = 0;
        }
        *(u16 *)msg->data[1] = obj->flags0;
        break;
    case MSG_RESTORE_STATE:
        flags = *(u16 *)msg->data[1];
        obj->flags0 = flags;
        if (obj->move != NULL) {
            if (type == 0x64) {
                if (flags & 8) {
                    obj->move->pathPoint = PathGetNumPoints(obj) - 1;
                    obj->move->pathReverse = 0;
                    SysPostMessage(MSG_UPDATE, 4, obj->id, obj->id, 0, 0, 0, 0);
                }
            } else if (type == 0x6C) {
                if (flags & 8) {
                    SiloMissileStart(obj->id);
                } else if (obj->typeData <= other.vy) { /* reads other before it is set */
                    obj->flags23 = (obj->flags23 & ~GOBJ_FLAG23_4) | 2;
                }
            } else {
                break;
            }
            other.vx = obj->anim->frame->matrix.t[0];
            other.vy = obj->anim->frame->matrix.t[1];
            other.vz = obj->anim->frame->matrix.t[2];
            other.vy = -other.vy;
            other.vy = *(s32 *)msg->data[0];
            EGSFrameSetPosition(obj->anim->frame, 0, &other);
        }
        if (type != 0x58 && (obj->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
            show = (*(u32 *)obj & 0x28) == 0x20;
            if (type == 0x64 && show && obj->move != NULL && !PathObjectIsAtPoint(obj, PathGetNumPoints(obj) - 1)) {
                show = 0;
            }
            if (show) {
                EGSAnimShowDetailDef(obj->anim);
            }
        }
        break;
    case MSG_INIT:
        INTERACTObjInit(obj, type);
        break;
    }
}

void PICKUPObjDispatch(SysMsg *msg) {
    VECTOR pos;
    VECTOR playerPos;
    Gobj *obj = gameObjectsInfo[msg->to].runtime;

    switch (msg->id) {
    case MSG_ACTIVATE:
        if (LevelGameObjectHasModel(msg->to)) {
            CobjAddBulletCollisionBoxGobj(obj, 1, 0, 0);
            CobjAddCollisionBoxGobj(obj, 1, 0, 1, 0);
        }
        break;
    case MSG_DEACTIVATE:
        if (LevelGameObjectHasModel(msg->to)) {
            CobjRemoveBulletCollisionBoxGobj(obj);
            CobjRemoveCollisionBoxGobj(obj);
        }
        break;
    case MSG_TRIGGER:
        if (!(obj->flags0 & GOBJ_FLAG0_USED)) {
            if (LevelGameObjectHasModel(msg->to)) {
                pos.vx = obj->anim->frame->matrix.t[0];
                pos.vy = obj->anim->frame->matrix.t[1];
                pos.vz = obj->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
            } else {
                GameObjectInfo *info = (GameObjectInfo *)(obj->id * sizeof(GameObjectInfo) + (u32)gameObjectsInfo);

                pos.vx = info->matrix.t[0];
                pos.vy = info->matrix.t[1];
                pos.vz = info->matrix.t[2];
            }
            playerPos = gObjPlayer->move->lowest;
            SysPostMessage(pos.vy < playerPos.vy + 0x69 ? 0x16 : 0x17, 4, obj->id, gPlayerOffset, 0, 0, 0, 0);
            PickupObjectAddUseMsgs(obj, obj->flags1);
        }
        break;
    case MSG_UNTRIGGER:
        if (!(obj->flags0 & GOBJ_FLAG0_USED)) {
            PickupRemoveUseMsg(obj->id);
            SysPostMessage(MSG_USE_CANCEL, 4, obj->id, gPlayerOffset, 0, 0, 0, 0);
        }
        break;
    case MSG_PICKUP_LOW:
    case MSG_PICKUP_HIGH:
    case MSG_USE:
        if (!(obj->flags0 & GOBJ_FLAG0_USED) && msg->from == gPlayerOffset) {
            PickupObjectTake(1);
        }
        break;
    case MSG_SAVE_STATE:
        *(s32 *)msg->data[0] = obj->flags0;
        break;
    case MSG_RESTORE_STATE: {
        s32 flags = *(s32 *)msg->data[0];

        obj->flags0 = flags;
        if ((flags & 0x20) && LevelGameObjectHasModel(msg->to) && (obj->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
            EGSAnimShowDetailDef(obj->anim);
        }
        break;
    }
    case MSG_INIT:
        PICKUPObjInit(obj, msg);
        break;
    }
}

void SWITCHObjDispatch(SysMsg *msg) {
    VECTOR pos;
    Gobj *sw = gameObjectsInfo[msg->to].runtime;
    s16 type = GOBJ_TYPE(sw->id);
    s32 ref;
    Gobj *other;
    u8 more;
    u8 linked;
    s32 result;
    char *str;
    s32 ticks;
    u32 *words;
    s32 bit;
    s32 misalign;
    s32 word;
    s32 mask;
    u16 flags;

    switch (msg->id) {
    case MSG_ACTIVATE:
        CobjAddBulletCollisionBoxGobj(sw, 1, 0, 1);
        CobjAddCollisionBoxGobj(sw, 1, 0, 1, 0);
        break;
    case MSG_DEACTIVATE:
        CobjRemoveBulletCollisionBoxGobj(sw);
        CobjRemoveCollisionBoxGobj(sw);
        break;
    case MSG_TRIGGER:
        sw->flags0 |= GOBJ_FLAG0_ACTIVE;
        if (!(sw->flags0 & GOBJ_FLAG0_USED)) {
            SysPostMessage(MSG_TOGGLE, 3, sw->id, gPlayerOffset, 0, 0, 0, 0);
            PickupAddUseMsg(sw->id, 4);
        }
        break;
    case MSG_UNTRIGGER:
        sw->flags0 &= ~GOBJ_FLAG0_ACTIVE;
        if (!(sw->flags0 & GOBJ_FLAG0_USED)) {
            SysPostMessage(MSG_USE_CANCEL, 3, sw->id, gPlayerOffset, 0, 0, 0, 0);
            PickupRemoveUseMsg(sw->id);
        }
        break;
    case MSG_USE_COMPUTER:
    case MSG_UNLOCK:
        if (sw->flags0 & GOBJ_FLAG0_LOCKED) {
            sw->flags0 &= ~GOBJ_FLAG0_LOCKED;
        }
        break;
    case MSG_DAMAGED:
        if (type == 0x1C || type == 0x7A || type == 0x24 || type == 0x7B || type == 0x79 || type == 0x7C ||
            type == 0x6A) {
            return;
        }
        if (type == 0x3A) {
            if (msg->from != gPlayerOffset) {
                return;
            }
            more = 1;
            ref = sw->id;
            do {
                ref = gameObjectsInfo[ref].refId;
                if (ref != -1) {
                    other = gameObjectsInfo[ref].runtime;
                    if (other != NULL) {
                        if (other->kind == GOBJ_KIND_LIGHT) {
                            more = 0;
                        } else if (other->kind == GOBJ_KIND_DOOR && (other->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
                            EGSAnimShowDetailDef(other->anim);
                        }
                    }
                    SysPostMessage(MSG_TOGGLE, 3, sw->id, ref, 0, 0, 0, 0);
                } else {
                    more = 0;
                }
            } while (more);
            if (!(sw->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
                sw->flags23 |= GOBJ_FLAG23_DISABLED;
            } else {
                EGSAnimShowDetailDef(sw->anim);
            }
            return;
        }
        /* other switches treat "use" as a press */
    case MSG_TOGGLE:
    case MSG_USE:
        if (!(sw->flags0 & GOBJ_FLAG0_LOCKED)) {
            if (sw->flags0 & GOBJ_FLAG0_USED) {
                break;
            }
            sw->flags0 |= GOBJ_FLAG0_USED;
            switch (type) {
            case 0x3A:
                break;
            case 0x6A:
                if (msg->from == gPlayerOffset) {
                    sw->flags0 &= ~GOBJ_FLAG0_USED;
                    break;
                }
            case 0x1B:
            case 0x1C:
            case 0x1D:
            case 0x24:
            case 0x41:
            case 0x79:
            case 0x7A:
            case 0x7B:
            case 0x7C:
                if (ObjectMatchToRefID(sw->id, 0x63)->id != sw->id) {
                    words = (u32 *)gWeaponsAvailable;
                    bit = 0x17;
                    misalign = (u32)words & 3;
                    if (misalign) {
                        bit = misalign * 8 + 0x17;
                        words = (u32 *)((u32)words & ~3);
                    }
                    word = bit >> 5;
                    mask = 1 << (bit & 0x1F);
                    if (words[word] & mask) {
                        WeaponRemove(0x17);
                    }
                }
                pos.vx = sw->anim->frame->matrix.t[0];
                pos.vy = sw->anim->frame->matrix.t[1];
                pos.vz = sw->anim->frame->matrix.t[2];
                pos.vy = -pos.vy;
                SysPlaySong(0, 0x14, 0, (s32)&pos);
                result = 1;
                if (type != 0x1D && type != 0x6A) {
                    result = 3;
                }
                if (mSwitchCallback != NULL) {
                    result = mSwitchCallback(sw->id);
                }
                if (sw->flags0 & GOBJ_FLAG0_ACTIVE) {
                    UseObject(sw->id);
                }
                if (result & 1) {
                    ObjectRefMultiSYSPOSTMSG0(sw->id, 0x14, 3);
                }
                if (result & 2) {
                    if (sw->flags0 & GOBJ_FLAG0_ACTIVE) {
                        SysExeTickQueueTimer(iSwitchReactivate, 0x14, sw);
                    }
                    if (msg->id == MSG_DAMAGED) {
                        sw->healthInfo->health = sw->healthInfo->armor;
                    }
                    sw->flags0 &= ~GOBJ_FLAG0_USED;
                }
                if (sw->anim->flags2 & EGS_ANIM2_HAS_DETAIL) {
                    sw->anim->flags2 ^= EGS_ANIM2_DETAIL;
                }
                break;
            }
        } else if (mLockedStringCallback != NULL && (u32)gExeTick > (u32)mNextLockedMsgTick) {
            str = mLockedStringCallback(sw->id, type);
            if (str != NULL) {
                ticks = strlen(str) * 2 + 0x18;
                TextStatusMessage(str, ticks);
                ticks += gExeTick;
                if ((u32)mNextLockedMsgTick < (u32)ticks) {
                    mNextLockedMsgTick = ticks;
                }
            }
        }
        break;
    case MSG_SAVE_STATE:
        *(s32 *)msg->data[0] = (sw->flags23 >> 1) & 1;
        *(u16 *)msg->data[1] = sw->flags0;
        break;
    case MSG_RESTORE_STATE:
        flags = *(u16 *)msg->data[1];
        sw->flags0 = flags;
        if ((flags & 0x20) && (sw->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
            EGSAnimShowDetailDef(sw->anim);
        }
        if (*(s32 *)msg->data[0] != 0) {
            sw->flags23 |= GOBJ_FLAG23_DISABLED;
            if (type == 0x3A) {
                ref = sw->id;
                linked = 1;
                while (linked) {
                    ref = gameObjectsInfo[ref].refId;
                    if (ref != -1) {
                        other = gameObjectsInfo[ref].runtime;
                        if (other != NULL) {
                            if (other->kind == GOBJ_KIND_LIGHT) {
                                linked = 0;
                            } else if (other->kind == GOBJ_KIND_DOOR && (other->anim->flags2 & EGS_ANIM2_HAS_DETAIL)) {
                                EGSAnimShowDetailDef(other->anim);
                            }
                        }
                    } else {
                        linked = 0;
                    }
                }
            }
        }
        break;
    case MSG_INIT:
        SWITCHObjInit(sw, type);
        break;
    }
}

