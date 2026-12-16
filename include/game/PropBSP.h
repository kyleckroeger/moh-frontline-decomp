// A prop BSP tree file (the level's trigger/cover-point tree, loaded from the level big file by
// LoadPropBSPTree, propdat.cpp): the on-disc structs, shared by the loader (propdat.cpp,
// PatchUpPropBSPTreeNode/Leaf) and the files that walk it or read its leaves (proxtrig,
// proxtrig, AIFilter.cpp) (research/notes/disc-formats.md).
//
// Byte order: little-endian on the disc. LoadPropBSPTree swaps it once (unless the caller says
// it already is): the header's two words, then each node and leaf and the leaf's lists.
//
// Stored offsets (from the start of the file, all 32 bits, turned into addresses by the
// loader): the header's root node (+0x24, added on use, never written back); each node's front
// and back child; each leaf's five lists (an empty list is pointed at its own field). Two of the
// lists are read through pointers by the walkers (triggers, covers); the loader handles all five
// as 32-bit integers.
//
// Layout: PBSPHeader 40 bytes; _PropBSPNode 16 (a split value, two children, two leaf flags);
// _PropBSPLeaf 48.
//
// Names from the symbols: _PropBSPNode, _PropBSPLeaf (PatchUpPropBSPTreeNode/Leaf), PBSPHeader
// (g_pPBSPHeader is not typed by a symbol; the name is the loader's). Field names are inferred.
#ifndef GAME_PROPBSP_H
#define GAME_PROPBSP_H

#include "game/GamePtr32.h"

struct PBSPHeader {
    unsigned char unknown00[32];
    int field20;
    int rootOffset;  // the root node's offset
};

struct _PropBSPLeaf {
    unsigned int triggerCount;  // +0x00: entries in `triggers`
    unsigned short waypointCount; // entries in `waypoints`
    unsigned short coverCount;  // +0x06: entries in `covers`
    unsigned short pairCount;   // +0x08: entries in the +0x1c list (pairs of shorts)
    unsigned short field0a;     // entries in the +0x2c list
    float minX;                 // +0x0c: the leaf's extent
    float maxX;
    float minY;
    float maxY;
    int pairs;                                // +0x1c: 32-bit address
    GAME_PTR32(unsigned short) triggers;      // +0x20: trigger indices
    int waypoints;                            // trigger indices (WaypointAt, AIFilter.cpp); +0x24: 32-bit address
    GAME_PTR32(unsigned short) covers;        // +0x28: cover-point indices
    int field2c;                              // +0x2c: 32-bit address
};

struct _PropBSPNode;

union PBSPNodeOrLeaf {
    GAME_PTR32(_PropBSPNode) node;
    GAME_PTR32(_PropBSPLeaf) leaf;
    int offset;  // as stored: from the start of the file
};

struct _PropBSPNode {
    float split;
    PBSPNodeOrLeaf front;
    PBSPNodeOrLeaf back;
    bool frontIsLeaf;
    bool backIsLeaf;
};

#endif
