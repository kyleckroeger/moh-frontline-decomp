// The band-pass FIR filter.
#include "game/SNDFilter.h"

void SNDI_fir8(SNDFIRSTATE*, int, void*, void*);
void SNDI_fir8init(SNDFIRSTATE*);
void calcFIRCoeffs(SNDFIRSTATE*, int);

int SFILTER_bpfFIR8(void* filter, int count, void* source, void* destination, int) {
    BPFSTATE* state = static_cast<BPFSTATE*>(filter);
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

int SFILTER_createBPFFIR8(BPFSTATE* state) {
    state->in[0] = 0;
    state->in[1] = 0;
    state->out[0] = 0;
    state->out[1] = 0;
    state->unknown1b = 0;
    state->restore = 0;
    state->process = SFILTER_bpfFIR8;
    SNDI_fir8init(&state->fir);
    return 0;
}

void SFILTER_modifyBPFFIR8(BPFSTATE* state, int* parameters) {
    int low = parameters[0] >> 7;
    int high = parameters[1] >> 7;
    int rate = parameters[2] >> 8;
    state->fir.low = (float)low / (float)rate;
    state->fir.high = (float)high / (float)rate;
    calcFIRCoeffs(&state->fir, 4);
}
