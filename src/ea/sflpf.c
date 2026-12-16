// The one-pole (RC) low-pass filter.
#include "game/SNDFilter.h"

int SFILTER_lpfRC(void* filter, int count, void* source, void* destination, int) {
    LPFRCSTATE* state = static_cast<LPFRCSTATE*>(filter);
    if (state->in[0]) {
        int result = state->in[0]->process(state->in[0], count, destination, source, state->port);
        if (result <= 0)
            return result;
    }
    float* in = static_cast<float*>(source);
    float* out = static_cast<float*>(destination);
    for (int i = 0; i < count; i++) {
        state->output = state->output * state->feedback + state->gain * in[i];
        out[i] = state->output;
    }
    return count;
}

int SFILTER_createLPFRC(LPFRCSTATE* state) {
    state->in[0] = 0;
    state->in[1] = 0;
    state->out[0] = 0;
    state->out[1] = 0;
    state->unknown1b = 0;
    state->restore = 0;
    state->process = SFILTER_lpfRC;
    state->output = 0.0f;
    return 0;
}

void SFILTER_modifyLPFRC(LPFRCSTATE* state, int* parameters) {
    state->gain = 2.0f * parameters[0] / parameters[1];
    state->feedback = 1.0f - state->gain;
    state->gain = state->gain * ((1.0f / 256.0f) * parameters[2]);
    state->feedback = state->feedback * ((1.0f / 256.0f) * parameters[2]);
}
