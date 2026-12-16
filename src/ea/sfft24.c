// Converts float samples to integers clamped to +/-32767.
#include "game/SNDFilter.h"

int SFILTER_ft24_32(void*, int count, void* source, void* destination, int) {
    float* in = static_cast<float*>(source);
    int* out = static_cast<int*>(destination);
    for (int i = 0; i < count; i++) {
        int value = (int)*in;
        if (value < -32767)
            value = -32767;
        else if (value > 32767)
            value = 32767;
        *out = value;
        in++;
        out++;
    }
    return count;
}

void SFILTER_ft24_32init(FT24_32STATE* state) {
    state->process = SFILTER_ft24_32;
    state->restore = 0;
}
