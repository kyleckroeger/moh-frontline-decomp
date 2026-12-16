// Unpacker for EA-XA compressed audio fed by the packet player, decoding through SND::CEAXABLKDecf:
// SFILTER_unpackxapf decodes into the output, releasing the frames of the previous call and
// fetching the next packet (restarting the decoder from the packet's two-sample header) when the
// current one runs out, padding with silence when none is left.
#include "game/SNDUnpack.h"

int SNDDRV_getmastervoice(int);
void SNDPKTPLAYI_freeframes(int, int, int);
void* SNDPKTPLAYI_get(int, int, int*, int*);
extern "C" void* memset(void*, int, unsigned long);
int SNDPKTPLAYI_voicetopackethandle(int);
int SNDDRV_getsamplechan(int);

int SFILTER_unpackxapf(void* data, int count, void*, void* out, int) {
    UNPACKXAPACKETSTATE* state = (UNPACKXAPACKETSTATE*)data;
    int frames;
    int total = 0;
    float* destination = (float*)out;

    if (state->consumed) {
        SNDPKTPLAYI_freeframes(state->handle, state->channel, state->consumed);
        state->consumed = 0;
    }
    while (count > 0) {
        int decoded = state->decoder->Decode(&destination, count);
        state->position += decoded;
        total += decoded;
        destination += decoded;
        state->consumed += decoded;
        if (decoded < count) {
            count -= decoded;
            state->data = SNDPKTPLAYI_get(state->handle, state->channel, &state->length, &frames);
            if (state->data) {
                SND::XAFSTATE prediction;
                prediction.previous = ((short*)state->data)[0];
                prediction.previous2 = ((short*)state->data)[1];
                state->decoder->SetState(&prediction);
                state->data = (char*)state->data + 4;
                state->position = 0;
                state->decoder->Feed(state->data, state->length * 4, state->length);
            } else {
                if (count > 0 && state->consumed) {
                    memset(destination, 0, count * 4);
                    total += count;
                }
                count = 0;
            }
        } else {
            count -= decoded;
        }
    }
    return total;
}

void SFILTER_unpackxapfrestore(void* data) {
    if (((UNPACKXAPACKETSTATE*)data)->decoder)
        delete ((UNPACKXAPACKETSTATE*)data)->decoder;
}

void SFILTER_unpackxapfinit(void* data, UNPACKINITPARAMS* params) {
    UNPACKXAPACKETSTATE* state = (UNPACKXAPACKETSTATE*)data;

    state->process = SFILTER_unpackxapf;
    state->restore = SFILTER_unpackxapfrestore;
    state->handle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(params->voice));
    state->channel = SNDDRV_getsamplechan(params->voice);
    state->data = 0;
    state->length = params->length;
    state->position = 0;
    state->consumed = 0;
    state->decoder = new SND::CEAXABLKDecf;
}
