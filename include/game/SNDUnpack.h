#ifndef GAME_SNDUNPACK_H
#define GAME_SNDUNPACK_H

#include "game/SNDFilter.h"

/* The stages that start a mixer voice's chain: they read a sample from memory (once or looping) or from the packet player and make it
   float. The init functions (SFILTER_unpack...init) are registered in sndmix by the sinit*.c files. UNPACKINITPARAMS, UTALKSTATE and the
   SND types are named by the mangled symbols; the UNPACK...STATE names and all members are inferred. */

/* what MIX_playinit hands to an init function */
struct UNPACKINITPARAMS {
    void* data;                      /* the channel's data, in memory */
    int loopdata;                    /* always -1 and not read here; inferred: Rising Sun passes the data that a loop restarts from */
    int channels;
    unsigned int length;             /* frames */
    unsigned int loopstart;          /* frames */
    unsigned int loopend;            /* the last frame of the loop, or -1 */
    int convert;                     /* 0: play silence */
    int voice;                       /* the mixer voice */
    int highQuality;
    int (*getframe)(void*);          /* filled in: the current frame, for samples in memory */
};

/* 16-bit PCM: once, looping, and from packets (supf.c, suplf.c, suppf.c) */
struct UNPACKSTATE : SFILTER {
    short* data;
    unsigned int position;
    unsigned int length;
    int convert;
};

struct UNPACKLOOPSTATE : SFILTER {
    short* data;
    unsigned int position;
    unsigned int loopstart;
    unsigned int loopend;
    int convert;
};

struct UNPACKPSTATE : SFILTER {
    short* packet;
    int packetlength;
    int position;
    int handle;                      /* the packet player */
    unsigned int consumed;           /* frames to give back on the next call */
    unsigned char convert;
    unsigned char channel;
};

/* MicroTalk speech: the decoder (sdecmut.c), and once and from packets (supmutf.c, supmutpf.c) */
struct UTALKSTATE {
    unsigned char* ptr;
    unsigned int bits;
    int count;                       /* bits left in bits */
    int shift;
    float table[64];
    float a[12];
    float b[12];
    float c[324];                    /* history; the pitch lag reads on into samples */
    float samples[432];
};

struct UNPACKMTSTATE : SFILTER {
    unsigned int length;
    unsigned int position;
    int available;                   /* samples decoded and not given out */
    UTALKSTATE utalk;
};

struct UNPACKMTPSTATE : SFILTER {
    unsigned char* packet;
    int packetlength;
    int handle;
    unsigned int consumed;
    unsigned short position;
    unsigned short available;
    UTALKSTATE utalk;
    unsigned char channel;
};

/* EA-XA: the decoder (eaxadecf.cpp), and once, looping and from packets (supxaf.cpp, supxalf.cpp, supxapf.cpp) */
namespace SND {
/* the last two samples, which predict the next */
struct XAFSTATE {
    float previous;
    float previous2;
};

/* a decode request; decodexac writes the state in front of out */
struct MXAPACKETF {
    int count;
    XAFSTATE state;
    unsigned char* in;
    float* out;
};

class CEAXABLKDecf {
public:
    CEAXABLKDecf();
    void* operator new(unsigned long);
    void operator delete(void*);
    int Feed(void*, int, int);
    int Decode(float**, int);
    XAFSTATE GetState();
    void SetState(XAFSTATE*);

    int m_unknown00;
    int m_left;                      /* samples decoded into m_buffer and not given out */
    int m_frames;
    int m_bytes;
    float* m_read;
    float m_history[4];              /* room for decodexac's state, in front of m_buffer */
    float m_buffer[28];
    MXAPACKETF m_packet;
};
}

struct UNPACKXASTATE : SFILTER {
    SND::CEAXABLKDecf* decoder;
    void* data;
    int length;
    int position;
};

struct UNPACKXALOOPSTATE : SFILTER {
    SND::CEAXABLKDecf* decoder;
    void* data;
    int length;
    int position;
    int looped;                      /* loopState is set */
    int started;                     /* the part before the loop was fed */
    int loopstart;
    int loopend;
    SND::XAFSTATE loopState;
};

struct UNPACKXAPACKETSTATE : SFILTER {
    SND::CEAXABLKDecf* decoder;
    void* data;
    int length;
    int position;
    int handle;
    unsigned int consumed;
    unsigned char channel;
};

#endif
