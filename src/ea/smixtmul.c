// MIX_settimemult: set a mixer channel's time-stretch ratio when it has a time-stretch stage.
#include "game/SNDMixer.h"

void SFILTER_timestretchsetratio(TIMESTRETCHSTATE*, int);

extern "C" void MIX_settimemult(int channel, int ratio) {
    SNDMIXVOICE* voice = &sndmix.voices[channel];
    TIMESTRETCHSTATE* state = voice->stretch;

    if (state)
        SFILTER_timestretchsetratio(state, ratio);
}
