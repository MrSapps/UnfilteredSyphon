#ifndef CAS_H
#define CAS_H

#include "common.h"

/*
 * Character animation system tables. A gobj's CASState points at a CASAnimSet table
 * (CAS_NUM_ANIM_SETS entries, one per CAS action; playcas.c gActionInfo for the player)
 * and a CASAction table (one per animation, gCASAnimInfo, filled by init.c).
 */

/* One step of an anim set: the animations started for an action/sub request (0x18 bytes). */
typedef struct CASSequence {
    /* 0x00 */ s16 action; /* request action, <= 0 terminates the list */
    /* 0x02 */ s16 sub;    /* 0: any */
    /* 0x04 */ u8 needFlags2;
    /* 0x05 */ u8 blockFlags2;
    /* 0x06 */ u8 actions[3]; /* animations per layer (lower, upper, full body), 0xFF: none */
    /* 0x09 */ s8 startFrame[3]; /* per layer; -2: keep the running one, -3: restart at 0 */
    /* 0x0C */ u8 prio; /* lower wins */
    /* 0x0D */ u8 newActive; /* new CASState.active when nonzero */
    /* 0x0E */ u8 newMode;   /* new CASState.mode (with newActive) */
    /* 0x0F */ u8 nextAction; /* requested when the sequence ends */
    /* 0x10 */ void (*onStart)(s16 id, s32 set); /* prototyped: callers pass an s32 id */
    /* 0x14 */ u8 startMsg;
    /* 0x15 */ u8 pad15[3];
} CASSequence; /* size 0x18 */

/* Collision box copied over the gobj's model header while an anim set runs */
typedef struct CASModelData {
    s32 w[8];
} CASModelData;

/* What a CAS action does (0x2C bytes, CAS_NUM_ANIM_SETS per character). */
typedef struct CASAnimSet {
    /* 0x00 */ u32 stateMask; /* request states it may run in (bit per state), 0: any */
    /* 0x04 */ u8 id;         /* the CAS action, passed to the callbacks */
    /* 0x05 */ u8 pad05[3];
    /* 0x08 */ u32 require;   /* CAS flags that must be set */
    /* 0x0C */ s32 forbid;    /* CAS flags that must be clear; -1: flags must equal require */
    /* 0x10 */ u32 setFlags;  /* applied when no sequence action is */
    /* 0x14 */ u32 clearFlags;
    /* 0x18 */ CASSequence *sequences;
    /* 0x1C */ void (*onDone)(); /* (s16 id, s32 set), called if the action asks for it */
    /* 0x20 */ s32 doneMsg;      /* message posted if the action asks for it */
    /* 0x24 */ CASModelData *modelData;
    /* 0x28 */ u8 pad28[2];
    /* 0x2A */ s16 numSequences; /* counted by CASInit */
} CASAnimSet; /* size 0x2C */

#define CAS_NUM_ANIM_SETS 99

/* Animation event callback entry; a list ends with valid == 0. */
typedef struct CASEvent {
    /* 0x00 */ u8 valid;
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ s32 code; /* animation frame/event code */
    /* 0x08 */ void (*fn)(); /* (s16 id, s32 set, s32 index) */
} CASEvent; /* size 0xC */

typedef struct CASDone {
    /* 0x00 */ u8 call; /* run the anim set's onDone */
    /* 0x01 */ u8 post; /* post the anim set's doneMsg */
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ u32 event; /* animation event (high half) that finishes the action */
} CASDone;

/* Per animation flags and event callbacks (gCASAnimInfo[], 0x20 bytes). */
typedef struct CASAction {
    /* 0x00 */ u8 hasEvents;
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ u32 setFlags;
    /* 0x08 */ u32 clearFlags;
    /* 0x0C */ u32 setFlags2;
    /* 0x10 */ u32 clearFlags2;
    /* 0x14 */ CASDone done;
    /* 0x1C */ CASEvent *events;
} CASAction; /* size 0x20 */

/* Per-frame hip offset of an animation. */
typedef struct CASHipMotion {
    s8 x, y, z, pad;
} CASHipMotion;

/* Defined in cas.c */
void CASProcess(void);
CASHipMotion *CASGetHipMotion(s32 id);
void CASInit(s32 id, CASAnimSet *sets, CASAction *actions, s32 maxRequests);
void CASRequestAction(s32 id, s32 action);
void CASReset(s32 id);
void SYSCasInit(void);

#endif /* CAS_H */
