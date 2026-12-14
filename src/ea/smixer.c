// smixer.c: the software mixer.
//
// MIX_create takes the mixer's options, allocates the aligned work and mix buffers and the voice records and gives
// every output a float-to-integer stage; MIX_destroy frees them. MIX_reset installs the plain mixing and decoding
// routines. MIX_playinit prepares a voice: it picks the unpacker for the sample format and the mode (its state goes on
// the voice's filter chain with priority 240) and adds a time-stretch stage (priority 200) when one is given; MIX_play
// starts it and MIX_stop frees its filters, adding what it last put out to the totals that fade out.
// MIX_audioslice mixes one slice: it fades out those totals (MIXI_interpolateto0), clears the mix buffers, runs every
// playing voice's filter chain into the work buffer, adds the result to each output and to the effect send, and runs the
// outputs' filter chains into the caller's buffers. A voice whose gains were set (SNDMIX_setdrygain, SNDMIX_setwetgain)
// first plays a block of 16 samples that moves from the old gains to the new ones (SNDMIXI_volramp,
// MIXI_interpolatemix). SNDI_New and SNDI_Delete are the allocation hooks of the coda library.
//
// The functions, the globals, SNDMIXVOICE and FT24_32STATE are named by the symbols. The other types, all members and
// the meaning of the arguments are inferred.

enum { MIX_OUTPUTS = 4, MIX_SENDS = 1 };

struct FT24_32STATE;
struct TIMESTRETCHSTATE;

/* inferred: the parameters handed to an unpacker's init function */
struct SNDUNPACKPARAMS {
    int value00;
    int value04;
    int value08;
    int value0c;
    int value10;
    int value14;
    int value18;
    int channel;
    int value20;
    int result;
};

/* inferred: the header of a filter stage (sfilter.c), which a filter's own state follows */
struct SFILTER {
    int (*process)(SFILTER*, int, void*, void*, int);
    void (*release)(SFILTER*);
    SFILTER* next;
    unsigned char unknown0c[12];
    unsigned short priority;
    unsigned char value1a;
};

/* a float-to-integer stage (named by SFILTER_ft24_32init's symbol) */
struct FT24_32STATE : SFILTER {};

/* a voice (80 bytes) */
struct SNDMIXVOICE {
    unsigned char state;                    // 1 ready, 2 playing
    signed char dirty;                      // a gain was set
    unsigned char unknown02[2];
    float dry[MIX_OUTPUTS];                 // +0x04 the current gains
    float targetDry[MIX_OUTPUTS];           // +0x14 the gains as set
    float wet[MIX_SENDS];                   // +0x24
    float targetWet[MIX_SENDS];             // +0x28
    float last;                             // +0x2c the last sample mixed
    SFILTER* filters;                       // +0x30
    int value34;
    SFILTER* unpack;                        // +0x38
    SFILTER* stretch;
    int value40;
    unsigned char unknown44[4];
    int value48;
    int value4c;
};

/* inferred: the creation options */
struct SNDMIXOPTS {
    unsigned int value00;
    unsigned char voices;
    unsigned char outputs;
    unsigned char value06;
    unsigned char value07;
    void (*stop)(int);
};

/* inferred: the mixer's state */
struct SNDMIX {
    unsigned int value00;
    unsigned char voiceCount;
    unsigned char outputs;
    unsigned char value06;
    unsigned char value07;
    void (*stop)(int);                      // +0x08 called when a voice ends
    short frameSamples;                     // +0x0c
    unsigned char unknown0e;
    signed char effects[MIX_SENDS];         // +0x0f the send's mode; 0: none
    unsigned char unknown10[4];
    void (*post)(int);                      // +0x14 called before the outputs' filters run
    void (*unpackInit[33])(SFILTER*, SNDUNPACKPARAMS*);  // +0x18
    int unpackSize[33];                     // +0x9c
    void* work[2];                          // +0x120
    float* alignedWork[2];
    void* mix[MIX_OUTPUTS];                 // +0x130
    float* alignedMix[MIX_OUTPUTS];
    float dryTotal[MIX_OUTPUTS];            // +0x150 what the stopped voices put out last
    float wetTotal[MIX_SENDS];
    SFILTER* filters[MIX_OUTPUTS];          // +0x164
    SFILTER* effectFilters[MIX_OUTPUTS];
    FT24_32STATE ft[MIX_OUTPUTS];           // +0x184
    SNDMIXVOICE* voices;                    // +0x1f4
    void (*scalemix)(int, float*, float*, float);
    void (*decode16)(void);                 // +0x1fc
};

/* inferred: the effect send's buffer and its idle counter (smixfx.c) */
struct SNDFX {
    float samples[480];
    int idle;
};

/* inferred: the sound system's globals, as far as they are used here */
struct SNDGSVIEW {
    unsigned char unknown000[367];
    unsigned char value16f;
};

namespace SND {
void CODASetNew(void* (*)(unsigned long));
void CODASetDelete(void (*)(void*));
}

void* SNDMEMI_allocz(int);
void SNDMEMI_free(void*);
void SFILTER_ft24_32init(FT24_32STATE*);
void SFILTER_timestretchinit(TIMESTRETCHSTATE*, unsigned char*, int);

extern "C" {
extern SNDGSVIEW sndgs;
extern SNDFX sndfx;
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
void MIXI_initunpack16(void);
void MIXI_initunpackxa(void);
void MIXI_initunpackmt(void);
void SFILTER_add(SFILTER**, SFILTER*);
void mixc(int, float*, float*, float);
void decode16x87(void);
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
            MIXI_interpolatemix(voice->wet[0], voice->targetWet[0], sndmix.alignedWork[1], sndfx.samples);
            voice->wet[0] = voice->targetWet[0];
        } else if (0.0f != voice->targetWet[0]) {
            m->scalemix(16, sndmix.alignedWork[1], sndfx.samples, voice->targetWet[0]);
        }
    }
    for (int i = 0; i < sndmix.outputs; i++) {
        if (voice->dry[i] != voice->targetDry[i]) {
            MIXI_interpolatemix(voice->dry[i], voice->targetDry[i], sndmix.alignedWork[1], m->alignedMix[i]);
            voice->dry[i] = voice->targetDry[i];
        } else if (0.0f != voice->targetDry[i]) {
            m->scalemix(16, sndmix.alignedWork[1], m->alignedMix[i], voice->targetDry[i]);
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
    sndmix.value00 = opts->value00;
    sndmix.voiceCount = opts->voices;
    sndmix.outputs = opts->outputs;
    sndmix.value06 = opts->value06;
    sndmix.value07 = opts->value07;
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

extern "C" void MIX_playinit(int index, int format, int mode, int value3, int value4, unsigned char* stretch,
                             int value6, int value7, int value8, int value9, int, int, int value12) {
    SNDMIXVOICE* voice = &sndmix.voices[index];
    SNDUNPACKPARAMS params;
    int unpack;

    voice->filters = 0;
    voice->unpack = 0;
    voice->value40 = 0;
    voice->value48 = 0;
    voice->value4c = 0;
    voice->stretch = 0;
    params.value18 = 1;
    params.result = 0;
    unpack = 0;
    if (format == 8)
        unpack = 3;
    else if (format == 7)
        unpack = 3;
    else if (format == 9) {
        params.value18 = 0;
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
    if (mode == 1) {
        if (value9 > 0)
            unpack += 1;
    } else if (mode == 0) {
        unpack += 2;
    }
    if (sndmix.unpackInit[unpack]) {
        voice->unpack = (SFILTER*)SNDMEMI_allocz(sndmix.unpackSize[unpack]);
        params.value00 = value3;
        params.value04 = value4;
        params.value08 = value6;
        params.value0c = value7;
        params.value10 = value8;
        params.value14 = value9;
        params.channel = index;
        params.value20 = sndgs.value16f;
        voice->unpack->release = 0;
        voice->unpack->priority = 240;
        voice->unpack->value1a = value12;
        sndmix.unpackInit[unpack](voice->unpack, &params);
        voice->value34 = params.result;
        SFILTER_add(&voice->filters, voice->unpack);
    }
    if (stretch) {
        if (mode)
            index = -1;
        voice->stretch = (SFILTER*)SNDMEMI_allocz(6184);
        voice->stretch->release = 0;
        voice->stretch->priority = 200;
        SFILTER_timestretchinit((TIMESTRETCHSTATE*)voice->stretch, stretch, index);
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
        if (voice->filters->release)
            voice->filters->release(voice->filters);
        next = voice->filters->next;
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
            MIXI_interpolateto0(&sndmix.wetTotal[i], sndfx.samples);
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
                sndmix.scalemix(count, sndmix.alignedWork[1], sndmix.alignedMix[i] + ramp, voice->targetDry[i]);
        }
        for (i = 0; i < 1; i++) {
            if (sndmix.effects[0] && voice->targetWet[i]) {
                sndmix.scalemix(count, sndmix.alignedWork[1], sndfx.samples + ramp, voice->targetWet[i]);
                sndfx.idle = 0;
            }
        }
    }
    if (sndmix.post)
        sndmix.post(samples);
    for (i = 0; i < sndmix.outputs; i++) {
        if (sndmix.effectFilters[i]) {
            sndmix.effectFilters[i]->process(sndmix.effectFilters[i], samples, sndmix.alignedMix[i], sndmix.alignedWork[0], 0);
            sndmix.filters[i]->process(sndmix.filters[i], samples, sndmix.alignedWork[0], out[i], 0);
        } else {
            sndmix.filters[i]->process(sndmix.filters[i], samples, sndmix.alignedMix[i], out[i], 0);
        }
    }
}
