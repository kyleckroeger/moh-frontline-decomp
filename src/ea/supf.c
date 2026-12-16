// Unpacker for 16-bit PCM held in memory.
#include "game/SNDMixer.h"
#include "game/SNDUnpack.h"

extern "C" {
void* memset(void*, int, unsigned long);
}

int SFILTER_unpackfgetframe(void* state) {
    return ((UNPACKSTATE*)state)->position;
}

int SFILTER_unpackf(void* data, int count, void* unused, void* destination, int channels) {
    UNPACKSTATE* state = (UNPACKSTATE*)data;
    float* output = (float*)destination;
    unsigned int position = state->position;

    if (position >= state->length)
        return -1;
    state->position = position + count;
    if (state->position < state->length) {
        if (state->convert)
            sndmix.decode16(count, state->data + position, output);
    } else {
        int remaining = state->length - position;

        if (state->convert)
            sndmix.decode16(remaining, state->data + position, output);
        memset(output + remaining, 0, (count - remaining) * 4);
    }
    return 1;
}

void SFILTER_unpackfinit(void* data, UNPACKINITPARAMS* params) {
    UNPACKSTATE* state = (UNPACKSTATE*)data;

    state->process = SFILTER_unpackf;
    state->data = (short*)params->data;
    state->position = 0;
    state->length = params->length;
    state->convert = params->convert;
    params->getframe = SFILTER_unpackfgetframe;
}
