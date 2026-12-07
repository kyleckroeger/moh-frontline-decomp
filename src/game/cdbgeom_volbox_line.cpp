// A fragment of cdbgeom.cpp (0x8006efc0): CCDBVolBox::TestCollision against
// a line, a slab test over the box's three axes: each axis clips the line
// parameter range by the projections of the centre offset and the direction
// (a direction nearly perpendicular to the axis misses when the offset is
// outside the half extent). An empty range, or one outside [0, 1], returns 1;
// otherwise 3 (the collision is not written). The file name is this
// project's; the original record is cdbgeom.cpp. The classes and functions
// are named by the mangled symbols; the members, the inline clip helper with
// by-value vectors and the result codes are inferred. // The vector helpers use the x, y, z view of CVector3 (its copies move
// doubleword pairs) and fabs is the inline double function of the MSL math
// header (the SDK macro form gives other register numbers). 
// Constants are the file's .sdata2 pool entries. The rest of the file is in
// other units.
#include <math.h>
#undef fabs
inline double fabs(double x) { return __fabs(x); }

class CMatrix;
class CTriangle;
class CPlane;
class CVolSphere;
class CVolCapsule;
class CVolFiber;
class CCDBObject;
class CWorldVolume;
class CAnimatedVolume;



#include "game/CVector3.h"


#include "game/CLine3.h"


class IVolume;

#include "game/SClsnContact.h"


#include "game/CCollision.h"


inline bool Clip(CVector3 axis, CVector3 offset, CVector3 dir, float half, float& tNear, float& tFar) {
    float e = axis.Dot(offset);
    float d = axis.Dot(dir);
    if ((float)fabs(d) > 1e-05f) {
        float inv = 1.0f / d;
        float t1 = inv * (e + half);
        float t2 = inv * (e - half);
        if (t1 > t2) {
            if (t2 > tNear)
                tNear = t2;
            if (t1 < tFar)
                tFar = t1;
        } else {
            if (t1 > tNear)
                tNear = t1;
            if (t2 < tFar)
                tFar = t2;
        }
        if (tNear > tFar)
            return false;
        if (tFar < 0.0f)
            return false;
    } else if (e > half || e < -half) {
        return false;
    }
    return true;
}

class IVolume {
public:
    virtual ~IVolume();
};

class CCDBVolBox : public IVolume {
public:
    int TestCollision(const CLine3&, CCollision&, bool) const;
    CVector3 GetAxis(int i) const { return m_axes[i]; }

    float m_half[3];
    CVector3 m_axes[3];
    CVector3 m_center;
};

int CCDBVolBox::TestCollision(const CLine3& line, CCollision&, bool) const {
    CVector3 dir;
    CVector3 offset;
    float tNear = -3.4028235e+38f;
    float tFar = 3.4028235e+38f;
    dir = line.GetDirection();
    const CVector3& start = line.GetStart();
    offset.d.v[0] = m_center.d.v[0] - start.d.v[0];
    offset.d.v[1] = m_center.d.v[1] - start.d.v[1];
    offset.d.v[2] = m_center.d.v[2] - start.d.v[2];
    const CVector3* rdir = &dir;
    const CVector3* roff = &offset;
    if (!Clip(GetAxis(0), *roff, *rdir, m_half[0], tNear, tFar))
        return 1;
    if (!Clip(GetAxis(1), *roff, *rdir, m_half[1], tNear, tFar))
        return 1;
    if (!Clip(GetAxis(2), *roff, *rdir, m_half[2], tNear, tFar))
        return 1;
    if (tNear > 1.0f || tFar < 0.0f)
        return 1;
    return 3;
}
