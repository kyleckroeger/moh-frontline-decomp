// A character skeleton file (loaded through the level big file's repository by the object
// factories, AnimObjFactory.cpp): the on-disc structs, shared by the loader (skeleton.cpp,
// CharRelocateSkeleton) and the files that read a skeleton (research/notes/disc-formats.md).
//
// Byte order: little-endian on the disc. CharRelocateSkeleton swaps the header, the 80 entries
// and orientations, each bone (and its matrix), each hierarchy node and each joint once, then
// sets flag 0x8000 (ChangeEndian in skeleton.cpp, skipped where GAME_LITTLE_ENDIAN is defined).
//
// Stored offsets (from the start of the file, relocated in place to pointers by
// CharRelocateSkeleton, all 32 bits): the header's hierarchy, joints and bones; each bone's
// matrix; each hierarchy node's parent and children; each joint's offset (kept as a 32-bit
// address, GAME_FROM_ADDR32 to read it).
//
// Layout: CharSkel_t is 1792 bytes (0x20 header, 80 x 16-byte entries at 0x20, 80 x 6-byte
// orientations at 0x520); a joint is 20 bytes (offset, then its 16-byte name); a bone (a named
// node: name, bone matrix index, own matrix; the Soldier_object and weapon readers) 24 bytes;
// a hierarchy node 8 bytes plus 4 per child.
//
// Names from the symbols: CharSkel_t, CharJointHierarchy_t (CharTraverseSkeleton). The other
// record and field names are inferred.
#ifndef GAME_CHARSKEL_H
#define GAME_CHARSKEL_H

#include "game/GamePtr32.h"

class CMatrix;

struct CharJoint_t {
    int offset;  // relocated: the joint's 32-bit address
    char name[16];
};

struct CharJointHierarchy_t {
    unsigned char childcount;
    unsigned char limit;
    unsigned char field02[2];
    GAME_PTR32(CharJointHierarchy_t) parent;
    GAME_PTR32(CharJointHierarchy_t) children[1];
};

struct CharBone_t {
    char name[16];
    int boneIndex;  // the object's bone matrix the node follows
    GAME_PTR32(CMatrix) matrix;
};

struct CharSkelEntry_t {
    float a;
    float b;
    float c;
    int d;
};

struct CharSkelShorts_t {
    short v[3];

    void EndianSwap();  // skeleton.cpp
};

struct CharSkel_t {
    int field00;
    unsigned short flags;  // 0x8000: relocated
    unsigned short jointcount;
    GAME_PTR32(CharJointHierarchy_t) hierarchy;
    GAME_PTR32(CharJoint_t) joints;
    unsigned int bonecount;
    GAME_PTR32(CharBone_t) bones;
    unsigned char field18[8];
    CharSkelEntry_t entries[80];
    CharSkelShorts_t shorts[80];  // the default orientations
};

#endif
