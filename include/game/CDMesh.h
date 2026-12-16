// A dynamic (skinned) mesh file (.dmh: a character's or animated object's mesh, loaded from the
// repository by CAnimObjectFactory, AnimObjFactory.cpp, and used in place as a CDMesh): the
// file header, shared by the loader (dmesh.cpp, CDMesh::Init, BindTextures, BindSkeleton) and
// the files that read it (dmcluster, dmgeom, animated, AnimObjFactory, Moh2)
// (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc. Nothing in the game swaps it; the vertex data goes to
// the GPU as it is.
//
// Stored offsets (from the start of the file, relocated in place by CDMesh::Init unless flag 1
// says it already was, all 32 bits): the skeleton references, the parts, the texture names,
// the node table, its variants and part indices, the joint names and positions, and three
// vertex-stream tables (+0x60 positions, +0x68 normals, +0x70 texture coordinates). Each part's own
// offsets (its display-list records, +0x34) are relocated too. The parts are CPartBin images (a runtime class with a vtable, built in
// place by placement new); ruling 8 (Q7, disc-formats.md) declares the image below as the plain
// CPartBinRecord, from which the PC builds native CPartBin objects at load.
//
// Layout: 0x74 bytes. Version 6.1.3 (+4, +5, +6; AnimObjFactory rejects any other).
//
// Names from the symbols: CDMesh and its methods. Field names are inferred.
#ifndef GAME_CDMESH_H
#define GAME_CDMESH_H

#include "game/GamePtr32.h"

class CDrawContext;
class CTexturePack;
class CRenderList;
class CPartBin;

// The on-disc image of a CPartBin (0x38 bytes). The render-bin words and the vtable slot are
// overwritten at load.
struct CPartBinRecord {
    unsigned int renderBin[7];         // CRenderBinData (links, tags, priority)
    unsigned int vtable;               // +0x1c
    int field20;
    unsigned long flags;               // +0x24 (0x100 on part 1: the mesh's flag 8)
    unsigned long texture;             // +0x28
    unsigned long listCount;           // +0x2c
    GAME_PTR32(char) lists;            // +0x30: CDMeshListRecord, 18 bytes each
    GAME_PTR32(unsigned char) field34; // +0x34 rebased when set; target unknown
};
// One display list of a part (18 bytes, so 2-byte aligned): CDMesh::Init rebases its file offset when set, and
// CPartBin::Link (dmesh.cpp) loads the matrices it names and calls it.
#pragma pack(push, 2)
struct CDMeshListRecord {
    GAME_PTR32(void) list;
    unsigned short size;               // +0x04: in 32-byte units
    unsigned short matrixCount;
    unsigned char matrices[10];        // +0x08: indices into the mesh's matrices, one per matrix slot
};
#pragma pack(pop)

struct DMRenderObject_T;
struct CharSkel_t;
struct DMNodeView;

class CDMesh {
public:
    void Draw(CDrawContext&, DMRenderObject_T*);
    void BindTextures(CTexturePack*, char*);
    void BindSkeleton(CharSkel_t*);
    void Init(bool);
    static void InitClass(CRenderList*);

    unsigned char unknown00[4];
    unsigned char m_major;     // +0x04: 6
    unsigned char m_version;   // +0x05: the minor version, 1 (the loader tests it for 1)
    unsigned short m_revision; // +0x06: 3
    unsigned long m_flags;     // +0x08: 1 relocated, 2 skeleton bound, 8 one draw list, 0x10 weapon
    char m_name[20];
    unsigned long m_refCount;                 // +0x20: skeleton references (4 bytes each)
    GAME_PTR32(unsigned char) m_refs;         // +0x24
    unsigned long m_partCount;                // +0x28
    GAME_PTR32(CPartBin) m_parts;             // +0x2c: 0x38 bytes each
    unsigned long m_textureCount;             // +0x30
    GAME_PTR32(char) m_textureNames;          // +0x34: 16 bytes each
    unsigned long m_nodeCount;                // +0x38
    GAME_PTR32(DMNodeView) m_nodes;           // +0x3c
    GAME_PTR32(DMNodeView) m_variants;        // +0x40
    GAME_PTR32(unsigned short) m_partIndices; // +0x44
    unsigned long m_jointCount;               // +0x48
    GAME_PTR32(char) m_jointNames;            // +0x4c: 16 bytes each
    GAME_PTR32(short) m_jointPositions;       // +0x50: three shorts each
    unsigned char unknown54[8];
    unsigned long m_positionCount;
    GAME_PTR32(char) m_positions;                // positions, 6 bytes each
    unsigned long m_normalCount;
    GAME_PTR32(char) m_normals;                // normals, 6 bytes each
    unsigned long m_texCoordCount;
    GAME_PTR32(char) m_texCoords;                // texture coordinates, 4 bytes each
};

#endif
