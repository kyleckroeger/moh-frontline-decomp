// ispausegroup.cpp: the pause screen group as the screen tool exported it: its screen files
// and PauseScreenInfo; PauseIsScreen selects it.

struct ScreenInfoView { // inferred: the number of screens and their .SCR file names
    int count;
    const char** names;
};

const char* szscreen_pauseexport[2] = {
    "data\\pausescreen\\DDayIntro.SCR",
    "data\\pausescreen\\PauseScr.SCR",
};

ScreenInfoView PauseScreenInfo = {2, szscreen_pauseexport};

extern void* ScreenInfo;

void PauseIsScreen() {
    ScreenInfo = &PauseScreenInfo;
}
