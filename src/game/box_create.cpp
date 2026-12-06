// A fragment of box.cpp (0x800c52d0): CVolBox::TransformedCopy (copies the
// three floats, transforms three vectors as directions and the last as a
// point by the matrix), CVolBox::Create allocates a new,
// default-constructed box (80 bytes) through DWI_alloc (no name, flag 1024;
// the inline class operator new is inferred from the call; the inline
// constructors set the IVolume and CVolBox virtual tables), and the
// assignment operator (unless assigning to itself: three floats and four
// 16-byte vectors). IVolume and CVolBox are named by the mangled symbols;
// IVolume's virtual functions are declared in the order of __vt__7IVolume,
// CVolBox declares its destructor first (defined elsewhere, so its virtual
// table is not emitted here), and its members are inferred from the copy
// (their meaning is not known). The rest of the file is not part of this
// unit.
void* DWI_alloc(const char*, int, int);

class CVector3 {
public:
    union {
        struct {
            float x;
            float y;
            float z;
            float w;
        };
        double pair[2];
    };
} __attribute__((aligned(8)));

class CMatrix {
public:
    void TransformVector(CVector3&, CVector3) const;
    void TransformPoint(CVector3&, CVector3) const;
};
class CTriangle;
class CPlane;
class CLine3;
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CVolFiber;
class CCDBObject;
class CWorldVolume;
class CAnimatedVolume;
class CCollision;

#include "game/IVolume.h"


#include "game/CVolBox.h"


void CVolBox::TransformedCopy(const IVolume& volume, const CMatrix& matrix) {
    const CVolBox& other = (const CVolBox&)volume;

    m_halfWidth = other.m_halfWidth;
    m_halfDepth = other.m_halfDepth;
    m_halfHeight = other.m_halfHeight;
    matrix.TransformVector(m_basis[0], other.m_basis[0]);
    matrix.TransformVector(m_basis[1], other.m_basis[1]);
    matrix.TransformVector(m_basis[2], other.m_basis[2]);
    matrix.TransformPoint(m_center, other.m_center);
}

IVolume* CVolBox::Create() const {
    return new CVolBox;
}

CVolBox& CVolBox::operator=(const CVolBox& other) {
    if (&other != this) {
        m_halfWidth = other.m_halfWidth;
        m_halfDepth = other.m_halfDepth;
        m_halfHeight = other.m_halfHeight;
        m_basis[0] = other.m_basis[0];
        m_basis[1] = other.m_basis[1];
        m_basis[2] = other.m_basis[2];
        m_center = other.m_center;
    }
    return *this;
}
