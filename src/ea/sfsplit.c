// The splitter filter: on alternate calls it pulls from its input and keeps a copy, then replays
// the copy.
#include "game/SNDFilter.h"

void* SNDMEMI_allocz(int);
void SNDMEMI_free(void*);
extern "C" void SNDI_memcpy(void*, const void*, int);

int SFILTER_splitter(void* filter, int count, void* source, void* destination, int) {
    SPLITSTATE* state = static_cast<SPLITSTATE*>(filter);
    if (state->replayed) {
        state->replayed = 0;
        state->pull = 1;
    }
    int bytes = count * sizeof(float);
    if (state->bufferCount < count) {
        if (state->buffer)
            SNDMEMI_free(state->buffer);
        state->buffer = static_cast<float*>(SNDMEMI_allocz(bytes));
        state->bufferCount = count;
    }
    if (state->pull) {
        int result = state->in[0]->process(state->in[0], count, destination, source, 1);
        if (result <= 0)
            return result;
        SNDI_memcpy(destination, source, bytes);
        SNDI_memcpy(state->buffer, source, bytes);
        state->pull = 0;
    } else {
        SNDI_memcpy(destination, state->buffer, bytes);
        state->replayed = 1;
    }
    return count;
}

void SFILTER_splitrestore(void* filter) {
    SPLITSTATE* state = static_cast<SPLITSTATE*>(filter);
    if (state->buffer)
        SNDMEMI_free(state->buffer);
}

int SFILTER_createSPLIT(SPLITSTATE* state) {
    state->in[0] = 0;
    state->in[1] = 0;
    state->out[0] = 0;
    state->out[1] = 0;
    state->unknown1b = 0;
    state->restore = SFILTER_splitrestore;
    state->process = SFILTER_splitter;
    state->bufferCount = 0;
    state->buffer = 0;
    state->replayed = 0;
    state->pull = 1;
    return 0;
}
