#ifndef GAME_SNDMIXER_H
#define GAME_SNDMIXER_H

#include "game/SNDFilter.h"

/* The software mixer's state (smixer.c and the smix*.c files). sndmix, sndfx, sndfb, SNDMIXVOICE and MIXFXFILTHEADER are named by the
   symbols, the other types and all members inferred. */
struct UNPACKINITPARAMS;
struct MIXFXFILTHEADER;

enum { MIX_OUTPUTS = 4, MIX_SENDS = 1 };

/* a voice (80 bytes) */
struct SNDMIXVOICE {
    unsigned char state;                    /* 1 ready, 2 playing */
    signed char dirty;                      /* a gain was set */
    unsigned char unknown02[2];
    float dry[MIX_OUTPUTS];                 /* 0x04: the current gains */
    float targetDry[MIX_OUTPUTS];           /* 0x14: the gains as set */
    float wet[MIX_SENDS];                   /* 0x24 */
    float targetWet[MIX_SENDS];             /* 0x28 */
    float last;                             /* 0x2c: the last sample mixed */
    SFILTER* filters;                       /* 0x30: the chain */
    int (*getframe)(void*);                 /* 0x34: from the unpacker, with its stage */
    SFILTER* unpack;                        /* 0x38: the chain's stages */
    TIMESTRETCHSTATE* stretch;
    RSFSTATE* resample;                     /* 0x40 */
    unsigned char unknown44[4];
    LPFRCSTATE* lowpass;                    /* 0x48 */
    HPFSTATE* highpass;                     /* 0x4c */
};

/* what MIX_create gets */
struct SNDMIXOPTS {
    unsigned int rate;
    unsigned char voices;
    unsigned char outputs;
    unsigned char unknown06;
    unsigned char unknown07;                /* not set by the driver */
    void (*stop)(int);
};

struct SNDMIX {
    unsigned int rate;
    unsigned char voiceCount;
    unsigned char outputs;
    unsigned char unknown06;
    unsigned char unknown07;
    void (*stop)(int);                      /* 0x08: called when a voice ends */
    short frameSamples;                     /* 0x0c */
    unsigned char quality;                  /* inferred; 50 or more: the resampler keeps its interpolation function */
    signed char effects[MIX_SENDS];         /* 0x0f: the send's mode; 0 none, 1 a version 10 effect file, 2 the reverb */
    void (*effectInit)(MIXFXFILTHEADER*);   /* 0x10 */
    void (*effect)(int);                    /* 0x14: called before the outputs' filters run */
    void (*unpackInit[33])(void*, UNPACKINITPARAMS*);  /* 0x18: per format, three each: once, looping, from packets */
    int unpackSize[33];                     /* 0x9c */
    void* work[2];                          /* 0x120 */
    float* alignedWork[2];
    void* mix[MIX_OUTPUTS];                 /* 0x130 */
    float* alignedMix[MIX_OUTPUTS];
    float dryTotal[MIX_OUTPUTS];            /* 0x150: what the stopped voices put out last */
    float wetTotal[MIX_SENDS];
    SFILTER* filters[MIX_OUTPUTS];          /* 0x164 */
    SFILTER* effectFilters[MIX_OUTPUTS];
    FT24_32STATE ft[MIX_OUTPUTS];           /* 0x184 */
    SNDMIXVOICE* voices;                    /* 0x1f4 */
    void (*scalemix)(int count, float scale, float* source, float* destination);
    void (*decode16)(int count, short* source, float* destination);  /* 0x1fc */
};

/* the effect send's buffers (the second and third are the reverb's) and the samples since something was last sent to it */
struct SNDFX {
    float samples[3][160];
    int idle;
};

/* a comb filter of the reverb */
struct REVERBSTATE {
    int writepos;                           /* both count down */
    int readpos;
    int length;
    float* buffer;
    float feedback;
    float feedforward;
    float lowpass;
    float lowpasscoef;
    float inputcoef;
};

/* a version 10 effect file's header: big-endian counts per number of output channels, less one */
struct MIXFXFILTHEADER {
    unsigned char unknown00[2];
    unsigned char version;
    unsigned char unknown03[5];
    int filtercount[6];
    int entrycount[6];
};

extern "C" {
extern SNDMIX sndmix;
extern SNDFX sndfx;
}
extern REVERBSTATE sndfb[11];

/* the loaded version 10 effect (smixfx.c) */
extern MIXFXFILTHEADER* pheaderinfo;
extern SFILTER** pfilterlist;
extern SFILTER** phead;                     /* the last stage for each output */
extern unsigned char* plisthead;            /* the filters' records */
extern unsigned char* pconhead;             /* the connections' */
extern int lastoutputchannels;
extern int validstructoutputs;

#endif
