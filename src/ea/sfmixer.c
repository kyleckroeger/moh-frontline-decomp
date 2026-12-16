// The mixer filter: sums the output of two input filters.
#include "game/SNDFilter.h"

void* SNDMEMI_allocz(int);
void SNDMEMI_free(void*);

int SFILTER_mixer(void* filter, int count, void* source, void* destination, int) {
    MIXERSTATE* state = static_cast<MIXERSTATE*>(filter);
    if (count > state->bufferCount) {
        if (state->buffer)
            SNDMEMI_free(state->buffer);
        state->bufferCount = count;
        state->buffer = static_cast<float*>(SNDMEMI_allocz(count * sizeof(float)));
    }
    int result = state->in[0]->process(state->in[0], count, source, destination, 1);
    if (result <= 0)
        return result;
    result = state->in[1]->process(state->in[1], count, source, state->buffer, 2);
    if (result <= 0)
        return result;
    float* out = static_cast<float*>(destination);
    for (int i = 0; i < count; i++)
        out[i] = out[i] + state->buffer[i];
    return count;
}

void SFILTER_mixerrestore(void* filter) {
    MIXERSTATE* state = static_cast<MIXERSTATE*>(filter);
    if (state->buffer)
        SNDMEMI_free(state->buffer);
}

int SFILTER_createMIX(MIXERSTATE* state) {
    state->in[0] = 0;
    state->in[1] = 0;
    state->out[0] = 0;
    state->out[1] = 0;
    state->unknown1b = 0;
    state->restore = SFILTER_mixerrestore;
    state->process = SFILTER_mixer;
    state->buffer = 0;
    state->bufferCount = 0;
    return 0;
}
