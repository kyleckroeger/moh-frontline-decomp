// A fragment of AISplinePath.cpp (0x80050af4): CAISplinePath::GenerateTestSplinePath builds a
// natural cubic spline through a list of points. It solves the usual tridiagonal system for the
// tangents D (gamma and delta forward, D backward), then stores each segment's polynomial
// a t^3 + b t^2 + c t + d. A segment's arc-length estimate gives its parameter step
// (0.25 / length); a segment too short for that is stored as a straight line.
// The segment's next pointer, its Set and the local names are inferred; the coefficient
// layout follows the landed segment functions. The stack layout (zero, then a, b, c, d
// declared d first) and the copy loops' temporary are read from the original's frame; the
// arc-length sum is right-nested as the original's fmadds chain shows. b is finished before
// a (the original's segment-loop order), and the last segment is set through m_segments[last]
// directly (a reference local keeps &tangents[last] in a later register).
#include "game/CVector3.h"


struct _aifilter_simple_v3 {
    float x, y, z;
};

class CAISplinePathSegment {
public:
    CAISplinePathSegment();
    ~CAISplinePathSegment();
    CAISplinePathSegment* m_next;
    float m_step;
    // Inferred setter. The original keeps a dead stack copy of the step at each of its three
    // uses (one slot per inlined call), which the cast read reproduces.
    void Set(float step, const CVector3& a, const CVector3& b, const CVector3& c, const CVector3& d) {
        m_step = *(float*)&step;
        m_coefficients[0] = a;
        m_coefficients[1] = b;
        m_coefficients[2] = c;
        m_coefficients[3] = d;
    }
    CVector3 m_coefficients[4];
};

class CAISplinePath;

// Work buffers shared by every path built at level load (names from AISplinePath.cpp,
// whose AllocateGenerateBuffers names them).
class CAISplinePathManager {
public:
    unsigned long m_count;
    CAISplinePath* m_paths;
    CVector3* m_points;
    float* m_diagonals;
    CVector3* m_deltas;
    CVector3* m_derivatives;
};

class CAISplinePath {
public:
    void GenerateTestSplinePath(const CAISplinePathManager&, unsigned long, const _aifilter_simple_v3*, bool);
    CAISplinePathSegment* m_segments;
    unsigned long m_lastIndex;
};

void CAISplinePath::GenerateTestSplinePath(const CAISplinePathManager& manager, unsigned long count,
                                           const _aifilter_simple_v3* source, bool reversed) {
    unsigned long last;
    CVector3* points = manager.m_points;
    float* gamma = manager.m_diagonals;
    CVector3* delta = manager.m_deltas;
    CVector3* tangents = manager.m_derivatives;
    last = count - 1;
    m_lastIndex = last;
    m_segments = new CAISplinePathSegment[count];

    unsigned long i;
    if (reversed) {
        for (i = 0; i < count; i++) {
            CVector3 v;
            v.x = source[count - i - 1].x;
            points[i].x = v.x;
            v.y = source[count - i - 1].y;
            points[i].y = v.y;
            v.z = source[count - i - 1].z;
            points[i].z = v.z;
        }
    } else {
        for (i = 0; i < count; i++) {
            CVector3 v;
            v.x = source[i].x;
            points[i].x = v.x;
            v.y = source[i].y;
            points[i].y = v.y;
            v.z = source[i].z;
            points[i].z = v.z;
        }
    }

    // Forward sweep.
    gamma[0] = 0.5f;
    for (i = 1; i < last; i++)
        gamma[i] = 1.0f / (4.0f - gamma[i - 1]);
    gamma[last] = 1.0f / (2.0f - gamma[last - 1]);

    delta[0].Sub(points[1], points[0]);
    delta[0] *= 3.0f * gamma[0];
    for (i = 1; i < last; i++) {
        delta[i].Sub(points[i + 1], points[i - 1]);
        delta[i] *= 3.0f;
        delta[i] -= delta[i - 1];
        delta[i] *= gamma[i];
    }
    delta[last].Sub(points[last], points[last - 1]);
    delta[last] *= 3.0f;
    delta[last] -= delta[last - 1];
    delta[last] *= gamma[last];

    // Back substitution.
    tangents[last] = delta[last];
    for (i = last - 1; i != -1; i--) {
        tangents[i].Scale(tangents[i + 1], -gamma[i]);
        tangents[i].Add(delta[i]);
    }

    // One polynomial per segment. A short one is stored as a straight line.
    CVector3 d;
    CVector3 c;
    CVector3 b;
    CVector3 a;
    CVector3 zero;
    zero.x = zero.y = zero.z = 0.0f;
    for (i = 0; i < last; i++) {
        CVector3& p0 = points[i];
        CVector3& p1 = (&p0)[1];
        CVector3& d0 = tangents[i];
        CVector3& d1 = (&d0)[1];
        d = p0;
        b.Sub(p1, p0);
        c = d0;
        b *= 3.0f;
        CVector3 t;
        t.Scale(d0, 2.0f);
        t += d1;
        b -= t;
        a.Sub(p0, p1);
        a *= 2.0f;
        a += d0;
        a += d1;
        float estimate = c.Dot(c) + (2.0f * b.Dot(c) + (1.3333332f * b.Dot(b) + (2.0f * a.Dot(c)
                       + (1.8f * a.Dot(a) + 3.0f * a.Dot(b)))));
        if (estimate < 1.0f) {
            c.Sub(p1, p0);
            m_segments[i].Set(0.25f, zero, zero, c, d);
        } else {
            float step = 0.25f / sqrtf(estimate);
            m_segments[i].Set(step, a, b, c, d);
        }
    }

    m_segments[last].Set(0.25f, zero, zero, tangents[last], points[last]);

    for (i = 0; i < count; i++)
        m_segments[i].m_next = &m_segments[i + 1];
    m_segments[last].m_next = 0;
}
