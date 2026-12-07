// A fragment of box.cpp (0x800c514c): CVolBox's depth and width (twice the
// half extents), SetCorners (the centre midway between the corners, each half
// extent the absolute projection of the centre's offset from the first
// corner on a basis row) and the shape setters. The depth, height and width
// setters store half their argument; SetBasis and SetCenter copy whole
// vectors.
// CVolBox, IVolume and CVector3 are named by the mangled symbols; the member
// layout (half extents at +4, basis rows at +16, centre at +64) is inferred
// from offsets. CVector3 is a view: its doubleword copies need an 8-byte
// aligned three-float body.


struct VECTOR3VIEW {
    float x;
    float y;
    float z;
} __attribute__((aligned(8)));

#include "game/CVector3.h"


#include "game/CVolBox.h"


float CVolBox::GetDepth() const {
    return 2.0f * m_halfDepth;
}

float CVolBox::GetWidth() const {
    return 2.0f * m_halfWidth;
}

void CVolBox::SetCorners(CVector3 a, CVector3 b) {
    m_center.d.v[0] = b.d.v[0] + a.d.v[0];
    m_center.d.v[1] = b.d.v[1] + a.d.v[1];
    m_center.d.v[2] = b.d.v[2] + a.d.v[2];
    m_center.d.v[0] *= 0.5f;
    m_center.d.v[1] *= 0.5f;
    m_center.d.v[2] *= 0.5f;
    float dx = m_center.d.v[0] - a.d.v[0];
    float dy = m_center.d.v[1] - a.d.v[1];
    float dz = m_center.d.v[2] - a.d.v[2];
    float t = m_basisZ.d.v[0] * dx + m_basisZ.d.v[1] * dy + m_basisZ.d.v[2] * dz;
    float h = m_basisY.d.v[0] * dx + m_basisY.d.v[1] * dy + m_basisY.d.v[2] * dz;
    float w = m_basisX.d.v[0] * dx + m_basisX.d.v[1] * dy + m_basisX.d.v[2] * dz;
    double fw = __fabs(w);
    double fh = __fabs(h);
    double ft = __fabs(t);
    m_halfWidth = fw;
    m_halfDepth = fh;
    m_halfHeight = ft;
}

void CVolBox::SetDepth(float depth) {
    m_halfDepth = 0.5f * depth;
}

void CVolBox::SetHeight(float height) {
    m_halfHeight = 0.5f * height;
}

void CVolBox::SetWidth(float width) {
    m_halfWidth = 0.5f * width;
}

void CVolBox::SetBasis(CVector3 x, CVector3 y, CVector3 z) {
    m_basisX = x;
    m_basisY = y;
    m_basisZ = z;
}

void CVolBox::SetCenter(CVector3 center) {
    m_center = center;
}
