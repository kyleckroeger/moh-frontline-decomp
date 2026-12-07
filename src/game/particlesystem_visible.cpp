// A fragment of particlesystem.cpp (0x8007f7ec): CParticleSystem::IsVisible and
// CParticleSystem::UpdateBoundingBox (row 27, mJ 2026-12-07; notes at the function).
// An inactive system is not visible. Otherwise a box volume with the unit
// axes and the system's bounding corners is moved into the world by the
// system's local-to-world matrix and tested by the file-local IsBoxVisible;
// the system's centre is transformed into the world as well and its squared
// distance from the camera (the draw context's scene node at +212) is kept
// at +112. The file name is this project's; the original record is
// particlesystem.cpp. The classes and functions are named by the mangled
// symbols; the members, the draw-context view, the vector constructors and
// the result types are inferred, and the unit-axis constants are entries of
// the file's .sdata2 pool. The virtuals are declared in table order up to
// GetLocalToWorld (as in particlesystem_link.cpp); the destructor is declared
// first, so the table stays elsewhere.
#include <math.h>
#undef fabs
inline double fabs(double x) { return __fabs(x); }

class CDmaTag;
class CDmaPacket;

/* Inferred: vectors are copied as two doubles. */


#include "game/CVector3.h"


struct VECTOR3VIEW {
    float x;
    float y;
    float z;
} __attribute__((aligned(8)));

#include "game/CMatrix.h"


#include "game/IVolume.h"


#include "game/CVolBox.h"


/* Only GetPosition (table offset 64) of the camera node is used. */
#include "game/ISceneNode.h"


/* Inferred: the camera node at +212. */
#include "game/CDrawContext.h"


static bool IsBoxVisible(const CVolBox&, CDrawContext&);

#include "game/CRenderBin.h"


#include "game/CParticleSystem.h"
#include "game/CCamera.h"


bool CParticleSystem::IsVisible(CDrawContext& context) {
    if (!IsActive())
        return false;

    CVolBox box;
    CMatrix localToWorld;
    GetLocalToWorld(localToWorld);
    box.SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    box.SetCorners(m_boundsMin, m_boundsMax);
    box.TransformedCopy(box, localToWorld);
    bool visible = IsBoxVisible(box, context);
    CVector3 center;
    localToWorld.TransformPoint(center, m_center);
    CVector3 camera;
    ((ISceneNode*)context.m_camera)->GetPosition(camera);
    float dx = center.d.v[0] - camera.d.v[0];
    float dy = center.d.v[1] - camera.d.v[1];
    float dz = center.d.v[2] - camera.d.v[2];
    m_cameraDistSq = dx * dx + dy * dy + dz * dz;
    return visible;
}

/* Inferred: a frustum plane (normal first, distance at +16, 32 bytes). */
struct FrustumPlaneView {
    CVector3 normal;
    float d;
    unsigned char unknown14[12];

    float Distance(CVector3 p) const { return normal.Dot(p) - d; }
};

static bool IsBoxVisible(const CVolBox& box, CDrawContext& context) {
    CVector3 c = *(const CVector3*)&box.m_center;
    CVector3 b0 = box.m_basisX;
    CVector3 b1 = box.m_basisY;
    CVector3 b2 = box.m_basisZ;
    const FrustumPlaneView* plane = (const FrustumPlaneView*)((char*)((ISceneNode*)context.m_camera) + 0x150);
    CVector3 a0;
    a0.d.v[0] = box.m_halfWidth * b0.d.v[0];
    a0.d.v[1] = box.m_halfWidth * b0.d.v[1];
    a0.d.v[2] = box.m_halfWidth * b0.d.v[2];
    CVector3 a1;
    a1.d.v[0] = box.m_halfDepth * b1.d.v[0];
    a1.d.v[1] = box.m_halfDepth * b1.d.v[1];
    a1.d.v[2] = box.m_halfDepth * b1.d.v[2];
    CVector3 a2;
    a2.d.v[0] = box.m_halfHeight * b2.d.v[0];
    a2.d.v[1] = box.m_halfHeight * b2.d.v[1];
    a2.d.v[2] = box.m_halfHeight * b2.d.v[2];
    for (int i = 0; i < 6; i++) {
        float r = (float)fabs(a0.Dot(plane->normal)) + (float)fabs(a1.Dot(plane->normal)) + (float)fabs(a2.Dot(plane->normal));
        if (plane->Distance(c) > r)
            return false;
        plane++;
    }
    return true;
}

/* Inferred (as particlesystem_texture): the manager's current tick count at +68. */
class CPSManager {
public:
    float GetCurrentTicks() const { return m_currentTicks; }

    unsigned char unknown00[68];
    float m_currentTicks;
};

extern CPSManager g_ParticleSystemManager;

/* UpdateBoundingBox: the IsMoving block is vector code in the style of the first block (Scale / +=): t and age
   through the returning inline Sec() (fresh vregs keep t volatile); the kinematics in two inlines, Kin (start, vel)
   and End (end), with the lo/hi copies of start between them (the copy temps then rank below end's products: the
   colours of t, sv.x and the copies); `CVector3 at(t * t, t * t, t * t); MulV(at, sa);` (broadcast then
   componentwise, ruling 3, 2026-12-06) keeps the t*t*sa products out of start += at. Sec/Kin/End/MulV/Turn are
   inferred single-purpose inlines (ruling 3). */

// inferred: componentwise multiply in place (ruling 3)
static inline void MulV(CVector3& a, const CVector3& v) {
    a.d.v[0] *= v.d.v[0];
    a.d.v[1] *= v.d.v[1];
    a.d.v[2] *= v.d.v[2];
}

/* inferred: widens [lo, hi] by the turning point of p(t) = v t + a t^2 inside (0, limit) */
static inline void Turn(float a, float v, const float& limit, float& lo, float& hi) {
    float t = -0.5f * v / a;
    if (t > 0.0f && t < limit) {
        float p = v * t + t * (a * t);
        if (p < lo)
            lo = p;
        else if (p > hi)
            hi = p;
    }
}


static inline float Sec(float d) { return d / 60.0f; }
static inline void Kin(CVector3& start, CVector3& vel, const CVector3& sv, const CVector3& sa, float t) {
    CVector3 at(t * t, t * t, t * t);
    MulV(at, sa);
    start.Scale(sv, t);
    start += at;
    vel.Scale(sa, 2.0f * t);
    vel += sv;
}
static inline void End(CVector3& end, const CVector3& start, const CVector3& vel, const CVector3& sa, float age) {
    end.Scale(vel, age);
    end += start;
    CVector3 aa;
    aa.Scale(sa, age * age);
    end += aa;
}
void CParticleSystem::UpdateBoundingBox() {
    if (!IsBoundingBoxValid()) {
        m_boundsMin = CVector3(3.4028235e38f, 3.4028235e38f, 3.4028235e38f);
        m_boundsMax = CVector3(-3.4028235e38f, -3.4028235e38f, -3.4028235e38f);
        float life = GetParticleLifetime();
        CVector3 v0;
        CVector3 v1;
        GetParticleVelocity(v0, v1);
        CVector3 a;
        GetParticleAcceleration(a);
        float t2 = life * life;
        CVector3 at;
        at.Scale(a, t2);
        CVector3 p0;
        p0.Scale(v0, life);
        CVector3 p1;
        p1.Scale(v1, life);
        p0 += at;
        p1 += at;
        m_boundsMin.d.v[0] = m_boundsMin.d.v[0] < p0.d.v[0] ? m_boundsMin.d.v[0] : p0.d.v[0];
        m_boundsMin.d.v[1] = m_boundsMin.d.v[1] < p0.d.v[1] ? m_boundsMin.d.v[1] : p0.d.v[1];
        m_boundsMin.d.v[2] = m_boundsMin.d.v[2] < p0.d.v[2] ? m_boundsMin.d.v[2] : p0.d.v[2];
        m_boundsMax.d.v[0] = m_boundsMax.d.v[0] > p1.d.v[0] ? m_boundsMax.d.v[0] : p1.d.v[0];
        m_boundsMax.d.v[1] = m_boundsMax.d.v[1] > p1.d.v[1] ? m_boundsMax.d.v[1] : p1.d.v[1];
        m_boundsMax.d.v[2] = m_boundsMax.d.v[2] > p1.d.v[2] ? m_boundsMax.d.v[2] : p1.d.v[2];
        CVector3 lo(0.0f, 0.0f, 0.0f);
        CVector3 hi(0.0f, 0.0f, 0.0f);
        if ((float)__fabs(a.d.v[0]) > 1e-05f) {
            Turn(a.d.v[0], v0.d.v[0], life, lo[0], hi[0]);
            Turn(a.d.v[0], v1.d.v[0], life, lo[0], hi[0]);
        }
        if ((float)__fabs(a.d.v[1]) > 1e-05f) {
            Turn(a.d.v[1], v0.d.v[1], life, lo[1], hi[1]);
            Turn(a.d.v[1], v1.d.v[1], life, lo[1], hi[1]);
        }
        if ((float)__fabs(a.d.v[2]) > 1e-05f) {
            Turn(a.d.v[2], v0.d.v[2], life, lo[2], hi[2]);
            Turn(a.d.v[2], v1.d.v[2], life, lo[2], hi[2]);
        }
        m_boundsMin.d.v[0] = m_boundsMin.d.v[0] < lo.d.v[0] ? m_boundsMin.d.v[0] : lo.d.v[0];
        m_boundsMin.d.v[1] = m_boundsMin.d.v[1] < lo.d.v[1] ? m_boundsMin.d.v[1] : lo.d.v[1];
        m_boundsMin.d.v[2] = m_boundsMin.d.v[2] < lo.d.v[2] ? m_boundsMin.d.v[2] : lo.d.v[2];
        m_boundsMax.d.v[0] = m_boundsMax.d.v[0] > hi.d.v[0] ? m_boundsMax.d.v[0] : hi.d.v[0];
        m_boundsMax.d.v[1] = m_boundsMax.d.v[1] > hi.d.v[1] ? m_boundsMax.d.v[1] : hi.d.v[1];
        m_boundsMax.d.v[2] = m_boundsMax.d.v[2] > hi.d.v[2] ? m_boundsMax.d.v[2] : hi.d.v[2];
        CVector3 q0;
        CVector3 q1;
        GetParticlePosition(q0, q1);
        m_boundsMin.d.v[0] += q0.d.v[0];
        m_boundsMin.d.v[1] += q0.d.v[1];
        m_boundsMin.d.v[2] += q0.d.v[2];
        m_boundsMax.d.v[0] += q1.d.v[0];
        m_boundsMax.d.v[1] += q1.d.v[1];
        m_boundsMax.d.v[2] += q1.d.v[2];
        CVector3 s0;
        CVector3 s1;
        float scale;
        GetParticleSize(s0, s1, scale);
        float radius;
        if (s1.d.v[0] > s1.d.v[1])
            radius = 0.5f * s1.d.v[0];
        else
            radius = 0.5f * s1.d.v[1];
        if (scale > 1.0f)
            radius *= scale;
        m_boundsMin.d.v[0] -= radius;
        m_boundsMin.d.v[1] -= radius;
        m_boundsMin.d.v[2] -= radius;
        m_boundsMax.d.v[0] += radius;
        m_boundsMax.d.v[1] += radius;
        m_boundsMax.d.v[2] += radius;
        m_localMin = m_boundsMin;
        m_localMax = m_boundsMax;
        m_center.d.v[0] = m_boundsMax.d.v[0] - m_boundsMin.d.v[0];
        m_center.d.v[1] = m_boundsMax.d.v[1] - m_boundsMin.d.v[1];
        m_center.d.v[2] = m_boundsMax.d.v[2] - m_boundsMin.d.v[2];
        m_center.d.v[0] *= 0.5f;
        m_center.d.v[1] *= 0.5f;
        m_center.d.v[2] *= 0.5f;
        m_center.d.v[0] += m_boundsMin.d.v[0];
        m_center.d.v[1] += m_boundsMin.d.v[1];
        m_center.d.v[2] += m_boundsMin.d.v[2];
        ValidateBoundingBox(true);
    }
    if (IsMoving()) {
        CVector3 sv;
        GetSystemInitialVelocity(sv);
        CVector3 sa;
        GetSystemAcceleration(sa);
        float t = Sec(m_emitTicks - m_activationTicks);
        float age = Sec(g_ParticleSystemManager.GetCurrentTicks() - m_emitTicks);
        CVector3 start;
        CVector3 vel;
        CVector3 end;
        Kin(start, vel, sv, sa, t);
        CVector3 lo = start;
        CVector3 hi = start;
        End(end, start, vel, sa, age);
        lo.d.v[0] = lo.d.v[0] < end.d.v[0] ? lo.d.v[0] : end.d.v[0];
        lo.d.v[1] = lo.d.v[1] < end.d.v[1] ? lo.d.v[1] : end.d.v[1];
        lo.d.v[2] = lo.d.v[2] < end.d.v[2] ? lo.d.v[2] : end.d.v[2];
        hi.d.v[0] = hi.d.v[0] > end.d.v[0] ? hi.d.v[0] : end.d.v[0];
        hi.d.v[1] = hi.d.v[1] > end.d.v[1] ? hi.d.v[1] : end.d.v[1];
        hi.d.v[2] = hi.d.v[2] > end.d.v[2] ? hi.d.v[2] : end.d.v[2];
        CVector3 tlo = lo;
        CVector3 thi = hi;
        if ((float)__fabs(sa.d.v[0]) > 1e-05f)
            Turn(sa.d.v[0], vel.d.v[0], age, tlo.d.v[0], thi.d.v[0]);
        if ((float)__fabs(sa.d.v[1]) > 1e-05f)
            Turn(sa.d.v[1], vel.d.v[1], age, tlo.d.v[1], thi.d.v[1]);
        if ((float)__fabs(sa.d.v[2]) > 1e-05f)
            Turn(sa.d.v[2], vel.d.v[2], age, tlo.d.v[2], thi.d.v[2]);
        lo.d.v[0] = lo.d.v[0] < tlo.d.v[0] ? lo.d.v[0] : tlo.d.v[0];
        lo.d.v[1] = lo.d.v[1] < tlo.d.v[1] ? lo.d.v[1] : tlo.d.v[1];
        lo.d.v[2] = lo.d.v[2] < tlo.d.v[2] ? lo.d.v[2] : tlo.d.v[2];
        hi.d.v[0] = hi.d.v[0] > thi.d.v[0] ? hi.d.v[0] : thi.d.v[0];
        hi.d.v[1] = hi.d.v[1] > thi.d.v[1] ? hi.d.v[1] : thi.d.v[1];
        hi.d.v[2] = hi.d.v[2] > thi.d.v[2] ? hi.d.v[2] : thi.d.v[2];
        m_boundsMin.d.v[0] = lo.d.v[0] + m_localMin.d.v[0];
        m_boundsMin.d.v[1] = lo.d.v[1] + m_localMin.d.v[1];
        m_boundsMin.d.v[2] = lo.d.v[2] + m_localMin.d.v[2];
        m_boundsMax.d.v[0] = hi.d.v[0] + m_localMax.d.v[0];
        m_boundsMax.d.v[1] = hi.d.v[1] + m_localMax.d.v[1];
        m_boundsMax.d.v[2] = hi.d.v[2] + m_localMax.d.v[2];
        m_center.d.v[0] = m_boundsMax.d.v[0] - m_boundsMin.d.v[0];
        m_center.d.v[1] = m_boundsMax.d.v[1] - m_boundsMin.d.v[1];
        m_center.d.v[2] = m_boundsMax.d.v[2] - m_boundsMin.d.v[2];
        m_center.d.v[0] *= 0.5f;
        m_center.d.v[1] *= 0.5f;
        m_center.d.v[2] *= 0.5f;
        m_center.d.v[0] += m_boundsMin.d.v[0];
        m_center.d.v[1] += m_boundsMin.d.v[1];
        m_center.d.v[2] += m_boundsMin.d.v[2];
    }
}
