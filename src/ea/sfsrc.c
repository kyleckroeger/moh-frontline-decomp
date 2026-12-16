// The source filter: copies samples from a caller-supplied buffer.
#include "game/SNDFilter.h"

extern "C" void SNDI_memcpy(void*, const void*, int);

int SFILTER_src(void* filter, int count, void*, void* destination, int) {
    SRCSTATE* state = static_cast<SRCSTATE*>(filter);
    SNDI_memcpy(destination, state->samples, count * sizeof(float));
    state->samples += count;
    return count;
}

void SFILTER_initSOURCE(SRCSTATE* state, void* samples) {
    state->process = SFILTER_src;
    state->restore = 0;
    state->samples = static_cast<float*>(samples);
}

int SFILTER_createSOURCE(SRCSTATE* state) {
    state->in[0] = 0;
    state->in[1] = 0;
    state->out[0] = 0;
    state->out[1] = 0;
    state->unknown1b = 0;
    state->samples = 0;
    return 0;
}
