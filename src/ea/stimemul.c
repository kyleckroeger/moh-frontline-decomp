// SNDCTRL_timemult: set the time multiplier on every platform voice of a sound.
#include "game/SNDSystem.h"

int SNDVOICEI_get(int);
int iSNDpatchkey(int, int*);
void SNDPLATFORM_timemult(int, int);

extern "C" int SNDCTRL_timemult(int handle, int multiplier) {
    int voice = SNDVOICEI_get(handle);

    if (voice >= 0) {
        int key = -1;

        while (iSNDpatchkey(voice, &key)) {
            sndgs.voices[key].timeMult = multiplier;
            SNDPLATFORM_timemult(key, multiplier);
        }
    }
    return 0;
}
