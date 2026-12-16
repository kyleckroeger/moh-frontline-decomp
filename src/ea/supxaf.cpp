// Unpacker for EA-XA compressed audio in memory, decoding through SND::CEAXABLKDecf (four-byte
// float samples; the tail of a short decode is zero-filled).
#include "game/SNDUnpack.h"

extern "C" void* memset(void*, int, unsigned long);

// Decodes up to count samples into the destination; a short decode is
// zero-filled to count. Returns -1 once every frame has been decoded.
int SFILTER_unpackxaf(void* data, int count, void*, void* destination, int) {
    UNPACKXASTATE* state = (UNPACKXASTATE*)data;
    float* out = (float*)destination;
    int total = 0;
    if (state->position >= state->length) return -1;
    int decoded = state->decoder->Decode(&out, count);
    total += decoded;
    state->position += decoded;
    out += decoded;
    if (decoded < count) {
        count -= decoded;
        memset(out, 0, count * sizeof(float));
        total += count;
    }
    return total;
}

int SFILTER_unpackgetframexaf(void* data) {
    return ((UNPACKXASTATE*)data)->position;
}

void SFILTER_unpackxafrestore(void* data) {
    if (((UNPACKXASTATE*)data)->decoder)
        delete ((UNPACKXASTATE*)data)->decoder;
}

void SFILTER_unpackxafinit(void* data, UNPACKINITPARAMS* params) {
    UNPACKXASTATE* state = (UNPACKXASTATE*)data;

    state->process = SFILTER_unpackxaf;
    state->restore = SFILTER_unpackxafrestore;
    state->data = params->data;
    state->length = params->length;
    state->position = 0;
    state->decoder = new SND::CEAXABLKDecf;
    params->getframe = SFILTER_unpackgetframexaf;
    state->decoder->Feed(state->data, state->length * 4, state->length);
}
