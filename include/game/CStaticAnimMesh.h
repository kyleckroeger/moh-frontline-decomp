// CStaticAnimMesh: a static mesh with animation frames (staticmesh.cpp).
//
// From the original: the class and function names and the virtual table. Inferred: the members, and the private base: the
// original's type record (__RTTI__15CStaticAnimMesh) lists no base class, which the compiler writes for a private one.
#ifndef GAME_CSTATICANIMMESH_H
#define GAME_CSTATICANIMMESH_H

#include "game/CStaticMesh.h"

struct SAnimMeshData;

class CStaticAnimMesh : private CStaticMesh {
public:
    CStaticAnimMesh() { m_data = 0; }
    virtual ~CStaticAnimMesh();
    virtual void Draw(CDrawContext&, int);
    void Init(void*, bool);
    void Relocate(int base);
    int numFrames() const;
    int ticksPerFrame() const;

    SAnimMeshData* m_data;     // the animated mesh file
};

#endif
