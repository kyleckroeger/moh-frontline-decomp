#ifndef GAME_SNDPACKETPLAYER_H
#define GAME_SNDPACKETPLAYER_H

/* The packet player (spktplay.c), which feeds a voice from packets as they are played. sndpps is named by its symbol, the types and
   members are inferred. */

/* a packet as submitted */
struct SNDPKTSUBMIT {
    int unknown00;
    unsigned int frames : 31;
    unsigned int first : 1;          /* a request's first packet */
    int unknown08;
    void* data[4];                   /* each channel's */
};

/* a packet as queued */
struct SNDPKTPLAYPACKET {
    int sequence;
    int frames : 31;
    int first : 1;
    void* data[4];
};

/* A player. The sequence number, the counts and the indices are volatile: the original rereads them. */
struct SNDPKTPLAYER {
    int handle;                      /* the voice's, or -1 or an error */
    volatile int sequence;
    short read[4];                   /* each channel's next packet */
    volatile short queued[4];
    volatile short maxpackets;
    signed char primary;             /* the channel whose reads release the packets */
    signed char active;
    volatile short released;
    volatile short write;
    unsigned int frames;             /* submitted and not given to the voice */
    unsigned int pending;            /* given to the voice and not played */
    void* memory;
    void (*release)(void*, void*);
    void (*framesdone)(int, int, void*);
    void* data;                      /* the callbacks' */
    unsigned short rate;
    unsigned char channels;
    unsigned char type;
    void* buffers[4];
    SNDPKTPLAYPACKET packets[1];
};

/* a callback put off until SNDPKTPLAYI_flushcallbackdata */
struct SNDPKTCALLBACK {
    unsigned short type;             /* 0: frames done, 1: packet released */
    unsigned short player;
    int data;
};

struct SNDPPSVIEW {
    int count;
    SNDPKTCALLBACK callbacks[96];
    SNDPKTPLAYER* players[32];
};

extern "C" SNDPPSVIEW sndpps;

#endif
