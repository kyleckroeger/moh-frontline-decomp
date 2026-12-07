// A fragment of static_obj.cpp (0x800afb3c): CStaticObject's transform wrappers, from
// GetUpward to GetTMLocalToWorld, each forwarding to the object's transform
// (a CMatrix at +64). The file
// name is this project's; the original record is static_obj.cpp and the functions
// around these are not reconstructed. CStaticObject and CMatrix's methods are named by
// the mangled symbols; CStaticObject is the shared header's; the bodies are inferred from the calls, and the by-value
// row getters are inferred inline helpers.
//
// CVector3 view: four floats, 8-byte aligned, overlaid with two doubles. The
// union is inferred from the code, not the original declaration: vectors are
// copied as two lfd/stfd pairs, which an implicit copy through the double pair
// reproduces.
#include "game/CVector3.h"

#include "game/CMatrix.h"


#include "game/CStaticObject.h"

// view-only helpers (ruling 11; inline in the original): a row of the object's transform, by value
static inline CVector3 UpRow(const CStaticObject* o) { return o->m_matrix.up; }
static inline CVector3 ForwardRow(const CStaticObject* o) { return o->m_matrix.front; }
static inline CVector3 RightRow(const CStaticObject* o) { return o->m_matrix.right; }
static inline CVector3 PositionRow(const CStaticObject* o) { return o->m_matrix.pos; }

void CStaticObject::GetUpward(CVector3& v) const {
    v = UpRow(this);
}

void CStaticObject::GetForward(CVector3& v) const {
    v = ForwardRow(this);
}

void CStaticObject::GetRightward(CVector3& v) const {
    v = RightRow(this);
}

void CStaticObject::GetPosition(CVector3& v) const {
    v = PositionRow(this);
}

void CStaticObject::GetTMLocalToWorld(CMatrix& matrix) const {
    matrix = m_matrix;
}
