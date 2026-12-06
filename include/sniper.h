#ifndef SNIPER_H
#define SNIPER_H

#include "common.h"
#include "camera.h"

/* gSniperMode: how the player is aiming */
#define SNIPER_MODE_OFF 0
#define SNIPER_MODE_AIM 1         /* first-person aim (guns, grenades) */
#define SNIPER_MODE_SCOPE 2       /* sniper rifle: the scope camera (gSniperCam) */
#define SNIPER_MODE_NIGHTVISION 3 /* nightvision rifle: the game camera, infrared */
#define SNIPER_MODE_SCANNER 4     /* viral scanner */

/* Screen rectangle of the scope view (PsyQ RECT layout); interface.c places it. */
typedef struct SniperView {
    s16 x, y, w, h;
} SniperView;

/* Defined in sniper.c */
extern s32 gSniperBonesHit;
extern s16 gSniperGobjHit;
extern s16 gSniperGobjBoxHit;
extern s32 gSniperMode;
extern struct Camera gSniperCam; /* the scope camera (a common) */
extern SniperView gSniperView;
extern s32 sWindowCount;
extern Gobj *sWindowArray[]; /* losWindowArray of the last sniper line of sight */
void SniperInit(void);
u8 SniperSetMode(u8 on);
void SniperShoot(void);
void SniperUpdate(void);
u8 SniperToggleMode(void);
Camera *SniperGetCam(void);
VECTOR *SniperGetTarget(s32 *outId);
s32 SniperSetupCamera(void);

s32 SniperCamModeInit(Camera *cam);
s32 SniperCamModePreUpdate(Camera *cam);
s32 SniperCamModeUpdate(Camera *cam);
void SniperCheckLOS(GameObjectRuntime *rt);

#endif /* SNIPER_H */
