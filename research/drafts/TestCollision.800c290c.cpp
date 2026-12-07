// mN loop12 2026-12-07: 86 -> 84, respelled onto the shared headers (CVector3.h, CLine3.h, SClsnContact.h,
// CCollision.h, CVolBox.h, CVolCapsule.h; BoxPoint is a file-local inline taking the box). On the shared
// CVector3 (base-copy ctor, by-value operator=) the old `CVector3 s, d; d = ..; s = ..;` in Evaluate costs 197
// (extra stack copies); copy-init fixes that. Evaluate takes the direction BY VALUE as a parameter
// (`Evaluate(line, line.GetDirection(), t, ..)`) and copies the start inside: the original's copy order (dir
// loaded first) with its slots (start at 96, dir at 112) = 86. Evaluate writes the three products into its
// out-references first and adds the start after (`x = t * d.x; ..; x = s.x + x;`): the redefinition keeps the
// products out of the adds, so the tail's pre-RA input order matches: 84. With BoxPoint in the same form
// (`x = b0 * ax.x; ..; x = c.x + x;`, scratch/loop12/mN/p/eRbR.cpp, 86) the tail's schedule equals the original
// exactly (sched.py + scratch/loop12/mN/pre.py); with the q/r adds as compound `x += qx; .. x += rx;`
// (scratch/loop12/mN/q/q1.cpp, 95) every FPR colour is feasible on our graph (nmap: no conflicting edge), only
// index/degree order is left (separation must colour after the Evaluate sums; the X/Y/Z chains late).
// Left in this draft: first-block pair swaps (30-56), projection colours (311-321), compare colours and the
// cmpwi on the result copy (412-431), tail colours. Notes: research/drafts/notes/TestCollision.800c290c.md.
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
    x = t * d.d.c.x;
    y = t * d.d.c.y;
    z = t * d.d.c.z;
    x = s.d.c.x + x;
    y = s.d.c.y + y;
    z = s.d.c.z + z;
}

inline float SegmentBoxDistance(const CLine3& line, const CVolBox& box, float* t, float* b0, float* b1, float* b2, const float& radius) {
    float sq = SegmentBoxSqrDistance(line, box, t, b0, b1, b2);
    float rr = radius;
    return sqrtf(sq) - rr;
}

inline int Compare(float separation) {
    if (separation > CONTACT_EPSILON)
        return 1;
    if (separation < -CONTACT_EPSILON)
        return 3;
    return 2;
}


inline void BoxPoint(const CVolBox& box, float b0, float b1, float b2, float& x, float& y, float& z) {
    float px = b0 * box.m_basisX.d.c.x;
    float py = b0 * box.m_basisX.d.c.y;
    float pz = b0 * box.m_basisX.d.c.z;
    x = box.m_center.d.c.x + px;
    y = box.m_center.d.c.y + py;
    z = box.m_center.d.c.z + pz;
    float qx = b1 * box.m_basisY.d.c.x;
    float qy = b1 * box.m_basisY.d.c.y;
    float qz = b1 * box.m_basisY.d.c.z;
    float rx = b2 * box.m_basisZ.d.c.x;
    float ry = b2 * box.m_basisZ.d.c.y;
    float rz = b2 * box.m_basisZ.d.c.z;
    x = x + qx + rx;
    y = y + qy + ry;
    z = z + qz + rz;
}

int CVolBox::TestCollision(const CVolCapsule& capsule, CCollision& collision, bool flag) const {
    OSGetTick();
    CVector3 start = capsule.m_line.GetStart();
    CVector3 dir = capsule.m_line.GetDirection();
    const CLine3& line = capsule.m_line;
    CVector3 diff;
    diff.Sub(start, m_center);
    float r = CONTACT_EPSILON + capsule.m_radius;
    int result;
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
    float h1;
    float h2;
    float lenSq;
    float inv;
    float a2;
    float len;
    float a1;
    float a0;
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
            a2 = (float)fabs(s2.Dot(n));
            h1 = m_halfDepth;
            CVector3 s1;
            s1.Scale(m_basisY, h1);
            a1 = (float)fabs(s1.Dot(n));
            CVector3 s0;
            s0.Scale(m_basisX, h0);
            a0 = (float)fabs(s0.Dot(n));
            float proj = a0 + a1 + a2;
            if (len - proj > r) {
                if (flag && collision.m_result < 1)
                    collision.m_result = 1;
                result = 1;
                goto done;
            }
        }
        float separation = SegmentBoxDistance(line, *this, &t, &b0, &b1, &b2, capsule.m_radius);
        int code = Compare(separation);
        result = code;
        if (flag) {
            if (code > collision.m_result)
                collision.m_result = code;
            if (code == 2) {
                float cx, cy, cz;
                Evaluate(line, line.GetDirection(), t, cx, cy, cz);
                float bx, by, bz;
                BoxPoint(*this, b0, b1, b2, bx, by, bz);
                normal.d.c.x = cx - bx;
                normal.d.c.y = cy - by;
                normal.d.c.z = cz - bz;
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

