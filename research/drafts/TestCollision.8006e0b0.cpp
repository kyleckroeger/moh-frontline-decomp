// mB 2026-12-06: promoted scratch/loop4/sweep/hc/r32_best.cpp (449 -> 445): declaration order of the block floats only.
// mN2 loop12 2026-12-07: 445 -> 438 on the shared headers (CCDBVolBox.h/CVolBox.h: m_halfWidth/Depth/Height and
// m_basisX/Y/Z for the old m_half[k]/m_axes[k]; same code). Float declarations re-ordered so dx..gz take the
// original's f30..f22 (declared in their natural order, best first and b1e1 last); a single-move climb from there
// finds nothing better. Notes: research/drafts/notes/TestCollision.8006e0b0.md.
// mT loop13 2026-12-07: 438 -> 437. The original keeps each b-term's fabs and frsp in different registers (separate
// virtual registers); `(float)ifabs(a)` splits them where `(float)fabs(a)` does not. Every b-term but b2e1 is
// split (splitting b2e1 too drops the frame to 17 callee FPRs, one fewer than the original); b1e1 declared before
// dx and best after gz give the original's b1e1 f31 and dx..gz f30..f22 (best f21, original f19).
#include <math.h>



#include "game/CVector3.h"
#include "game/CCDBVolBox.h"


extern const float CONTACT_EPSILON;

inline int Compare(float separation) {
    if (separation > CONTACT_EPSILON)
        return 1;
    if (separation < -CONTACT_EPSILON)
        return 3;
    return 2;
}

template <class T> inline const T& Min(const T& a, const T& b) { return a < b ? a : b; }
template <class T> inline const T& Max(const T& a, const T& b) { return a < b ? b : a; }

inline double ifabs(double x) { return __fabs(x); }
enum EBoxTriSeperatingAxis { kAxisNone };

inline bool Separate(float r, float p, EBoxTriSeperatingAxis axis, float& best, EBoxTriSeperatingAxis& bestAxis) {
    float d = (float)fabs(p) - r;
    if (Compare(d) == 1)
        return true;
    if ((float)ifabs(d) < (float)ifabs(best)) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

inline bool Separate(float r, float p0, float p1, EBoxTriSeperatingAxis axis, float& best, EBoxTriSeperatingAxis& bestAxis) {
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
    if (Compare(d) == 1)
        return true;
    if ((float)ifabs(d) < (float)ifabs(best)) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

inline bool Separate(float r, float p0, float p1, float p2, EBoxTriSeperatingAxis axis, float& best, EBoxTriSeperatingAxis& bestAxis) {
    float d;
    if (p0 >= 0.0f) {
        float m = Min(p1, p2);
        if (m > 0.0f)
            d = p0 - r;
        else
            d = p0 + m - r;
    } else {
        float m = Max(p1, p2);
        if (m < 0.0f)
            d = -p0 - r;
        else
            d = -(p0 + m) - r;
    }
    if (Compare(d) == 1)
        return true;
    if ((float)ifabs(d) < (float)ifabs(best)) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

class CTriangle {
public:
    CVector3 m_vertices[3];
};

int CCDBVolBox::TestCollision(const CTriangle& tri, CCollision&, bool) const {
    float b0e0;
    float a0e0;
    float a0e2;
    float b1e2;
    float a1d;
    float b0e1;
    float a1e1;
    float a2e2;
    float c10;
    float c11;
    float b2e0;
    float b1e0;
    float b2e1;
    float b1e1;
    float dx;
    float dy;
    float a1n;
    float dz;
    float a1e2;
    float a2e1;
    float fx;
    float a2d;
    float a2e0;
    float a1e0;
    float c21;
    float a0n;
    float fy;
    float a0e1;
    float b2e2;
    float c00;
    float nd;
    float fz;
    float a2n;
    float gx;
    float b0e2;
    float a0d;
    float gy;
    float gz;
    float best;
    CVector3 diff;
    CVector3 e0;
    CVector3 e1;
    CVector3 normal;
    CVector3 c;
    best = 3.4028235e38f;
    EBoxTriSeperatingAxis bestAxis;
    dx = tri.m_vertices[0].d.v[0] - m_center.d.v[0];
    dy = tri.m_vertices[0].d.v[1] - m_center.d.v[1];
    dz = tri.m_vertices[0].d.v[2] - m_center.d.v[2];
    fx = tri.m_vertices[1].d.v[0] - tri.m_vertices[0].d.v[0];
    fy = tri.m_vertices[1].d.v[1] - tri.m_vertices[0].d.v[1];
    fz = tri.m_vertices[1].d.v[2] - tri.m_vertices[0].d.v[2];
    gx = tri.m_vertices[2].d.v[0] - tri.m_vertices[0].d.v[0];
    gy = tri.m_vertices[2].d.v[1] - tri.m_vertices[0].d.v[1];
    gz = tri.m_vertices[2].d.v[2] - tri.m_vertices[0].d.v[2];
    diff.d.v[0] = dx;
    diff.d.v[1] = dy;
    diff.d.v[2] = dz;
    e0.d.v[0] = fx;
    e0.d.v[1] = fy;
    e0.d.v[2] = fz;
    e1.d.v[0] = gx;
    e1.d.v[1] = gy;
    e1.d.v[2] = gz;
    a0e1 = e1.Dot(m_basisX);
    a0e0 = e0.Dot(m_basisX);
    a0d = diff.Dot(m_basisX);
    if (Separate(m_halfWidth, a0d, a0e0, a0e1, (EBoxTriSeperatingAxis)1, best, bestAxis))
        return 1;
    a1d = diff.Dot(m_basisY);
    a1e1 = e1.Dot(m_basisY);
    a1e0 = e0.Dot(m_basisY);
    if (Separate(m_halfDepth, a1d, a1e0, a1e1, (EBoxTriSeperatingAxis)2, best, bestAxis))
        return 1;
    a2d = diff.Dot(m_basisZ);
    a2e1 = e1.Dot(m_basisZ);
    a2e0 = e0.Dot(m_basisZ);
    if (Separate(m_halfHeight, a2d, a2e0, a2e1, (EBoxTriSeperatingAxis)3, best, bestAxis))
        return 1;
    normal.Cross(e0, e1);
    normal.Unitize();
    nd = normal.Dot(diff);
    a1n = m_basisY.Dot(normal);
    a2n = m_basisZ.Dot(normal);
    a0n = m_basisX.Dot(normal);
    if (Separate((float)fabs(a0n) * m_halfWidth + (float)fabs(a1n) * m_halfDepth + (float)fabs(a2n) * m_halfHeight, nd,
                 (EBoxTriSeperatingAxis)4, best, bestAxis))
        return 1;
float c01;
float c02;
    b1e0 = (float)ifabs(a1e0);
    b2e0 = (float)ifabs(a2e0);
    c.Cross(m_basisX, e0);
    c00 = c.Dot(diff);
    if (Separate(m_halfDepth * b2e0 + m_halfHeight * b1e0, c00, a0n, (EBoxTriSeperatingAxis)5, best, bestAxis))
        return 1;
    b1e1 = (float)ifabs(a1e1);
    b2e1 = (float)fabs(a2e1);
    c.Cross(m_basisX, e1);
    c01 = c.Dot(diff);
    if (Separate(m_halfDepth * b2e1 + m_halfHeight * b1e1, c01, -a0n, (EBoxTriSeperatingAxis)6, best, bestAxis))
        return 1;
    a1e2 = a1e1 - a1e0;
    a2e2 = a2e1 - a2e0;
    b1e2 = (float)ifabs(a1e2);
    b2e2 = (float)ifabs(a2e2);
    c02 = c01 - c00;
    if (Separate(m_halfDepth * b2e2 + m_halfHeight * b1e2, c02, -a0n, (EBoxTriSeperatingAxis)7, best, bestAxis))
        return 1;
    b0e0 = (float)ifabs(a0e0);
    c.Cross(m_basisY, e0);
    c10 = c.Dot(diff);
    if (Separate(m_halfWidth * b2e0 + m_halfHeight * b0e0, c10, a1n, (EBoxTriSeperatingAxis)8, best, bestAxis))
        return 1;
    b0e1 = (float)ifabs(a0e1);
    c.Cross(m_basisY, e1);
    c11 = c.Dot(diff);
    if (Separate(m_halfWidth * b2e1 + m_halfHeight * b0e1, c11, -a1n, (EBoxTriSeperatingAxis)9, best, bestAxis))
        return 1;
    a0e2 = a0e1 - a0e0;
    b0e2 = (float)ifabs(a0e2);
    if (Separate(m_halfWidth * b2e2 + m_halfHeight * b0e2, c11 - c10, -a1n, (EBoxTriSeperatingAxis)10, best, bestAxis))
        return 1;
    c.Cross(m_basisZ, e0);
    float c20 = c.Dot(diff);
    if (Separate(m_halfWidth * b1e0 + m_halfDepth * b0e0, c20, a2n, (EBoxTriSeperatingAxis)11, best, bestAxis))
        return 1;
    c.Cross(m_basisZ, e1);
    c21 = c.Dot(diff);
    if (Separate(m_halfWidth * b1e1 + m_halfDepth * b0e1, c21, -a2n, (EBoxTriSeperatingAxis)12, best, bestAxis))
        return 1;
    if (Separate(m_halfWidth * b1e2 + m_halfDepth * b0e2, c21 - c20, -a2n, (EBoxTriSeperatingAxis)13, best, bestAxis))
        return 1;
    return Compare(best);
}
