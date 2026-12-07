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
    xz = fabs(hx.z);
    hy.Scale(m_basisY, m_halfDepth);
    xy = fabs(hx.y);
    hz.Scale(m_basisZ, m_halfHeight);
    xx = fabs(hx.x);
    yy = fabs(hy.y);
    yx = fabs(hy.x);
    zx = fabs(hz.x);
    min.x = m_center.x - xx - yx - zx;
    zy = fabs(hz.y);
    yz = fabs(hy.z);
    min.y = m_center.y - xy - yy - zy;
    zz = fabs(hz.z);
    min.z = m_center.z - xz - yz - zz;
    max.x = m_center.x + xx + yx + zx;
    max.y = m_center.y + xy + yy + zy;
    max.z = m_center.z + xz + yz + zz;
}
