#ifndef GAME_SNDTYPES_H
#define GAME_SNDTYPES_H

/* The sound library's small records that its files hand to each other. The type names come from the mangled symbols; the members are
   named by their uses (docs: research/notes/shared-headers.md, "SNDTypes.h"). */

struct TAGGEDPATCH;

/* How to play a sound. The comments give SNDplaysetdef's defaults. Multipliers are 4.12 fixed point. */
struct SNDPLAYOPTS {
    signed char volume;              /* 127 */
    signed char pitchWheel;          /* 64, the centre */
    signed char key;                 /* 60: picks a bank patch's timbre, and its pitch */
    signed char velocity;            /* 127: likewise, and its volume */
    unsigned char dryLevel;          /* 127 */
    signed char fxLevel;             /* 127 */
    unsigned short unknown06;        /* not set */
    unsigned short azimuth;          /* 0, in 1/65536 turns */
    short elevation;                 /* 0 */
    unsigned short pitchMult;        /* 4096 */
    unsigned short timeMult;         /* 4096 */
    unsigned short unknown10;        /* 4096 */
    unsigned short unknown12;        /* 0: passed to the driver, which ignores it */
    unsigned short lowpass;          /* 0xffff, off */
    unsigned short highpass;         /* 0, off */
};

/* a sample's format */
struct SNDSAMPLEFORMAT {
    unsigned short rate;
    unsigned char channels;
    unsigned char type;              /* the codec (patch tag 160) */
};

/* How a sample asks to be played: the patch tags that SNDI_patchtohdr reads. SND_attrsetdef sets the defaults. */
struct SNDSAMPLEATTR {
    short detune;
    unsigned char priority;          /* tag 6 */
    unsigned char volume;            /* 127 */
    unsigned char unknown04;         /* 64 */
    unsigned char fxSend;            /* tag 19 */
    signed char wheelRange;          /* tag 10, in semitones */
    unsigned char codecVersion;      /* 2, tag 128; not read here (see SNDIPATCHHEADER) */
    unsigned short rendermode;       /* 0x200, tag 140 */
    unsigned short unknown0a;
    unsigned short azimuths[4];      /* each channel's */
    void* stretch[4];                /* each channel's time-stretch data (stretch.c), allocated (tags 152..155) */
    int stretchSize[4];
    unsigned char* userdata[4];      /* for the user-data clients (tag 20) */
    int userdatasize[4];
};

/* where a sample's data is */
struct SNDSAMPLEDESC {
    unsigned int frames;
    int address[4];
};

/* what a user-data client is called with */
struct SNDUSERDATAINFO {
    int event;                       /* 2: the bank is removed, 3: a stream reaches the data */
    unsigned char* data;
    int size;
    int unknown0c;                   /* not set */
    int handle;                      /* event 3: the stream request */
};

/* a doubly linked list's node, the start of each list's own node type */
struct SNDLINKNODE {
    SNDLINKNODE* next;
    SNDLINKNODE* prev;
};

struct SNDLINKLIST {
    SNDLINKNODE* head;
    SNDLINKNODE* tail;
    int count;
};

/* a tag read from a patch (SNDI_gettag) */
struct SNDTAGINFO {
    unsigned char* p;
    int tag;
    int value;
    unsigned char* data;
    unsigned int length;
};

/* a 64-bit product (iSNDmulu64) */
struct SINT64 {
    unsigned int lo;
    unsigned int hi;
};

#endif
