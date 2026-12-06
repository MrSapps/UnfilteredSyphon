#include "common.h"
#include "system.h"
#include "gameobj.h"
#include "gobj.h"
#include "level.h"

/* Hot box (trigger box): a rotated box of a display sector (0x48 bytes). Cobj calls
 * HotboxCallback each time the player enters or leaves one. */
typedef struct Hotbox {
    /* 0x00 */ union {
        u8 type;   /* HOTBOX_* */
        u32 flags; /* low byte: type; HOTBOX_FLAG_INSIDE */
    } hdr;
    /* 0x04 */ u8 unk04[0x40];
    /* 0x44 */ s32 data; /* per type, see below */
} Hotbox;

/* Hot box types and what data holds */
#define HOTBOX_NPC_TRIGGER 0x10 /* object id to message, or NPC generator id | 0x80000000 */
#define HOTBOX_CLIMB 0x11
#define HOTBOX_CAMERA 0x12      /* self-relative offset of the fixed camera, made absolute by HotboxInit */
#define HOTBOX_FENCE 0x14       /* electric fence: damage per hit */
#define HOTBOX_CLIMB_UP 0x18    /* climb without the way down */

#define HOTBOX_FLAG_INSIDE 0x200 /* the player is inside */

/* CAS actions requested on the climbing boxes */
#define CAS_ACTION_CLIMB_START 0x35
#define CAS_ACTION_CLIMB_START_NO_DOWN 0x36
#define CAS_ACTION_CLIMB_END 0x37

#define LEVEL_ELECTRIC_FENCE 0xE /* the only level whose fence boxes spark */
#define DAMAGE_TYPE_ELECTRIC 0x10
#define SPARK_FENCE_COLOR 0xFF8080
#define MSG_DAMAGED 0xD
#define MSG_PLAYER_NEAR 0x12
#define MSG_PLAYER_LEAVE 0x13

extern u8 gElectricFenceFlag;
extern u8 gPlayerOnFireFlag;
void ParticleSparkFence(VECTOR32 *pos, s32 color);
void DamageGOBJ(s32 a, s32 b, s32 id, u8 damage, s32 type);
void GameCameraSetModeFixed(s32 on, s32 arg1, s32 camera, s32 arg3, s32 arg4);
void NPCEnableGenerator(s32 id);
void printf();
int rand(void);
void EGSDisplayGetSectorRotBoxList(void *sector, u32 *count, Hotbox **boxes);
void NPCInitHotBoxGenerator(s32 id);

void HotboxInit(void *sector) {
    u32 count;
    Hotbox *boxes;
    u32 i;

    EGSDisplayGetSectorRotBoxList(sector, &count, &boxes);
    for (i = 0; i < count; i++) {
        Hotbox *box = &boxes[i];
        s32 type = box->hdr.type;

        if (type == HOTBOX_NPC_TRIGGER && (box->data & 0x80000000)) {
            NPCInitHotBoxGenerator(box->data & 0x7FFFFFFF);
        }
        if (type == HOTBOX_CAMERA) {
            box->data = (s32)((u8 *)box + (box->data + 0x44));
        }
    }
}

static const s32 D_800123A8[4] = { 1, 1, 1, 0 }; /* starts every game TU's .rdata */

s32 HotboxCallback(Hotbox **event) {
    GameObjectRuntime *player = gameObjectsInfo[gPlayerOffset].runtime;
    Hotbox *box;
    u32 flags;
    u32 type;
    s32 spark;
    s32 spark2;
    VECTOR32 pos;

    if (!gLevelReady) {
        return 0;
    }
    if (player->healthInfo->health <= 0) {
        return 0;
    }
    box = *event;
    flags = box->hdr.flags;
    type = flags & 0xFF;
    if (type == HOTBOX_FENCE) {
        if (gSysInfo.level != LEVEL_ELECTRIC_FENCE) {
            if (gObjPlayer->healthInfo->health > 0 && !gPlayerOnFireFlag) {
                SysPostMessage(MSG_DAMAGED, 4, SYS_MSG_OBJ_666, gPlayerOffset, 0, 0, 0, 0);
            }
            return 1;
        }
        if (!gElectricFenceFlag) {
            return 1;
        }
        if (gSystemTick & 3) {
            return 1;
        }
        spark = rand() % 15;
        pos.vx = player->anim->frames[spark]->pos.vx;
        pos.vy = player->anim->frames[spark]->pos.vy;
        pos.vz = player->anim->frames[spark]->pos.vz;
        pos.vy = -pos.vy;
        ParticleSparkFence(&pos, SPARK_FENCE_COLOR);
        spark2 = rand() % 15;
        if (spark != spark2) {
            pos.vx = player->anim->frames[spark2]->pos.vx;
            pos.vy = player->anim->frames[spark2]->pos.vy;
            pos.vz = player->anim->frames[spark2]->pos.vz;
            pos.vy = -pos.vy;
            ParticleSparkFence(&pos, SPARK_FENCE_COLOR);
        }
        DamageGOBJ(-1, -1, player->id, box->data, DAMAGE_TYPE_ELECTRIC);
        return 1;
    }
    if (type == HOTBOX_CLIMB || type == HOTBOX_CLIMB_UP) {
        if (flags & HOTBOX_FLAG_INSIDE) {
            box->hdr.flags = flags & ~HOTBOX_FLAG_INSIDE;
            CASRequestAction(player->id, CAS_ACTION_CLIMB_END);
            return 1;
        }
        box->hdr.flags = flags | HOTBOX_FLAG_INSIDE;
        if (type == HOTBOX_CLIMB) {
            CASRequestAction(player->id, CAS_ACTION_CLIMB_START);
            return 1;
        }
        printf("NO_CLIMB_DOWN\n");
        CASRequestAction(player->id, CAS_ACTION_CLIMB_START_NO_DOWN);
        return 1;
    }
    if (type == HOTBOX_CAMERA) {
        if (flags & HOTBOX_FLAG_INSIDE) {
            box->hdr.flags = flags & ~HOTBOX_FLAG_INSIDE;
            GameCameraSetModeFixed(0, 0, box->data, 0, 1);
        } else {
            box->hdr.flags = flags | HOTBOX_FLAG_INSIDE;
            GameCameraSetModeFixed(1, 0, box->data, 0, 1);
        }
        return 1;
    }
    if (type == HOTBOX_NPC_TRIGGER) {
        if (flags & HOTBOX_FLAG_INSIDE) {
            box->hdr.flags = flags & ~HOTBOX_FLAG_INSIDE;
            if (box->data >= 0) {
                SysPostMessage(MSG_PLAYER_LEAVE, 4, SYS_MSG_LEVEL, box->data, 0, 0, 0, 0);
            }
        } else {
            box->hdr.flags = flags | HOTBOX_FLAG_INSIDE;
            if (box->data < 0) {
                NPCEnableGenerator(box->data & 0x7FFFFFFF);
                return 1;
            }
            SysPostMessage(MSG_PLAYER_NEAR, 4, SYS_MSG_LEVEL, box->data, 0, 0, 0, 0);
        }
    }
    return 1;
}
