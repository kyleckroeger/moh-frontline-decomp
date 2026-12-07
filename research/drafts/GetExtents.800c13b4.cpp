// tier A run 2026-12-02: [tE] 37 -> 35: box-family inline fabs (#undef fabs; __fabs, landed in box_sphere) and fabs order yx zy yy xy xx zz xz zx yz; z-column load order left (scratch/loop8/tE/notes.md).
// best WIP (harvest1, 2026-11-12): 37 real lines (was 45; index said 45), from
// scratch/loop3/geometry/bge/best_split_4_d0m.cpp: declaration order xx..zz and the fabs terms
// reordered; the local fabs override is gone. Left: FPR colouring.
// mB 2026-12-06: onto CVector3.h/CMatrix.h/CVolBox.h (m_basisX/Y/Z): 35 unchanged.
#include <math.h>
#undef fabs
inline double fabs(double x) { return __fabs(x); }
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CVolBox.h"

void CVolBox::GetExtents(CVector3& min, CVector3& max) const {
    float xx, xy, xz, yx, yy, yz, zx, zy, zz;
    zy = fabs(m_halfHeight * m_basisZ.y);
    yx = fabs(m_halfDepth * m_basisY.x);
    yy = fabs(m_halfDepth * m_basisY.y);
    xy = fabs(m_halfWidth * m_basisX.y);
    zz = fabs(m_halfHeight * m_basisZ.z);
    xz = fabs(m_halfWidth * m_basisX.z);
    zx = fabs(m_halfHeight * m_basisZ.x);
    yz = fabs(m_halfDepth * m_basisY.z);
    xx = fabs(m_halfWidth * m_basisX.x);

    min.x = m_center.x - xx - yx - zx;
    min.y = m_center.y - xy - yy - zy;
    min.z = m_center.z - xz - yz - zz;
    max.x = m_center.x + xx + yx + zx;
    max.y = m_center.y + xy + yy + zy;
    max.z = m_center.z + xz + yz + zz;
}
