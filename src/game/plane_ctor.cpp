// A fragment of plane.cpp (0x800910ac): CPlane::GetIntersection (the line
// parameter of the plane crossing, with a cached-length parallel test and a
// near-plane fallback), CPlane::Transform (the normal scaled by the distance is
// transformed as a point, the normal as a vector, and the distance is
// recomputed as their dot product) and the CPlane constructor from a normal
// (copied as two doubles) and a distance. The file name is this project's; the
// original record is plane.cpp. CPlane, CLine3, CVector3 and CMatrix are named
// by the mangled symbols; the member layouts, the vector view (four floats,
// copied through a double pair), the cached CLine3 length and the helper
// inlines are inferred.
#include <math.h>
#undef fabs
inline double fabs(double x) { return __fabs(x); }
inline float Abs(float x) { return fabs(x); }

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CLine3.h"
#include "game/CPlane.h"

static const float kEpsilon = 0.001745328f;

unsigned char CPlane::GetIntersection(const CLine3& line, float& t, CVector3* point) const {
    CVector3 dir;
    dir = line.GetDirection();
    float denominator = m_normal.Dot(dir);
    float numerator = m_normal.Dot(line.GetStart());
    if (Abs(denominator) > kEpsilon * line.GetLength()) {
        t = (m_d - numerator) / denominator;
    } else {
        if (Abs(numerator) > kEpsilon * line.GetStart().Length())
            t = -1.0f;
        else
            t = 1.0f;
    }
    bool hit = t >= 0.0f && t <= 1.0f;
    if (hit && point) {
        float x = t * dir.d.v[0];
        float y = t * dir.d.v[1];
        float z = t * dir.d.v[2];
        point->d.v[0] = x;
        point->d.v[1] = y;
        point->d.v[2] = z;
        *point += line.GetStart();
    }
    return hit;
}

void CPlane::Transform(const CMatrix& matrix) {
    CVector3 scaled;
    CVector3 point;
    scaled.d.v[0] = m_d * m_normal.d.v[0];
    scaled.d.v[1] = m_d * m_normal.d.v[1];
    scaled.d.v[2] = m_d * m_normal.d.v[2];
    matrix.TransformPoint(point, scaled);
    matrix.TransformVector(m_normal, m_normal);
    m_d = m_normal.d.v[0] * point.d.v[0] + m_normal.d.v[1] * point.d.v[1] + m_normal.d.v[2] * point.d.v[2];
}

CPlane::CPlane(CVector3 normal, float d) : m_normal(normal), m_d(d) {
}
