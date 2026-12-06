// A fragment of staticmesh.cpp (0x800f2510): CStaticMesh's destructor and
// constructor (records the mesh data, sets two flag bits and initialises the
// mesh when asked), whose definitions place the class's virtual table here.
// CStaticMesh, StaticMesh and the virtual functions are named by the mangled
// symbols and the virtual table; the members and flag bits are inferred.
// Built with -RTTI on: the virtual table's second word points at the
// __RTTI__11CStaticMesh record in .sdata.
class CDrawContext;
struct StaticMesh;

#include "game/CStaticMesh.h"


CStaticMesh::~CStaticMesh() {
}

CStaticMesh::CStaticMesh(StaticMesh* mesh, bool init) {
    m_mesh = mesh;
    m_lighting = 1;
    m_fogging = 1;
    if (init)
        Init();
}
