// box.cpp: CVolBox, an oriented box (half sizes, three axes and a centre) as a collision volume: its tests against the other
// volumes, planes and lines, the distances of points and lines from it, and its setters. Functions are in the reverse of the
// image's order (deferred code generation).
//
// Results: 1 apart, 2 in contact (within CONTACT_EPSILON), 3 overlapping. A test against a volume that has its own test for
// boxes swaps the collision's order and calls that.
//
// Inferred: the inline helpers' names and forms.
#include <math.h>
#undef fabs
inline double fabs(double x) { return __fabs(x); }

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/IVolume.h"
#include "game/CVolBox.h"
#include "game/CLine3.h"
#include "game/CPlane.h"
#include "game/CCamera.h"
#include "game/CDrawContext.h"
#include "game/SClsnContact.h"
#include "game/CCollision.h"
#include "game/CCSGVolume.h"
#include "game/CVolSphere.h"
#include "game/CVolFiber.h"
#include "game/CAnimatedVolume.h"
#include "game/CVolCapsule.h"
#include "game/CCDBObject.h"
#include "game/CWorldVolume.h"

static void Case00(int, int, int, CVector3&, const CVector3&, const CVolBox&, float*, float&);
static void Case0(int, int, int, CVector3&, const CVector3&, const CVolBox&, float*, float&);
static void Face(int, int, int, CVector3&, const CVector3&, const CVolBox&, const CVector3&, float*, float&);

// The nearest points of a line and a box in the box's frame (Eberly's method): the direction is made non-negative, then one
// case per number of its components that are zero.
static inline void CaseNoZeros(CVector3& rkPnt, const CVector3& rkDir, const CVolBox& rkBox, float* pfLParam, float& rfSqrDistance) {
    CVector3 kPmE(rkPnt[0] - rkBox.Extent(0), rkPnt[1] - rkBox.Extent(1), rkPnt[2] - rkBox.Extent(2));

    float fProdDxPy = rkDir[0] * kPmE[1];
    float fProdDyPx = rkDir[1] * kPmE[0];
    float fProdDzPx, fProdDxPz, fProdDzPy, fProdDyPz;

    if (fProdDyPx >= fProdDxPy) {
        fProdDzPx = rkDir[2] * kPmE[0];
        fProdDxPz = rkDir[0] * kPmE[2];
        if (fProdDzPx >= fProdDxPz)
            Face(0, 1, 2, rkPnt, rkDir, rkBox, kPmE, pfLParam, rfSqrDistance);
        else
            Face(2, 0, 1, rkPnt, rkDir, rkBox, kPmE, pfLParam, rfSqrDistance);
    } else {
        fProdDzPy = rkDir[2] * kPmE[1];
        fProdDyPz = rkDir[1] * kPmE[2];
        if (fProdDzPy >= fProdDyPz)
            Face(1, 2, 0, rkPnt, rkDir, rkBox, kPmE, pfLParam, rfSqrDistance);
        else
            Face(2, 0, 1, rkPnt, rkDir, rkBox, kPmE, pfLParam, rfSqrDistance);
    }
}

static inline void Case000(CVector3& rkPnt, const CVolBox& rkBox, float& rfSqrDistance) {
    float fDelta;

    if (rkPnt[0] < -rkBox.m_halfWidth) {
        fDelta = rkPnt[0] - -rkBox.m_halfWidth;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[0] = -rkBox.m_halfWidth;
    } else if (rkPnt[0] > rkBox.m_halfWidth) {
        fDelta = rkPnt[0] - rkBox.m_halfWidth;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[0] = rkBox.m_halfWidth;
    }

    if (rkPnt[1] < -rkBox.m_halfDepth) {
        fDelta = rkPnt[1] - -rkBox.m_halfDepth;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[1] = -rkBox.m_halfDepth;
    } else if (rkPnt[1] > rkBox.m_halfDepth) {
        fDelta = rkPnt[1] - rkBox.m_halfDepth;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[1] = rkBox.m_halfDepth;
    }

    if (rkPnt[2] < -rkBox.m_halfHeight) {
        fDelta = rkPnt[2] - -rkBox.m_halfHeight;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[2] = -rkBox.m_halfHeight;
    } else if (rkPnt[2] > rkBox.m_halfHeight) {
        fDelta = rkPnt[2] - rkBox.m_halfHeight;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[2] = rkBox.m_halfHeight;
    }
}

// Inferred: the box's half sizes projected on a plane's normal.
inline float Radius(float a0, float a1, float a2, float h0, float h1, float h2) { return a0 * h0 + a1 * h1 + a2 * h2; }

extern const float CONTACT_EPSILON;

inline int Compare(float separation) {
    if (separation > CONTACT_EPSILON)
        return 1;
    if (separation < -CONTACT_EPSILON)
        return 3;
    return 2;
}

// Inferred: the distance of a point from the plane; out is the point's projection on it.
inline float Project2(const CPlane& plane, CVector3 p, CVector3& out) {
    float distance = plane.GetDistance(p);
    out.Scale(plane.m_normal, -distance);
    out.Add(p);
    return distance;
}

extern const float CONTACT_EPSILON_SQRD;

inline int CompareSqrd(float distSq) {
    if (-distSq > CONTACT_EPSILON_SQRD)
        return 1;
    if (distSq > CONTACT_EPSILON_SQRD)
        return 3;
    return 2;
}

inline bool Clip(CVector3 axis, CVector3 offset, CVector3 dir, float half, float& tNear, float& tFar, CVector3& nearNormal,
                 CVector3& farNormal) {
    float d; float e; float t1; float inv; float t2;
    d = dir.Dot(axis);
    e = offset.Dot(axis);
    if ((float)fabs(d) > 1e-06f) {
        inv = 1.0f / d;
        t2 = inv * (-half - e);
        t1 = inv * (half - e);
        if (t2 < t1) {
            if (t2 > tNear) {
                tNear = t2;
                nearNormal.SetNegative(axis);
            }
            if (t1 < tFar) {
                tFar = t1;
                farNormal = axis;
            }
        } else {
            if (t1 > tNear) {
                tNear = t1;
                nearNormal = axis;
            }
            if (t2 < tFar) {
                tFar = t2;
                farNormal.SetNegative(axis);
            }
        }
    } else if ((float)fabs(e) > half) {
        return false;
    }
    return tNear <= tFar && tFar >= 0.0f;
}

extern "C" unsigned long OSGetTick();

float BoxLineSqrDistance(const CLine3&, const CVolBox&, float*, float*, float*, float*);
float BoxPointSqrDistance(const CVector3&, const CVolBox&, float*, float*, float*);

inline bool AxisSeparates(float dd, float ds, float half, float r) {
    bool sep;
    if ((float)fabs(dd) > 1e-5f) {
        if (dd > 0.0f) {
            if (ds > 0.0f)
                sep = ds - r > half;
            else
                sep = r + (ds + dd) < -half;
        } else if (ds > 0.0f) {
            sep = (ds + dd) - r > half;
        } else {
            sep = ds + r < -half;
        }
    } else {
        sep = (float)fabs(ds) - r > half;
    }
    return sep;
}

float SegmentBoxSqrDistance(const CLine3&, const CVolBox&, float*, float*, float*, float*);

inline void Evaluate(const CLine3& line, CVector3 d, float t, float& x, float& y, float& z) {
    CVector3 s = line.GetStart();
    float py;
    float pz = t;
    pz *= d.d.c.z;
    x = t;
    x *= d.d.c.x;
    py = t;
    z = s.d.c.z + pz;
    py *= d.d.c.y;
    x = s.d.c.x + x;
    y = s.d.c.y + py;
}

inline void SegmentBoxDistance(const CLine3& line, const CVolBox& box, float* t, float* b0, float* b1, float* b2, const float& radius, float& sep) {
    float sq = SegmentBoxSqrDistance(line, box, t, b0, b1, b2);
    float rr = radius;
    sep = sqrtf(sq) - rr;
}

// The axis of least overlap so far: 0 none, 1-3 this box's, 4-6 the other's, 7-15 their cross products.
enum EAxis {};

#define FAIL() \
    { \
        if (flag && collision.m_result < 1) \
            collision.m_result = 1; \
        return 1; \
    }

#define TEST(a, b, p, n) \
    ra = a; \
    rb = b; \
    if (!BoxBoxTest(ra + rb, p, (EAxis)n, depth, sign, axis)) \
        FAIL();

#define ETEST(a, b, p, n) \
    ra = a; \
    rb = b; \
    proj = p; \
    if (proj != 0.0f && !BoxBoxTest(ra + rb, proj, (EAxis)n, depth, sign, axis)) \
        FAIL();

static inline float Sign(float x) {
    unsigned int r = *(unsigned int*)&x;
    if (r & 0x7f800000) {
        r &= 0x80000000;
        r |= 0x3f800000;
    } else {
        r = 0;
    }
    x = *(float*)&r;
    return x;
}

static bool BoxBoxTest(float extent, float projection, EAxis axis, float& depth, float& sign, EAxis& bestAxis) {
    float d = (float)__fabs(projection) - extent;
    if (Compare(d) != 1) {
        if (d < depth) {
            depth = d;
            sign = Sign(projection);
            bestAxis = axis;
        }
        return true;
    }
    return false;
}

CVolBox::~CVolBox() {
}

CVolBox& CVolBox::operator=(const CVolBox& other) {
    if (&other != this) {
        m_halfWidth = other.m_halfWidth;
        m_halfDepth = other.m_halfDepth;
        m_halfHeight = other.m_halfHeight;
        m_basisX = other.m_basisX;
        m_basisY = other.m_basisY;
        m_basisZ = other.m_basisZ;
        m_center = other.m_center;
    }
    return *this;
}

IVolume* CVolBox::Create() const {
    return new CVolBox;
}

void CVolBox::TransformedCopy(const IVolume& volume, const CMatrix& matrix) {
    const CVolBox& other = (const CVolBox&)volume;

    m_halfWidth = other.m_halfWidth;
    m_halfDepth = other.m_halfDepth;
    m_halfHeight = other.m_halfHeight;
    matrix.TransformVector(m_basisX, other.m_basisX);
    matrix.TransformVector(m_basisY, other.m_basisY);
    matrix.TransformVector(m_basisZ, other.m_basisZ);
    matrix.TransformPoint(m_center, other.m_center);
}

void CVolBox::SetCenter(CVector3 center) {
    m_center = center;
}

void CVolBox::SetBasis(CVector3 x, CVector3 y, CVector3 z) {
    m_basisX = x;
    m_basisY = y;
    m_basisZ = z;
}

void CVolBox::SetWidth(float width) {
    m_halfWidth = 0.5f * width;
}

void CVolBox::SetHeight(float height) {
    m_halfHeight = 0.5f * height;
}

void CVolBox::SetDepth(float depth) {
    m_halfDepth = 0.5f * depth;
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

float CVolBox::GetWidth() const {
    return 2.0f * m_halfWidth;
}

float CVolBox::GetDepth() const {
    return 2.0f * m_halfDepth;
}

int CVolBox::TestCollision(const IVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolBox::TestCollision(const CVolBox& other, CCollision& collision, bool flag) const {
    const CMatrix& ma = *(const CMatrix*)&m_basisX;  // the basis rows and centre read as a matrix
    const CMatrix& mb = *(const CMatrix*)&other.m_basisX;
    SClsnContact contact;
    CVector3 d;
    CVector3 r;
    d.Sub(mb.GetRow(3), ma.GetRow(3));
    float sign;
    EAxis axis = (EAxis)0;
    float depth = 3.4028235e38f;
    CVector3 a0 = GetAxis(0);
    CVector3 a1 = GetAxis(1);
    CVector3 a2 = GetAxis(2);
    CVector3 b0 = other.GetAxis(0);
    CVector3 b1 = other.GetAxis(1);
    CVector3 b2 = other.GetAxis(2);
    CVector3 p;
    float proj;
    float ra;
    float rb;
    int code;
    r.DotDotDot(a0, a1, a2, d);
    float tx = r.d.c.x;
    float ty = r.d.c.y;
    float tz = r.d.c.z;
    r.DotDotDot(b0, b1, b2, d);
    float ux = r.d.c.x;
    float uy = r.d.c.y;
    float uz = r.d.c.z;
    r.DotDotDot(b0, b1, b2, a0);
    float R00 = r.d.c.x;
    float R01 = r.d.c.y;
    float R02 = r.d.c.z;
    r.Abs(r);
    float A00 = r.d.c.x;
    float A01 = r.d.c.y;
    float A02 = r.d.c.z;
    r.DotDotDot(b0, b1, b2, a1);
    float R10 = r.d.c.x;
    float R11 = r.d.c.y;
    float R12 = r.d.c.z;
    r.Abs(r);
    float A10 = r.d.c.x;
    float A11 = r.d.c.y;
    float A12 = r.d.c.z;
    r.DotDotDot(b0, b1, b2, a2);
    float R20 = r.d.c.x;
    float R21 = r.d.c.y;
    float R22 = r.d.c.z;
    r.Abs(r);
    float A20 = r.d.c.x;
    float A21 = r.d.c.y;
    float A22 = r.d.c.z;

    TEST(m_halfWidth, other.m_halfWidth * A00 + other.m_halfDepth * A01 + other.m_halfHeight * A02, tx, 1);
    TEST(m_halfDepth, other.m_halfWidth * A10 + other.m_halfDepth * A11 + other.m_halfHeight * A12, ty, 2);
    TEST(m_halfHeight, other.m_halfWidth * A20 + other.m_halfDepth * A21 + other.m_halfHeight * A22, tz, 3);
    TEST(m_halfWidth * A00 + m_halfDepth * A10 + m_halfHeight * A20, other.m_halfWidth, ux, 4);
    TEST(m_halfWidth * A01 + m_halfDepth * A11 + m_halfHeight * A21, other.m_halfDepth, uy, 5);
    TEST(m_halfWidth * A02 + m_halfDepth * A12 + m_halfHeight * A22, other.m_halfHeight, uz, 6);

    ETEST(m_halfDepth * A20 + m_halfHeight * A10, other.m_halfDepth * A02 + other.m_halfHeight * A01, R10 * tz - R20 * ty, 7);
    ETEST(m_halfDepth * A21 + m_halfHeight * A11, other.m_halfWidth * A02 + other.m_halfHeight * A00, R11 * tz - R21 * ty, 8);
    ETEST(m_halfDepth * A22 + m_halfHeight * A12, other.m_halfWidth * A01 + other.m_halfDepth * A00, R12 * tz - R22 * ty, 9);
    ETEST(m_halfWidth * A20 + m_halfHeight * A00, other.m_halfDepth * A12 + other.m_halfHeight * A11, R20 * tx - R00 * tz, 10);
    ETEST(m_halfWidth * A21 + m_halfHeight * A01, other.m_halfWidth * A12 + other.m_halfHeight * A10, R21 * tx - R01 * tz, 11);
    ETEST(m_halfWidth * A22 + m_halfHeight * A02, other.m_halfWidth * A11 + other.m_halfDepth * A10, R22 * tx - R02 * tz, 12);
    ETEST(m_halfWidth * A10 + m_halfDepth * A00, other.m_halfDepth * A22 + other.m_halfHeight * A21, R00 * ty - R10 * tx, 13);
    ETEST(m_halfWidth * A11 + m_halfDepth * A01, other.m_halfWidth * A22 + other.m_halfHeight * A20, R01 * ty - R11 * tx, 14);
    ETEST(m_halfWidth * A12 + m_halfDepth * A02, other.m_halfWidth * A21 + other.m_halfDepth * A20, R02 * ty - R12 * tx, 15);

    code = Compare(depth);
    if (flag) {
        if (code > collision.m_result)
            collision.m_result = code;
        if (code == 2) {
            contact.m_depth = depth;
            switch (axis) {
            case 1:
                {
                contact.m_normal.Scale(a0, sign);
                p.d.c.x = other.m_halfWidth * (-sign * Sign(R00));
                p.d.c.y = other.m_halfDepth * (-sign * Sign(R01));
                p.d.c.z = other.m_halfHeight * (-sign * Sign(R02));
                mb.TransformPoint(contact.m_position, p);
                }
                break;
            case 2:
                {
                contact.m_normal.Scale(a1, sign);
                p.d.c.x = other.m_halfWidth * (-sign * Sign(R10));
                p.d.c.y = other.m_halfDepth * (-sign * Sign(R11));
                p.d.c.z = other.m_halfHeight * (-sign * Sign(R12));
                mb.TransformPoint(contact.m_position, p);
                }
                break;
            case 3:
                {
                contact.m_normal.Scale(a2, sign);
                p.d.c.x = other.m_halfWidth * (-sign * Sign(R20));
                p.d.c.y = other.m_halfDepth * (-sign * Sign(R21));
                p.d.c.z = other.m_halfHeight * (-sign * Sign(R22));
                mb.TransformPoint(contact.m_position, p);
                }
                break;
            case 4:
                {
                contact.m_normal.Scale(b0, sign);
                p.d.c.x = m_halfWidth * (sign * Sign(R00));
                p.d.c.y = m_halfDepth * (sign * Sign(R10));
                p.d.c.z = m_halfHeight * (sign * Sign(R20));
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 5:
                {
                contact.m_normal.Scale(b1, sign);
                p.d.c.x = m_halfWidth * (sign * Sign(R01));
                p.d.c.y = m_halfDepth * (sign * Sign(R11));
                p.d.c.z = m_halfHeight * (sign * Sign(R21));
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 6:
                {
                contact.m_normal.Scale(b2, sign);
                p.d.c.x = m_halfWidth * (sign * Sign(R02));
                p.d.c.y = m_halfDepth * (sign * Sign(R12));
                p.d.c.z = m_halfHeight * (sign * Sign(R22));
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 7:
                {
                contact.m_normal.Cross(a0, b0);
                contact.m_normal.Normalize();
                contact.m_normal *= sign;
                p.d.c.y = m_halfDepth * (-sign * Sign(R20));
                p.d.c.z = m_halfHeight * (sign * Sign(R10));
                float qy = other.m_halfDepth * (-sign * Sign(R02));
                float qz = other.m_halfHeight * (sign * Sign(R01));
                float den = 1.0f - R00 * R00;
                if ((float)fabs(den) > 1e-5f)
                    p.d.c.x = (tx + R00 * (R10 * p.d.c.y + R20 * p.d.c.z - ux) + R01 * qy + R02 * qz) / den;
                else
                    p.d.c.x = 0.0f;
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 8:
                {
                contact.m_normal.Cross(a0, b1);
                contact.m_normal.Normalize();
                contact.m_normal *= sign;
                p.d.c.y = m_halfDepth * (-sign * Sign(R21));
                p.d.c.z = m_halfHeight * (sign * Sign(R11));
                float qx = other.m_halfWidth * (sign * Sign(R02));
                float qz = other.m_halfHeight * (-sign * Sign(R00));
                float den = 1.0f - R01 * R01;
                if ((float)fabs(den) > 1e-5f)
                    p.d.c.x = (tx + R01 * (R11 * p.d.c.y + R21 * p.d.c.z - uy) + R00 * qx + R02 * qz) / den;
                else
                    p.d.c.x = 0.0f;
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 9:
                {
                contact.m_normal.Cross(a0, b2);
                contact.m_normal.Normalize();
                contact.m_normal *= sign;
                p.d.c.y = m_halfDepth * (-sign * Sign(R22));
                p.d.c.z = m_halfHeight * (sign * Sign(R12));
                float qx = other.m_halfWidth * (-sign * Sign(R01));
                float qy = other.m_halfDepth * (sign * Sign(R00));
                float den = 1.0f - R02 * R02;
                if ((float)fabs(den) > 1e-5f)
                    p.d.c.x = (tx + R02 * (R12 * p.d.c.y + R22 * p.d.c.z - uz) + R00 * qx + R01 * qy) / den;
                else
                    p.d.c.x = 0.0f;
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 10:
                {
                contact.m_normal.Cross(a1, b0);
                contact.m_normal.Normalize();
                contact.m_normal *= sign;
                p.d.c.x = m_halfWidth * (sign * Sign(R20));
                p.d.c.z = m_halfHeight * (-sign * Sign(R00));
                float qy = other.m_halfDepth * (-sign * Sign(R12));
                float qz = other.m_halfHeight * (sign * Sign(R11));
                float den = 1.0f - R10 * R10;
                if ((float)fabs(den) > 1e-5f)
                    p.d.c.y = (ty + R10 * (R00 * p.d.c.x + R20 * p.d.c.z - ux) + R11 * qy + R12 * qz) / den;
                else
                    p.d.c.y = 0.0f;
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 11:
                {
                contact.m_normal.Cross(a1, b1);
                contact.m_normal.Normalize();
                contact.m_normal *= sign;
                p.d.c.x = m_halfWidth * (sign * Sign(R21));
                p.d.c.z = m_halfHeight * (-sign * Sign(R01));
                float qx = other.m_halfWidth * (sign * Sign(R12));
                float qz = other.m_halfHeight * (-sign * Sign(R10));
                float den = 1.0f - R11 * R11;
                if ((float)fabs(den) > 1e-5f)
                    p.d.c.y = (ty + R11 * (R01 * p.d.c.x + R21 * p.d.c.z - uy) + R10 * qx + R12 * qz) / den;
                else
                    p.d.c.y = 0.0f;
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 12:
                {
                contact.m_normal.Cross(a1, b2);
                contact.m_normal.Normalize();
                contact.m_normal *= sign;
                p.d.c.x = m_halfWidth * (sign * Sign(R22));
                p.d.c.z = m_halfHeight * (-sign * Sign(R02));
                float qx = other.m_halfWidth * (-sign * Sign(R11));
                float qy = other.m_halfDepth * (sign * Sign(R10));
                float den = 1.0f - R12 * R12;
                if ((float)fabs(den) > 1e-5f)
                    p.d.c.y = (ty + R12 * (R02 * p.d.c.x + R22 * p.d.c.z - uz) + R10 * qx + R11 * qy) / den;
                else
                    p.d.c.y = 0.0f;
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 13:
                {
                contact.m_normal.Cross(a2, b0);
                contact.m_normal.Normalize();
                contact.m_normal *= sign;
                p.d.c.x = m_halfWidth * (-sign * Sign(R10));
                p.d.c.y = m_halfDepth * (sign * Sign(R00));
                float qy = other.m_halfDepth * (-sign * Sign(R22));
                float qz = other.m_halfHeight * (sign * Sign(R21));
                float den = 1.0f - R10 * R10;
                if ((float)fabs(den) > 1e-5f)
                    p.d.c.z = (tz + R20 * (R00 * p.d.c.x + R10 * p.d.c.y - ux) + R21 * qy + R22 * qz) / den;
                else
                    p.d.c.z = 0.0f;
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 14:
                {
                contact.m_normal.Cross(a2, b1);
                contact.m_normal.Normalize();
                contact.m_normal *= sign;
                p.d.c.x = m_halfWidth * (-sign * Sign(R11));
                p.d.c.y = m_halfDepth * (sign * Sign(R01));
                float qx = other.m_halfWidth * (sign * Sign(R22));
                float qz = other.m_halfHeight * (-sign * Sign(R20));
                float den = 1.0f - R21 * R21;
                if ((float)fabs(den) > 1e-5f)
                    p.d.c.z = (tz + R21 * (R01 * p.d.c.x + R11 * p.d.c.y - uy) + R20 * qx + R22 * qz) / den;
                else
                    p.d.c.z = 0.0f;
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            case 15:
                {
                contact.m_normal.Cross(a2, b2);
                contact.m_normal.Normalize();
                contact.m_normal *= sign;
                p.d.c.x = m_halfWidth * (-sign * Sign(R12));
                p.d.c.y = m_halfDepth * (sign * Sign(R02));
                float qx = other.m_halfWidth * (-sign * Sign(R21));
                float qy = other.m_halfDepth * (sign * Sign(R20));
                float den = 1.0f - R22 * R22;
                if ((float)fabs(den) > 1e-5f)
                    p.d.c.z = (tz + R22 * (R02 * p.d.c.x + R12 * p.d.c.y - uz) + R20 * qx + R21 * qy) / den;
                else
                    p.d.c.z = 0.0f;
                ma.TransformPoint(contact.m_position, p);
                }
                break;
            }
            contact.m_tri = 0;
            collision.AddContact(contact);
        }
    }
    return code;
}

int CVolBox::TestCollision(const CVolSphere& sphere, CCollision& collision, bool flag) const {
    OSGetTick();
    const CVector3& center = sphere.GetCenter();
    CVector3 diff;
    diff.Sub(center, m_center);
    CVector3 local(m_basisX.Dot(diff), m_basisY.Dot(diff), m_basisZ.Dot(diff));
    CVector3 normal;
    bool outside;
    float maxDist;
    CVector3 closest;
    float distSq;
    CVector3 abs;
    abs.d.c.x = fabs(local.d.c.x);
    abs.d.c.y = fabs(local.d.c.y);
    abs.d.c.z = fabs(local.d.c.z);
    outside = false;
    maxDist = -3.4028235e+38f;
    distSq = 0.0f;
    if (flag) {
        closest = local;
        normal.d.c.z = 0.0f;
        normal.d.c.y = 0.0f;
        normal.d.c.x = 0.0f;
        float d = abs.d.c.x - m_halfWidth;
        if (d > 0.0f) {
            distSq += d * d;
            outside = true;
            float s = Sign(local.d.c.x);
            normal.Add(CVector3(s * d, 0.0f, 0.0f));
            closest.d.c.x = s * m_halfWidth;
        } else {
            maxDist = d;
        }
        d = abs.d.c.y - m_halfDepth;
        if (d > 0.0f) {
            distSq += d * d;
            outside = true;
            float s = Sign(local.d.c.y);
            normal.Add(CVector3(0.0f, s * d, 0.0f));
            closest.d.c.y = s * m_halfDepth;
        } else if (d > maxDist) {
            maxDist = d;
        }
        d = abs.d.c.z - m_halfHeight;
        if (d > 0.0f) {
            distSq += d * d;
            outside = true;
            float s = Sign(local.d.c.z);
            normal.Add(CVector3(0.0f, 0.0f, s * d));
            closest.d.c.z = s * m_halfHeight;
        } else if (d > maxDist) {
            maxDist = d;
        }
    } else {
        float d = abs.d.c.x - m_halfWidth;
        if (d > 0.0f) {
            distSq += d * d;
            outside = true;
        } else {
            maxDist = d;
        }
        d = abs.d.c.y - m_halfDepth;
        if (d > 0.0f) {
            distSq += d * d;
            outside = true;
        } else if (d > maxDist) {
            maxDist = d;
        }
        d = abs.d.c.z - m_halfHeight;
        if (d > 0.0f) {
            distSq += d * d;
            outside = true;
        } else if (d > maxDist) {
            maxDist = d;
        }
    }
    float separation;
    if (outside)
        separation = sqrtf(distSq) - sphere.GetRadius();
    else
        separation = maxDist - sphere.GetRadius();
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
            float zx = m_basisZ.d.c.x;
            float yx = m_basisY.d.c.x;
            float xx = m_basisX.d.c.x;
            float zy = m_basisZ.d.c.y;
            float yy = m_basisY.d.c.y;
            float xy = m_basisX.d.c.y;
            float zz = m_basisZ.d.c.z;
            float yz = m_basisY.d.c.z;
            float xz = m_basisX.d.c.z;
            contact.m_normal.d.c.x = xx * normal.d.c.x + yx * normal.d.c.y + zx * normal.d.c.z;
            contact.m_normal.d.c.y = xy * normal.d.c.x + yy * normal.d.c.y + zy * normal.d.c.z;
            contact.m_normal.d.c.z = xz * normal.d.c.x + yz * normal.d.c.y + zz * normal.d.c.z;
            contact.m_normal.Unitize();
            contact.m_position.d.c.z = xz * closest.d.c.x + yz * closest.d.c.y + zz * closest.d.c.z;
            contact.m_position.d.c.x = xx * closest.d.c.x + yx * closest.d.c.y + zx * closest.d.c.z;
            contact.m_position.d.c.y = xy * closest.d.c.x + yy * closest.d.c.y + zy * closest.d.c.z;
            contact.m_position.Add(m_center);
            contact.m_tri = 0;
            collision.AddContact(contact);
        }
    }
    OSGetTick();
    return result;
}

int CVolBox::TestCollision(const CVolCapsule& capsule, CCollision& collision, bool flag) const {
    // A profiling timer nothing reads. The original calls OSGetTick once, drops the result and scheduled this block with one
    // more, dead, instruction; the array, the loop and the negation are inferred (accepted 2026-12-14, docs/SourceForms.md).
    int ticks[1];
    for (int k = 0; k < 1; k++)
        ticks[k] = OSGetTick();
    CVector3 start = capsule.m_line.GetStart();
    CVector3 dir = capsule.m_line.GetDirection();
    const CLine3& line = capsule.m_line;
    CVector3 diff;
    diff.Sub(start, m_center);
    float r = CONTACT_EPSILON + capsule.m_radius;
    int result;
    ticks[0] = -ticks[0];
    if (AxisSeparates(dir.Dot(m_basisX), diff.Dot(m_basisX), m_halfWidth, r)) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        result = 1;
    } else if (AxisSeparates(dir.Dot(m_basisY), diff.Dot(m_basisY), m_halfDepth, r)) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        result = 1;
    } else if (AxisSeparates(dir.Dot(m_basisZ), diff.Dot(m_basisZ), m_halfHeight, r)) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        result = 1;
    } else {
        CVector3 p;
        CVector3 tmp;
        CVector3 normal;
        float t, b0, b1, b2;
        line.GetProjection(m_center, p, b2);
        float nx = p.d.c.x - m_center.d.c.x;
        float ny = p.d.c.y - m_center.d.c.y;
        float nz = p.d.c.z - m_center.d.c.z;
        if (nx * nx + ny * ny + nz * nz > r * r) {
            float h0;
            float lenSq;
            float h1;
            float h2;
            float inv;
            float a2;
            float a0;
            float a1;
            float len;
            lenSq = nx * nx + ny * ny + nz * nz;
            len = sqrtf(lenSq);
            inv = 1.0f / len;
            nx *= inv;
            ny *= inv;
            nz *= inv;
            CVector3 n(nx, ny, nz);
            h0 = m_halfWidth;
            h2 = m_halfHeight;
            CVector3 s2;
            s2.Scale(m_basisZ, h2);
            a2 = s2.Dot(n);
            h1 = m_halfDepth;
            CVector3 s1;
            s1.Scale(m_basisY, h1);
            a1 = s1.Dot(n);
            CVector3 s0;
            s0.Scale(m_basisX, h0);
            a0 = s0.Dot(n);
            a0 = (float)fabs(a0);
            a1 = (float)fabs(a1);
            a2 = (float)fabs(a2);
            float proj = a0 + a1 + a2;
            if (len - proj > r) {
                if (flag && collision.m_result < 1)
                    collision.m_result = 1;
                result = 1;
                goto done;
            }
        }
        float cy;
        float cz;
        float separation;
        float cx;
        SegmentBoxDistance(line, *this, &t, &b0, &b1, &b2, capsule.m_radius, separation);
        int code = Compare(separation);
        result = code;
        if (flag) {
            if (code > collision.m_result)
                result = collision.m_result = code;
            if (result == 2) {
                float tv = *(float*)&t;
                Evaluate(line, line.GetDirection(), tv, cx, cy, cz);
                float bx;
                float rz;
                float by;
                float yAxisZ;
                float yAxisY;
                float bz;
                float rx;
                float qy;
                bx = b0 * m_basisX.d.c.x;
                by = ((float*)&b0)[0];
                by *= m_basisX.d.c.y;
                yAxisY = m_basisY.d.c.y;
                float w2 = ((float*)&b2)[0];
                rx = w2;
                float xAxisZ = m_basisX.d.c.z;
                float qz = b1;
                bz = b0 * xAxisZ;
                bz = m_center.d.c.z + bz;
                float zAxisX = m_basisZ.d.c.x;
                float centerY = m_center.d.c.y;
                qy = ((float*)&b1)[0] * yAxisY;
                float yAxisX = m_basisY.d.c.x;
                bx = m_center.d.c.x + bx;
                yAxisZ = m_basisY.d.c.z;
                rx *= zAxisX;
                float qx = b1;
                qx *= yAxisX;
                bx += qx;
                bx += rx;
                by = centerY + by;
                by += qy;
                qz *= yAxisZ;
                float ry = w2 * m_basisZ.d.c.y;
                rz = w2 * m_basisZ.d.c.z;
                by += ry;
                bz += qz;
                bz += rz;

                normal.d.c.z = cz - bz;
                normal.d.c.y = cy - by;
                normal.d.c.x = cx - bx;
                normal.Unitize();
                SClsnContact contact;
                contact.m_depth = separation;
                CVector3 o;
                o.Scale(normal, -capsule.m_radius);
                tmp.d.c.x = cx + o.d.c.x;
                tmp.d.c.y = cy + o.d.c.y;
                tmp.d.c.z = cz + o.d.c.z;
                contact.m_position = tmp;
                contact.m_normal = normal;
                contact.m_tri = 0;
                collision.AddContact(contact);
            }
        }
    }
done:
    return result;
}

int CVolBox::TestCollision(const CCDBObject& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolBox::TestCollision(const CWorldVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolBox::TestCollision(const CCSGVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolBox::TestCollision(CVector3 point, CCollision& collision, bool flag) const {
    CVolSphere sphere(point, CONTACT_EPSILON);
    return TestCollision(sphere, collision, flag);
}

int CVolBox::TestCollision(const CVolFiber& other, CCollision& collision, bool flag) const {
    collision.m_scaleTime = 1;
    return TestCollision(other.GetLine(), collision, flag);
}

int CVolBox::TestCollision(const CAnimatedVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolBox::TestCollision(const CLine3& line, CCollision& collision, bool flag) const {
    CVector3 nearNormal;
    CVector3 farNormal;
    CVector3 offset;
    CVector3 dir;
    CVector3 normal;
    CVector3 point;
    const CVector3& start = line.GetStart();
    offset.d.c.x = start.d.c.x - m_center.d.c.x;
    offset.d.c.y = start.d.c.y - m_center.d.c.y;
    offset.d.c.z = start.d.c.z - m_center.d.c.z;
    dir = line.GetDirection();
    const CVector3* rdir = &dir;
    const CVector3* roff = &offset;
    float tNear = -3.4028235e+38f;
    float tFar = 3.4028235e+38f;
    if (!Clip(GetAxis(0), *roff, *rdir, m_halfWidth, tNear, tFar, nearNormal, farNormal)) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        return 1;
    }
    if (!Clip(GetAxis(1), *roff, *rdir, m_halfDepth, tNear, tFar, nearNormal, farNormal)) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        return 1;
    }
    if (!Clip(GetAxis(2), *roff, *rdir, m_halfHeight, tNear, tFar, nearNormal, farNormal)) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        return 1;
    }
    if (tNear > 1.0f || tFar < 0.0f) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        return 1;
    }
    float t;
    if (tNear >= 0.0f) {
        normal = nearNormal;
        t = tNear;
    } else {
        normal = farNormal;
        t = 0.0f;
    }
    collision.m_scale = t;
    float distSq;
    int result;
    if (collision.m_scaleTime) {
        distSq = 0.0f;
        result = 2;
    } else {
        CVector3 rest;
        float s = 1.0f - t;
        rest.Scale(dir, s);
        distSq = rest.LengthSq();
        result = CompareSqrd(distSq);
    }
    if (flag) {
        if (result > collision.m_result)
            collision.m_result = result;
        if (result == 2) {
            point.Scale(dir, t);
            point += line.GetStart();
            SClsnContact contact;
            contact.m_depth = sqrtf(distSq);
            contact.m_position = point;
            contact.m_normal = normal;
            contact.m_tri = 0;
            collision.AddContact(contact);
        }
    }
    return result;
}

int CVolBox::TestCollision(const CPlane& plane, CCollision& collision, bool flag) const {
    CVector3 a;
    CVector3 b;
    CVector3 c;
    SClsnContact contact;
    CVector3 point;
    a.Scale(m_basisX, m_halfWidth);
    b.Scale(m_basisY, m_halfDepth);
    c.Scale(m_basisZ, m_halfHeight);
    contact.m_normal.SetNegative(plane.m_normal);
    CVector3 corner = m_center;
    corner.Sub(corner, a);
    corner.Sub(corner, b);
    corner.Sub(corner, c);
    contact.m_depth = Project2(plane, corner, point);
    contact.m_position = point;
    corner.Add(a);
    corner.Add(a);
    {
        float distance = Project2(plane, corner, point);
        if (distance < contact.m_depth) {
            contact.m_depth = distance;
            contact.m_position = point;
        }
    }
    corner.Add(b);
    corner.Add(b);
    {
        float distance = Project2(plane, corner, point);
        if (distance < contact.m_depth) {
            contact.m_depth = distance;
            contact.m_position = point;
        }
    }
    corner.Sub(corner, a);
    corner.Sub(corner, a);
    {
        float distance = Project2(plane, corner, point);
        if (distance < contact.m_depth) {
            contact.m_depth = distance;
            contact.m_position = point;
        }
    }
    corner.Add(c);
    corner.Add(c);
    {
        float distance = Project2(plane, corner, point);
        if (distance < contact.m_depth) {
            contact.m_depth = distance;
            contact.m_position = point;
        }
    }
    corner.Sub(corner, b);
    corner.Sub(corner, b);
    {
        float distance = Project2(plane, corner, point);
        if (distance < contact.m_depth) {
            contact.m_depth = distance;
            contact.m_position = point;
        }
    }
    corner.Add(a);
    corner.Add(a);
    {
        float distance = Project2(plane, corner, point);
        if (distance < contact.m_depth) {
            contact.m_depth = distance;
            contact.m_position = point;
        }
    }
    corner.Add(b);
    corner.Add(b);
    {
        float distance = Project2(plane, corner, point);
        if (distance < contact.m_depth) {
            contact.m_depth = distance;
            contact.m_position = point;
        }
    }
    int result = Compare(contact.m_depth);
    if (flag) {
        if (result > collision.m_result)
            collision.m_result = result;
        if (result == 2) {
            contact.m_tri = 0;
            collision.AddContact(contact);
        }
    }
    return result;
}

int CVolBox::TestCollision(const CTriangle&, CCollision&, bool) const {
    return false;
}

bool CVolBox::TestVisibility(CDrawContext& context) const {
    static unsigned int remapCodes[6] = {0x20, 0x10, 0x2, 0x1, 0x4, 0x8};
    const unsigned int* code = remapCodes;
    const CPlane* plane = context.m_camera->m_planes;
    float h0;
    float h1;
    float h2;
    h2 = m_halfHeight;
    h1 = m_halfDepth;
    h0 = m_halfWidth;
    for (int i = 0; i < 6; i++) {
        unsigned int mask = *code;
        float nx = plane->m_normal.d.v[0];
        float ny = plane->m_normal.d.v[1];
        float nz = plane->m_normal.d.v[2];
        CVector3 proj(m_basisX.d.v[0] * nx + m_basisX.d.v[1] * ny + m_basisX.d.v[2] * nz, m_basisY.d.v[0] * nx + m_basisY.d.v[1] * ny + m_basisY.d.v[2] * nz, m_basisZ.d.v[0] * nx + m_basisZ.d.v[1] * ny + m_basisZ.d.v[2] * nz);
        float a0 = (float)fabs(proj.d.v[0]);
        float a1 = (float)fabs(proj.d.v[1]);
        float a2 = (float)fabs(proj.d.v[2]);
        float radius = Radius(a0, a1, a2, h0, h1, h2);
        float distance = plane->GetDistance(m_center);
        if (distance > radius)
            return false;
        if (distance >= -radius)
            context.m_clipFlags |= mask;
        code++;
        plane++;
    }
    return true;
}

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

float BoxPointSqrDistance(const CVector3& rkPoint, const CVolBox& rkBox, float* pfBParam0, float* pfBParam1, float* pfBParam2) {
    CMatrix kMat(1);
    kMat.SetRight(rkBox.m_basisX);
    kMat.SetFront(rkBox.m_basisY);
    kMat.SetUp(rkBox.m_basisZ);
    kMat.SetPos(rkBox.m_center);
    kMat.Inverse();
    CVector3 kClosest;
    kMat.TransformPoint(kClosest, rkPoint);

    float fSqrDistance = 0.0f;
    float fDelta;

    if (kClosest[0] < -rkBox.m_halfWidth) {
        fDelta = kClosest[0] - -rkBox.m_halfWidth;
        fSqrDistance += fDelta * fDelta;
        kClosest[0] = -rkBox.m_halfWidth;
    } else if (kClosest[0] > rkBox.m_halfWidth) {
        fDelta = kClosest[0] - rkBox.m_halfWidth;
        fSqrDistance += fDelta * fDelta;
        kClosest[0] = rkBox.m_halfWidth;
    }

    if (kClosest[1] < -rkBox.m_halfDepth) {
        fDelta = kClosest[1] - -rkBox.m_halfDepth;
        fSqrDistance += fDelta * fDelta;
        kClosest[1] = -rkBox.m_halfDepth;
    } else if (kClosest[1] > rkBox.m_halfDepth) {
        fDelta = kClosest[1] - rkBox.m_halfDepth;
        fSqrDistance += fDelta * fDelta;
        kClosest[1] = rkBox.m_halfDepth;
    }

    if (kClosest[2] < -rkBox.m_halfHeight) {
        fDelta = kClosest[2] - -rkBox.m_halfHeight;
        fSqrDistance += fDelta * fDelta;
        kClosest[2] = -rkBox.m_halfHeight;
    } else if (kClosest[2] > rkBox.m_halfHeight) {
        fDelta = kClosest[2] - rkBox.m_halfHeight;
        fSqrDistance += fDelta * fDelta;
        kClosest[2] = rkBox.m_halfHeight;
    }

    if (pfBParam0) {
        *pfBParam0 = kClosest[0];
        *pfBParam1 = kClosest[1];
        *pfBParam2 = kClosest[2];
    }

    return fSqrDistance;
}

static void Face(int i0, int i1, int i2, CVector3& rkPnt, const CVector3& rkDir, const CVolBox& rkBox, const CVector3& rkPmE, float* pfLParam, float& rfSqrDistance) {
    float fE0, fE1, fE2;
    rkBox.Extent(i0, fE0);
    rkBox.Extent(i1, fE1);
    rkBox.Extent(i2, fE2);
    CVector3 kPpE;
    float fLSqr, fInv, fTmp, fParam, fT, fDelta;

    kPpE[i1] = rkPnt[i1] + fE1;
    kPpE[i2] = rkPnt[i2] + fE2;
    if (rkDir[i0] * kPpE[i1] >= rkDir[i1] * rkPmE[i0]) {
        if (rkDir[i0] * kPpE[i2] >= rkDir[i2] * rkPmE[i0]) {
            if (pfLParam) {
                rkPnt[i0] = fE0;
                fInv = 1.0f / rkDir[i0];
                rkPnt[i1] -= rkDir[i1] * rkPmE[i0] * fInv;
                rkPnt[i2] -= rkDir[i2] * rkPmE[i0] * fInv;
                *pfLParam = -rkPmE[i0] * fInv;
            }
        } else {
            fLSqr = rkDir[i0] * rkDir[i0] + rkDir[i2] * rkDir[i2];
            fTmp = fLSqr * kPpE[i1] - rkDir[i1] * (rkDir[i0] * rkPmE[i0] + rkDir[i2] * kPpE[i2]);
            if (fTmp <= 2.0f * fLSqr * fE1) {
                fT = fTmp / fLSqr;
                fLSqr += rkDir[i1] * rkDir[i1];
                fTmp = kPpE[i1] - fT;
                fDelta = rkDir[i0] * rkPmE[i0] + rkDir[i1] * fTmp + rkDir[i2] * kPpE[i2];
                fParam = -fDelta / fLSqr;
                rfSqrDistance += rkPmE[i0] * rkPmE[i0] + fTmp * fTmp + kPpE[i2] * kPpE[i2] + fDelta * fParam;
                if (pfLParam) {
                    *pfLParam = fParam;
                    rkPnt[i0] = fE0;
                    rkPnt[i1] = fT - fE1;
                    rkPnt[i2] = -fE2;
                }
            } else {
                fLSqr += rkDir[i1] * rkDir[i1];
                fDelta = rkDir[i0] * rkPmE[i0] + rkDir[i1] * rkPmE[i1] + rkDir[i2] * kPpE[i2];
                fParam = -fDelta / fLSqr;
                rfSqrDistance += rkPmE[i0] * rkPmE[i0] + rkPmE[i1] * rkPmE[i1] + kPpE[i2] * kPpE[i2] + fDelta * fParam;
                if (pfLParam) {
                    *pfLParam = fParam;
                    rkPnt[i0] = fE0;
                    rkPnt[i1] = fE1;
                    rkPnt[i2] = -fE2;
                }
            }
        }
    } else {
        if (rkDir[i0] * kPpE[i2] >= rkDir[i2] * rkPmE[i0]) {
            fLSqr = rkDir[i0] * rkDir[i0] + rkDir[i1] * rkDir[i1];
            fTmp = fLSqr * kPpE[i2] - rkDir[i2] * (rkDir[i0] * rkPmE[i0] + rkDir[i1] * kPpE[i1]);
            if (fTmp <= 2.0f * fLSqr * fE2) {
                fT = fTmp / fLSqr;
                fLSqr += rkDir[i2] * rkDir[i2];
                fTmp = kPpE[i2] - fT;
                fDelta = rkDir[i0] * rkPmE[i0] + rkDir[i1] * kPpE[i1] + rkDir[i2] * fTmp;
                fParam = -fDelta / fLSqr;
                rfSqrDistance += rkPmE[i0] * rkPmE[i0] + kPpE[i1] * kPpE[i1] + fTmp * fTmp + fDelta * fParam;
                if (pfLParam) {
                    *pfLParam = fParam;
                    rkPnt[i0] = fE0;
                    rkPnt[i1] = -fE1;
                    rkPnt[i2] = fT - fE2;
                }
            } else {
                fLSqr += rkDir[i2] * rkDir[i2];
                fDelta = rkDir[i0] * rkPmE[i0] + rkDir[i1] * kPpE[i1] + rkDir[i2] * rkPmE[i2];
                fParam = -fDelta / fLSqr;
                rfSqrDistance += rkPmE[i0] * rkPmE[i0] + kPpE[i1] * kPpE[i1] + rkPmE[i2] * rkPmE[i2] + fDelta * fParam;
                if (pfLParam) {
                    *pfLParam = fParam;
                    rkPnt[i0] = fE0;
                    rkPnt[i1] = -fE1;
                    rkPnt[i2] = fE2;
                }
            }
        } else {
            fLSqr = rkDir[i0] * rkDir[i0] + rkDir[i2] * rkDir[i2];
            fTmp = fLSqr * kPpE[i1] - rkDir[i1] * (rkDir[i0] * rkPmE[i0] + rkDir[i2] * kPpE[i2]);
            if (fTmp >= 0.0f) {
                if (fTmp <= 2.0f * fLSqr * fE1) {
                    fT = fTmp / fLSqr;
                    fLSqr += rkDir[i1] * rkDir[i1];
                    fTmp = kPpE[i1] - fT;
                    fDelta = rkDir[i0] * rkPmE[i0] + rkDir[i1] * fTmp + rkDir[i2] * kPpE[i2];
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += rkPmE[i0] * rkPmE[i0] + fTmp * fTmp + kPpE[i2] * kPpE[i2] + fDelta * fParam;
                    if (pfLParam) {
                        *pfLParam = fParam;
                        rkPnt[i0] = fE0;
                        rkPnt[i1] = fT - fE1;
                        rkPnt[i2] = -fE2;
                    }
                } else {
                    fLSqr += rkDir[i1] * rkDir[i1];
                    fDelta = rkDir[i0] * rkPmE[i0] + rkDir[i1] * rkPmE[i1] + rkDir[i2] * kPpE[i2];
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += rkPmE[i0] * rkPmE[i0] + rkPmE[i1] * rkPmE[i1] + kPpE[i2] * kPpE[i2] + fDelta * fParam;
                    if (pfLParam) {
                        *pfLParam = fParam;
                        rkPnt[i0] = fE0;
                        rkPnt[i1] = fE1;
                        rkPnt[i2] = -fE2;
                    }
                }
                return;
            }

            fLSqr = rkDir[i0] * rkDir[i0] + rkDir[i1] * rkDir[i1];
            fTmp = fLSqr * kPpE[i2] - rkDir[i2] * (rkDir[i0] * rkPmE[i0] + rkDir[i1] * kPpE[i1]);
            if (fTmp >= 0.0f) {
                if (fTmp <= 2.0f * fLSqr * fE2) {
                    fT = fTmp / fLSqr;
                    fLSqr += rkDir[i2] * rkDir[i2];
                    fTmp = kPpE[i2] - fT;
                    fDelta = rkDir[i0] * rkPmE[i0] + rkDir[i1] * kPpE[i1] + rkDir[i2] * fTmp;
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += rkPmE[i0] * rkPmE[i0] + kPpE[i1] * kPpE[i1] + fTmp * fTmp + fDelta * fParam;
                    if (pfLParam) {
                        *pfLParam = fParam;
                        rkPnt[i0] = fE0;
                        rkPnt[i1] = -fE1;
                        rkPnt[i2] = fT - fE2;
                    }
                } else {
                    fLSqr += rkDir[i2] * rkDir[i2];
                    fDelta = rkDir[i0] * rkPmE[i0] + rkDir[i1] * kPpE[i1] + rkDir[i2] * rkPmE[i2];
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += rkPmE[i0] * rkPmE[i0] + kPpE[i1] * kPpE[i1] + rkPmE[i2] * rkPmE[i2] + fDelta * fParam;
                    if (pfLParam) {
                        *pfLParam = fParam;
                        rkPnt[i0] = fE0;
                        rkPnt[i1] = -fE1;
                        rkPnt[i2] = fE2;
                    }
                }
                return;
            }

            fLSqr += rkDir[i2] * rkDir[i2];
            fDelta = rkDir[i0] * rkPmE[i0] + rkDir[i1] * kPpE[i1] + rkDir[i2] * kPpE[i2];
            fParam = -fDelta / fLSqr;
            rfSqrDistance += rkPmE[i0] * rkPmE[i0] + kPpE[i1] * kPpE[i1] + kPpE[i2] * kPpE[i2] + fDelta * fParam;
            if (pfLParam) {
                *pfLParam = fParam;
                rkPnt[i0] = fE0;
                rkPnt[i1] = -fE1;
                rkPnt[i2] = -fE2;
            }
        }
    }
}

static void Case0(int i0, int i1, int i2, CVector3& rkPnt, const CVector3& rkDir, const CVolBox& rkBox, float* pfLParam, float& rfSqrDistance) {
    float fE0, fE1, fE2;
    rkBox.Extent(i0, fE0);
    rkBox.Extent(i1, fE1);
    rkBox.Extent(i2, fE2);
    float fPmE0 = rkPnt[i0] - fE0;
    float fPmE1 = rkPnt[i1] - fE1;
    float fProd0 = rkDir[i1] * fPmE0;
    float fProd1 = rkDir[i0] * fPmE1;
    float fDelta, fInvLSqr, fInv;

    if (fProd0 >= fProd1) {
        rkPnt[i0] = fE0;

        float fPpE1 = rkPnt[i1] + fE1;
        fDelta = fProd0 - rkDir[i0] * fPpE1;
        if (fDelta >= 0.0f) {
            fInvLSqr = 1.0f / (rkDir[i0] * rkDir[i0] + rkDir[i1] * rkDir[i1]);
            rfSqrDistance += fDelta * fDelta * fInvLSqr;
            if (pfLParam) {
                rkPnt[i1] = -fE1;
                *pfLParam = -(rkDir[i0] * fPmE0 + rkDir[i1] * fPpE1) * fInvLSqr;
            }
        } else {
            if (pfLParam) {
                fInv = 1.0f / rkDir[i0];
                rkPnt[i1] -= fProd0 * fInv;
                *pfLParam = -fPmE0 * fInv;
            }
        }
    } else {
        rkPnt[i1] = fE1;

        float fPpE0 = rkPnt[i0] + fE0;
        fDelta = fProd1 - rkDir[i1] * fPpE0;
        if (fDelta >= 0.0f) {
            fInvLSqr = 1.0f / (rkDir[i0] * rkDir[i0] + rkDir[i1] * rkDir[i1]);
            rfSqrDistance += fDelta * fDelta * fInvLSqr;
            if (pfLParam) {
                rkPnt[i0] = -fE0;
                *pfLParam = -(rkDir[i0] * fPpE0 + rkDir[i1] * fPmE1) * fInvLSqr;
            }
        } else {
            if (pfLParam) {
                fInv = 1.0f / rkDir[i1];
                rkPnt[i0] -= fProd1 * fInv;
                *pfLParam = -fPmE1 * fInv;
            }
        }
    }

    if (rkPnt[i2] < -fE2) {
        fDelta = rkPnt[i2] + fE2;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[i2] = -fE2;
    } else if (rkPnt[i2] > fE2) {
        fDelta = rkPnt[i2] - fE2;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[i2] = fE2;
    }
}

// The three half sizes are read in place: through CVolBox::Extent the function is short enough to be inlined, and the
// original calls it.
static void Case00(int i0, int i1, int i2, CVector3& rkPnt, const CVector3& rkDir, const CVolBox& rkBox, float* pfLParam, float& rfSqrDistance) {
    float fE0, fE1, fE2;
    switch (i0) {
    case 0:
        fE0 = rkBox.m_halfWidth;
        break;
    case 1:
        fE0 = rkBox.m_halfDepth;
        break;
    case 2:
        fE0 = rkBox.m_halfHeight;
        break;
    }
    switch (i1) {
    case 0:
        fE1 = rkBox.m_halfWidth;
        break;
    case 1:
        fE1 = rkBox.m_halfDepth;
        break;
    case 2:
        fE1 = rkBox.m_halfHeight;
        break;
    }
    switch (i2) {
    case 0:
        fE2 = rkBox.m_halfWidth;
        break;
    case 1:
        fE2 = rkBox.m_halfDepth;
        break;
    case 2:
        fE2 = rkBox.m_halfHeight;
        break;
    }
    float fDelta;

    if (pfLParam)
        *pfLParam = (fE0 - rkPnt[i0]) / rkDir[i0];

    rkPnt[i0] = fE0;

    if (rkPnt[i1] < -fE1) {
        fDelta = rkPnt[i1] + fE1;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[i1] = -fE1;
    } else if (rkPnt[i1] > fE1) {
        fDelta = rkPnt[i1] - fE1;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[i1] = fE1;
    }

    if (rkPnt[i2] < -fE2) {
        fDelta = rkPnt[i2] + fE2;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[i2] = -fE2;
    } else if (rkPnt[i2] > fE2) {
        fDelta = rkPnt[i2] - fE2;
        rfSqrDistance += fDelta * fDelta;
        rkPnt[i2] = fE2;
    }
}

float BoxLineSqrDistance(const CLine3& rkLine, const CVolBox& rkBox, float* pfLParam, float* pfBParam0, float* pfBParam1, float* pfBParam2) {
    CMatrix kMat(1);
    kMat.SetRight(rkBox.m_basisX);
    kMat.SetFront(rkBox.m_basisY);
    kMat.SetUp(rkBox.m_basisZ);
    kMat.SetPos(rkBox.m_center);
    kMat.Inverse();
    CVector3 kPnt;
    kMat.TransformPoint(kPnt, rkLine.m_start);
    CVector3 kDir;
    kMat.TransformVector(kDir, rkLine.m_dir);

    bool bReflect[3];
    int i;
    for (i = 0; i < 3; i++) {
        bReflect[i] = kDir[i] < 0.0f;
        if (bReflect[i]) {
            kPnt[i] = -kPnt[i];
            kDir[i] = -kDir[i];
        }
    }

    float fSqrDistance = 0.0f;

    if (kDir[0] > 1.880790961e-37f) {
        if (kDir[1] > 1.880790961e-37f) {
            if (kDir[2] > 1.880790961e-37f)
                CaseNoZeros(kPnt, kDir, rkBox, pfLParam, fSqrDistance);
            else
                Case0(0, 1, 2, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
        } else {
            if (kDir[2] > 1.880790961e-37f)
                Case0(0, 2, 1, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
            else
                Case00(0, 1, 2, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
        }
    } else {
        if (kDir[1] > 1.880790961e-37f) {
            if (kDir[2] > 1.880790961e-37f)
                Case0(1, 2, 0, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
            else
                Case00(1, 0, 2, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
        } else {
            if (kDir[2] > 1.880790961e-37f) {
                Case00(2, 0, 1, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
            } else {
                Case000(kPnt, rkBox, fSqrDistance);
                if (pfLParam)
                    *pfLParam = 0.0f;
            }
        }
    }

    if (pfLParam) {
        for (i = 0; i < 3; i++) {
            if (bReflect[i])
                kPnt[i] = -kPnt[i];
        }
        *pfBParam0 = kPnt[0];
        *pfBParam1 = kPnt[1];
        *pfBParam2 = kPnt[2];
    }

    return fSqrDistance;
}

// Inferred: the name, and that it is a function of its own. The capsule test inlines it and the original linker dropped the
// separate copy; its 0.0f and 1.0f come first among the file's constants, so it was the first function compiled.
float SegmentBoxSqrDistance(const CLine3& line, const CVolBox& box, float* t, float* b0, float* b1, float* b2) {
    float lt, lb0, lb1, lb2;
    float sqDist = BoxLineSqrDistance(line, box, &lt, &lb0, &lb1, &lb2);
    if (lt >= 0.0f) {
        if (lt <= 1.0f) {
            *t = lt;
            *b0 = lb0;
            *b1 = lb1;
            *b2 = lb2;
            return sqDist;
        } else {
            sqDist = BoxPointSqrDistance(line.GetEnd(), box, b0, b1, b2);
            if (t)
                *t = 1.0f;
            return sqDist;
        }
    } else {
        sqDist = BoxPointSqrDistance(line.GetStart(), box, b0, b1, b2);
        if (t)
            *t = 0.0f;
        return sqDist;
    }
}
