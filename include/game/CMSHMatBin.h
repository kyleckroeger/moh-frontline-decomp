// CMSHMatBin: a static mesh material, the render bin its chunks are queued into each frame; the
// mesh file's material records are CMSHMatBin objects the loader constructs in place
// (staticmesh.cpp, CStaticMesh::Init; research/notes/disc-formats.md question 7). Shared by every
// file that uses it (PortReadiness step 3.3).
//
// From the original: CMSHMatBin derives from MSHMaterial, which derives from CRenderBin
// (__dt__10CMSHMatBin calls __dt__11MSHMaterial, which calls __dt__10CRenderBin; RTTI records
// __RTTI__10CMSHMatBin, __RTTI__11MSHMaterial). __vt__11MSHMaterial (weak) holds only CRenderBin's
// slots and its destructor; __vt__10CMSHMatBin (0x8018b49c) overrides Render and Link. Both
// destructors are weak copies (inline here); Render and Link are out of line in staticmesh.cpp,
// as is the constructor from the file base (an inline there). 0x70 bytes.
//
// Inferred, not in any mangled name: the member names and types; the texture object at +0x28,
// the palette object at +0x48 and its flag at +0x54, the shape (a file offset the constructor
// rebases) at +0x60, the material flags at +0x64 (bit 0: two-sided, 3: wrap, 0x10: unlit) and the
// chunks queued for drawing at +0x68 (linked through MSHChunk::next by CStaticMesh::DrawNode,
// drained by Render). The GX objects are the SDK's types where the including file has them
// (dolphin/gx.h first), else word arrays of the same size.
#ifndef GAME_CMSHMATBIN_H
#define GAME_CMSHMATBIN_H

#include "game/CRenderBin.h"
#include "game/GamePtr32.h"

struct ShapeFile;
struct MSHChunk;

class MSHMaterial : public CRenderBin {
public:
    virtual ~MSHMaterial() {}
};

class CMSHMatBin : public MSHMaterial {
public:
    CMSHMatBin(int base);
    virtual ~CMSHMatBin() {}
    virtual int Render(CDmaPacket&, void*);
    virtual void Link(CDmaTag*, CDmaPacket&);

    unsigned char unknown20[8];
#ifdef _DOLPHIN_GX_GXSTRUCT_H_
    GXTexObj m_texObj;
    GXTlutObj m_tlutObj;
#else /* files without the SDK's GX types: the same bytes */
    unsigned long m_texObj[8];
    unsigned long m_tlutObj[3];
#endif
    int m_hasTlut;
    unsigned char unknown58[8];
    GAME_PTR32(ShapeFile) m_shape;
    unsigned int m_flags;
    GAME_PTR32(MSHChunk) m_chunks;
    unsigned char unknown6c[4];
};

#endif
