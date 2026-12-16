#ifndef GAME_SNDFILTER_H
#define GAME_SNDFILTER_H

/* The software mixer's filter stages (sf*.c, stretch.c, the sup*.c unpackers). Every stage starts with the same 28 bytes and asks its
   input stages for samples through process. The ...STATE types are named by the mangled symbols and so is SFILTER's place in them by the
   C functions (SFILTER_add); the members are inferred. */
struct SFILTER {
    int (*process)(void* filter, int count, void* source, void* destination, int port); /* returns the samples made; 0 or less: none */
    void (*restore)(void* filter);   /* 0x04: frees what the stage holds, or null */
    SFILTER* in[2];                  /* 0x08: in a mixer voice's chain in[0] is the next stage */
    SFILTER* out[2];                 /* 0x10 */
    unsigned short priority;         /* 0x18: a chain runs from its highest to its lowest */
    unsigned char port;              /* 0x1a: which of its input's outputs it takes; handed to the input's process */
    unsigned char unknown1b;         /* cleared by the create functions */
};

extern "C" {
void SFILTER_add(SFILTER** list, SFILTER* filter);
void SFILTER_remove(SFILTER** list, SFILTER* filter);
int SFILTER_connect(SFILTER* source, SFILTER* dest, int output, int input);
}

/* eight-tap symmetric FIR filter (sfir8.c), and the band its coefficients are made for (sfir.c), as fractions of half the rate */
struct SNDFIRSTATE {
    float history[8];
    float coeffs[5];
    float low;
    float high;
};

/* float samples to clamped integers */
struct FT24_32STATE : SFILTER {};

/* copies samples from a buffer */
struct SRCSTATE : SFILTER {
    float* samples;
};

/* one-pole low-pass */
struct LPFRCSTATE : SFILTER {
    float output;
    float feedback;
    float gain;
};

/* FIR low-pass, high-pass and band-pass */
struct LPFSTATE : SFILTER {
    SNDFIRSTATE fir;
};

struct HPFSTATE : SFILTER {
    SNDFIRSTATE fir;
};

struct BPFSTATE : SFILTER {
    SNDFIRSTATE fir;
};

/* two-pole resonator */
struct RESONSTATE : SFILTER {
    int rate;
    float frequency;
    float bandwidth;
    float radius;
    float coefficient1;
    float coefficient2;
    float history[3];
};

/* amplifier */
struct AMPLFSTATE : SFILTER {
    float gain;
};

/* echo: a delay line */
struct ECHOSTATE : SFILTER {
    float* buffer;                   /* aligned, in memory */
    void* memory;
    int position;
    int length;
    float gain;
    float negGain;
};

/* sums its two inputs */
struct MIXERSTATE : SFILTER {
    float* buffer;
    int bufferCount;
};

/* gives its input's samples to two stages */
struct SPLITSTATE : SFILTER {
    float* buffer;
    int bufferCount;
    short replayed;
    short pull;
};

/* resampler (sfrsf.c) */
struct RSFSTATE : SFILTER {
    int pitch;                       /* 16.16 input samples per output sample */
    unsigned int position;           /* 16.16 */
    void (*interpolate)(int, float*, float*, int*, unsigned int*, int, unsigned int);
    short started;
    short lead;
    float history[4];
};

/* time stretch (stretch.c) */
struct TIMESTRETCHSTATE : SFILTER {
    unsigned char* m_actions;        /* the sample's time-stretch data: a byte for each frame */
    int m_packet;                    /* the packet player, or -1 */
    float m_ratio;                   /* 0.5 to 2 */
    float m_error;                   /* the ratio's part not stretched yet */
    int m_framesize;
    int m_available;                 /* the sample's frames not read yet */
    int m_carried;
    int m_pending;
    int m_position;
    float m_carry[510];
    float m_output[1020];
};

#endif
