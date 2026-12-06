#ifndef PLAYCAS_H
#define PLAYCAS_H

#include "common.h"
#include "cas.h"

/* Defined in playcas.c */
extern EGSBox gBoxStand;
extern CASEvent iCallbackAIM[];
extern CASEvent iCallbackCW[];
extern CASEvent iCallbackCWLOB[];
extern CASEvent iCallbackClimbA[];
extern CASEvent iCallbackDeathCamGunshot[];
extern CASEvent iCallbackIdle13[];
extern CASEvent iCallbackJP1[];
extern CASEvent iCallbackKIKDR[];
extern CASEvent iCallbackKNLOB[];
extern CASEvent iCallbackLAND[];
extern CASEvent iCallbackPul4[];
extern CASEvent iCallbackPul8[];
extern CASEvent iCallbackRN[];
extern CASEvent iCallbackRNLOB[];
extern CASEvent iCallbackReloadSnd_CW2RLD[];
extern CASEvent iCallbackReloadSnd_RN1RLD[];
extern CASEvent iCallbackReloadSnd_ST2RLD_RN2RLD_KN2RLD[];
extern CASEvent iCallbackReloadSnd_STRLD1B[];
extern CASEvent iCallbackReloadSnd_WK1RLD_WK2RLD[];
extern CASEvent iCallbackSTLOB[];
extern CASEvent iCallbackShimL[];
extern CASEvent iCallbackShimR[];
extern CASEvent iCallbackSurrender[];
extern CASEvent iCallbackWK[];
extern CASEvent iCallbackWKLOB[];
void PlayerCASInit(Gobj *gobj, s32 mode);

void NPCActionDoneCAS(s16 id, s32 action);

#endif /* PLAYCAS_H */
