// AEMS module banks (EA's sound library: a module bank file, loaded by the game and installed by
// SNDAEMSI_addmodulebank, saemsamb.c / saemsmbf.c; relocated by SNDAEMSI_resolvemodulebank, saems.c):
// the bank header and the records it points at, as the three files read them
// (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc; nothing swaps it.
//
// Stored offsets: `modules` and `globalLinks` are file offsets made pointers by the resolver;
// `info` is allocated at load (SNDMEMI_allocz) and its address stored in the file's 32-bit slot;
// `extra` (version 5+) is relocated too, and kind 4 stores the bank there (GAME_PTR32(void),
// ruling 8 Q8). The patch and MIDI sound banks stay offsets used on the fly.
//
// Names: MODULEBANK from the mangled symbols; the fields and the *VIEW records are inferred.
#ifndef GAME_AEMSMODULEBANK_H
#define GAME_AEMSMODULEBANK_H

#include "game/GamePtr32.h"

/* inferred: a loaded bank's sound bank handles, name and user value */
struct AEMSBANKINFOVIEW {
    int soundBank;
    int soundBank2;
    char* name;
    int user;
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
    GAME_PTR32(void) extra;                    // +0x34 version 5+
};

#endif
