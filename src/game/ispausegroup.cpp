// ispausegroup.cpp: the pause screen group as the screen tool exported it: its screen files
// and PauseScreenInfo; PauseIsScreen selects it.

#include "game/ScreenExport.h"

const char* szscreen_pauseexport[2] = {
    "data\\pausescreen\\DDayIntro.SCR",
    "data\\pausescreen\\PauseScr.SCR",
};

ScreenInfoView PauseScreenInfo = {2, szscreen_pauseexport};

void PauseIsScreen() {
    ScreenInfo = &PauseScreenInfo;
}
