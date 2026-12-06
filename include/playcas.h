#ifndef PLAYCAS_H
#define PLAYCAS_H

#include "common.h"

/* Animation event lists (CASEvent, cas.h) */
struct CASEvent;

/* Defined in playcas.c */
extern u32 gBoxStand[]; /* CASModelData; park2.c still takes it as words */
extern struct CASEvent iCallbackAIM[];
extern struct CASEvent iCallbackCW[];
extern struct CASEvent iCallbackCWLOB[];
extern struct CASEvent iCallbackClimbA[];
extern struct CASEvent iCallbackDeathCamGunshot[];
extern struct CASEvent iCallbackIdle13[];
extern struct CASEvent iCallbackJP1[];
extern struct CASEvent iCallbackKIKDR[];
extern struct CASEvent iCallbackKNLOB[];
extern struct CASEvent iCallbackLAND[];
extern struct CASEvent iCallbackPul4[];
extern struct CASEvent iCallbackPul8[];
extern struct CASEvent iCallbackRN[];
extern struct CASEvent iCallbackRNLOB[];
extern struct CASEvent iCallbackReloadSnd_CW2RLD[];
extern struct CASEvent iCallbackReloadSnd_RN1RLD[];
extern struct CASEvent iCallbackReloadSnd_ST2RLD_RN2RLD_KN2RLD[];
extern struct CASEvent iCallbackReloadSnd_STRLD1B[];
extern struct CASEvent iCallbackReloadSnd_WK1RLD_WK2RLD[];
extern struct CASEvent iCallbackSTLOB[];
extern struct CASEvent iCallbackShimL[];
extern struct CASEvent iCallbackShimR[];
extern struct CASEvent iCallbackSurrender[];
extern struct CASEvent iCallbackWK[];
extern struct CASEvent iCallbackWKLOB[];

#endif /* PLAYCAS_H */
