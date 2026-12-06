// The level contents file (levelfile.lfc in the level big file): the on-disc structs, shared by
// the loader (toilet.cpp, TLT_LoadLevelContentsFile) and the files that look resources up in it
// (research/notes/disc-formats.md).
//
// Byte order: little-endian on the disc. The GameCube loader swaps every word of the header, the
// entries and the pairs once after loading (ChangeEndian in toilet.cpp, skipped where
// GAME_LITTLE_ENDIAN is defined).
//
// Layout (offsets from the start of the file; all fields 32 bits):
//   LevelFileContentsHeader   16 bytes: version (1), checksum (0x858cd, the definition the
//                             Toilet tool generated tltheader.h from), entry count, offset of the
//                             entry table. The loader relocates the offset in place.
//   LevelFileContentsStruct_  12 bytes per entry: resource type, pair count, offset of the
//                             entry's pairs (relocated in place to a pointer).
//   TLTPair                   8 bytes: a field type and its value. A value of field type 0 or 4
//                             (strings, names) is an offset from the file's start that the loader
//                             relocates in place when it is not 0; the other types hold an int or
//                             float as is.
// Each resource type's pairs are one record (tltheader.h in the original, not recovered): the
// files that read a resource view its pairs through their own record struct, whose relocated
// fields are GAME_PTR32 (TLT_RESOURCE_DATA below).
//
// Names from the symbols: LevelFileContentsStruct_, TLTResourceID and the TLT_ functions. The
// header, pair and field names are inferred.
#ifndef GAME_LEVELFILECONTENTS_H
#define GAME_LEVELFILECONTENTS_H

#include "game/GamePtr32.h"

enum TLTResourceID {};

struct TLTPair {
    int type;
    int value;  // types 0 and 4: an offset in the file, relocated to an address (GAME_FROM_ADDR32)
};

struct LevelFileContentsStruct_ {
    TLTResourceID type;
    int count;                 // pairs
    GAME_PTR32(TLTPair) data;  // offset in the file, relocated
};

struct LevelFileContentsHeader {
    int version;
    int checksum;
    int count;                                     // entries
    GAME_PTR32(LevelFileContentsStruct_) entries;  // offset in the file, relocated
};

// An entry's pairs through a resource type's record view.
#define TLT_RESOURCE_DATA(T, entry) ((T*)(TLTPair*)(entry)->data)

LevelFileContentsStruct_* TLT_FindNextResourceByType(TLTResourceID, LevelFileContentsStruct_*);
LevelFileContentsStruct_* TLT_FindNextResourceByTypeAndVal(TLTResourceID, int, int, LevelFileContentsStruct_*);
void TLT_InitResourceType(void (*)(LevelFileContentsStruct_*), TLTResourceID);

#endif
