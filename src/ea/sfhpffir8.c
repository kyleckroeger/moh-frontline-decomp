// The high-pass FIR filter.
#include "game/SNDFilter.h"

void SNDI_fir8(SNDFIRSTATE*, int, void*, void*);
void SNDI_fir8init(SNDFIRSTATE*);
void calcFIRCoeffs(SNDFIRSTATE*, int);

int SFILTER_hpfFIR8(void* filter, int count, void* source, void* destination, int) {
    HPFSTATE* state = static_cast<HPFSTATE*>(filter);
    int samples;
    if (state->in[0]) {
        samples = state->in[0]->process(state->in[0], count, destination, source, state->port);
        if (samples <= 0)
            return samples;
    } else {
        samples = count;
    }
    SNDI_fir8(&state->fir, samples, source, destination);
    return samples;
}

int SFILTER_createHPFFIR8(HPFSTATE* state) {
    state->in[0] = 0;
    state->in[1] = 0;
    state->out[0] = 0;
    state->out[1] = 0;
    state->unknown1b = 0;
    state->restore = 0;
    state->process = SFILTER_hpfFIR8;
    SNDI_fir8init(&state->fir);
    return 0;
}

void SFILTER_modifyHPFFIR8(HPFSTATE* state, int* parameters) {
    state->fir.low = (float)(parameters[0] >> 7) / (float)(parameters[1] >> 8);
    calcFIRCoeffs(&state->fir, 3);
}
