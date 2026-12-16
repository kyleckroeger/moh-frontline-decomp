// The run-time state of EA's sound library: the sound globals `sndgs` (568 bytes, defined by salloc.c), the
// system options inside them, the voice records (128 bytes each, sndgs.voices) and the sound memory pool.
//
// Names: only `sndgs` and the functions come from the original's symbols; the types and members are inferred
// from the code that uses them, and a member no code explains keeps an offset name. Sizes: sndgs from its
// symbol, a voice from the table's stride, the options from the copies in SNDSYS_getopts/SNDSYS_setopts
// (ssysinit.c): the compiler copies a structure member by member, so those copies also give each member's
// width and which members are arrays.
#ifndef GAME_SNDSYSTEM_H
#define GAME_SNDSYSTEM_H

struct SNDBANKSLOT; /* game/SNDBank.h */

/* a voice: one playing channel. A sound with several channels takes several voices; the first one (the group's
   lead) holds the handle, the voice numbers and the settings, the others point back to it. */
struct SNDVOICEVIEW {
    int handle;                    /* 0x00: the sound's handle (its low byte is the lead voice's number), -1 in
                                      the group's other voices */
    short channels[4];             /* 0x04: the voice number of each channel (lead voice) */
    short patch;                   /* 0x0c: the patch number (SNDBANK_play) */
    short bank;                    /* 0x0e: the bank (SNDbankremove stops its voices), -1 for a packet player */
    int length;                    /* 0x10: the sample's length in frames */
    int loopEnd;                   /* 0x14: -1 or 0 when it doesn't loop (SNDtimeremaining) */
    unsigned short azimuth;        /* 0x18: baseAzimuth plus the position set by SND3dpos */
    short elevation;               /* 0x1a */
    unsigned short rate;           /* 0x1c: the sample's rate in Hz */
    unsigned char type;            /* 0x1e: the sample format (7: 16-bit, 18: ADPCM) */
    unsigned char channelCount;    /* 0x1f */
    unsigned short rendermode;     /* 0x20: how it plays (0x200: a DSP voice, 4: the software mixer) */
    unsigned char patchKey;        /* 0x22: shared by the voices one patch started, 0 for a single one */
    unsigned char lastOfPatch;     /* 0x23 */
    short master;                  /* 0x24: the group's lead voice, -1 in the lead itself */
    unsigned char priority;        /* 0x26: 0..100, 101: never stolen */
    unsigned char unknown27;
    unsigned int starttime;        /* 0x28: sndgs.ticks when it was taken or freed */
    int fadeRate;                  /* 0x2c: SNDautovol's fade, 16.16 per tick */
    int fadeTarget;                /* 0x30 */
    int volume;                    /* 0x34: the program volume, 16.16 */
    int envRate;                   /* 0x38: the envelope's step, level (16.16) and ticks left in the stage */
    int envLevel;                  /* 0x3c */
    int envTime;                   /* 0x40 */
    signed char soundVolume;       /* 0x44: the timbre's volume times the velocity */
    signed char outVolume;         /* 0x45: the resulting volume (iSNDcalcvol) */
    unsigned short baseAzimuth;    /* 0x46: the timbre's pan */
    unsigned short azimuths[4];    /* 0x48: each channel's azimuth */
    signed char envStages;         /* 0x50 */
    signed char envStage;          /* 0x51 */
    unsigned char unknown52;       /* the timbre's tag 8; 0 for a packet player; not read */
    signed char dryLevel;          /* 0x53 */
    signed char fxSend;            /* 0x54: the timbre's own send to the effect bus */
    signed char fxLevel[1];        /* 0x55: the level SNDfxlevel sets, per bus */
    short fxVolume[1];             /* 0x56: the resulting send (SNDI_calcfxlevel), per bus */
    signed char pitchWheel;        /* 0x58: 0..127, 64 is the centre */
    unsigned char volLfoLength;    /* 0x59: the volume and pitch oscillators: ticks per cycle and position */
    unsigned char pitchLfoLength;  /* 0x5a */
    unsigned char volLfoPhase;     /* 0x5b */
    unsigned char pitchLfoPhase;   /* 0x5c */
    signed char state;             /* 0x5d: 0 free, 1 playing, 2 finished but its patch still plays */
    unsigned short timeMult;       /* 0x5e: 4096 is 1.0 */
    int* envelope;                 /* 0x60: pairs of (ticks, level) */
    signed char* volumeCurve;      /* 0x64: maps the resulting volume */
    signed char* wheelCurve;       /* 0x68: maps the pitch wheel */
    signed char* volLfo;           /* 0x6c: one cycle of each oscillator */
    signed char* pitchLfo;         /* 0x70 */
    short pitchLfoDepth;           /* 0x74: cents */
    short wheelRange;              /* 0x76: cents */
    short detune;                  /* 0x78: cents */
    unsigned short pitch;          /* 0x7a: the linear pitch (4096 is 1.0); 0 has iSNDcalcpitch work it out */
    unsigned short pitchMult;      /* 0x7c: SNDpitchmult's factor, 4096 is 1.0 */
    unsigned short outPitch;       /* 0x7e: the resulting pitch */
};

/* the part of the system options that the sound system keeps a second copy of as applied (152 bytes; offsets
   in sndgs). Values in brackets are the GameCube's defaults (SNDPLATFORM_outputcaps, SNDSYS_getopts). */
struct SNDSYSOPTS {
    int unknown20;                   /* 0x20: SoundInit sets 512 */
    unsigned int randomSeed;         /* 0x24 */
    unsigned short bankCount;        /* 0x28 (16): entries in sndgs.banks */
    unsigned short outputRate;       /* 0x2a (32000): Hz; the platform always sets 32000 */
    unsigned short unknown2c;
    unsigned char mixVoices;         /* 0x2e (8): voices of the software mixer */
    unsigned char unknown2f;
    unsigned char unknown30;
    unsigned char unknown31;
    unsigned char unknown32;
    unsigned char dspVoices;         /* 0x33 (48): voices the DSP plays; the mixer's voices follow them */
    unsigned char unknown34;         /* 0x34 (10): kept within 1..200 */
    unsigned char unknown35[7];
    unsigned char stealEqual;        /* 0x3c (1): a new voice may steal one of equal priority */
    unsigned char unknown3d;
    unsigned char unknown3e;
    unsigned char unknown3f;         /* SoundInit sets 0 */
    unsigned char unknown40;
    unsigned char unknown41;
    unsigned char unknown42;
    unsigned char unknown43;
    unsigned char unknown44;
    unsigned char unknown45;
    unsigned char useAram;           /* 0x46 (1) */
    unsigned char packetPlayers;     /* 0x47 (8): entries used in sndpps.players; at most 32 */
    unsigned char speakers;          /* 0x48 (2): 1 mono, 2 stereo, 3 surround */
    unsigned char unknown49;
    unsigned char unknown4a;         /* 0x4a (1) */
    unsigned char unknown4b;
    unsigned char unknown4c;         /* 0x4c (90) */
    unsigned char rendermodeCount;   /* 0x4d (2) */
    unsigned char unknown4e;
    unsigned short rendermodes[4];   /* 0x50 (0x220, 0x24): tried in this order for a new sound */
    int unknown58;
    unsigned int aramBase;           /* 0x5c: the ARAM range for samples */
    int aramSize;                    /* 0x60 */
    int unknown64;
    int unknown68;
    int unknown6c;
    int unknown70;
    int unknown74;
    unsigned short azimuths[8][4];   /* 0x78: the speakers' azimuths, a row per speaker count; only the first three
                                        are set. One array of eight rows: as two arrays the structure's copy is
                                        over the size the compiler inlines, and SNDPLATFORM_outputset would call it */
};

/* the platform's limits (32 bytes; values set by SNDPLATFORM_outputcaps) */
struct SNDSYSCAPS {
    unsigned short unknown00;        /* 0x00 (32000) */
    unsigned short unknown02;        /* 0x02 (32000) */
    unsigned char minSpeakers;       /* 0x04 (1) */
    unsigned char maxSpeakers;       /* 0x05 (3) */
    unsigned char maxMixVoices;      /* 0x06 (16) */
    unsigned char unknown07[4];
    unsigned char maxDspVoices;      /* 0x0b (61) */
    unsigned char unknown0c[7];
    unsigned char rendermodeCount;   /* 0x13 (2): inferred from the two below, which are the options' default render modes */
    unsigned short rendermodes[2];   /* 0x14 (0x220, 0x24) */
    int unknown18[2];
};

/* replaceable functions (24 bytes) */
struct SNDSYSHOOKS {
    void* (*memalloc)(int);          /* 0xb8: both set: used instead of the ARAM allocator */
    void (*memfree)(unsigned int);   /* 0xbc */
    int unknownc0;
    void (*abortmsg)(char*);         /* 0xc4 */
    int unknownc8;
    int unknowncc;
};

/* what SNDSYS_getopts hands out and SNDSYS_setopts takes back (208 bytes). That it is three nested records
   shows in the copies: SNDSYS_getopts's copy moves each as a block, SNDSYS_setopts's copies of the options
   and the hooks go member by member. */
struct SNDSYSTEM {
    SNDSYSCAPS caps;                 /* 0x00 */
    SNDSYSOPTS opts;                 /* 0x20 */
    SNDSYSHOOKS hooks;               /* 0xb8 */
};

/* an effect bus */
struct SNDFXBUS {
    short type;
    unsigned char level;
    unsigned char unknown03;
    int param1;
    int param2;
    char unknown0c[8];
};

/* an allocation in the sound memory pool; the table grows down from the pool's end */
struct SNDMEMRECORDVIEW {
    unsigned int offset;
    int size;
};

/* the sound memory pool's header (smemman.c) */
struct SNDMEMPOOLVIEW {
    char* base;
    SNDMEMRECORDVIEW* records;
    int size;
    unsigned int free;
    int lowest;                      /* the least `free` has been */
    int count;                       /* records in use, negative: they are indexed 0, -1, -2, ... */
};

struct SNDGSVIEW : SNDSYSTEM {
    SNDSYSOPTS applied;              /* 0xd0: the options as last applied */
    signed char running;             /* 0x168 */
    signed char masterVolume;        /* 0x169: 0..127 */
    unsigned char unknown16a;
    signed char critical;            /* 0x16b: SNDSYS_entercritical calls without their leave */
    signed char hzclients;           /* 0x16c */
    signed char serverclients;       /* 0x16d */
    signed char userdataclients;     /* 0x16e */
    unsigned char highQuality;       /* 0x16f: passed to the mixer's rate converter */
    short voiceCount;                /* 0x170: entries in voices */
    unsigned char unknown172[2];
    unsigned int ticks;              /* 0x174: 100 Hz */
    void (*hzclient[6])(void);       /* 0x178: called every tick */
    void (*serverclient[6])(void);   /* 0x190: called by SNDSYS_service */
    void (*userdataclient[4])(void*); /* 0x1a8: called with the user data of a patch or a stream */
    void (*aemsRestore)(void);       /* 0x1b8: shutdown hooks, set by the modules that need one */
    void (*unknown1bc)(void);
    void (*unknown1c0)(void);
    int (*removebank)(int);          /* 0x1c4 */
    void (*unknown1c8)(void);
    void (*unknown1cc)(void);
    void (*destroystreams)(void);    /* 0x1d0 */
    SNDVOICEVIEW* voices;            /* 0x1d4 */
    SNDBANKSLOT* banks;              /* 0x1d8 */
    SNDFXBUS reverb[1];              /* 0x1dc: the software mixer's effect bus */
    SNDFXBUS auxbus[1];              /* 0x1f0: the DSP voices' effect bus */
    SNDMEMPOOLVIEW* pool;            /* 0x204 */
    unsigned short pan[4][4];        /* 0x208: each channel's azimuth, a row per channel count */
    void (*premix)(void);            /* 0x228: called by the driver's thread before and after it mixes */
    void (*postmix)(void);           /* 0x22c */
    unsigned char unknown230[8];
};

extern "C" SNDGSVIEW sndgs;

#endif
