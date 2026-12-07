// A collision database (CDB) file (the level's and each compartment's, loaded from the level
// big file; compartment_sharedsize.cpp): the on-disc structs, shared by the loader
// (cdbobject_init.cpp, CCDBObject::Init) and the files that walk the tree
// (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc. Nothing in the game swaps it.
//
// Stored offsets (from the start of the file, relocated in place to pointers by
// CCDBObject::Init's offsetPtr calls, all 32 bits): the header's triangles, groups, leaves,
// branches and materials; each group's triangle pointers; each triangle's three vertex pointers;
// each leaf's group pointers; each branch's two children.
//
// Layout: the header (CDB) is 116 bytes; a triangle group is 20 bytes plus 4 per triangle and a
// leaf 68 plus 4 per group (CCDBObject::Init steps through them by those sizes); a branch is
// 28 bytes. A triangle (CDBTri) is three vertex pointers and an info word: an 11-bit texture-swap
// index in its middle bits, read as a word (compartment_fastvec_tri), and two flags in its third
// byte, read as a byte (the walkers); the union keeps both access widths.
//
// Names from the symbols: CDB, CDBNode, CDBTri, CDBTriGroup, CDBLeafNode, CDBBranchNode,
// CDBVector, CDBMaterial (the offsetPtr instantiations in cdbobject_offsetptr.cpp). Field names
// are inferred.
#ifndef GAME_CDBFILE_H
#define GAME_CDBFILE_H

#include "game/GamePtr32.h"

class CDBMaterial;

struct CDBVector {
    float x, y, z;
};

// The triangle's info word (+12), as a word: bits 31..21, the surface type (a CSurfaceType index in every
// reader, decision (cv)), bits 20..10, the texture-swap index (negative = none), bits 9..0.
struct CDBTriTexIndex {
    int m_surface : 11;
    int m_index : 11;
    int m_rest : 10;
};

// The same word's third byte (+14): the index's low six bits, then the pass-through flag
// (cleared triangles are skipped while g_bDisablePassThru is set) and the no-line flag (line
// tests skip the triangle).
struct CDBTriFlags {
    unsigned char unknown0c[2];
    signed char m_indexLow : 6;
    signed char m_passThru : 1;
    signed char m_noLine : 1;
};

union CDBTriInfo {
    CDBTriTexIndex m_word;
    CDBTriFlags m_bytes;
};

struct CDBTri {
    GAME_PTR32(CDBVector) m_verts[3];
    CDBTriInfo m_info;  // +12
};

struct CDBNode {
    int m_type;
};

struct CDBTriGroup {
    CDBVector m_normal;
    float m_d;
    int m_count;  // negated while the group is marked (the line and CSG tests)
    GAME_PTR32(CDBTri) m_tris[1];
};

struct CDBPlane {
    CDBVector m_normal;
    float m_d;
};

// A leaf's bounding box: half extents, the three axes and the centre (60 bytes; named by
// __ct__10CCDBVolBoxFRC6CDBBox; the leaf walkers build a CCDBVolBox from it). Field names inferred.
struct CDBBox {
    float width;
    float depth;
    float height;
    float basis[3][3];
    float center[3];
};

struct CDBLeafNode : CDBNode {
    CDBBox m_box;
    int m_groupCount;
    GAME_PTR32(CDBTriGroup) m_groups[1];
};

struct CDBBranchNode : CDBNode {
    GAME_PTR32(CDBNode) m_front;
    GAME_PTR32(CDBNode) m_back;
    CDBPlane m_plane;
};

class CDB {
public:
    unsigned char unknown00[20];
    int m_groupCount;
    int m_leafCount;
    int m_branchCount;
    int unknown20;
    GAME_PTR32(CDBTri) m_tris;
    GAME_PTR32(CDBTriGroup) m_groups;
    GAME_PTR32(CDBLeafNode) m_leaves;
    GAME_PTR32(CDBBranchNode) m_branches;
    GAME_PTR32(CDBMaterial) m_materials;
    CDBVector m_size;
    CDBVector m_rows[3];
    CDBVector m_position;
};

#endif
