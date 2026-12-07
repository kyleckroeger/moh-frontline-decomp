// AEMS module banks (EA's sound library: a module bank file, loaded by the game and installed by
// SNDAEMSI_addmodulebank, saemsamb.c / saemsmbf.c; relocated by SNDAEMSI_resolvemodulebank, saems.c):
// the bank header, the records it points at and the player definitions, as the files read them
// (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc; nothing swaps it.
//
// Stored offsets: `modules` and `globalLinks` are file offsets made pointers by the resolver;
// `info` is allocated at load (SNDMEMI_allocz) and its address stored in the file's 32-bit slot;
// `streams` (version 5+) is relocated too. A player definition's `bank` (kind 4) is filled in
// at load with the bank's address. The patch and MIDI sound banks stay offsets used on the fly.
//
// Names: MODULEBANK from the mangled symbols; the fields and the *VIEW records are inferred.
#ifndef GAME_AEMSMODULEBANK_H
#define GAME_AEMSMODULEBANK_H

#include "game/GamePtr32.h"

/* inferred: a loaded bank's sound bank handles, then the stream file name and the offset of the
   bank's streams in it (SNDAEMSI_resolvemodulebank's arguments; saemsstr queues them) */
struct AEMSBANKINFOVIEW {
    int soundBank;
    int soundBank2;
    char* name;
    int user;
};

/* inferred: a stream definition in a module bank (id, priority, flags, start and loop offsets in
   the stream file, from the info record's `user`) */
struct AEMSSTREAMDEFVIEW {
    unsigned short id;
    unsigned char priority;
    unsigned char flags;
    int start;
    int loop;
};

/* inferred: a global link (cleared, then an offset made a pointer) */
struct AEMSGLOBALLINKVIEW {
    int value;
    unsigned char unknown04[4];
    int target;
};

struct MODULEBANK {
    unsigned char unknown00[2];
    unsigned char version;                     // +0x02
    unsigned char unknown03;
    int size;                                  // +0x04 (saemsamb, saemsmbf)
    unsigned char unknown08[4];
    int moduleCount;                           // +0x0c
    GAME_PTR32(char) modules;                  // +0x10
    unsigned short id;                         // +0x14
    unsigned char unknown16[2];
    short globalLinkCount;                     // +0x18
    unsigned char unknown1a[2];
    unsigned int patchOffset;                  // +0x1c the patch sound bank, from the bank's start
    int moduleSize;
    unsigned int midiOffset;                   // +0x24 the MIDI sound bank
    int soundBankSize;
    GAME_PTR32(AEMSGLOBALLINKVIEW) globalLinks; // +0x2c
    GAME_PTR32(AEMSBANKINFOVIEW) info;         // +0x30
    GAME_PTR32(AEMSSTREAMDEFVIEW) streams;     // +0x34 version 5+ (saemsstr is the only reader)
};

/* inferred: a player definition (component kind 4) as the bank and stream players read it */
struct AEMSPLAYEROUTPUTSVIEW {
    unsigned char unknown00[12];
    short timeUsed;
    unsigned char unknown0e[6];
    short frameUsed;
};

struct AEMSPLAYERTABLEVIEW {
    GAME_PTR32(int) sounds;
    short count;
};

struct AEMSPLAYERDEFVIEW {
    unsigned char unknown00[8];
    GAME_PTR32(AEMSPLAYEROUTPUTSVIEW) outputs;
    GAME_PTR32(AEMSPLAYERTABLEVIEW) table;
    GAME_PTR32(MODULEBANK) bank;
};

#endif
