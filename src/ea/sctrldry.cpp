// SNDCTRL_drylevel: set the dry level on every platform voice of a sound; returns the voice index
// (or the negative error from the lookup).
#include "game/SNDSystem.h"

int SNDVOICEI_get(int);
int iSNDpatchkey(int, int*);
void SNDPLATFORM_setdrylevel(int);

extern "C" int SNDCTRL_drylevel(int handle, int level) {
    int voice = SNDVOICEI_get(handle);

    if (voice >= 0) {
        int key = -1;

        while (iSNDpatchkey(voice, &key)) {
            sndgs.voices[key].dryLevel = level;
            SNDPLATFORM_setdrylevel(key);
        }
    }
    return voice;
}
