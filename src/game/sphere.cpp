// sphere.cpp: CVolSphere, the whole file, with its vtable and the RTTI records of IVolume and
// CVolSphere: the extents and the view-frustum test; the collision tests against a triangle
// (none), a plane, a line (also a fiber's), a point and another sphere, and the tests that
// hand the pair to the other volume (the collision order swapped) or to the sphere test (an
// animated volume); the radius and centre accessors, TransformedCopy, Create (a new
// default-constructed sphere through DWI_alloc), the assignment and the destructor.
//
// The names come from the mangled symbols; IVolume's virtual functions are declared in the
// order of __vt__7IVolume and CVolSphere's new one (the CSG-volume test) follows
// __vt__10CVolSphere. IVolume's destructor is inline (weak in the original): its copy and
// IVolume's weak vtable are weak duplicates.
//
// Inferred, not in any mangled name: the int results of the tests, the members (radius at
// +12, centre at +16), the collision view (time, line flag, result), the contact record, the
// frustum and draw-context views, and the inline class operator new. CVector3, CMatrix,
// CLine3 and CPlane are the shared headers (since question 17 (B) CVector3's union operator=
// gives SetCenter's copy). The point helpers
// Compare/CompareSqrd are inferred inlines. The unit is compiled -inline auto,deferred, which
// emits the functions in reverse source order (and the RTTI name before the constants), so
// they are written last to first.
#include <math.h>

class CDrawContext;
class CTriangle;
class CLine3;
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CVolFiber;
class CCDBObject;
class CWorldVolume;
class CAnimatedVolume;
class CCSGVolume;

void* DWI_alloc(const char*, int, int);

/* file-private views (inferred) */
#include "game/CVector3.h"


#include "game/CVector4.h"

#include "game/CMatrix.h"


#include "game/CLine3.h"


#include "game/SClsnContact.h"


#include "game/CCollision.h"


#include "game/CPlane.h"


struct CFrustumPlane {
    float GetDistance(CVector3 point) const {
        return normal.d.v[0] * point.d.v[0] + normal.d.v[1] * point.d.v[1] + normal.d.v[2] * point.d.v[2] - distance;
    }

    CVector3 normal;
    float distance;
    unsigned char unknown14[12];
};

struct CFrustumView {
    unsigned char unknown000[128];
    CMatrix m_worldToView;
    CMatrix m_projection;
    unsigned char unknown100[80];
    CFrustumPlane planes[6];
};

union ClipFlags {
    struct {
        bool plane3 : 1;
        bool plane2 : 1;
        bool plane4 : 1;
        bool plane5 : 1;
        bool plane1 : 1;
        bool plane0 : 1;
    } bits;
    unsigned int all;
};

class CDrawContext {
public:
    unsigned char unknown00[0xd4];
    CFrustumView* m_view;
    unsigned char unknownD8[0x28];
    ClipFlags m_clipFlags;
    float m_screenMin[2];
    float m_screenMax[2];
};

extern const float CONTACT_EPSILON;
extern const float CONTACT_EPSILON_SQRD;

inline int Compare(float separation) {
    if (separation > CONTACT_EPSILON)
        return 1;
    if (separation < -CONTACT_EPSILON)
        return 3;
    return 2;
}

inline int CompareSqrd(float distSq) {
    if (-distSq > CONTACT_EPSILON_SQRD)
        return 1;
    if (distSq > CONTACT_EPSILON_SQRD)
        return 3;
    return 2;
}

#include "game/IVolume.h"


#include "game/CVolBox.h"

#include "game/CCDBObject.h"

class CVolCapsule : public IVolume {};
class CWorldVolume : public IVolume {};
#include "game/CCSGVolume.h"


class CVolFiber : public IVolume {
public:
    const CLine3& GetLine() const;
};

#include "game/CVolSphere.h"

#include "game/CAnimatedVolume.h"

CVolSphere::~CVolSphere() {
}

CVolSphere& CVolSphere::operator=(const CVolSphere& other) {
    m_radius = other.m_radius;
    m_center = other.m_center;
    return *this;
}

IVolume* CVolSphere::Create() const {
    return new CVolSphere;
}

void CVolSphere::TransformedCopy(const IVolume& other, const CMatrix& matrix) {
    const CVolSphere& sphere = (const CVolSphere&)other;
    matrix.TransformPoint(m_center, sphere.m_center);
    m_radius = sphere.m_radius;
}

void CVolSphere::SetCenter(CVector3 center) {
    m_center = center;
}

void CVolSphere::SetRadius(float radius) {
    m_radius = radius;
}

CVector3 CVolSphere::GetCenter() const {
    return m_center;
}

float CVolSphere::GetRadius() const {
    return m_radius;
}

int CVolSphere::TestCollision(const IVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolSphere::TestCollision(const CVolBox& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolSphere::TestCollision(const CVolSphere& other, CCollision& collision, bool flag) const {
    CVector3 direction;
    direction.d.v[0] = other.m_center.d.v[0] - m_center.d.v[0];
    direction.d.v[1] = other.m_center.d.v[1] - m_center.d.v[1];
    direction.d.v[2] = other.m_center.d.v[2] - m_center.d.v[2];
    float distance = sqrtf(direction.d.v[0] * direction.d.v[0] + direction.d.v[1] * direction.d.v[1] +
                           direction.d.v[2] * direction.d.v[2]);
    if (distance != 0.0f) {
        direction.d.v[0] *= 1.0f / distance;
        direction.d.v[1] *= 1.0f / distance;
        direction.d.v[2] *= 1.0f / distance;
    }
    float separation = distance - (m_radius + other.m_radius);
    int result;
    if (separation > CONTACT_EPSILON)
        result = 1;
    else if (separation < -CONTACT_EPSILON)
        result = 3;
    else
        result = 2;
    if (flag) {
        if (result > collision.m_result)
            collision.m_result = result;
        if (result == 2) {
            SClsnContact contact;
            contact.m_depth = separation;
            float radius = m_radius;
            contact.m_normal = direction;
            direction.d.v[0] *= radius;
            direction.d.v[1] *= radius;
            direction.d.v[2] *= radius;
            contact.m_position.d.v[0] = m_center.d.v[0] + direction.d.v[0];
            contact.m_position.d.v[1] = m_center.d.v[1] + direction.d.v[1];
            contact.m_position.d.v[2] = m_center.d.v[2] + direction.d.v[2];
            contact.m_tri = 0;
            collision.AddContact(contact);
        }
    }
    return result;
}

int CVolSphere::TestCollision(const CAnimatedVolume& other, CCollision& collision, bool flag) const {
    return TestCollision((const CVolSphere&)other, collision, flag);
}

int CVolSphere::TestCollision(const CCSGVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolSphere::TestCollision(const CWorldVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolSphere::TestCollision(const CVolCapsule& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolSphere::TestCollision(const CVolFiber& other, CCollision& collision, bool flag) const {
    collision.m_scaleTime = 1;
    return TestCollision(other.GetLine(), collision, flag);
}

int CVolSphere::TestCollision(const CCDBObject& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolSphere::TestCollision(CVector3 point, CCollision& collision, bool flag) const {
    CVector3 direction;
    direction.d.v[0] = point.d.v[0] - m_center.d.v[0];
    direction.d.v[1] = point.d.v[1] - m_center.d.v[1];
    direction.d.v[2] = point.d.v[2] - m_center.d.v[2];
    float distance = sqrtf(direction.d.v[0] * direction.d.v[0] + direction.d.v[1] * direction.d.v[1] +
                           direction.d.v[2] * direction.d.v[2]);
    if (distance != 0.0f) {
        direction.d.v[0] *= 1.0f / distance;
        direction.d.v[1] *= 1.0f / distance;
        direction.d.v[2] *= 1.0f / distance;
    }
    float separation = distance - m_radius;
    int result;
    if (separation > CONTACT_EPSILON)
        result = 1;
    else if (separation < -CONTACT_EPSILON)
        result = 3;
    else
        result = 2;
    if (flag) {
        if (result > collision.m_result)
            collision.m_result = result;
        if (result == 2) {
            SClsnContact contact;
            contact.m_depth = separation;
            float radius = m_radius;
            contact.m_normal = direction;
            direction.d.v[0] *= radius;
            direction.d.v[1] *= radius;
            direction.d.v[2] *= radius;
            contact.m_position.d.v[0] = m_center.d.v[0] + direction.d.v[0];
            contact.m_position.d.v[1] = m_center.d.v[1] + direction.d.v[1];
            contact.m_position.d.v[2] = m_center.d.v[2] + direction.d.v[2];
            contact.m_tri = 0;
            collision.AddContact(contact);
        }
    }
    return result;
}

int CVolSphere::TestCollision(const CLine3& line, CCollision& collision, bool flag) const {
    CVector3 dir;
    CVector3 diff;
    CVector3 point;
    CVector3 normal;
    float t;
    int result;
    dir = line.GetDirection();
    const CVector3& start = line.GetStart();
    diff.d.v[0] = start.d.v[0] - m_center.d.v[0];
    diff.d.v[1] = start.d.v[1] - m_center.d.v[1];
    diff.d.v[2] = start.d.v[2] - m_center.d.v[2];
    float a = dir.LengthSq();
    float b = 2.0f * dir.Dot(diff);
    float distSq = diff.LengthSq();
    float c = distSq - m_radius * m_radius;
    if (a > 1e-05f) {
        float discr = b * b - 4.0f * a * c;
        if (discr < 0.0f) {
            if (flag && collision.m_result < 1)
                collision.m_result = 1;
            return 1;
        }
        if (discr > 1e-05f) {
            float root = sqrtf(discr);
            float inv = 0.5f / a;
            float t0 = inv * (-b - root);
            float t1 = inv * (-b + root);
            if (t0 > 1.0f || t1 < 0.0f) {
                if (flag && collision.m_result < 1)
                    collision.m_result = 1;
                return 1;
            }
            if (t0 >= 0.0f) {
                t = t0;
            } else if (collision.m_scaleTime) {
                t = 0.0f;
            } else {
                if (flag && collision.m_result < 3)
                    collision.m_result = 3;
                return 3;
            }
        } else {
            t = -b / (2.0f * a);
        }
    } else {
        collision.m_scale = 1.0f;
        float separation = diff.Length() - m_radius;
        int code = Compare(separation);
        if (collision.m_scaleTime && code == 3)
            code = 2;
        if (flag) {
            if (code > collision.m_result)
                collision.m_result = code;
            if (code == 2) {
                SClsnContact contact;
                contact.m_normal = diff;
                contact.m_depth = separation;
                contact.m_position = line.GetEnd();
                contact.m_normal.Unitize();
                contact.m_tri = 0;
                collision.AddContact(contact);
            }
        }
        return code;
    }
    if (t < 0.0f || t > 1.0f) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        return 1;
    }
    collision.m_scale = t;
    point.Scale(dir, t);
    point += line.GetStart();
    if (collision.m_scaleTime) {
        distSq = 0.0f;
        result = 2;
    } else {
        const CVector3& end = line.GetEnd();
        diff.d.v[0] = end.d.v[0] - point.d.v[0];
        diff.d.v[1] = end.d.v[1] - point.d.v[1];
        diff.d.v[2] = end.d.v[2] - point.d.v[2];
        distSq = diff.LengthSq();
        result = CompareSqrd(distSq);
        if (result != 2)
            result = 3;
    }
    if (flag) {
        if (result > collision.m_result)
            collision.m_result = result;
        if (result == 2) {
            normal.d.v[0] = point.d.v[0] - m_center.d.v[0];
            normal.d.v[1] = point.d.v[1] - m_center.d.v[1];
            normal.d.v[2] = point.d.v[2] - m_center.d.v[2];
            normal.Unitize();
            SClsnContact contact;
            contact.m_depth = -sqrtf(distSq);
            contact.m_position = point;
            contact.m_normal = normal;
            contact.m_tri = 0;
            collision.AddContact(contact);
        }
    }
    return result;
}

int CVolSphere::TestCollision(const CPlane& plane, CCollision& collision, bool flag) const {
    CVector3 center = m_center;
    float distance = plane.Dist(center) - m_radius;
    int result;
    if (distance > CONTACT_EPSILON)
        result = 1;
    else if (distance < -CONTACT_EPSILON)
        result = 3;
    else
        result = 2;
    if (flag) {
        if (result > collision.m_result)
            collision.m_result = result;
        if (result == 2) {
            SClsnContact contact;
            distance = -distance;
            contact.m_position.d.v[0] = distance * plane.m_normal.d.v[0];
            contact.m_position.d.v[1] = distance * plane.m_normal.d.v[1];
            contact.m_position.d.v[2] = distance * plane.m_normal.d.v[2];
            contact.m_position.d.v[0] += m_center.d.v[0];
            contact.m_position.d.v[1] += m_center.d.v[1];
            contact.m_position.d.v[2] += m_center.d.v[2];
            contact.m_normal.d.v[0] = -plane.m_normal.d.v[0];
            contact.m_normal.d.v[1] = -plane.m_normal.d.v[1];
            contact.m_normal.d.v[2] = -plane.m_normal.d.v[2];
            contact.m_tri = 0;
            collision.AddContact(contact);
        }
    }
    return result;
}

int CVolSphere::TestCollision(const CTriangle&, CCollision&, bool) const {
    return false;
}

bool CVolSphere::TestVisibility(CDrawContext& context) const {
    CFrustumView* view = context.m_view;
    CMatrix* projection = &view->m_projection;
    CVector3 point;
    view->m_worldToView.TransformPoint(point, m_center);
    CVector3 low(point.d.v[0] - m_radius, point.d.v[1] - m_radius, point.d.v[2]);
    CVector3 high(m_radius + point.d.v[0], m_radius + point.d.v[1], point.d.v[2]);
    CVector4 lowScreen;
    CVector4 highScreen;
    projection->Transform(lowScreen, low);
    projection->Transform(highScreen, high);
    float scale = 1.0f / lowScreen.w;
    context.m_screenMin[0] = scale * lowScreen.x;
    context.m_screenMin[1] = scale * lowScreen.y;
    scale = 1.0f / highScreen.w;
    context.m_screenMax[0] = scale * highScreen.x;
    context.m_screenMax[1] = scale * highScreen.y;
    ClipFlags outside;
    outside.all = 0;
    context.m_clipFlags.all = 0;
    float distance = view->planes[0].GetDistance(m_center);
    outside.bits.plane0 = distance - m_radius > 0.0f;
    context.m_clipFlags.bits.plane0 = distance + m_radius > 0.0f;
    distance = view->planes[1].GetDistance(m_center);
    outside.bits.plane1 = distance - m_radius > 0.0f;
    context.m_clipFlags.bits.plane1 = distance + m_radius > 0.0f;
    distance = view->planes[2].GetDistance(m_center);
    outside.bits.plane2 = distance - m_radius > 0.0f;
    context.m_clipFlags.bits.plane2 = distance + m_radius > 0.0f;
    distance = view->planes[3].GetDistance(m_center);
    outside.bits.plane3 = distance - m_radius > 0.0f;
    context.m_clipFlags.bits.plane3 = distance + m_radius > 0.0f;
    distance = view->planes[4].GetDistance(m_center);
    outside.bits.plane4 = distance - m_radius > 0.0f;
    context.m_clipFlags.bits.plane4 = distance + m_radius > 0.0f;
    distance = view->planes[5].GetDistance(m_center);
    outside.bits.plane5 = distance - m_radius > 0.0f;
    context.m_clipFlags.bits.plane5 = distance + m_radius > 0.0f;
    return outside.all == 0;
}

void CVolSphere::GetExtents(CVector3& min, CVector3& max) const {
    float radius = m_radius;
    min.d.v[0] = m_center.d.v[0] - radius;
    min.d.v[1] = m_center.d.v[1] - radius;
    min.d.v[2] = m_center.d.v[2] - radius;
    max.d.v[0] = m_center.d.v[0] + radius;
    max.d.v[1] = m_center.d.v[1] + radius;
    max.d.v[2] = m_center.d.v[2] + radius;
}
