// A compartment geometry (CPT) file (the level's shared one and each compartment's, loaded from
// the level and compartment big files; compartment_sharedsize.cpp): the on-disc structs, shared
// by the loader (compartment_init.cpp, CCompartment's Init) and the files that draw, test and
// reset a compartment (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc. Nothing in the game swaps it; the display lists and
// vertex arrays go to the GPU as they are.
//
// Stored offsets (from the start of the file, relocated in place to pointers by the loader's
// offsetPtr calls, all 32 bits): the header's simple and alpha materials, chunks, nodes and
// texture-swap table, and each table entry; each chunk's and swap's node, material and display
// list; each display list's position, normal, uv, colour and command arrays; each node's two
// children, chunks and swaps; each swap's alternate materials. The material records
// (CCPTMatBin) are constructed in place over the file (a runtime class with a vtable), so they
// are not declared here (disc-formats.md question 7).
//
// Layout: CPTHeader 48 bytes; CPTDisplayList 24; CPTChunk 20; CPTTexSwap 44 (a chunk, five
// alternates, then the swap state); CPTNode 112 (an oriented box: three axes and the centre,
// the extents in their fourth words).
//
// Names from the symbols: CPTHeader (CCompartment::Init), CPTNode, CPTChunk, CPTTexSwap,
// CCPTMatBin (the offsetPtr instantiations). Field names are inferred.
#ifndef GAME_CPTFILE_H
#define GAME_CPTFILE_H

#include "game/GamePtr32.h"
#include "game/CVector3.h"

class CCPTMatBin;
struct gcVertex;
struct CPTNode;
struct CLightPoolEntry;
struct ShapeFile;

// The on-disc image of a CCPTMatBin (0x70 bytes; the material records the loader constructs in
// place, `new (bin) CCPTMatBin(base)` in compartment_init.cpp). Ruling 8 (Q7, disc-formats.md):
// a plain record; the PC builds native CCPTMatBin objects from it at load. The render-bin words
// and the vtable slot are overwritten at load.
struct CCPTMatBinRecord {
    unsigned int renderBin[7];         // CRenderBinData (links, tags, priority)
    unsigned int vtable;               // +0x1c
    unsigned char unknown20[8];
    unsigned long texObj[8];           // +0x28 GXTexObj, built at load
    unsigned long tlutObj[3];          // +0x48 GXTlutObj
    int hasPalette;                    // +0x54
    unsigned char unknown58[8];
    GAME_PTR32(ShapeFile) shape;       // +0x60 a file offset, rebased by CCPTMatBin::Load
    int flags;                         // +0x64 8 wraps the texture, 2 redirects to a global bin
    int field68;
    unsigned int global;               // +0x6c the global bin's index (a pointer once fixed up)
};

struct CPTDisplayList {
    unsigned short m_flags;
    unsigned short m_count;  // vertices; the command list's size once built
    GAME_PTR32(float) m_positions;
    GAME_PTR32(unsigned long) m_colors;
    GAME_PTR32(signed char) m_normals;
    GAME_PTR32(short) m_uvs;
    GAME_PTR32(unsigned char) m_commands;
};

struct CPTChunk {
    GAME_PTR32(CPTNode) m_node;
    GAME_PTR32(void) m_next;           // runtime: the next record in its material's draw list (DrawNode)
    GAME_PTR32(CCPTMatBin) m_bin;
    GAME_PTR32(CPTDisplayList) m_list;
    unsigned char unknown10[4];
};

// The texture-swap state byte (+0x2b): how many alternates, how the frames advance (0 stops at
// the last, 1 wraps, 2 ping-pongs) and the ping-pong direction (compartment_texswap.cpp).
struct CPTTexSwapBits {
    unsigned char unused : 2;
    unsigned char m_reverse : 1;
    unsigned char m_kind : 2;
    unsigned char m_count : 3;
};

union CPTTexSwapState {
    unsigned char m_flags;
    CPTTexSwapBits m_bits;
};

struct CPTTexSwap {
    GAME_PTR32(CPTNode) m_node;
    GAME_PTR32(void) m_next;    // runtime: the next record in its material's draw list (DrawNode)
    GAME_PTR32(CCPTMatBin) m_bin;  // the current material
    GAME_PTR32(CPTDisplayList) m_list;
    unsigned char unknown10[4];
    GAME_PTR32(CCPTMatBin) m_alternate[5];  // +0x14: the frames, m_swap.m_bits.m_count of them
    unsigned char m_delay;      // +0x28
    unsigned char m_countdown;  // +0x29 (restored from the swap cache by CCompartment::Init)
    unsigned char m_field2a;
    CPTTexSwapState m_swap;     // +0x2b
};

struct CPTNode {
    CVector3 right;
    CVector3 forward;
    CVector3 up;
    CVector3 center;
    GAME_PTR32(CPTNode) m_children[2];  // +0x40
    GAME_PTR32(CPTChunk) m_chunks;
    int m_numChunks;
    GAME_PTR32(CPTTexSwap) m_swaps;
    int m_numSwaps;
    short m_flags;              // +0x58 runtime (DrawNode): 2 lit, 4 clipped, 8 fogged
    signed char m_visible : 1;  // +0x5a
    signed char m_bits : 7;
    unsigned char unknown5b;
    GAME_PTR32(CLightPoolEntry) m_lights;  // +0x5c runtime (DrawNode): the lights touching the node, at most three
    int m_numLights;
    unsigned char unknown64[0xc];

    float Extent(int axis) const { return ((const float*)this)[axis * 4 + 3]; }
};

class CPTHeader {
public:
    unsigned char unknown00[8];
    GAME_PTR32(CCPTMatBin) m_simple;
    int m_numSimple;
    GAME_PTR32(CCPTMatBin) m_alpha;
    int m_numAlpha;
    GAME_PTR32(CPTChunk) m_chunks;
    int m_numChunks;
    GAME_PTR32(CPTNode) m_nodes;  // the root first
    int m_numNodes;
    GAME_PTR32(GAME_PTR32(CPTTexSwap)) m_swaps;
    int m_numSwaps;
};

#endif
