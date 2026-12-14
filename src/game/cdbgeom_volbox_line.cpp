// A fragment of cdbgeom.cpp (0x8006e0b0): CCDBVolBox::TestCollision against a triangle and against a line.
//
// The triangle test is a separating-axis test over 13 axes, in order: the box's three axes (the triangle's first
// vertex from the box centre and its two edges from that vertex projected on each), the triangle's unit normal, then
// each box axis crossed with the two edges and with their difference, whose projections follow from the other two.
// A separating axis returns 1; otherwise the smallest penetration is classified against CONTACT_EPSILON (the
// collision is not written). The local names are the axis digits: aIJ is edge J (or the offset d, or the normal n) on
// box axis I, bIJ its absolute value, cIJ the offset on axis I x edge J, rN the box's radius on axis N. How it was
// matched: research/notes/volbox-triangle-row32.md.
//
// The line test is a slab test over the box's three axes: each axis clips the line
// parameter range by the projections of the centre offset and the direction
// (a direction nearly perpendicular to the axis misses when the offset is
// outside the half extent). An empty range, or one outside [0, 1], returns 1;
// otherwise 3 (the collision is not written). The file name is this
// project's; the original record is cdbgeom.cpp. The classes and functions
// are named by the mangled symbols; the members, the inline clip helper with
// by-value vectors and the result codes are inferred. fabs is the inline
// double function of the MSL math header (the SDK macro form gives other
// register numbers).
// Constants are the file's .sdata2 pool entries. The rest of the file is in
// other units.
#include <math.h>
#include "game/DwiContainers.h"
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


#include "game/CVolBox.h"
#include "game/CCDBVolBox.h"

/* Inferred view: the three vertices. */
class CTriangle {
public:
    CVector3 m_vertices[3];
};

extern const float CONTACT_EPSILON;

/* Inferred: which side of the contact band a distance lies on. */
static inline int Classify(float d, float eps) {
    if (d > eps)
        return 1;
    if (d < -eps)
        return 3;
    return 2;
}

/* Inferred: only the name is known. */
enum EBoxTriSeperatingAxis { kAxisNone };

/* The file's separate overloads (their out-of-line copies are in cdbgeom_volbox_ctor; the bodies are the same), and
   the one-projection overload (inline only, as in cdbgeom_triangle_line). */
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

static inline bool separate(float r, float p0, float p1, EBoxTriSeperatingAxis axis, float& best, EBoxTriSeperatingAxis& bestAxis) {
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

static inline bool separate(float r, float p0, float p1, float p2, EBoxTriSeperatingAxis axis, float& best, EBoxTriSeperatingAxis& bestAxis) {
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

/* Inferred: the absolute value as a float. */
inline float Abs(float x) { return (float)fabs(x); }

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
    if (separate(m_halfWidth, a0d, a0e0, a0e1, (EBoxTriSeperatingAxis)1, best, bestAxis))
        return 1;
    float a1e1 = e1.Dot(m_basisY);
    float a1e0 = e0.Dot(m_basisY);
    float a1d = diff.Dot(m_basisY);
    if (separate(m_halfDepth, a1d, a1e0, a1e1, (EBoxTriSeperatingAxis)2, best, bestAxis))
        return 1;
    float a2e1 = e1.Dot(m_basisZ);
    float a2e0 = e0.Dot(m_basisZ);
    float a2d = diff.Dot(m_basisZ);
    if (separate(m_halfHeight, a2d, a2e0, a2e1, (EBoxTriSeperatingAxis)3, best, bestAxis))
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
    if (separate(r5, c00, a0n, (EBoxTriSeperatingAxis)5, best, bestAxis))
        return 1;
    CVector3 cross01;
    cross01.Cross(m_basisX, e1);
    float c01 = cross01.Dot(diff);
    float b2e1 = Abs(a2e1);
    float b1e1 = Abs(a1e1);
    float r6 = m_halfDepth * b2e1 + m_halfHeight * b1e1;
    if (separate(r6, c01, -a0n, (EBoxTriSeperatingAxis)6, best, bestAxis))
        return 1;
    float a1e2 = a1e1 - a1e0;
    float a2e2 = a2e1 - a2e0;
    float b2e2 = Abs(a2e2);
    float b1e2 = Abs(a1e2);
    float r7 = m_halfDepth * b2e2 + m_halfHeight * b1e2;
    if (separate(r7, c01 - c00, -a0n, (EBoxTriSeperatingAxis)7, best, bestAxis))
        return 1;
    CVector3 cross10;
    cross10.Cross(m_basisY, e0);
    float c10 = cross10.Dot(diff);
    float b0e0 = Abs(a0e0);
    float r8 = m_halfWidth * b2e0 + m_halfHeight * b0e0;
    if (separate(r8, c10, a1n, (EBoxTriSeperatingAxis)8, best, bestAxis))
        return 1;
    CVector3 cross11;
    cross11.Cross(m_basisY, e1);
    float c11 = cross11.Dot(diff);
    float b0e1 = Abs(a0e1);
    float r9 = m_halfWidth * b2e1 + m_halfHeight * b0e1;
    if (separate(r9, c11, -a1n, (EBoxTriSeperatingAxis)9, best, bestAxis))
        return 1;
    float a0e2 = a0e1 - a0e0;
    float b0e2 = Abs(a0e2);
    float r10 = m_halfWidth * b2e2 + m_halfHeight * b0e2;
    if (separate(r10, c11 - c10, -a1n, (EBoxTriSeperatingAxis)10, best, bestAxis))
        return 1;
    CVector3 cross20;
    cross20.Cross(m_basisZ, e0);
    float c20 = cross20.Dot(diff);
    float r11 = m_halfWidth * b1e0 + m_halfDepth * b0e0;
    if (separate(r11, c20, a2n, (EBoxTriSeperatingAxis)11, best, bestAxis))
        return 1;
    CVector3 cross21;
    cross21.Cross(m_basisZ, e1);
    float c21 = cross21.Dot(diff);
    float r12 = m_halfWidth * b1e1 + m_halfDepth * b0e1;
    if (separate(r12, c21, -a2n, (EBoxTriSeperatingAxis)12, best, bestAxis))
        return 1;
    float r13 = m_halfWidth * b1e2 + m_halfDepth * b0e2;
    if (separate(r13, c21 - c20, -a2n, (EBoxTriSeperatingAxis)13, best, bestAxis))
        return 1;
    return Classify(best, CONTACT_EPSILON);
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
