// MIX_sethighpass: set a mixer channel's high-pass cutoff, creating its FIR stage on first use, or
// remove the stage for a cutoff of 0.
#include "game/SNDMixer.h"
#include "game/SNDSystem.h"

void* SNDMEMI_allocz(int);
void SNDMEMI_free(void*);
void SFILTER_createHPFFIR8(HPFSTATE*);
void SFILTER_modifyHPFFIR8(HPFSTATE*, int*);

extern "C" void MIX_sethighpass(int channel, int frequency) {
    SNDMIXVOICE* voice = &sndmix.voices[channel];

    if (frequency > 0) {
        int params[2];

        if (!voice->highpass) {
            voice->highpass = (HPFSTATE*)SNDMEMI_allocz(sizeof(HPFSTATE));
            voice->highpass->restore = 0;
            voice->highpass->priority = 80;
            SFILTER_createHPFFIR8(voice->highpass);
            SFILTER_add(&voice->filters, voice->highpass);
        }
        params[0] = frequency << 8;
        params[1] = sndgs.opts.outputRate << 8;
        SFILTER_modifyHPFFIR8(voice->highpass, params);
    } else if (voice->highpass) {
        SFILTER_remove(&voice->filters, voice->highpass);
        SNDMEMI_free(voice->highpass);
        voice->highpass = 0;
    }
}
