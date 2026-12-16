// The amplifier filter.
#include "game/SNDFilter.h"

int SFILTER_amplf(void* filter, int count, void* source, void* destination, int) {
    AMPLFSTATE* state = static_cast<AMPLFSTATE*>(filter);
    if (state->in[0]) {
        int result = state->in[0]->process(state->in[0], count, destination, source, state->port);
        if (result <= 0)
            return result;
    }
    float* in = static_cast<float*>(source);
    float* out = static_cast<float*>(destination);
    for (int i = 0; i < count; i++)
        out[i] = state->gain * in[i];
    return count;
}

int SFILTER_createAMPLF(AMPLFSTATE* state) {
    state->in[0] = 0;
    state->in[1] = 0;
    state->out[0] = 0;
    state->out[1] = 0;
    state->unknown1b = 0;
    state->restore = 0;
    state->process = SFILTER_amplf;
    state->gain = 0.0f;
    return 0;
}

void SFILTER_modifyAMPLF(AMPLFSTATE* state, int* parameters) {
    state->gain = (1.0f / 256.0f) * parameters[0];
}
