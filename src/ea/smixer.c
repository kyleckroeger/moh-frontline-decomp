// smixer.c: the software mixer. MIX_create takes the mixer's options, allocates the aligned work
// and mix buffers and the voice records and gives every output a float-to-integer stage;
// MIX_destroy frees them. MIX_reset installs the plain mixing and decoding routines. MIX_playinit
// prepares a voice: it picks the unpacker for the sample format and for memory or packets (its
// state goes on the voice's filter chain with priority 240) and adds a time-stretch stage (priority
// 200) when one is given; MIX_play starts it and MIX_stop frees its filters, adding what it last
// put out to the totals that fade out. MIX_audioslice mixes one slice: it fades out those totals
// (MIXI_interpolateto0), clears the mix buffers, runs every playing voice's filter chain into the
// work buffer, adds the result to each output and to the effect send, and runs the outputs' filter
// chains into the caller's buffers. A voice whose gains were set (SNDMIX_setdrygain,
// SNDMIX_setwetgain) first plays a block of 16 samples that moves from the old gains to the new
// ones (SNDMIXI_volramp, MIXI_interpolatemix). SNDI_New and SNDI_Delete are the allocation hooks of
// the coda library. The meaning of the arguments is inferred.
#include "game/SNDMixer.h"
#include "game/SNDSystem.h"
#include "game/SNDUnpack.h"

namespace SND {
void CODASetNew(void* (*)(unsigned long));
void CODASetDelete(void (*)(void*));
}

void* SNDMEMI_allocz(int);
void SNDMEMI_free(void*);
void SFILTER_ft24_32init(FT24_32STATE*);
void SFILTER_timestretchinit(TIMESTRETCHSTATE*, unsigned char*, int);

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
void MIXI_initunpack16(void);
void MIXI_initunpackxa(void);
void MIXI_initunpackmt(void);
void mixc(int, float, float*, float*);
void decode16x87(int, short*, float*);
void* memset(void*, int, unsigned long);

void MIX_reset(void);
void MIX_stop(int);

SNDMIX sndmix;
/* the mixer's entry points, set by SNDSYS_linkmaincpumixer (slinkmix.c) */
void* MIXinitfn;
void* MIXrestorefn;
void* MIXaudioslicefn;
void* MIXplayinitfn;
void* MIXplayfn;
void* MIXstopfn;
void* MIXsetpitchfn;
}

/* fades a 16-sample block out: sample i gets (16 - i) / 17 of the level, which is then 0 */
void MIXI_interpolateto0(float* level, float* buffer) {
    buffer[0] += (16.0f / 17.0f) * *level;
    buffer[1] += (15.0f / 17.0f) * *level;
    buffer[2] += (14.0f / 17.0f) * *level;
    buffer[3] += (13.0f / 17.0f) * *level;
    buffer[4] += (12.0f / 17.0f) * *level;
    buffer[5] += (11.0f / 17.0f) * *level;
    buffer[6] += (10.0f / 17.0f) * *level;
    buffer[7] += (9.0f / 17.0f) * *level;
    buffer[8] += (8.0f / 17.0f) * *level;
    buffer[9] += (7.0f / 17.0f) * *level;
    buffer[10] += (6.0f / 17.0f) * *level;
    buffer[11] += (5.0f / 17.0f) * *level;
    buffer[12] += (4.0f / 17.0f) * *level;
    buffer[13] += (3.0f / 17.0f) * *level;
    buffer[14] += (2.0f / 17.0f) * *level;
    buffer[15] += (1.0f / 17.0f) * *level;
    *level = 0.0f;
}

/* mixes a 16-sample block while the gain moves: sample i gets from + (i + 1) * (to - from) / 17 */
void MIXI_interpolatemix(float from, float to, float* src, float* dst) {
    float step = (1.0f / 17.0f) * (to - from);
    dst[0] += src[0] * (from + step);
    dst[1] += src[1] * (from + 2.0f * step);
    dst[2] += src[2] * (from + 3.0f * step);
    dst[3] += src[3] * (from + 4.0f * step);
    dst[4] += src[4] * (from + 5.0f * step);
    dst[5] += src[5] * (from + 6.0f * step);
    dst[6] += src[6] * (from + 7.0f * step);
    dst[7] += src[7] * (from + 8.0f * step);
    dst[8] += src[8] * (from + 9.0f * step);
    dst[9] += src[9] * (from + 10.0f * step);
    dst[10] += src[10] * (from + 11.0f * step);
    dst[11] += src[11] * (from + 12.0f * step);
    dst[12] += src[12] * (from + 13.0f * step);
    dst[13] += src[13] * (from + 14.0f * step);
    dst[14] += src[14] * (from + 15.0f * step);
    dst[15] += src[15] * (from + 16.0f * step);
}

int SNDMIXI_volramp(SNDMIXVOICE* voice) {
    SNDMIX* m;
    if (voice->filters->process(voice->filters, 16, sndmix.alignedWork[0], sndmix.alignedWork[1], 0) <= 0) {
        voice->wet[0] = voice->targetWet[0];
        m = &sndmix;
        for (int i = 0; i < m->outputs; i++)
            voice->dry[i] = voice->targetDry[i];
        return 0;
    }
    voice->last = sndmix.alignedWork[1][15];
    m = &sndmix;
    if (m->effects[0]) {
        if (voice->wet[0] != voice->targetWet[0]) {
            MIXI_interpolatemix(voice->wet[0], voice->targetWet[0], sndmix.alignedWork[1], sndfx.samples[0]);
            voice->wet[0] = voice->targetWet[0];
        } else if (0.0f != voice->targetWet[0]) {
            m->scalemix(16, voice->targetWet[0], sndmix.alignedWork[1], sndfx.samples[0]);
        }
    }
    for (int i = 0; i < sndmix.outputs; i++) {
        if (voice->dry[i] != voice->targetDry[i]) {
            MIXI_interpolatemix(voice->dry[i], voice->targetDry[i], sndmix.alignedWork[1], m->alignedMix[i]);
            voice->dry[i] = voice->targetDry[i];
        } else if (0.0f != voice->targetDry[i]) {
            m->scalemix(16, voice->targetDry[i], sndmix.alignedWork[1], m->alignedMix[i]);
        }
    }
    return 16;
}

void* SNDI_New(unsigned long size) {
    return SNDMEMI_allocz(size);
}

void SNDI_Delete(void* memory) {
    SNDMEMI_free(memory);
}

extern "C" void MIX_create(SNDMIXOPTS* opts) {
    int i;

    SND::CODASetNew(SNDI_New);
    SND::CODASetDelete(SNDI_Delete);
    sndmix.effects[0] = 0;
    sndmix.rate = opts->rate;
    sndmix.voiceCount = opts->voices;
    sndmix.outputs = opts->outputs;
    sndmix.unknown06 = opts->unknown06;
    sndmix.unknown07 = opts->unknown07;
    sndmix.stop = opts->stop;
    SNDSYS_entercritical();
    for (i = 0; i < 2; i++) {
        sndmix.work[i] = SNDMEMI_allocz(5308);
        sndmix.alignedWork[i] = (float*)sndmix.work[i];
        sndmix.alignedWork[i] += 2;
        while ((unsigned long)sndmix.alignedWork[i] & 63)
            sndmix.alignedWork[i]++;
    }
    for (i = 0; i < sndmix.outputs; i++) {
        sndmix.mix[i] = SNDMEMI_allocz(704);
        sndmix.alignedMix[i] = (float*)sndmix.mix[i];
        while ((unsigned long)sndmix.alignedMix[i] & 63)
            sndmix.alignedMix[i]++;
    }
    if (sndmix.voiceCount) {
        sndmix.voices = (SNDMIXVOICE*)SNDMEMI_allocz(sndmix.voiceCount * sizeof(SNDMIXVOICE));
        memset(sndmix.voices, 0, sndmix.voiceCount * sizeof(SNDMIXVOICE));
    }
    SNDSYS_leavecritical();
    MIXI_initunpack16();
    MIXI_initunpackxa();
    MIXI_initunpackmt();
    MIX_reset();
    for (i = 0; i < sndmix.outputs; i++) {
        sndmix.filters[i] = 0;
        SFILTER_ft24_32init(&sndmix.ft[i]);
        sndmix.ft[i].priority = 0;
        SFILTER_add(&sndmix.filters[i], &sndmix.ft[i]);
        memset(sndmix.alignedMix[i], 0, 640);
    }
}

extern "C" void MIX_destroy(void) {
    int i;

    SNDSYS_entercritical();
    if (sndmix.voices) {
        SNDMEMI_free(sndmix.voices);
        sndmix.voices = 0;
    }
    for (i = 0; i < 2; i++) {
        if (sndmix.work[i]) {
            SNDMEMI_free(sndmix.work[i]);
            sndmix.work[i] = 0;
        }
    }
    for (i = 0; i < sndmix.outputs; i++) {
        if (sndmix.mix[i]) {
            SNDMEMI_free(sndmix.mix[i]);
            sndmix.mix[i] = 0;
        }
    }
    SNDSYS_leavecritical();
}

extern "C" void MIX_reset(void) {
    sndmix.scalemix = mixc;
    sndmix.decode16 = decode16x87;
    sndmix.frameSamples = 320;
}

extern "C" void MIX_playinit(int index, int format, int memory, void* data, int unknown04, unsigned char* stretch,
                             int channels, int length, int loopstart, int loopend, int, int, int port) {
    SNDMIXVOICE* voice = &sndmix.voices[index];
    UNPACKINITPARAMS params;
    int unpack;

    voice->filters = 0;
    voice->unpack = 0;
    voice->resample = 0;
    voice->lowpass = 0;
    voice->highpass = 0;
    voice->stretch = 0;
    params.convert = 1;
    params.getframe = 0;
    unpack = 0;
    if (format == 8)
        unpack = 3;
    else if (format == 7)
        unpack = 3;
    else if (format == 9) {
        params.convert = 0;
        unpack = 0;
    } else if (format == 10)
        unpack = 6;
    else if (format == 4)
        unpack = 9;
    else if (format == 14)
        unpack = 12;
    else if (format == 15)
        unpack = 15;
    else if (format == 16)
        unpack = 18;
    else if (format == 64)
        unpack = 21;
    if (memory == 1) {
        if (loopend > 0)
            unpack += 1;
    } else if (memory == 0) {
        unpack += 2;
    }
    if (sndmix.unpackInit[unpack]) {
        voice->unpack = (SFILTER*)SNDMEMI_allocz(sndmix.unpackSize[unpack]);
        params.data = data;
        params.unknown04 = unknown04;
        params.channels = channels;
        params.length = length;
        params.loopstart = loopstart;
        params.loopend = loopend;
        params.voice = index;
        params.highQuality = sndgs.highQuality;
        voice->unpack->restore = 0;
        voice->unpack->priority = 240;
        voice->unpack->port = port;
        sndmix.unpackInit[unpack](voice->unpack, &params);
        voice->getframe = params.getframe;
        SFILTER_add(&voice->filters, voice->unpack);
    }
    if (stretch) {
        if (memory)
            index = -1;
        voice->stretch = (TIMESTRETCHSTATE*)SNDMEMI_allocz(sizeof(TIMESTRETCHSTATE));
        voice->stretch->restore = 0;
        voice->stretch->priority = 200;
        SFILTER_timestretchinit(voice->stretch, stretch, index);
        SFILTER_add(&voice->filters, voice->stretch);
    }
    voice->state = 1;
}

extern "C" void MIX_play(int index) {
    SNDMIXVOICE* voice = &sndmix.voices[index];
    int i;

    voice->last = 0.0f;
    voice->dirty = 0;
    voice->wet[0] = voice->targetWet[0];
    for (i = 0; i < sndmix.outputs; i++)
        voice->dry[i] = voice->targetDry[i];
    voice->state = 2;
}

extern "C" void MIX_stop(int index) {
    SNDMIXVOICE* voice = &sndmix.voices[index];
    SFILTER* next;
    int i;

    sndmix.wetTotal[0] += voice->wet[0] * voice->last;
    for (i = 0; i < sndmix.outputs; i++)
        sndmix.dryTotal[i] += voice->dry[i] * voice->last;
    do {
        if (voice->filters->restore)
            voice->filters->restore(voice->filters);
        next = voice->filters->in[0];
        SNDMEMI_free(voice->filters);
        voice->filters = next;
    } while (next);
    voice->state = 0;
}

extern "C" void SNDMIX_setdrygain(int voice, int output, float gain) {
    sndmix.voices[voice].targetDry[output] = gain;
    sndmix.voices[voice].dirty = 1;
}

extern "C" void SNDMIX_setwetgain(int voice, int send, float gain) {
    if (sndmix.effects[send] == 2)
        sndmix.voices[voice].targetWet[send] = 1.5f * gain;
    else
        sndmix.voices[voice].targetWet[send] = gain;
    sndmix.voices[voice].dirty = 1;
}

extern "C" void MIX_audioslice(float** out, int samples) {
    SNDMIXVOICE* voice;
    int i;
    int count;
    int ramp;
    int remaining;
    int channel;

    
    /* the original loops over the sends although there is only one */
    for (i = 0; i < 1; i++) {
        if (sndmix.effects[0] && sndmix.wetTotal[i] != 0.0f)
            MIXI_interpolateto0(&sndmix.wetTotal[i], sndfx.samples[0]);
    }
    for (i = 0; i < sndmix.outputs; i++) {
        memset(sndmix.alignedMix[i], 0, samples * 4);
        if (sndmix.dryTotal[i] != 0.0f)
            MIXI_interpolateto0(&sndmix.dryTotal[i], sndmix.alignedMix[i]);
    }
    for (channel = 0; channel < sndmix.voiceCount; channel++) {
        voice = &sndmix.voices[channel];

        if (voice->state != 2)
            continue;
        if (voice->dirty) {
            ramp = SNDMIXI_volramp(voice);
            voice->dirty = 0;
            remaining = samples - ramp;
        } else {
            ramp = 0;
            remaining = samples;
        }
        if (!remaining)
            continue;
        count = voice->filters->process(voice->filters, remaining, sndmix.alignedWork[0], sndmix.alignedWork[1], 0);
        if (count < 0) {
            MIX_stop(channel);
            sndmix.stop(channel);
            continue;
        }
        if (!count)
            continue;
        voice->last = sndmix.alignedWork[1][count - 1];
        for (i = 0; i < sndmix.outputs; i++) {
            if (voice->targetDry[i])
                sndmix.scalemix(count, voice->targetDry[i], sndmix.alignedWork[1], sndmix.alignedMix[i] + ramp);
        }
        for (i = 0; i < 1; i++) {
            if (sndmix.effects[0] && voice->targetWet[i]) {
                sndmix.scalemix(count, voice->targetWet[i], sndmix.alignedWork[1], sndfx.samples[0] + ramp);
                sndfx.idle = 0;
            }
        }
    }
    if (sndmix.effect)
        sndmix.effect(samples);
    for (i = 0; i < sndmix.outputs; i++) {
        if (sndmix.effectFilters[i]) {
            sndmix.effectFilters[i]->process(sndmix.effectFilters[i], samples, sndmix.alignedMix[i], sndmix.alignedWork[0], 0);
            sndmix.filters[i]->process(sndmix.filters[i], samples, sndmix.alignedWork[0], out[i], 0);
        } else {
            sndmix.filters[i]->process(sndmix.filters[i], samples, sndmix.alignedMix[i], out[i], 0);
        }
    }
}
