// SNDstopall: stop every voice.
#include "game/SNDSystem.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
int SNDstop(int);
}

extern "C" void SNDstopall(void) {
    int i;

    SNDSYS_entercritical();
    for (i = 0; i < sndgs.voiceCount; i++)
        SNDstop(sndgs.voices[i].handle);
    SNDSYS_leavecritical();
}
