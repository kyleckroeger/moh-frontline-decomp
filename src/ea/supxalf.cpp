// Looping unpacker for EA-XA compressed audio in memory, decoding through SND::CEAXABLKDecf:
// SFILTER_unpackxalf feeds the data up to the loop start once, decodes into the output and at the
// end of the data refeeds from the loop start's block, restoring the prediction state saved the
// first time (and discarding the samples before the loop start).
#include "game/SNDUnpack.h"

int SFILTER_unpackxalf(void* data, int count, void*, void* out, int) {
    UNPACKXALOOPSTATE* state = (UNPACKXALOOPSTATE*)data;
    float* destination = (float*)out;
    int skip;
    int total = 0;
    // The samples before the loop start, decoded and dropped. SND::decodexac stores its two history samples just
    // before its output, so a buffer for the decoder needs room for them in front. Nothing is stored there for the
    // 27 samples or fewer decoded here: that rest goes through the decoder's own buffer.
    float discard[2 + 28];
    SND::XAFSTATE saved;

    if (!state->started) {
        int start = state->loopstart / 28 * 28;
        state->decoder->Feed(state->data, start * 4, start);
        state->started = 1;
    }
    while (count) {
        int decoded = state->decoder->Decode(&destination, count);
        total += decoded;
        destination += decoded;
        state->position += decoded;
        if (decoded < count) {
            int length;
            count -= decoded;
            skip = state->loopstart % 28;
            length = state->loopend - (state->loopstart - skip) + 1;
            state->position = state->loopstart - skip;
            state->decoder->Feed((char*)state->data + state->position / 28 * 15, length * 4, length);
            if (!state->looped) {
                saved = state->decoder->GetState();
                state->loopState.previous = saved.previous;
                state->loopState.previous2 = saved.previous2;
                decoded = state->decoder->Decode(&destination, count);
                total += decoded;
                count -= decoded;
                destination += decoded;
                state->position += decoded;
                state->looped = 1;
            } else {
                float* skipped;
                saved.previous = state->loopState.previous;
                saved.previous2 = state->loopState.previous2;
                state->decoder->SetState(&saved);
                skipped = &discard[2];
                state->position += state->decoder->Decode(&skipped, skip);
            }
        } else {
            count -= decoded;
        }
    }
    return total;
}

int SFILTER_unpackgetframexalf(void* data) {
    return ((UNPACKXALOOPSTATE*)data)->position;
}

void SFILTER_unpackxalfrestore(void* data) {
    if (((UNPACKXALOOPSTATE*)data)->decoder)
        delete ((UNPACKXALOOPSTATE*)data)->decoder;
}

void SFILTER_unpackxalfinit(void* data, UNPACKINITPARAMS* params) {
    UNPACKXALOOPSTATE* state = (UNPACKXALOOPSTATE*)data;

    state->process = SFILTER_unpackxalf;
    state->restore = SFILTER_unpackxalfrestore;
    state->data = params->data;
    state->length = params->length;
    state->position = 0;
    state->looped = 0;
    state->started = 0;
    state->loopstart = params->loopstart;
    state->loopend = params->loopend;
    state->decoder = new SND::CEAXABLKDecf;
    params->getframe = SFILTER_unpackgetframexalf;
}
