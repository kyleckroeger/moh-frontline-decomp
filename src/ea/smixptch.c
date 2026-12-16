// MIX_setpitch: set a mixer channel's pitch (at most 4.0 in 16.16), creating its resampling stage
// on first use.
#include "game/SNDMixer.h"
#include "game/SNDSystem.h"

void* SNDMEMI_allocz(int);
void SFILTER_rsfinit(RSFSTATE*, int, int);
void SFILTER_rsfsetpitch(RSFSTATE*, int);

extern "C" void MIX_setpitch(int channel, int pitch) {
    SNDMIXVOICE* voice = &sndmix.voices[channel];
    int highquality = 0;

    if (pitch > 0x40000)
        pitch = 0x40000;
    if (!voice->resample) {
        voice->resample = (RSFSTATE*)SNDMEMI_allocz(sizeof(RSFSTATE));
        if (sndmix.unknown0e >= 50)
            highquality = 1;
        voice->resample->restore = 0;
        voice->resample->priority = 160;
        SFILTER_rsfinit(voice->resample, sndgs.highQuality, highquality);
        SFILTER_add(&voice->filters, voice->resample);
    }
    SFILTER_rsfsetpitch(voice->resample, pitch);
}
