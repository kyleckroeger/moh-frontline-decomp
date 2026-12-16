#ifndef GAME_SNDSTREAM_H
#define GAME_SNDSTREAM_H

#include "game/SNDTypes.h"

/* Sound streams (sst.c and the sst*.c files). SNDSTREAMCHANNEL and SNDLINKNODE are named by the mangled symbols; the request's name
   and all the members are inferred. */

/* a queued file, memory block or external stream handle (the original rereads left and hold after comparing them) */
struct SNDSTREAMREQUEST : SNDLINKNODE {
    int request;                     /* 0x08: the file stream's handle for it */
    int handle;                      /* 0x0c: a serial number, and the stream's index in the low byte */
    unsigned int rate;               /* 0x10: bytes per second; 0 until the header is read */
    unsigned int done;               /* 0x14: frames played */
    unsigned int total;              /* 0x18: frames */
    volatile unsigned int left;      /* 0x1c: frames submitted and not played yet */
    volatile int hold;               /* 0x20: milliseconds to buffer before starting; negative holds it */
    unsigned char started;           /* 0x24: a packet was submitted */
};

struct SNDSTREAMCHANNEL {
    int handle;                      /* 0x00: the file stream */
    int voice;                       /* 0x04: the handle of the sound playing it, or -1 */
    volatile int player;             /* 0x08: the packet player */
    volatile int serial;             /* 0x0c: the last request's, in steps of 256 */
    signed char state;               /* 0x10: 0 stopped, 1 playing, 2 waiting for the old format's packets to end */
    signed char external;            /* 0x11: the file stream belongs to the caller */
    unsigned char unknown12[2];
    SNDSAMPLEFORMAT format;          /* 0x14: of the packets being submitted */
    SNDSAMPLEFORMAT newFormat;       /* 0x18: of the last header read */
    SNDSAMPLEATTR attr;              /* 0x1c */
    SNDSAMPLEATTR newAttr;           /* 0x70 */
    SNDPLAYOPTS opts;                /* 0xc4: kept for the next sound that plays the stream */
    unsigned char filter[16];        /* 0xdc: a filter to add to each sound */
    void* filterSet;                 /* 0xec */
    unsigned char unknownf0[4];
    SNDLINKLIST active;              /* 0xf4: requests, the current one first */
    SNDLINKLIST finished;            /* 0x100: free ones */
    SNDSTREAMREQUEST* current;       /* 0x10c: the one being read */
};

/* What SNDSTRM_status and SNDSTRM_requeststatus fill in. The game's CSoundStream passes them on, and its mangled names give the two
   structures' names; the members are inferred. */
struct SSndStreamStatus {
    int m_requests;                  /* requests not finished */
    int m_request;                   /* the current one's handle */
    int m_buffered;                  /* milliseconds */
};

struct SSndStrmRequestStatus {
    int m_state;                     /* 0 nothing read yet, 1 waiting for the one before it, 2 current, 3 finished or unknown */
    int m_played;                    /* milliseconds */
    int m_remaining;                 /* milliseconds */
    int m_buffered;                  /* milliseconds submitted and not played yet */
};

SNDSTREAMCHANNEL* SNDSTRMI_getstreamptr(int stream);
SNDSTREAMREQUEST* SNDSTRMI_getrequestptr(int request);

#endif
