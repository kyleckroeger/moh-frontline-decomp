// SNDmastervol: set the master volume and recompute every playing voice.
#include "game/SNDSystem.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
}
void iSNDcalcvol(int);
void SNDPLATFORM_setvol(int);

extern "C" int SNDmastervol(int volume) {
    int i;

    SNDSYS_entercritical();
    sndgs.masterVolume = volume;
    for (i = 0; i < sndgs.voiceCount; i++) {
        SNDVOICEVIEW* entry = &sndgs.voices[i];

        if ((int)entry->state == 1 && entry->handle >= 0) {
            iSNDcalcvol(i);
            SNDPLATFORM_setvol(i);
        }
    }
    SNDSYS_leavecritical();
    return 0;
}
