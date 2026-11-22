#ifndef PLAYER_H
#define PLAYER_H

#include "common.h"
#include "gobj.h"

/* Defined in player.c */
extern s32 gPlayerNumConsecutiveHits;
extern Gobj *mGrenadeGobj[];
void PlayerConfirmOrders(void);
void PlayerFailMission(void);
void PlayerReinit(void);

#endif /* PLAYER_H */
