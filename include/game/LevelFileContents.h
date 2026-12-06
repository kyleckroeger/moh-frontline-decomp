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

// Per-type records: a resource's pairs read as one struct (tltheader.h in the original, not
// recovered). A field is a whole pair; readers use its `value`. Struct and field names are
// inferred from the readers.
struct TLTFloatPair {
    int type;
    float value;
};

struct TLTStringPair {
    int type;
    GAME_PTR32(const char) value;              // relocated by the loader
};

// Type 11 (one per level file): fonts, the weapon and bullet parameter files per difficulty,
// thrown-object and dump-object settings.
struct TLTSettingsResource {
    TLTPair pair00;
    TLTStringPair hudFont;                     // +0x08 (UserInterface_init)
    TLTStringPair subtitleFont;                // +0x10 (pumhandler, UserInterface_timestamp)
    TLTStringPair multiplayerFont;             // +0x18 (pumhandler)
    TLTStringPair easyFile;                    // +0x20 parameter files (bulletfactory,
    TLTStringPair normalFile;                  // +0x28  weaponfactory)
    TLTStringPair hardFile;                    // +0x30
    TLTPair pairs38[37];
    TLTStringPair font;                        // +0x160 (Pause, pumhandler)
    TLTPair pairs168[13];
    TLTPair maxRecycledThrown;                 // +0x1d0 (staticobjfactory)
    TLTPair pairs1d8[3];
    TLTFloatPair dumpCollisionRadius;          // +0x1f0 (objcreate)
    TLTPair pairs1f8[2];
    TLTStringPair multiplayerFile;             // +0x208
};

// A light of the type-13 record (mainloop).
struct TLTLightPairs {
    TLTFloatPair direction[3];
    TLTPair color[3];
    TLTFloatPair intensity;
};

// Type 13 (one per level file): the level's settings.
struct TLTLevelResource {
    TLTStringPair bulletTexture;               // +0x00 (projectilebullet)
    TLTStringPair skyboxFaces[6];              // +0x08 (skybox)
    TLTPair pairs38[8];
    TLTFloatPair fov;                          // +0x78 (mainloop)
    TLTFloatPair fovMultiplayer;
    TLTPair pair88;
    TLTPair fogColor[3];                       // +0x90 (mainloop, bsbifunc_fog)
    TLTFloatPair fogNear;
    TLTFloatPair fogFar;
    TLTPair clearColor[3];                     // +0xb8
    TLTPair pairsd0[2];
    TLTStringPair texturePack;                 // +0xe0 (AnimObjFactory, player_weapon_object_head)
    TLTPair ambientColor[3];                   // +0xe8
    TLTFloatPair ambientIntensity;
    TLTLightPairs lights[3];                   // +0x108
    TLTPair pairs1b0[2];
    TLTPair maxActiveSoldiers;                 // +0x1c0 (objcreate)
    TLTPair pair1c8;
    TLTPair compassFlipped;                    // +0x1d0 (UserInterface_init)
    TLTPair pair1d8;
    TLTPair staticPool;                        // +0x1e0 object pool sizes (staticobjfactory)
    TLTPair attachPool;
    TLTPair hierPool;
    TLTPair staticAIPool;
    TLTPair thrownPool;                        // +0x200
    TLTPair pairs208[9];
    TLTPair messageListSize;                   // +0x250 (bsutil)
    TLTPair pair258;                           // (mainloop)
};


LevelFileContentsStruct_* TLT_FindNextResourceByType(TLTResourceID, LevelFileContentsStruct_*);
LevelFileContentsStruct_* TLT_FindNextResourceByTypeAndVal(TLTResourceID, int, int, LevelFileContentsStruct_*);
void TLT_InitResourceType(void (*)(LevelFileContentsStruct_*), TLTResourceID);

#endif
