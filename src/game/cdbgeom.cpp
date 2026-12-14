// cdbgeom.cpp: collision tests between a collision-database triangle (CCDBTriangle) or box (CCDBVolBox) and the
// volumes, lines and planes. Functions are in the reverse of the image's order (deferred code generation).
//
// The result codes: 1 apart, 2 in contact (within CONTACT_EPSILON), 3 overlapping.
//
// Inferred: the file-local helpers' names and the result codes' meaning. CCDBVolBox's destructor and its tests that
// call CVolBox's are inline in the header.
#include <math.h>
#include "game/CVector3.h"
#include "game/CLine3.h"
#include "game/CVolCapsule.h"
#include "game/CCDBTriangle.h"
#include "game/SClsnContact.h"
#include "game/CCollision.h"
#include "game/CVolSphere.h"
#include "game/CAnimatedVolume.h"
#include "game/DwiContainers.h"
#include "game/CDBFile.h"
#include "game/IVolume.h"
#include "game/CVolBox.h"
#include "game/CCDBVolBox.h"
#include "game/CCSGVolume.h"
#include "game/CVolFiber.h"
#include "game/CPlane.h"

#undef fabs
inline double fabs(double x) { return __fabs(x); }

extern const float CONTACT_EPSILON;

inline int Compare(float separation) {
    if (separation > CONTACT_EPSILON)
        return 1;
    if (separation < -CONTACT_EPSILON)
        return 3;
    return 2;
}

inline int CompareSphere(float sq, float r, float& sep) { sep = sqrtf(sq) - r; return Compare(sep); }

// Inferred: a value-returning float product. The original's colouring shows the product as an inline return temporary
// (the contact point's edge terms).
inline float MulV(float a, float b) { return a * b; }

inline void SetSum(CVector3& r, const CVector3& a, const CVector3& b) {
    r.d.v[0] = a.d.v[0] + b.d.v[0];
    r.d.v[1] = a.d.v[1] + b.d.v[1];
    r.d.v[2] = a.d.v[2] + b.d.v[2];
}

#define EDGE0(a, b, dist) \
    seg.SetSD(m_v0, e0); \
    line.GetSquaredDistanceBetweenSegments(seg, a, b, &dist)
#define EDGE1(a, b, dist) \
    seg.SetSD(m_v0, e1); \
    line.GetSquaredDistanceBetweenSegments(seg, a, b, &dist)
#define EDGE2(a, b, dist) \
    seg.SetSD(m_v1, e2); \
    line.GetSquaredDistanceBetweenSegments(seg, a, b, &dist)
#define POINT(p) \
    pt.d = GetNearestPoint(p, &fS0, &fT0).d; \
    delta.Sub(p, pt); \
    fSqrDist0 = delta.LengthSq()
#define TAKE() \
    if (fSqrDist0 < fSqrDist) { \
        fSqrDist = fSqrDist0; \
        fR = fR0; \
        fS = fS0; \
        fT = fT0; \
    }

inline int TestSphere(const CCDBTriangle* t, const CVolSphere& sphere, CCollision& collision, const CDBTri* tri, bool flag) {
    CVector3 nearest = t->GetNearestPoint(sphere.GetCenter(), 0, 0);
    const CVector3& center = sphere.GetCenter();
    CVector3 diff;
    diff.d.v[0] = center.d.v[0] - nearest.d.v[0];
    diff.d.v[1] = center.d.v[1] - nearest.d.v[1];
    diff.d.v[2] = center.d.v[2] - nearest.d.v[2];
    float distance = sqrtf(diff.d.v[0] * diff.d.v[0] + diff.d.v[1] * diff.d.v[1] + diff.d.v[2] * diff.d.v[2]);
    float separation = distance - sphere.GetRadius();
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
            float scale = 1.0f / distance;
            SClsnContact contact;
            contact.m_normal.d.v[0] = scale * diff.d.v[0];
            contact.m_normal.d.v[1] = scale * diff.d.v[1];
            contact.m_normal.d.v[2] = scale * diff.d.v[2];
            contact.m_position = nearest;
            contact.m_depth = separation;
            contact.m_tri = tri;
            collision.AddContact(contact);
        }
    }
    return result;
}

enum EBoxTriSeperatingAxis { kAxisNone };

#define FAIL() \
    { \
        if (flag && collision.m_result < 1) \
            collision.m_result = 1; \
        return 1; \
    }

/* Inferred: which side of the contact band a distance lies on. */
static inline int Classify(float d, float eps) {
    if (d > eps)
        return 1;
    if (d < -eps)
        return 3;
    return 2;
}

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

/* Inferred view: the three vertices. */
class CTriangle {
public:
    CVector3 m_vertices[3];
};

/* Inferred: the one-projection overload of separate (always inlined). */
static inline bool separate(float r, float p, EBoxTriSeperatingAxis axis, float& best, EBoxTriSeperatingAxis& bestAxis) {
    float d = (float)fabs(p) - r;
    if (Classify(d, CONTACT_EPSILON) == 1)
        return true;
    if ((float)fabs(d) < (float)fabs(best)) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

/* Inferred: the absolute value as a float. */
inline float Abs(float x) { return (float)fabs(x); }

/* separate's two- and three-projection overloads. The original calls them in CCDBTriangle's box test and has their
   bodies inlined in CCDBVolBox's triangle test. How its source said so is not known: here the inlined ones are copies
   with a name of their own (inferred). */
static inline bool separateInline(float r, float p0, float p1, float p2, EBoxTriSeperatingAxis axis, float& best, EBoxTriSeperatingAxis& bestAxis) {
    float d;
    if (p0 >= 0.0f) {
        float m = dwi::min(p1, p2);
        if (m > 0.0f)
            d = p0 - r;
        else
            d = p0 + m - r;
    } else {
        float m = dwi::max(p1, p2);
        if (m < 0.0f)
            d = -p0 - r;
        else
            d = -(p0 + m) - r;
    }
    if (Classify(d, CONTACT_EPSILON) == 1)
        return true;
    if ((float)fabs(d) < (float)fabs(best)) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

static inline bool separateInline(float r, float p0, float p1, EBoxTriSeperatingAxis axis, float& best, EBoxTriSeperatingAxis& bestAxis) {
    float d;
    if (p0 >= 0.0f) {
        if (p1 > 0.0f)
            p1 = 0.0f;
        d = p0 + p1 - r;
    } else {
        if (p1 < 0.0f)
            p1 = 0.0f;
        d = -(p0 + p1) - r;
    }
    if (Classify(d, CONTACT_EPSILON) == 1)
        return true;
    if ((float)fabs(d) < (float)fabs(best)) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

static bool separate(float r, float p0, float p1, float p2, EBoxTriSeperatingAxis axis, float& best, EBoxTriSeperatingAxis& bestAxis) {
    float d;
    if (p0 >= 0.0f) {
        float m = dwi::min(p1, p2);
        if (m > 0.0f)
            d = p0 - r;
        else
            d = p0 + m - r;
    } else {
        float m = dwi::max(p1, p2);
        if (m < 0.0f)
            d = -p0 - r;
        else
            d = -(p0 + m) - r;
    }
    if (Classify(d, CONTACT_EPSILON) == 1)
        return true;
    if ((float)fabs(d) < (float)fabs(best)) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

static bool separate(float r, float p0, float p1, EBoxTriSeperatingAxis axis, float& best, EBoxTriSeperatingAxis& bestAxis) {
    float d;
    if (p0 >= 0.0f) {
        if (p1 > 0.0f)
            p1 = 0.0f;
        d = p0 + p1 - r;
    } else {
        if (p1 < 0.0f)
            p1 = 0.0f;
        d = -(p0 + p1) - r;
    }
    if (Classify(d, CONTACT_EPSILON) == 1)
        return true;
    if ((float)fabs(d) < (float)fabs(best)) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

CCDBVolBox::CCDBVolBox(const CDBBox& box) {
    CVector3 right(box.basis[0]);
    CVector3 forward(box.basis[1]);
    CVector3 up(box.basis[2]);
    CVector3 center(box.center);
    SetBasis(right, forward, up);
    SetCenter(center);
    SetWidth(box.width);
    SetDepth(box.depth);
    SetHeight(box.height);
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

int CCDBVolBox::TestCollision(const CAnimatedVolume& other, CCollision& collision, bool flag) const {
    return TestCollision((const CVolSphere&)other, collision, flag);
}

int CCDBVolBox::TestCollision(const CCSGVolume&, CCollision&, bool) const {
    return false;
}

int CCDBVolBox::TestCollision(const CVolCapsule& other, CCollision& collision, bool flag) const {
    return CVolBox::TestCollision(other, collision, flag);
}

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

int CCDBVolBox::TestCollision(const CVolFiber& fiber, CCollision& collision, bool flag) const {
    collision.m_scaleTime = 1;
    return TestCollision(fiber.GetLine(), collision, flag);
}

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
    if (!Clip(GetAxis(0), *roff, *rdir, m_halfWidth, tNear, tFar))
        return 1;
    if (!Clip(GetAxis(1), *roff, *rdir, m_halfDepth, tNear, tFar))
        return 1;
    if (!Clip(GetAxis(2), *roff, *rdir, m_halfHeight, tNear, tFar))
        return 1;
    if (tNear > 1.0f || tFar < 0.0f)
        return 1;
    return 3;
}

int CCDBVolBox::TestCollision(const CTriangle& tri, CCollision&, bool) const {
    CVector3 diff;
    CVector3 e0;
    CVector3 e1;
    CVector3 normal;
    float best = 3.4028235e38f;
    EBoxTriSeperatingAxis bestAxis;
    diff.Sub(tri.m_vertices[0], m_center);
    e0.Sub(tri.m_vertices[1], tri.m_vertices[0]);
    e1.Sub(tri.m_vertices[2], tri.m_vertices[0]);
    float a0e1 = e1.Dot(m_basisX);
    float a0e0 = e0.Dot(m_basisX);
    float a0d = diff.Dot(m_basisX);
    if (separateInline(m_halfWidth, a0d, a0e0, a0e1, (EBoxTriSeperatingAxis)1, best, bestAxis))
        return 1;
    float a1e1 = e1.Dot(m_basisY);
    float a1e0 = e0.Dot(m_basisY);
    float a1d = diff.Dot(m_basisY);
    if (separateInline(m_halfDepth, a1d, a1e0, a1e1, (EBoxTriSeperatingAxis)2, best, bestAxis))
        return 1;
    float a2e1 = e1.Dot(m_basisZ);
    float a2e0 = e0.Dot(m_basisZ);
    float a2d = diff.Dot(m_basisZ);
    if (separateInline(m_halfHeight, a2d, a2e0, a2e1, (EBoxTriSeperatingAxis)3, best, bestAxis))
        return 1;
    normal.Cross(e0, e1);
    normal.Unitize();
    float nd = normal.Dot(diff);
    float a2n = m_basisZ.Dot(normal);
    float a1n = m_basisY.Dot(normal);
    float a0n = m_basisX.Dot(normal);
    float b0n = Abs(a0n);
    float b1n = Abs(a1n);
    float b2n = Abs(a2n);
    float r4 = b0n * m_halfWidth + b1n * m_halfDepth + b2n * m_halfHeight;
    if (separate(r4, nd, (EBoxTriSeperatingAxis)4, best, bestAxis))
        return 1;
    CVector3 cross00;
    cross00.Cross(m_basisX, e0);
    float c00 = cross00.Dot(diff);
    float b2e0 = Abs(a2e0);
    float b1e0 = Abs(a1e0);
    float r5 = m_halfDepth * b2e0 + m_halfHeight * b1e0;
    if (separateInline(r5, c00, a0n, (EBoxTriSeperatingAxis)5, best, bestAxis))
        return 1;
    CVector3 cross01;
    cross01.Cross(m_basisX, e1);
    float c01 = cross01.Dot(diff);
    float b2e1 = Abs(a2e1);
    float b1e1 = Abs(a1e1);
    float r6 = m_halfDepth * b2e1 + m_halfHeight * b1e1;
    if (separateInline(r6, c01, -a0n, (EBoxTriSeperatingAxis)6, best, bestAxis))
        return 1;
    float a1e2 = a1e1 - a1e0;
    float a2e2 = a2e1 - a2e0;
    float b2e2 = Abs(a2e2);
    float b1e2 = Abs(a1e2);
    float r7 = m_halfDepth * b2e2 + m_halfHeight * b1e2;
    if (separateInline(r7, c01 - c00, -a0n, (EBoxTriSeperatingAxis)7, best, bestAxis))
        return 1;
    CVector3 cross10;
    cross10.Cross(m_basisY, e0);
    float c10 = cross10.Dot(diff);
    float b0e0 = Abs(a0e0);
    float r8 = m_halfWidth * b2e0 + m_halfHeight * b0e0;
    if (separateInline(r8, c10, a1n, (EBoxTriSeperatingAxis)8, best, bestAxis))
        return 1;
    CVector3 cross11;
    cross11.Cross(m_basisY, e1);
    float c11 = cross11.Dot(diff);
    float b0e1 = Abs(a0e1);
    float r9 = m_halfWidth * b2e1 + m_halfHeight * b0e1;
    if (separateInline(r9, c11, -a1n, (EBoxTriSeperatingAxis)9, best, bestAxis))
        return 1;
    float a0e2 = a0e1 - a0e0;
    float b0e2 = Abs(a0e2);
    float r10 = m_halfWidth * b2e2 + m_halfHeight * b0e2;
    if (separateInline(r10, c11 - c10, -a1n, (EBoxTriSeperatingAxis)10, best, bestAxis))
        return 1;
    CVector3 cross20;
    cross20.Cross(m_basisZ, e0);
    float c20 = cross20.Dot(diff);
    float r11 = m_halfWidth * b1e0 + m_halfDepth * b0e0;
    if (separateInline(r11, c20, a2n, (EBoxTriSeperatingAxis)11, best, bestAxis))
        return 1;
    CVector3 cross21;
    cross21.Cross(m_basisZ, e1);
    float c21 = cross21.Dot(diff);
    float r12 = m_halfWidth * b1e1 + m_halfDepth * b0e1;
    if (separateInline(r12, c21, -a2n, (EBoxTriSeperatingAxis)12, best, bestAxis))
        return 1;
    float r13 = m_halfWidth * b1e2 + m_halfDepth * b0e2;
    if (separateInline(r13, c21 - c20, -a2n, (EBoxTriSeperatingAxis)13, best, bestAxis))
        return 1;
    return Classify(best, CONTACT_EPSILON);
}

CCDBTriangle::CCDBTriangle(const CDBTri& tri) {
    m_v0.Set(tri.m_verts[0]->x, tri.m_verts[0]->y, tri.m_verts[0]->z);
    m_v1.Set(tri.m_verts[1]->x, tri.m_verts[1]->y, tri.m_verts[1]->z);
    m_v2.Set(tri.m_verts[2]->x, tri.m_verts[2]->y, tri.m_verts[2]->z);
}

int CCDBTriangle::TestCollision(const CLine3& line, CCollision& collision, const CDBTri* tri, bool flag) const {
    if (!collision.m_scaleTime && tri->m_info.m_bytes.m_noLine)
        return 1;
    CVector3 dir;
    CVector3 point;
    CVector3 normal;
    CVector3 e1;
    CVector3 e2;
    e1.Sub(m_v1, m_v0);
    e2.Sub(m_v2, m_v0);
    dir = line.GetDirection();
    CVector3 p;
    p.Cross(dir, e2);
    float det = e1.Dot(p);
    if ((float)fabs(det) < 1e-05f) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        return 1;
    }
    float inv = 1.0f / det;
    CVector3 s;
    s.Sub(line.GetStart(), m_v0);
    float u = inv * s.Dot(p);
    if (u < 0.0f || u > 1.0f) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        return 1;
    }
    CVector3 q;
    q.Cross(s, e1);
    float v = inv * dir.Dot(q);
    if (v < 0.0f || u + v > 1.0f) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        return 1;
    }
    float t = inv * e2.Dot(q);
    if (t < 0.0f || t > 1.0f) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        return 1;
    }
    if (flag)
        collision.ClearContacts();
    point.Scale(dir, t);
    point += line.GetStart();
    collision.m_scale = t;
    CVector3 rest;
    rest.Sub(point, line.GetEnd());
    dir.Unitize();
    float separation = dir.Dot(rest);
    int result = Compare(separation);
    if (flag) {
        if (collision.m_scaleTime) {
            result = 2;
            separation = 0.0f;
        }
        if (result > collision.m_result)
            collision.m_result = result;
        if (result == 2) {
            SClsnContact contact;
            normal.Cross(e1, e2);
            normal.Unitize();
            contact.m_position = point;
            contact.m_normal = normal;
            contact.m_depth = separation;
            contact.m_tri = tri;
            collision.AddContact(contact);
        }
    }
    return result;
}

int CCDBTriangle::TestCollision(const CVolBox& box, CCollision& collision, const CDBTri* tri, bool flag) const {
    SClsnContact contact;
    CVector3 e0;
    CVector3 e1;
    CVector3 normal;
    CVector3 diff;
    CVector3 p;
    CVector3 e2;
    float h2;
    float h0;
    float h1;
    float best = 3.4028235e38f;
    EBoxTriSeperatingAxis bestAxis = (EBoxTriSeperatingAxis)0;
    diff.Sub(m_v0, box.GetCenter());
    e0.Sub(m_v1, m_v0);
    e1.Sub(m_v2, m_v0);
    e2.Sub(m_v2, m_v1);
    h0 = box.m_halfWidth;
    CVector3 a0 = box.GetAxis(0);
    p.DotDotDot(diff, e0, e1, a0);
    if (separate(h0, p.d.c.x, p.d.c.y, p.d.c.z, (EBoxTriSeperatingAxis)1, best, bestAxis))
        FAIL();
    h1 = box.m_halfDepth;
    CVector3 a1 = box.GetAxis(1);
    p.DotDotDot(diff, e0, e1, a1);
    if (separate(h1, p.d.c.x, p.d.c.y, p.d.c.z, (EBoxTriSeperatingAxis)2, best, bestAxis))
        FAIL();
    h2 = box.m_halfHeight;
    CVector3 a2 = box.GetAxis(2);
    p.DotDotDot(diff, e0, e1, a2);
    if (separate(h2, p.d.c.x, p.d.c.y, p.d.c.z, (EBoxTriSeperatingAxis)3, best, bestAxis))
        FAIL();
    normal.Cross(e0, e1);
    normal.Normalize();
    p.DotDotDot(a0, a1, a2, normal);
    p.d.c.x = fabs(p.d.c.x);
    p.d.c.y = fabs(p.d.c.y);
    p.d.c.z = fabs(p.d.c.z);
    if (separate(p.d.c.x * h0 + p.d.c.y * h1 + p.d.c.z * h2, normal.Dot(diff), (EBoxTriSeperatingAxis)4, best, bestAxis))
        FAIL();
    CVector3 c00;
    c00.Cross(a0, e0);
    if (c00.Length() > 0.001f) {
        c00.Normalize();
        float q0 = c00.Dot(diff);
        float q1 = c00.Dot(e1);
        if (separate(h1 * (float)fabs(a1.Dot(c00)) + h2 * (float)fabs(a2.Dot(c00)), q0, q1, (EBoxTriSeperatingAxis)5, best, bestAxis))
            FAIL();
    }
    CVector3 c01;
    c01.Cross(a0, e1);
    if (c01.Normalize() > 0.001f) {
        float q0 = c01.Dot(diff);
        float q1 = c01.Dot(e0);
        if (separate(h1 * (float)fabs(a1.Dot(c01)) + h2 * (float)fabs(a2.Dot(c01)), q0, q1, (EBoxTriSeperatingAxis)6, best, bestAxis))
            FAIL();
    }
    CVector3 c02;
    c02.Cross(a0, e2);
    if (c02.Normalize() > 0.001f) {
        p.DotDotDot(diff, e0, e1, c02);
        float q0 = p.d.c.x;
        float q1 = p.d.c.y;
        float q2 = p.d.c.z;
        if (separate(h1 * (float)fabs(a1.Dot(c02)) + h2 * (float)fabs(a2.Dot(c02)), q0, q1, q2, (EBoxTriSeperatingAxis)7, best, bestAxis))
            FAIL();
    }
    CVector3 c10;
    c10.Cross(a1, e0);
    if (c10.Normalize() > 0.001f) {
        float q0 = c10.Dot(diff);
        float q1 = c10.Dot(e1);
        if (separate(h0 * (float)fabs(a0.Dot(c10)) + h2 * (float)fabs(a2.Dot(c10)), q0, q1, (EBoxTriSeperatingAxis)8, best, bestAxis))
            FAIL();
    }
    CVector3 c11;
    c11.Cross(a1, e1);
    if (c11.Normalize() > 0.001f) {
        float q0 = c11.Dot(diff);
        float q1 = c11.Dot(e0);
        if (separate(h0 * (float)fabs(a0.Dot(c11)) + h2 * (float)fabs(a2.Dot(c11)), q0, q1, (EBoxTriSeperatingAxis)9, best, bestAxis))
            FAIL();
    }
    CVector3 c12;
    c12.Cross(a1, e2);
    if (c12.Normalize() > 0.001f) {
        p.DotDotDot(diff, e0, e1, c12);
        float q0 = p.d.c.x;
        float q1 = p.d.c.y;
        float q2 = p.d.c.z;
        if (separate(h0 * (float)fabs(a0.Dot(c12)) + h2 * (float)fabs(a2.Dot(c12)), q0, q1, q2, (EBoxTriSeperatingAxis)10, best, bestAxis))
            FAIL();
    }
    CVector3 c20;
    c20.Cross(a2, e0);
    if (c20.Normalize() > 0.001f) {
        float q0 = c20.Dot(diff);
        float q1 = c20.Dot(e1);
        if (separate(h0 * (float)fabs(a0.Dot(c20)) + h1 * (float)fabs(a1.Dot(c20)), q0, q1, (EBoxTriSeperatingAxis)11, best, bestAxis))
            FAIL();
    }
    CVector3 c21;
    c21.Cross(a2, e1);
    if (c21.Normalize() > 0.001f) {
        float q0 = c21.Dot(diff);
        float q1 = c21.Dot(e0);
        if (separate(h0 * (float)fabs(a0.Dot(c21)) + h1 * (float)fabs(a1.Dot(c21)), q0, q1, (EBoxTriSeperatingAxis)12, best, bestAxis))
            FAIL();
    }
    CVector3 c22;
    c22.Cross(a2, e2);
    if (c22.Normalize() > 0.001f) {
        p.DotDotDot(diff, e0, e1, c22);
        float q0 = p.d.c.x;
        float q1 = p.d.c.y;
        float q2 = p.d.c.z;
        if (separate(h0 * (float)fabs(a0.Dot(c22)) + h1 * (float)fabs(a1.Dot(c22)), q0, q1, q2, (EBoxTriSeperatingAxis)13, best, bestAxis))
            FAIL();
    }
    int code = Compare(best);
    if (flag) {
        if (code > collision.m_result)
            collision.m_result = code;
        if (code == 2) {
            contact.m_depth = best;
            switch (bestAxis) {
            case 1: contact.m_normal = a0; break;
            case 2: contact.m_normal = a1; break;
            case 3: contact.m_normal = a2; break;
            case 4: contact.m_normal = normal; break;
            case 5: contact.m_normal = c00; break;
            case 6: contact.m_normal = c01; break;
            case 7: contact.m_normal = c02; break;
            case 8: contact.m_normal = c10; break;
            case 9: contact.m_normal = c11; break;
            case 10: contact.m_normal = c12; break;
            case 11: contact.m_normal = c20; break;
            case 12: contact.m_normal = c21; break;
            case 13: contact.m_normal = c22; break;
            }
            contact.m_tri = tri;
            collision.AddContact(contact);
        }
    }
    return code;
}

CVector3 CCDBTriangle::GetNearestPoint(CVector3 point, float* outS, float* outT) const {
    CVector3 e0;
    CVector3 e1;
    CVector3 diff;
    float a01, a00, b1, b0, a11;
    e0.d.v[0] = m_v1.d.v[0] - m_v0.d.v[0];
    e0.d.v[1] = m_v1.d.v[1] - m_v0.d.v[1];
    e0.d.v[2] = m_v1.d.v[2] - m_v0.d.v[2];
    e1.d.v[0] = m_v2.d.v[0] - m_v0.d.v[0];
    e1.d.v[1] = m_v2.d.v[1] - m_v0.d.v[1];
    e1.d.v[2] = m_v2.d.v[2] - m_v0.d.v[2];
    diff.d.v[1] = m_v0.d.v[1] - point.d.v[1];
    diff.d.v[0] = m_v0.d.v[0] - point.d.v[0];
    diff.d.v[2] = m_v0.d.v[2] - point.d.v[2];
    b0 = diff.Dot(e0);
    a01 = e1.Dot(e0);
    a00 = e0.Dot(e0);
    b1 = diff.Dot(e1);
    a11 = e1.Dot(e1);
    float det = fabs(a00 * a11 - a01 * a01);
    float s = a01 * b1 - a11 * b0;
    float t = a01 * b0 - a00 * b1;

    if (s + t <= det) {
        if (s < 0.0f) {
            if (t < 0.0f) {
                if (b0 < 0.0f) {
                    t = 0.0f;
                    if (-b0 >= a00)
                        s = 1.0f;
                    else
                        s = -b0 / a00;
                } else {
                    s = 0.0f;
                    if (b1 >= 0.0f)
                        t = 0.0f;
                    else if (-b1 >= a11)
                        t = 1.0f;
                    else
                        t = -b1 / a11;
                }
            } else {
                s = 0.0f;
                if (b1 >= 0.0f)
                    t = 0.0f;
                else if (-b1 >= a11)
                    t = 1.0f;
                else
                    t = -b1 / a11;
            }
        } else if (t < 0.0f) {
            t = 0.0f;
            if (b0 >= 0.0f)
                s = 0.0f;
            else if (-b0 >= a00)
                s = 1.0f;
            else
                s = -b0 / a00;
        } else {
            float inverse = 1.0f / det;
            s *= inverse;
            t *= inverse;
        }
    } else {
        if (s < 0.0f) {
            float tmp0 = a01 + b0;
            float tmp1 = a11 + b1;
            if (tmp1 > tmp0) {
                float numer = tmp1 - tmp0;
                float denom = a00 - 2.0f * a01 + a11;
                if (numer >= denom) {
                    s = 1.0f;
                    t = 0.0f;
                } else {
                    s = numer / denom;
                    t = 1.0f - s;
                }
            } else {
                s = 0.0f;
                if (tmp1 <= 0.0f)
                    t = 1.0f;
                else if (b1 >= 0.0f)
                    t = 0.0f;
                else
                    t = -b1 / a11;
            }
        } else if (t < 0.0f) {
            float tmp0 = a01 + b1;
            float tmp1 = a00 + b0;
            if (tmp1 > tmp0) {
                float numer = tmp1 - tmp0;
                float denom = a00 - 2.0f * a01 + a11;
                if (numer >= denom) {
                    t = 1.0f;
                    s = 0.0f;
                } else {
                    t = numer / denom;
                    s = 1.0f - t;
                }
            } else {
                t = 0.0f;
                if (tmp1 <= 0.0f)
                    s = 1.0f;
                else if (b0 >= 0.0f)
                    s = 0.0f;
                else
                    s = -b0 / a00;
            }
        } else {
            float numer = a11 + b1 - a01 - b0;
            if (numer <= 0.0f) {
                s = 0.0f;
                t = 1.0f;
            } else {
                float denom = a00 - 2.0f * a01 + a11;
                if (numer >= denom) {
                    s = 1.0f;
                    t = 0.0f;
                } else {
                    s = numer / denom;
                    t = 1.0f - s;
                }
            }
        }
    }

    CVector3 result;
    float sx = s * e0.d.v[0];
    float sy = s * e0.d.v[1];
    float sz = s * e0.d.v[2];
    result.d.v[0] = m_v0.d.v[0] + sx;
    result.d.v[1] = m_v0.d.v[1] + sy;
    result.d.v[2] = m_v0.d.v[2] + sz;
    float tx = t * e1.d.v[0];
    float ty = t * e1.d.v[1];
    float tz = t * e1.d.v[2];
    result.d.v[0] = result.d.v[0] + tx;
    result.d.v[1] = result.d.v[1] + ty;
    result.d.v[2] = result.d.v[2] + tz;
    if (outS)
        *outS = s;
    if (outT)
        *outT = t;
    return result;
}

int CCDBTriangle::TestCollision(const CVolSphere& sphere, CCollision& collision, const CDBTri* tri, bool flag) const {
    CVector3 nearest = GetNearestPoint(sphere.GetCenter(), 0, 0);
    const CVector3& center = sphere.GetCenter();
    CVector3 diff;
    diff.d.v[0] = center.d.v[0] - nearest.d.v[0];
    diff.d.v[1] = center.d.v[1] - nearest.d.v[1];
    diff.d.v[2] = center.d.v[2] - nearest.d.v[2];
    float distance = sqrtf(diff.d.v[0] * diff.d.v[0] + diff.d.v[1] * diff.d.v[1] + diff.d.v[2] * diff.d.v[2]);
    float separation = distance - sphere.GetRadius();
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
            float scale = 1.0f / distance;
            SClsnContact contact;
            contact.m_normal.d.v[0] = scale * diff.d.v[0];
            contact.m_normal.d.v[1] = scale * diff.d.v[1];
            contact.m_normal.d.v[2] = scale * diff.d.v[2];
            contact.m_position = nearest;
            contact.m_depth = separation;
            contact.m_tri = tri;
            collision.AddContact(contact);
        }
    }
    return result;
}

int CCDBTriangle::TestCollision(const CAnimatedVolume& volume, CCollision& collision, const CDBTri* tri, bool flag) const {
    return TestSphere(this, volume, collision, tri, flag);
}

int CCDBTriangle::TestCollision(const CVolCapsule& capsule, CCollision& collision, const CDBTri* tri, bool flag) const {
    float fSqrDist;
    float fSqrDist0;
    float fR;
    float fS;
    float fT;
    float fR0;
    float fS0;
    float fT0;
    CLine3 seg;
    SClsnContact contact;
    CVector3 pt;
    CVector3 delta;
    const CLine3& line = capsule.m_line;
    CVector3 start = line.GetStart();
    CVector3 end = line.GetEnd();
    CVector3 dir = line.GetDirection();
    CVector3 diff;
    CVector3 e0;
    CVector3 e1;
    CVector3 e2;
    CVector3 normal;
    diff.Sub(m_v0, start);
    e0.Sub(m_v1, m_v0);
    e1.Sub(m_v2, m_v0);
    e2.Sub(m_v2, m_v1);
    normal.Cross(e0, e1);
    float lengthN = normal.Length();
    float lengthD = dir.Length();
    if ((float)fabs(normal.Dot(dir)) > 0.001745328f * (lengthN * lengthD)) {
        CVector3 a;
        a.DotDotDot(dir, e0, e1, dir);
        float fA00 = a.d.c.x;
        float fA01 = -a.d.c.y;
        float fA02 = -a.d.c.z;
        float fA11 = e0.Dot(e0);
        float fA12 = e0.Dot(e1);
        float fA22 = e1.LengthSq();
        float fB0 = -diff.Dot(dir);
        float fB1 = diff.Dot(e0);
        float fB2 = diff.Dot(e1);
        float fCof00 = fA11 * fA22 - fA12 * fA12;
        float fCof01 = fA12 * fA02 - fA01 * fA22;
        float fCof02 = fA01 * fA12 - fA11 * fA02;
        float fCof11 = fA00 * fA22 - fA02 * fA02;
        float fCof12 = fA02 * fA01 - fA00 * fA12;
        float fCof22 = fA00 * fA11 - fA01 * fA01;
        float fInvDet = 1.0f / (fA00 * fCof00 + fA01 * fCof01 + fA02 * fCof02);
        float fRhs0 = -fB0 * fInvDet;
        float fRhs1 = -fB1 * fInvDet;
        float fRhs2 = -fB2 * fInvDet;
        fR = fCof00 * fRhs0 + fCof01 * fRhs1 + fCof02 * fRhs2;
        fS = fCof01 * fRhs0 + fCof11 * fRhs1 + fCof12 * fRhs2;
        fT = fCof02 * fRhs0 + fCof12 * fRhs1 + fCof22 * fRhs2;
        if (fR < 0.0f) {
            if (fS + fT <= 1.0f) {
                if (fS < 0.0f) {
                    if (fT < 0.0f) {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                        EDGE0(fR0, fS0, fSqrDist0);
                        fT0 = 0.0f;
                        TAKE();
                        POINT(start);
                        fR0 = 0.0f;
                        TAKE();
                    } else {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                        POINT(start);
                        fR0 = 0.0f;
                        TAKE();
                    }
                } else if (fT < 0.0f) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                    POINT(start);
                    fR0 = 0.0f;
                    TAKE();
                } else {
                    pt.d = GetNearestPoint(start, &fS, &fT).d;
                    delta.Sub(start, pt);
                    fSqrDist = delta.LengthSq();
                    fR = 0.0f;
                }
            } else {
                if (fS < 0.0f) {
                    EDGE1(fR, fT, fSqrDist);
                    fS = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                    pt.d = GetNearestPoint(start, &fS0, &fT0).d;
                    diff.Sub(start, pt);
                    fSqrDist0 = diff.Dot(diff);
                    fR0 = 0.0f;
                    TAKE();
                } else if (fT < 0.0f) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                    POINT(start);
                    fR0 = 0.0f;
                    TAKE();
                } else {
                    EDGE2(fR, fT, fSqrDist);
                    fS = 1.0f - fT;
                    POINT(start);
                    fR0 = 0.0f;
                    TAKE();
                }
            }
        } else if (fR <= 1.0f) {
            if (fS + fT <= 1.0f) {
                if (fS < 0.0f) {
                    if (fT < 0.0f) {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                        EDGE0(fR0, fS0, fSqrDist0);
                        fT0 = 0.0f;
                        TAKE();
                    } else {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                    }
                } else if (fT < 0.0f) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                } else {
                    fSqrDist = fR * (fA00 * fR + fA01 * fS + fA02 * fT + 2.0f * fB0) +
                               fS * (fA01 * fR + fA11 * fS + fA12 * fT + 2.0f * fB1) +
                               fT * (fA02 * fR + fA12 * fS + fA22 * fT + 2.0f * fB2) + diff.LengthSq();
                }
            } else {
                if (fS < 0.0f) {
                    EDGE1(fR, fT, fSqrDist);
                    fS = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                } else if (fT < 0.0f) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                } else {
                    EDGE2(fR, fT, fSqrDist);
                    fS = 1.0f - fT;
                }
            }
        } else {
            if (fS + fT <= 1.0f) {
                if (fS < 0.0f) {
                    if (fT < 0.0f) {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                        EDGE0(fR0, fS0, fSqrDist0);
                        fT0 = 0.0f;
                        TAKE();
                        POINT(end);
                        fR0 = 1.0f;
                        TAKE();
                    } else {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                        POINT(end);
                        fR0 = 1.0f;
                        TAKE();
                    }
                } else if (fT < 0.0f) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                    POINT(end);
                    fR0 = 1.0f;
                    TAKE();
                } else {
                    pt.d = GetNearestPoint(end, &fS, &fT).d;
                    delta.Sub(end, pt);
                    fSqrDist = delta.LengthSq();
                    fR = 1.0f;
                }
            } else {
                if (fS < 0.0f) {
                    EDGE1(fR, fT, fSqrDist);
                    fS = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                    POINT(end);
                    fR0 = 1.0f;
                    TAKE();
                } else if (fT < 0.0f) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                    POINT(end);
                    fR0 = 1.0f;
                    TAKE();
                } else {
                    EDGE2(fR, fT, fSqrDist);
                    fS = 1.0f - fT;
                    POINT(end);
                    fR0 = 1.0f;
                    TAKE();
                }
            }
        }
    } else {
        EDGE0(fR, fS, fSqrDist);
        fT = 0.0f;
        EDGE1(fR0, fT0, fSqrDist0);
        fS0 = 0.0f;
        TAKE();
        EDGE2(fR0, fT0, fSqrDist0);
        fS0 = 1.0f - fT0;
        TAKE();
        POINT(start);
        fR0 = 0.0f;
        TAKE();
        POINT(end);
        fR0 = 1.0f;
        TAKE();
    }
    float separation;
    int code = CompareSphere(fSqrDist, capsule.m_radius, separation);
    if (flag) {
        if (code > collision.m_result)
            collision.m_result = code;
        if (code == 2) {
            CVector3 point;
            CVector3 sv;
            sv.d.v[0] = MulV(fS, e0.d.v[0]);
            sv.d.v[1] = MulV(fS, e0.d.v[1]);
            sv.d.v[2] = MulV(fS, e0.d.v[2]);
            SetSum(point, m_v0, sv);
            float tvx = fT * e1.d.v[0];
            float tvy = fT * e1.d.v[1];
            float tvz = fT * e1.d.v[2];
            CVector3 tv;
            tv.d.v[0] = tvx;
            tv.d.v[1] = tvy;
            tv.d.v[2] = tvz;
            point.Add(tv);
            CVector3 rv;
            rv.Scale(dir, fR);
            diff.d.v[0] = start.d.v[0] + rv.d.v[0] - point.d.v[0];
            diff.d.v[1] = start.d.v[1] + rv.d.v[1] - point.d.v[1];
            diff.d.v[2] = start.d.v[2] + rv.d.v[2] - point.d.v[2];
            diff.Normalize();
            contact.m_depth = separation;
            contact.m_position = point;
            contact.m_normal = diff;
            contact.m_tri = tri;
            collision.AddContact(contact);
        }
    }
    return code;
}
