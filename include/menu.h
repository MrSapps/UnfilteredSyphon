#ifndef MENU_H
#define MENU_H

#include "common.h"
#include "egstex.h"

/* One menu line: a label plus (count - 1) option strings, each with its text id */
typedef struct MenuItem {
    /* 0x00 */ s32 count;
    /* 0x04 */ char **strings;
    /* 0x08 */ u16 *textIds;
} MenuItem; /* size 0xC */

/* Defined in menu.c */
void MenuExecute(void);

s32 MapLocateSubway(s32 map, VECTOR *pos, u32 *xy);
s32 MapLocatePark(s32 map, VECTOR *pos, u32 *xy);
s32 MapLocateMuseum(s32 map, VECTOR *pos, u32 *xy);
s32 MapLocateMuseum2(s32 map, VECTOR *pos, u32 *xy);
s32 MapLocateBaseExt(s32 map, VECTOR *pos, u32 *xy);
s32 MapLocateChurch(s32 map, VECTOR *pos, u32 *xy);
s32 MapLocateChurch2(s32 map, VECTOR *pos, u32 *xy);
s32 MapLocateWhouse(s32 map, VECTOR *pos, u32 *xy);
s32 MapLocateInWhouse(s32 map, VECTOR *pos, u32 *xy);
s32 MapLocateSilo(s32 map, VECTOR *pos, u32 *xy);
void MenuMapPulseMarkers(void);
void MenuSetHelp(s32 help);
void MenuSetHighlight(s32 x, s32 y, s32 w, s32 h);
void MenuSwitch(s32 menu);
void MenuPush(s32 menu);
void MenuPop(void);
void MenuQuitGame(void);
void MenuRestartCheckpoint(void);
void MenuRestartMission(void);
void MenuDialog(char *msg, u32 type, s32 cursor, void (*done)());
void MenuMainSelect(void);
void MenuBriefingSelect(void);
void MenuCheatsSelect(void);
void MenuOptionsSelect(void);
void MenuLevelsSelect(void);
void MenuSettingsSelect(void);
void MenuWeaponEquip(s32 accepted);
void MenuWeaponsSelect(void);
void MenuDialogSelect(void);
void MenuGammaSelect(void);
void MenuCenteringSelect(void);
void MenuListMove(s32 cursor);
void MenuMainMove(s32 cursor);
void MenuObjectivesMove(s32 cursor);
void MenuBriefingPage(s32 page);
void MenuDialogMove(s32 cursor);
void MenuMapMove(s32 cursor);
void MenuGammaMove(s32 cursor);
void MenuCenteringMove(s32 cursor);
void MenuWeaponsMove(s32 cursor);
void MenuSettingsLeave(void);
void MenuMapLeave(void);
void MenuGammaLeave(void);
void MenuCenteringLeave(void);
s32 MenuCheatFlags(void);
void MenuCheatsMove(s32 cursor);
s32 MenuCheatOn(void);
s32 MenuCheatOff(void);
void MenuSettingsMove(s32 cursor);
void MenuSoundTestDone(); /* display interrupt callback; also called with an argument */
void MenuSfxTest(void);
void MenuMusicTest(void);
void MenuVoiceTest(void);
void MenuVolumeAdjust(s32 delta);
s32 MenuSettingsChange(s32 delta);
void MenuControllerMove(s32 cursor);
u32 MenuControllerPreset(void);
s32 MenuControllerChanged(void);
void MenuControllerInput(u16 pressed);
void MenuInput(void);
void MenuWeaponStreamDone(u32 tag);
void MenuWeaponsBuild(void);
void MenuMapBuild(void);
void MenuObjectivesBuild(void);
void MenuParametersBuild(void);
void MenuBriefingBuild(void);
void MenuCenteringBuild(void);
void MenuCheatsBuilt(void);
void MenuSettingsBuilt(void);
void MenuLevelsBuild(void);
void MenuControllerBuilt(void);
void MenuGammaBuilt(void);
void MenuHighlightUpdate(void);
void MenuOpen(void);
void MenuReset(void);
void MenuClose(void);
void MenuBuild(void);

struct MenuBox; /* menu.c */
void MenuSetToggleColors(MenuItem *item, s32 on, s32 enabled);
void MenuSliderBuild(struct MenuBox *box, s32 y, s32 width, s32 value);
void MenuSliderSelect(struct MenuBox *box, s32 selected);
void MenuSliderSetValue(struct MenuBox *box, s32 value);
void MenuSliderRemove(struct MenuBox *box);
void MenuSaveClut(EGSTexture *tex);

#endif /* MENU_H */
