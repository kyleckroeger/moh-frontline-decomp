// BIFFile.h: the level's script built-in function table ("bif" file), as BSInitBIFuncs
// (bsbifunc_schedules.cpp) loads it: a header and `count` 16-byte entries, one per built-in the
// level's scripts call, each named by a CRC. Little-endian on the disc; the game swaps it after
// loading (skipped on the PC under GAME_LITTLE_ENDIAN). The entry table is an offset from the
// file start, relocated in place.
//
// BSInitBIFuncs then stores each entry's built-in, a code address, into the entry's first word
// (g_BIFCRCArray by CRC, else BSBifuncInvalid), and the script machine calls it from there
// (bsmachin.cpp BSOpCodeFunc_BIFNCALL). Ruling 8 (Q6, research/notes/disc-formats.md): the slot is
// a plain 32-bit field, read and written only through GAME_BIF_FUNCTION and
// GAME_SET_BIF_FUNCTION below; the PC defines its own, which resolve the slot through a side table
// indexed by entry. Names inferred (g_pBuiltInFunctions, BSInitBIFuncs, g_BIFCRCArray are the
// symbols).
#ifndef GAME_BIFFILE_H
#define GAME_BIFFILE_H

#include "game/GamePtr32.h"

typedef int (*BIFunction)(int**, void*);

struct BIFEntry {
    unsigned int function;             // run-time code pointer (BIFunction); see the accessors
    int crc;                           // +0x04 names the built-in
    short field08;
    short argumentCount;               // +0x0a stack words the built-in pops
    short parameterCount;              // +0x0c
    short field0e;
};

struct BIFFile {
    unsigned char unknown00[4];
    int version;                       // 29
    int checksum;                      // 0x3352b
    int count;
    GAME_PTR32(BIFEntry) entries;      // an offset in the file, then a pointer
};

// The accessors are macros so that units reading only the counts compile on the PC without
// them; the PC defines its own first.
#ifndef GAME_BIF_FUNCTION
#define GAME_BIF_FUNCTION(entry) ((BIFunction)(entry).function)
#define GAME_SET_BIF_FUNCTION(entry, f) ((entry).function = (unsigned int)(f))
#endif

// A slot of the script stack as a builtin reads or writes it (inferred; bsbifunc.cpp, alarm.cpp).
union BSValueView {
    int i;
    float f;
    void* p;
};

#endif
