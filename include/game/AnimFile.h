// game/AnimFile.h: the eMotion animation file (.emt), as loaded and relocated by
// AnimFileRelocate (animemot.cpp) and as copied into the anim-copy block by
// CopyAnimFileFormatStructureToDynMem. On the disc every pointer below is a
// file offset; AnimFileRelocate byte-swaps the file (little-endian on the disc)
// and adds the file's address. The copy's pointers point into game memory too,
// so every stored pointer is 32 bits (GAME_PTR32).
//
// AnimFileFormat_t, AnimEmotAnimation_t, AnimEmotStateDef_t and
// AnimFilePluginData_t are named by the mangled symbols; the other names and
// all field names are inferred. The count fields keep the types the code needs:
// the state and animation lists' counts are `long` (AnimFileRelocate swaps the
// state count through the long wrapper and loops over both with signed
// compares), the per-state lists' counts `int` (signed loops in the relocator;
// the copier and the queries loop with unsigned indexes).
#ifndef GAME_ANIMFILE_H
#define GAME_ANIMFILE_H

#include "game/GamePtr32.h"

// A plug-in record (a state's info, a state animation's data): version, length
// of the data after the head, then the selection callback's own layout
// (EndianSwapAnimPlugIn, anim_callback.cpp). Version >= 256 means the record
// is in the other byte order.
struct AnimFilePluginData_t {
    unsigned short version;
    unsigned short length;
    float words[9];
};

// A transition's data: the same head (the copier copies length + 4 bytes).
struct AnimTransBlob_t {
    unsigned short version;
    unsigned short length;
    short data04;
    short data06;
    int data08;
    short data0c;
    short data0e;
};

// An animation's compressed ('SKEL') data and its two tables.
struct AnimCompEntry_t {
    short a;
    short b;
    short c;
};

struct AnimCompTable_t {
    unsigned short count;
    AnimCompEntry_t entries[1];
};

struct AnimCompPair_t {
    unsigned char a;
    unsigned char b;
};

struct AnimCompPairTable_t {
    unsigned short count;
    AnimCompPair_t entries[1];
};

struct AnimCompressedData_t {
    int magic;  // 'SKEL'
    GAME_PTR32(AnimCompTable_t) table;
    GAME_PTR32(AnimCompPairTable_t) pairs;
};

// An animation: header bytes, its compressed data (an AnimCompressedData_t, or
// 0; `unsigned char*` as CopyCompressedData's symbol takes it) and the frame
// numbers up to the data (or to the next animation).
struct AnimEmotAnimation_t {
    unsigned char header[4];
    GAME_PTR32(unsigned char) data;
    unsigned short frames[1];
};

struct AnimEmotAnimList_t {
    long count;
    GAME_PTR32(AnimEmotAnimation_t) items[1];
};

// A state's animation list (+8): animation id and its plug-in data.
struct AnimStateAnim_t {
    unsigned short id;
    unsigned short pad;
    GAME_PTR32(AnimFilePluginData_t) data;
};

struct AnimStateAnimList_t {
    int count;
    AnimStateAnim_t entries[1];
};

// A state's transition list (+16): five shorts and the transition's data.
struct AnimTransition_t {
    unsigned short values[5];
    GAME_PTR32(AnimTransBlob_t) blob;
};

struct AnimTransList_t {
    int count;
    AnimTransition_t entries[1];
};

struct AnimEmotStateDef_t {
    unsigned short id;
    unsigned short flags;
    int callback;  // the file's callback id; AnimFileRelocate turns it into an index
    GAME_PTR32(AnimStateAnimList_t) anims;
    GAME_PTR32(AnimFilePluginData_t) info;
    GAME_PTR32(AnimTransList_t) transitions;
};

struct AnimEmotStateList_t {
    long count;
    AnimEmotStateDef_t states[1];
};

struct AnimFileFormat_t {
    int magic;    // 'EMT\0'
    int version;  // 1
    unsigned short objecttype;
    unsigned short filenum;
    unsigned short numFrames;
    unsigned short field0E;
    GAME_PTR32(AnimEmotStateList_t) states;
    GAME_PTR32(AnimEmotAnimList_t) animations;
    // numFrames + 1 frame addresses (relocated); UploadFramesToARAM rewrites
    // them as ARAM addresses.
    GAME_PTR32(unsigned int) frames;
};

// The query results (run-time lists filled across the loaded files; declared
// by their users).
struct AnimTranTransListArray_t;
struct AnimFileStateAnimList_t;

// animemot.cpp
extern "C" {
void AnimFileRelocate(AnimFileFormat_t* file, const char* name);
void AnimFileGetStateTransList(AnimFileFormat_t* file, unsigned long id, AnimTranTransListArray_t* list);
void AnimFileGetStateAnimList(AnimFileFormat_t* file, unsigned long id, AnimFileStateAnimList_t* list);
void* AnimFileGetStateInfo(AnimFileFormat_t* file, unsigned long id);
int AnimFileGetStateCallbackID(AnimFileFormat_t* file, unsigned long id);
unsigned short AnimFileGetObjectType(AnimFileFormat_t* file);
}
AnimFileFormat_t* CopyAnimFileFormatStructureToDynMem(AnimFileFormat_t* file);
void UploadFramesToARAM(AnimFileFormat_t* file, unsigned char* start, unsigned char* finish);

#endif
