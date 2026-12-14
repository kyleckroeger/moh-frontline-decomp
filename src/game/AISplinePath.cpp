// AISplinePath.cpp: the AI's spline paths.
// The path manager holds twice the given count of paths: each generated path
// and, in the second half of the array and tagged with bit 24 of its id, its
// reverse. It also allocates and frees the buffers used while generating.
// GenerateTestSplinePath builds a natural cubic spline through a list of
// points: it solves the usual tridiagonal system for the tangents (forward
// sweep, then back substitution) and stores each segment's polynomial
// a t^3 + b t^2 + c t + d with a parameter step of 0.25 over an estimate of the
// segment's length; a segment too short for that is stored as a straight line.
// A segment's GetClosestParameter runs up to eight Newton steps on the squared
// distance to the target, then falls back to a scan in steps of the segment's
// own size.
// A traversal starts at the first segment. Its states, as read from the code:
// 1 walking to the first point, 2 the same by an A* walk, 3 and 4 following the
// curve after 1 or 2, 5 and 6 on the way to the last point after 3 or 4, and 7
// finished. The followed point lies four steps ahead on the segment, or, past
// its end, a quarter unit beyond the end point along the tangent. Script events:
// 54 the first point is reached, 161 a new segment, 55 the end.
//
// Compiled with deferred inlining, so the image holds the functions in the
// reverse of this order. The classes, functions and the buffers' labels come
// from the symbols and strings. Inferred: the members, the helpers marked below
// and the states' meanings.
extern "C" void MEM_free(void*);
void* DWI_alloc(const char*, int, int);

#include <math.h>

// Header-defined hash-table primes; every unit that includes the header carries a copy.
#include "game/DwiHashMap.h"
#include "game/DwiContainers.h"
#include "game/CVector3.h"
#include "game/CAIFilterRealVector3.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CAIFilterObject.h"
#include "game/CAISplinePath.h"
#include "game/CAISplinePathManager.h"
#include "game/CAISplinePathSegment.h"
#include "game/CAISplinePathTraversal.h"

struct BSObject;
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

struct _aifilter_simple_v3 {
    float x, y, z;
};

/* inferred: the AI object's position and its walk state */
class CAIObject {
public:
    bool SetupAStarPathWalkForPatrol(const CAIFilterRealVector3&);
    void UpdateAStarPathWalk();

    unsigned char unknown000[24];
    CAIFilterRealPosition m_position;
    unsigned char unknown028[536 - 24 - sizeof(CAIFilterRealPosition)];
    int m_walkState;
};

CAISplinePathSegment::CAISplinePathSegment() {
}

CAISplinePathSegment::~CAISplinePathSegment() {
}

void CAISplinePathSegment::Expand(float t, CVector3& out) {
    out.d.v[0] = t * m_a.d.v[0];
    out.d.v[1] = t * m_a.d.v[1];
    out.d.v[2] = t * m_a.d.v[2];
    out += m_b;
    out *= t;
    out += m_c;
    out *= t;
    out += m_d;
}

void CAISplinePathSegment::ExpandDerivative(float t, CVector3& out) {
    out.d.v[0] = 1.5f * t * m_a.d.v[0];
    out.d.v[1] = 1.5f * t * m_a.d.v[1];
    out.d.v[2] = 1.5f * t * m_a.d.v[2];
    out += m_b;
    out *= 2.0f * t;
    out += m_c;
}

inline void SecondDerivative(const CAISplinePathSegment& s, float t, CVector3& out) {
    out.d.v[0] = 3.0f * t * s.m_a.d.v[0];
    out.d.v[1] = 3.0f * t * s.m_a.d.v[1];
    out.d.v[2] = 3.0f * t * s.m_a.d.v[2];
    out += s.m_b;
    out *= 2.0f;
}

float CAISplinePathSegment::GetClosestParameter(float start, const CAIFilterRealVector3& target) {
    CVector3 p;
    CVector3 d;
    CVector3 dd;
    float t;
    float num;
    float den;
    float next;
    float best;
    float bestDistance;
    float distance;
    t = start;
    for (int i = 8; i != 0; i--) {
        Expand(t, p);
        p.d.v[0] -= target.x;
        p.d.v[1] -= target.y;
        p.d.v[2] -= target.z;
        ExpandDerivative(t, d);
        SecondDerivative(*this, t, dd);
        num = p.d.v[0] * d.d.v[0] + p.d.v[1] * d.d.v[1] + p.d.v[2] * d.d.v[2];
        den = d.d.v[0] * d.d.v[0] + d.d.v[1] * d.d.v[1] + d.d.v[2] * d.d.v[2] + (p.d.v[0] * dd.d.v[0] + p.d.v[1] * dd.d.v[1] + p.d.v[2] * dd.d.v[2]);
        if (!((float)__fabs(den) > (float)__fabs(0.0001f * num)))
            break;
        next = t - num / den;
        if (__fabs(next - t) < 0.125f * m_step) {
            if (next >= start && next < 1.0f)
                return next;
            break;
        }
        t = next;
    }
    best = start;
    Expand(start, p);
    p.d.v[0] -= target.x;
    p.d.v[1] -= target.y;
    p.d.v[2] -= target.z;
    bestDistance = p.d.v[0] * p.d.v[0] + p.d.v[1] * p.d.v[1] + p.d.v[2] * p.d.v[2];
    float a = 1.0f + m_step;
    float b = 16.0f * m_step + start;
    float end = dwi::min(a, b);
    for (float u = start + m_step; u < end; u += m_step) {
        Expand(u, p);
        p.d.v[0] -= target.x;
        p.d.v[1] -= target.y;
        p.d.v[2] -= target.z;
        distance = p.d.v[0] * p.d.v[0] + p.d.v[1] * p.d.v[1] + p.d.v[2] * p.d.v[2];
        if (distance < bestDistance) {
            best = u;
            bestDistance = distance;
        }
    }
    return best;
}

CAISplinePath::CAISplinePath() {
}

CAISplinePath::~CAISplinePath() {
}

// Inferred setter. The original keeps a dead stack copy of the step at each of its three
// uses (one slot per inlined call), which the cast read reproduces.
inline void CAISplinePathSegment::Set(float step, const CVector3& a, const CVector3& b, const CVector3& c, const CVector3& d) {
    m_step = *(float*)&step;
    m_a = a;
    m_b = b;
    m_c = c;
    m_d = d;
}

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
            v.d.v[0] = source[count - i - 1].x;
            points[i].d.v[0] = v.d.v[0];
            v.d.v[1] = source[count - i - 1].y;
            points[i].d.v[1] = v.d.v[1];
            v.d.v[2] = source[count - i - 1].z;
            points[i].d.v[2] = v.d.v[2];
        }
    } else {
        for (i = 0; i < count; i++) {
            CVector3 v;
            v.d.v[0] = source[i].x;
            points[i].d.v[0] = v.d.v[0];
            v.d.v[1] = source[i].y;
            points[i].d.v[1] = v.d.v[1];
            v.d.v[2] = source[i].z;
            points[i].d.v[2] = v.d.v[2];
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
    zero.d.v[0] = zero.d.v[1] = zero.d.v[2] = 0.0f;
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

CAISplinePathTraversal::CAISplinePathTraversal() {
    m_state = 0;
    m_path = 0;
}

CAISplinePathTraversal::~CAISplinePathTraversal() {
}

void CAISplinePathTraversal::MakeModifiedNextPoint() {
    float t = 4.0f * m_segment->m_step + m_t;
    if (t > 1.0f) {
        m_t = 1.0f;
        m_segment->Expand(1.0f, m_point);
        CVector3 tangent;
        m_segment->ExpandDerivative(1.0f, tangent);
        tangent.Normalize();
        tangent *= 0.25f;
        m_point += tangent;
    } else {
        m_segment->Expand(t, m_point);
    }
}

void CAISplinePathTraversal::SetupNextSegmentForward(const CAIFilterRealPosition& position) {
    float t = m_segment->GetClosestParameter(0.0f, (const CAIFilterRealVector3&)position);
    while (t < 0.0f || t > 1.0f) {
        m_index++;
        m_segment++;
        t = m_segment->GetClosestParameter(0.0f, (const CAIFilterRealVector3&)position);
    }
    m_t = t;
    m_segment->Expand(t, m_point);
    MakeModifiedNextPoint();
}

void CAISplinePathTraversal::PrepareForTraversalForward(CAISplinePath* path, bool patrol, CAIFilterObject* filter) {
    m_path = path;
    m_index = 0;
    m_segment = &path->m_segments[m_index];
    m_t = 0.0f;
    m_segment->Expand(0.0f, m_point);
    if (patrol) {
        if (filter->m_aiObject->SetupAStarPathWalkForPatrol((CAIFilterRealVector3&)m_point))
            m_state = 2;
        else
            m_state = 1;
    } else {
        m_state = 1;
    }
    m_distance = 0.0f;
}

void CAISplinePathTraversal::ContinueTraversalForwardAStar(CAIFilterObject* object) {
    if (((CAIFilterRealVector3&)m_point).GetDistanceXYReal(object->m_aiObject->m_position) > 1.5f) {
        if (object->m_aiObject->SetupAStarPathWalkForPatrol((CAIFilterRealVector3&)m_point))
            m_state = 2;
        else
            m_state = 1;
        m_distance = 0.0f;
    }
}

/* inferred: the point is reached once the distance stops shrinking fast */
inline bool CAISplinePathTraversal::IsPointReached(const CAIFilterRealPosition& position) {
    float distance = ((CAIFilterRealPosition&)m_point).GetDistanceSquaredXYReal(position);
    if (2.0f * (m_distance - distance) >= distance)
        return true;
    m_distance = distance;
    return false;
}

void CAISplinePathTraversal::GetNextPointForward(const CAIFilterRealPosition& position, CAIFilterRealPosition* out,
                                                 CAIFilterObject* filter) {
    bool reached = true;
    if (m_state == 5 || m_state == 6) {
        GetFinalPointForward((CAIFilterRealPosition*)&m_point);
        if (IsPointReached(position)) {
            if (filter) {
                BSObjectTriggerEvent(filter->m_script, 55, 0, 0, false);
                filter->m_aiObject->m_walkState = 0;
            }
            m_state = 7;
        }
    } else {
        if (m_state == 1 || m_state == 2)
            reached = IsPointReached(position);
        if (reached) {
            float t = m_segment->GetClosestParameter(m_t, (const CAIFilterRealVector3&)position);
            if (t >= 0.0f)
                m_t = t;
            if (m_t >= 1.0f) {
                if (m_index == m_path->m_lastIndex - 1) {
                    m_distance = 0.0f;
                    if (m_state == 2 || m_state == 4)
                        m_state = 6;
                    else
                        m_state = 5;
                    GetFinalPointForward((CAIFilterRealPosition*)&m_point);
                } else {
                    if (filter)
                        BSObjectTriggerEvent(filter->m_script, 161, 0, 0, false);
                    m_index++;
                    m_segment++;
                    SetupNextSegmentForward(position);
                }
            } else {
                if (m_state == 1) {
                    if (filter)
                        BSObjectTriggerEvent(filter->m_script, 54, 0, 0, false);
                    m_state = 3;
                } else if (m_state == 2) {
                    if (filter)
                        BSObjectTriggerEvent(filter->m_script, 54, 0, 0, false);
                    m_state = 4;
                }
                m_segment->Expand(m_t, m_point);
                MakeModifiedNextPoint();
            }
        }
    }
    if (m_state == 2)
        filter->m_aiObject->UpdateAStarPathWalk();
    else {
        float y;
        float z = m_point.d.v[2];
        y = m_point.d.v[1];
        float x = m_point.d.v[0];
        out->x = x;
        out->y = y;
        out->z = z;
    }
}

void CAISplinePathTraversal::GetFinalPointForward(CAIFilterRealPosition* point) {
    m_path->m_segments[m_path->m_lastIndex].Expand(0.0f, *(CVector3*)point);
}

CAISplinePathManager::CAISplinePathManager(unsigned long count) {
    m_count = count * 2;
    m_paths = new CAISplinePath[m_count];
    m_points = 0;
    m_diagonals = 0;
    m_deltas = 0;
    m_derivatives = 0;
}

void CAISplinePathManager::AllocateGenerateBuffers() {
    m_points = (CVector3*)DWI_alloc("AI Spline Path Points", 16384, 256);
    m_diagonals = (float*)DWI_alloc("AI Spline Path Diagonals", 4096, 256);
    m_deltas = (CVector3*)DWI_alloc("AI Spline Path Deltas", 16384, 256);
    m_derivatives = (CVector3*)DWI_alloc("AI Spline Path Derivatives", 16384, 256);
}

void CAISplinePathManager::FreeGenerateBuffers() {
    MEM_free(m_points);
    MEM_free(m_diagonals);
    MEM_free(m_deltas);
    MEM_free(m_derivatives);
    m_points = 0;
    m_diagonals = 0;
    m_deltas = 0;
    m_derivatives = 0;
}

void CAISplinePathManager::GenerateSplinePath(unsigned long index, unsigned long id, unsigned long count,
                                              const _aifilter_simple_v3* points) {
    m_paths[index].GenerateTestSplinePath(*this, count, points, false);
    m_paths[index].m_id = id;
    unsigned long reverse = index + m_count / 2;
    m_paths[reverse].GenerateTestSplinePath(*this, count, points, true);
    m_paths[reverse].m_id = id + 0x1000000;
}
