// MIX_setlowpass: set a mixer channel's low-pass cutoff (a fraction of the sample rate), creating
// its RC filter stage on first use, or remove the stage for a cutoff of 1.0 or more.
#include "game/SNDMixer.h"
#include "game/SNDSystem.h"

void* SNDMEMI_allocz(int);
void SNDMEMI_free(void*);
void SFILTER_createLPFRC(LPFRCSTATE*);
void SFILTER_modifyLPFRC(LPFRCSTATE*, int*);

extern "C" void MIX_setlowpass(int channel, float cutoff) {
    SNDMIXVOICE* voice = &sndmix.voices[channel];

    if (cutoff < 1.0f) {
        int params[3];

        if (!voice->lowpass) {
            voice->lowpass = (LPFRCSTATE*)SNDMEMI_allocz(sizeof(LPFRCSTATE));
            voice->lowpass->restore = 0;
            voice->lowpass->priority = 40;
            SFILTER_createLPFRC(voice->lowpass);
            SFILTER_add(&voice->filters, voice->lowpass);
        }
        params[0] = (int)(cutoff * sndgs.opts.outputRate) << 7;
        params[1] = sndgs.opts.outputRate << 8;
        params[2] = 256;
        SFILTER_modifyLPFRC(voice->lowpass, params);
    } else if (voice->lowpass) {
        SFILTER_remove(&voice->filters, voice->lowpass);
        SNDMEMI_free(voice->lowpass);
        voice->lowpass = 0;
    }
}
