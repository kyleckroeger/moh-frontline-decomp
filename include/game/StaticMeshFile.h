// A static mesh file (loaded through the level big file's repository by the object factories):
// the on-disc structs, shared by the loader (staticmesh_init.cpp, CStaticMesh's constructor) and
// the files that read a mesh (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc. Nothing in the game swaps it; the display lists and
// vertex data go to the GPU as they are.
//
// Stored offsets (from the start of the file, relocated in place to pointers by the loader's
// offsetPtr calls, all 32 bits): the header's materials, alpha materials, chunks, nodes and
// attach nodes; each chunk's node, material and display list; each display list's position,
// colour, texcoord, index and command arrays; each node's chunk and two children. The material
// records are CMSHMatBin objects that the loader constructs in place over the file (a runtime
// class with a vtable and GXTexObj/GXTlutObj fields), so they stay declared in the files that
// use them (disc-formats.md question 7).
//
// Layout: StaticMesh 48 bytes; MSHChunk 32 (+0x10: the next chunk of a material's draw queue,
// set at run time); MSHNode 96 (chunks, their count, two children, then 80 bytes: four vectors
// and four words, typed where the including file has CVector3.h; staticmesh.cpp); MSHDisplayList 36;
// MSHAttachNode 80 (a matrix, the attach point's name CRC, 12 bytes not read; declared where the
// including file has CMatrix.h first: Soldier_object_attach/_bounds still have their own CMatrix).
//
// Names from the symbols: StaticMesh, MSHNode, MSHChunk, MSHAttachNode, MSHVertex_GC, CMSHMatBin
// (the offsetPtr instantiations in staticmesh.cpp). Field names are inferred.
#ifndef GAME_STATICMESHFILE_H
#define GAME_STATICMESHFILE_H

#include "game/GamePtr32.h"

class CMSHMatBin;
struct MSHVertex_GC;
struct MSHAttachNode;
struct MSHNode;

struct MSHDisplayList {
    unsigned int flags;
    unsigned char unknown04[8];
    unsigned int count;
    GAME_PTR32(float) position;
    GAME_PTR32(unsigned long) index;
    GAME_PTR32(unsigned char) color;
    GAME_PTR32(float) texcoord;
    GAME_PTR32(MSHVertex_GC) commands;
};

struct MSHChunk {
    GAME_PTR32(MSHNode) node;
    GAME_PTR32(CMSHMatBin) material;
    GAME_PTR32(MSHDisplayList) list;  // relocated through offsetPtr<void> (disc-formats.md)
    unsigned char unknown0c[4];
    GAME_PTR32(MSHChunk) next;  // runtime: the material's draw queue (CStaticMesh::DrawNode)
    unsigned char unknown14[12];
};

struct MSHNode {
#ifdef GAME_CVECTOR3_H
    MSHNode(const MSHNode&);  // weak in the original (placed by staticmesh.cpp after DrawNode)
#endif

    GAME_PTR32(MSHChunk) chunk;  // the node's chunks (chunkCount of them), or none for an inner node
    int chunkCount;
    GAME_PTR32(MSHNode) first;
    GAME_PTR32(MSHNode) second;
#ifdef GAME_CVECTOR3_H /* the bounding box: three half-axes and the centre */
    CVector3 axis0;
    CVector3 axis1;
    CVector3 axis2;
    CVector3 center;
    unsigned int flags;  // runtime: DrawNode's draw flags
    int word54;
    int word58;
    int word5c;
#else /* files without CVector3.h: the same bytes */
    unsigned char unknown10[80];
#endif
};

struct StaticMesh {
    unsigned char unknown00[8];
    GAME_PTR32(CMSHMatBin) materials;
    int materialCount;
    GAME_PTR32(CMSHMatBin) alphaMaterials;
    int alphaMaterialCount;
    GAME_PTR32(MSHChunk) chunks;
    int chunkCount;
    GAME_PTR32(MSHNode) nodes;
    int nodeCount;
    GAME_PTR32(MSHAttachNode) attachNodes;
    int attachNodeCount;
};

#ifdef GAME_CMATRIX_H
struct MSHAttachNode {
    CMatrix m_matrix;
    int m_crc;  // the attach point's name CRC (or the id hierobject looks up)
    unsigned char unknown44[12];
};
#endif

#endif
