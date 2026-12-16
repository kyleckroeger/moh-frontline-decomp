#ifndef GAME_SNDDRIVER_H
#define GAME_SNDDRIVER_H

/* The GameCube sound driver's state (snddrv.c, and sdfx.c's effects). snddrv, SNDDRVPKTCHAN and _AXVPB are named by the symbols, the
   other types and all members inferred. */
#define GAME_SDK_NO_LIBC
#include "game/GameAddr.h"
#include <dolphin/os.h>
#include <dolphin/arq.h>
#include <dolphin/ax.h>

/* a driver voice: the first dspVoices play on AX, the rest on the software mixer */
struct SNDDRVVOICE {
    short levels[4];                 /* 0x00: the volume on each output */
    int start;                       /* 0x08: the sample's address in ARAM, or -1 */
    signed char player;              /* 0x0c: the packet player, or -1 */
    unsigned char unknown0d[2];
    unsigned char freeing;           /* 0x0f: axvoice is to be freed at the next 100 Hz tick */
    unsigned char unknown10[4];
    volatile unsigned char playing;  /* 0x14 */
    unsigned char idle;              /* 0x15: it has no AX voice */
    unsigned char unknown16[22];
    _AXVPB* axvoice;                 /* 0x2c */
};

/* a packet player's AX streaming: two 1536-byte halves per channel in ARAM, refilled from the staging areas as playback passes */
struct SNDDRVPKTCHAN {
    unsigned char buffer[4800];
    unsigned char* staging[3];       /* 0x12c0: 32-byte aligned, in buffer */
    signed char voice;               /* 0x12cc: or -1 */
    unsigned char half;              /* 0x12cd: the half being refilled */
    signed char delay;               /* 0x12ce: driver updates until the AX voices start */
    unsigned char unknown12cf;
    unsigned int dsp[3];             /* 0x12d0: each channel's buffer in ARAM */
    unsigned int middle;             /* 0x12dc: the address where the second half starts */
    short frames[2];                 /* 0x12e0: frames from packets in each half */
    unsigned char unknown12e4[4];
    char* packet[3];                 /* 0x12e8: each channel's current packet */
    int size;                        /* 0x12f4: bytes */
    int offset;                      /* 0x12f8 */
};

/* a transfer to ARAM (64 bytes) */
struct SNDDRVDMA {
    volatile int id;                 /* -1: free */
    ARQRequest request;
    int priority;
    GameAddr source;
    GameAddr dest;
    int length;
    unsigned int time;               /* in ticks */
    unsigned char unknown38[8];
};

struct SNDDRVVIEW {
    SNDDRVVOICE voices[77];
    unsigned long silence;           /* 0xe70: 1280 bytes of silence in ARAM: its address, */
    unsigned long silencePcm;        /* 0xe74: in 16-bit samples, */
    unsigned long silenceAdpcm;      /* 0xe78: and in ADPCM nibbles */
    void (*setfx)(int bus);          /* 0xe7c: installed with the first effect (sdfx.c) */
    unsigned char unknown0e80[4];
    SNDDRVPKTCHAN* packets[8];       /* 0xe84 */
    unsigned char unknown0ea4[0xf20 - 0xea4];
    unsigned char buffer[0x1540 - 0xf20];
    unsigned char* silencebuffer;    /* 0x1540: 32-byte aligned, in buffer */
    unsigned char unknown1544[4];
    OSThread thread;                 /* 0x1548 */
    OSThreadQueue threadqueue;
    unsigned char stack[0x8000];
    int lastdma;                     /* 0x9860: the last transfer finished */
    int nextdma;                     /* 0x9864 */
    unsigned char unknown9868[0x98a8 - 0x9868];
    SNDDRVDMA dma[64];               /* 0x98a8 */
    OSMutex mutex;                   /* 0xa8a8 */
    unsigned char unknowna8c0[0xaac0 - 0xa8c0];
    signed char mixerinited;         /* 0xaac0 */
    unsigned char freeingvoices;     /* 0xaac1: voices with freeing set */
    unsigned char unknownaac2[6];
    void* mixalloc[4];               /* 0xaac8 */
    void* mixbuffer[3];              /* 0xaad8: 32-byte aligned, in mixalloc */
    unsigned char unknownaae4[0xab20 - 0xaae4];
};

extern SNDDRVVIEW snddrv;

#endif
