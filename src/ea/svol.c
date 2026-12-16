/* SNDvol: sets the volume of every channel playing a voice's patch, skipping the work when a
   channel already has that volume. */
#include "game/SNDSystem.h"

int SNDVOICEI_get(int);
int iSNDpatchkey(int, int*);
void iSNDcalcvol(int);
void SNDPLATFORM_setvol(int);
void SNDPLATFORM_setfxlevel(int, int);

extern "C" int SNDvol(int handle, int volume) {
    SNDVOICEVIEW* chan;
    int key;
    int voice = SNDVOICEI_get(handle);
    if (voice >= 0) {
        key = -1;
        while (iSNDpatchkey(voice, &key)) {
            chan = &sndgs.voices[key];
            chan->fadeRate = 0;
            if (chan->volume == volume << 16)
                return 0;
            chan->volume = volume << 16;
            iSNDcalcvol(key);
            SNDPLATFORM_setvol(key);
            if (chan->fxVolume[0] > 0)
                SNDPLATFORM_setfxlevel(chan->channels[0], 0);
        }
    }
    return voice;
}
