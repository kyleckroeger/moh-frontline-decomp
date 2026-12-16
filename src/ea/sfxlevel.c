// SNDfxlevel: set a sound's send level to an effect bus on every platform voice.
#include "game/SNDSystem.h"

int SNDVOICEI_get(int);
int iSNDpatchkey(int, int*);
void SNDI_calcfxlevel(int, int);
void SNDPLATFORM_setfxlevel(int, int);

extern "C" int SNDfxlevel(int handle, int bus, int level) {
    int voice = SNDVOICEI_get(handle);

    if (voice >= 0) {
        int key = -1;

        while (iSNDpatchkey(voice, &key)) {
            sndgs.voices[key].fxLevel[bus] = level;
            SNDI_calcfxlevel(bus, key);
            SNDPLATFORM_setfxlevel(key, bus);
        }
    }
    return voice;
}
