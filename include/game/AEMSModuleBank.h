// AEMS module banks (EA's sound library: a module bank file, loaded by the game and installed by
// SNDAEMSI_addmodulebank, saemsamb.c / saemsmbf.c; relocated by SNDAEMSI_resolvemodulebank, saems.c):
// the bank header, the records it points at, the modules and their components, as the files read them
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

struct MODULEINSTANCE;

/* inferred: a loaded bank's two sound banks, and the file its streams are in (SNDAEMSI_resolvemodulebank's arguments; the loader's
   symbols name them: SNDAEMSalmbpatchbankhandle, ...midibankhandle, ...streamfilename, ...streamfileoffset) */
struct AEMSBANKINFOVIEW {
    int patchBank;
    int midiBank;
    char* streamFile;
    int streamOffset;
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

/* inferred: where one output of a component goes: pairs of a component's index and its input's */
struct AEMSLINKDEFVIEW {
    GAME_PTR32(unsigned short) targets;
    short count;
};

/* inferred: the start of every component definition */
struct AEMSDEFVIEW {
    unsigned int id;
    unsigned char kind;                        // an index into aemscompinfo (saems.c)
    unsigned char inputs;
    unsigned char outputs;
    unsigned char unknown07;
    GAME_PTR32(AEMSLINKDEFVIEW) links;         // one for each output
};

/* inferred: a player definition (component kind 4) */
struct AEMSPLAYERTABLEVIEW {
    GAME_PTR32(int) sounds;
    short count;
};

struct AEMSPLAYERDEFVIEW : AEMSDEFVIEW {
    GAME_PTR32(AEMSPLAYERTABLEVIEW) table;
    GAME_PTR32(MODULEBANK) bank;
};

/* inferred: a module's run-time lists */
struct MODULEINSTANCELISTVIEW {
    MODULEINSTANCE** instances;                // one for each slot, or 0
    short live;
    int* offsets;                              // each component's offset in an instance's data
};

/* a module, in the bank file (28 bytes from version 8, 20 before); named by the symbols, the members inferred */
struct MODULE {
    unsigned short id;
    short slots;                               // how many instances can live
    short components;
    short onEvent;                             // 1: updated after each event, 0: at 100 Hz
    int trigger;                               // the event that starts an instance
    GAME_PTR32(char) definitions;              // the components', packed
    GAME_PTR32(MODULEINSTANCELISTVIEW) list;   // allocated at load
    int linkTotal;                             // version 8+
    int orderCount;                            // version 8+: how many components are updated
};

#endif
