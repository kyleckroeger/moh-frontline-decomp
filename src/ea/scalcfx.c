// SNDI_calcfxlevel: a voice's send level to an effect bus (bus level times the voice's two per-bus
// levels).
#include "game/SNDSystem.h"

signed char* SNDCTRLI_getfxbus(int, int);

void SNDI_calcfxlevel(int bus, int voice) {
    SNDVOICEVIEW* entry = &sndgs.voices[voice];
    signed char* fx = SNDCTRLI_getfxbus(bus, entry->rendermode);

    entry->fxVolume[bus] = fx[2] * ((&entry->fxSend)[bus] * entry->fxLevel[bus]) >> 6;
}
