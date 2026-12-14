// PENDING RULING (fg): row 45 CVolBox::TestCollision(CVolCapsule), 0 lines (SCORE_REGS=1) with the dead array timer of row 6.
// Not yet checked with one_unit. See research/plans/port-first.md (fg) and research/notes/testcdb-line-row6.md.
// mN loop12 2026-12-07: 86 -> 84 on the shared headers (Evaluate takes the direction by value and writes its
// products into the out-references before adding the start). mN2 loop12 2026-12-07: 84 -> 50:
// SegmentBoxDistance writes the separation through an out-reference (separation becomes a user local, not the
// inline's return temp: compare colours exact), BoxPoint in Evaluate's product-then-add form (mN's eRbR), and the
// three projection dots assigned first and made absolute after (`aK = sK.Dot(n); ... a0 = fabs(a0); a1 = ..; a2 = ..;`,
// later webs: projection colours exact). Left: first-block pair swaps (30-56), `cmpwi r30,2` on the result copy (431),
// the BoxPoint X/Y/Z chain colours (442-492). 50 -> 46: BoxPoint writes the corner (centre + b0 * X axis) into
// caller out-references tx/ty/tz and the point as `x = tx + qx; x += rx;` per axis: one register per chain and the
// original's operand order; the chain colours are left (nmap STUCK on the corner's late webs needing f9/f10).
// mZ loop13 2026-12-07: 46 -> 45: `result = collision.m_result = code;` in the max update gives the `result == 2`
// test two reaching definitions, so IR keeps `result = code` and the compare reads the copy (`cmpwi r30,2`).
// mAL loop15 2026-12-13: 45 -> 12, every colour exact. The box point is written in the function with one accumulated
// float per component (`by = b0 * X.y; by = centre + by; by += ..; by += ..;`, not a corner variable and a point
// variable); t, b0, b1 and b2 go through casts at some uses, which keeps them in named floats; separation is declared
// after cx, cy and cz; Evaluate's y and z products are inline locals. Left: lines 30-56, the first block, which the
// original scheduled again after allocation and ours is not.
// Notes: research/drafts/notes/TestCollision.800c290c.md.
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
extern "C" unsigned long OSGetTick();
extern const float CONTACT_EPSILON;

inline float Sign(float x) {
    float r;
    *(int*)&r = *(int*)&x;
    if (*(int*)&x & 0x7f800000) {
        *(int*)&r = *(int*)&x & 0x80000000;
        *(int*)&r |= 0x3f800000;
    } else {
        *(int*)&r = 0;
    }
    x = r;
    return x;
}






#include "game/CVolBox.h"
#include "game/CVolCapsule.h"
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

inline float SegmentBoxSqrDistance(const CLine3& line, const CVolBox& box, float* t, float* b0, float* b1, float* b2) {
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

inline int Compare(float separation) {
    if (separation > CONTACT_EPSILON)
        return 1;
    if (separation < -CONTACT_EPSILON)
        return 3;
    return 2;
}



int CVolBox::TestCollision(const CVolCapsule& capsule, CCollision& collision, bool flag) const {
    int t[1]; for (int k = 0; k < 1; k++) t[k] = OSGetTick();
    CVector3 start = capsule.m_line.GetStart();
    CVector3 dir = capsule.m_line.GetDirection();
    const CLine3& line = capsule.m_line;
    CVector3 diff;
    diff.Sub(start, m_center);
    float r = CONTACT_EPSILON + capsule.m_radius;
    int result;
    t[0] = -t[0];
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
