// A fragment of box.cpp (0x800c13b4): CVolBox::GetExtents, the box's
// axis-aligned bounds: each basis row scaled by its half extent (CVector3's
// Scale), the absolute values of the nine components summed per axis, and the
// centre minus / plus those sums. The file name is this project's; the
// original record is box.cpp. The class and function are named by the mangled
// symbols; the statement order is the one that gives the original schedule;
// fabs is the box-family inline double function (box_visibility). The rest of
// the file is in other units.
#include <math.h>
#undef fabs
inline double fabs(double x) { return __fabs(x); }

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CVolBox.h"

void CVolBox::GetExtents(CVector3& min, CVector3& max) const {
    CVector3 hy;
    float xx, xy, xz, yx, yy, yz, zx, zy, zz;
    CVector3 hx;
    CVector3 hz;
    hx.Scale(m_basisX, m_halfWidth);
    xz = fabs(hx.d.v[2]);
    hy.Scale(m_basisY, m_halfDepth);
    xy = fabs(hx.d.v[1]);
    hz.Scale(m_basisZ, m_halfHeight);
    xx = fabs(hx.d.v[0]);
    yy = fabs(hy.d.v[1]);
    yx = fabs(hy.d.v[0]);
    zx = fabs(hz.d.v[0]);
    min.d.v[0] = m_center.d.v[0] - xx - yx - zx;
    zy = fabs(hz.d.v[1]);
    yz = fabs(hy.d.v[2]);
    min.d.v[1] = m_center.d.v[1] - xy - yy - zy;
    zz = fabs(hz.d.v[2]);
    min.d.v[2] = m_center.d.v[2] - xz - yz - zz;
    max.d.v[0] = m_center.d.v[0] + xx + yx + zx;
    max.d.v[1] = m_center.d.v[1] + xy + yy + zy;
    max.d.v[2] = m_center.d.v[2] + xz + yz + zz;
}
