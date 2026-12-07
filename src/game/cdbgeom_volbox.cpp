// A fragment of cdbgeom.cpp (0x8006f44c): CCDBVolBox's collision tests
// against planes (the plane distance of the centre less the box's projected
// half extents: 1 beyond the contact epsilon, 3 behind it, else 2), capsules
// (CVolBox's test, called directly), CSG volumes (no collision), animated
// volumes (tested as spheres) and spheres (the squared distance from the
// sphere's centre, in box coordinates, to the box, against the radius: same
// 1/3/2 codes). The box-space vectors are built by the three-float
// constructor (its arguments are evaluated right to left, z first). The file
// name is this project's; the original record is cdbgeom.cpp. The classes come
// from the mangled symbols; CCDBVolBox derives from CVolBox (its capsule test
// calls CVolBox's), IVolume's and CVolBox's virtual functions are declared in
// the order of __vt__7IVolume and __vt__7CVolBox, and CAnimatedVolume derives
// from CVolSphere. CCDBVolBox overrides them all but Create, TransformedCopy,
// TestVisibility and GetExtents (CVolBox's in its table). Its sphere test is
// the class's key function (the destructor and the earlier overrides are inline,
// weak in the original), so this unit compiles with RTTI on and owns
// cdbgeom.cpp's CCDBVolBox virtual table and RTTI records (the start of the
// file's .data), without merging its neighbours (a stepping stone, accepted
// 2026-11-13: docs/Remaining.md). game/CCDBVolBox.h declares the sphere test first
// (the key function); its in-class destructor and CVolBox test are weak duplicates
// of cdbgeom's copies. The result codes are inferred; fabs is the
// inline double function of the MSL math header. Constants are the file's
// .sdata2 pool entries.
#include <math.h>
#undef fabs
inline double fabs(double x) { return __fabs(x); }

class CMatrix;
class CDrawContext;



#include "game/CVector3.h"

class CTriangle;
// Inferred plane view: the normal and the distance from the origin.
#include "game/CPlane.h"

class CLine3;
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CVolFiber;
class CCDBObject;
class CWorldVolume;
class CAnimatedVolume;

#include "game/CCollision.h"


#include "game/IVolume.h"


#include "game/CCSGVolume.h"


#include "game/CVolSphere.h"


#include "game/CVolCapsule.h"


#include "game/CVolBox.h"

extern const float CONTACT_EPSILON;

#include "game/CCDBVolBox.h"

class CAnimatedVolume : public CVolSphere {
public:
};

int CCDBVolBox::TestCollision(const CPlane& plane, CCollision&, bool) const {
    CVector3 proj(m_basisX.Dot(plane.m_normal), m_basisY.Dot(plane.m_normal), m_basisZ.Dot(plane.m_normal));
    float width = (float)fabs(proj.d.v[0]);
    float depth = (float)fabs(proj.d.v[1]);
    float height = (float)fabs(proj.d.v[2]);
    float separation = plane.GetDistance(m_center) - (width * m_halfWidth + depth * m_halfDepth + height * m_halfHeight);
    if (separation > CONTACT_EPSILON)
        return 1;
    if (separation < -CONTACT_EPSILON)
        return 3;
    return 2;
}

int CCDBVolBox::TestCollision(const CVolCapsule& other, CCollision& collision, bool flag) const {
    return CVolBox::TestCollision(other, collision, flag);
}

int CCDBVolBox::TestCollision(const CCSGVolume&, CCollision&, bool) const {
    return false;
}

int CCDBVolBox::TestCollision(const CAnimatedVolume& other, CCollision& collision, bool flag) const {
    return TestCollision((const CVolSphere&)other, collision, flag);
}

int CCDBVolBox::TestCollision(const CVolSphere& sphere, CCollision&, bool) const {
    const CVector3& center = sphere.GetCenter();
    CVector3 diff;
    diff.d.v[0] = center.d.v[0] - m_center.d.v[0];
    diff.d.v[1] = center.d.v[1] - m_center.d.v[1];
    diff.d.v[2] = center.d.v[2] - m_center.d.v[2];
    CVector3 local(m_basisX.Dot(diff), m_basisY.Dot(diff), m_basisZ.Dot(diff));
    float a0 = (float)fabs(local.d.v[0]);
    float a1 = (float)fabs(local.d.v[1]);
    float a2 = (float)fabs(local.d.v[2]);
    float distSq;
    float separation;
    distSq = 0.0f;
    if (a0 > m_halfWidth) {
        float d = a0 - m_halfWidth;
        distSq += d * d;
    }
    if (a1 > m_halfDepth) {
        float d = a1 - m_halfDepth;
        distSq += d * d;
    }
    if (a2 > m_halfHeight) {
        float d = a2 - m_halfHeight;
        distSq += d * d;
    }
    separation = sqrtf(distSq) - sphere.GetRadius();
    if (separation > CONTACT_EPSILON)
        return 1;
    if (separation < -CONTACT_EPSILON)
        return 3;
    return 2;
}
