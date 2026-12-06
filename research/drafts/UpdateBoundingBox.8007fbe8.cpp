// UpdateBoundingBox (CParticleSystem): 47 real lines ON THE SHARED CVector3.h (mA, loop10 2026-12-06: own view
// dropped, same score; bD tier B run 2026-12-05 took it 56 -> 47). The IsMoving block is vector code in the style of
// the first block (Scale / +=): t and age through a returning inline Sec() (fresh vregs keep t volatile), the
// kinematics in an inline Kin(start, vel, end, sv, sa, t, age); `CVector3 at(t2, t2, t2); MulV(at, sa);` (broadcast
// then componentwise, a file-local inline: ruling 3, 2026-12-06) so the t2*sa products are not substituted into
// start += at and the pre-RA order interleaves t*sv / t2*sa as the original. Sec/Kin: ruling 3.
// Left: t f9 vs f8 and sv.x f8 vs f11 (index order; nmap feasible, ixclimb 92 -> 97 of 99).
class CPSManager {
public:
    float GetCurrentTicks() const { return m_currentTicks; }

    unsigned char unknown00[68];
    float m_currentTicks;
};

extern CPSManager g_ParticleSystemManager;

#include "game/CVector3.h"

// inferred: componentwise multiply in place (ruling 3)
static inline void MulV(CVector3& a, const CVector3& v) {
    a.x *= v.x;
    a.y *= v.y;
    a.z *= v.z;
}

class CMatrix;
class CColor;
class CDmaPacket;
class CDmaTag;
class CDrawContext;
struct ShapeFile;

struct CRenderBinData {
    int data00;
    int m_next;
    int m_children;
    int data0c;
    int data10;
    int m_priority;
    int data18;
};

class CRenderBin : public CRenderBinData {
public:
    virtual ~CRenderBin();
    virtual int Render(CDmaPacket&, void*);
    virtual void Init();
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual bool IsUsed();
};

class CParticleSystem : public CRenderBin {
public:
    virtual ~CParticleSystem();
    virtual void DeActivate();
    virtual void Terminate();
    virtual bool IsActive() const;
    virtual bool IsEmitting() const;
    virtual bool IsBoundingBoxValid() const;
    virtual bool IsMoving() const;
    virtual bool HasRotation() const;
    virtual void GetTexture() const;
    virtual void GetRenderType() const;
    virtual void GetSeed() const;
    virtual void GetEmmisionRate() const;
    virtual void GetEmmisionDelay() const;
    virtual void GetSystemLifetime() const;
    virtual float GetParticleLifetime() const;
    virtual void GetLocalToWorld(CMatrix&) const;
    virtual void GetSystemInitialVelocity(CVector3&) const;
    virtual void GetSystemAcceleration(CVector3&) const;
    virtual void GetParticleColor(CColor&, CColor&, CColor&, CColor&) const;
    virtual void GetParticleSize(CVector3&, CVector3&, float&) const;
    virtual void GetParticlePosition(CVector3&, CVector3&) const;
    virtual void GetParticleVelocity(CVector3&, CVector3&) const;
    virtual void GetParticleAcceleration(CVector3&) const;
    virtual void GetParticleRotation(float&, float&) const;
    virtual void GetParticleAlpha(float&, float&, float&) const;
    virtual void GetFogEnable() const;
    virtual void SetSeed(int);
    virtual void SetRenderType(int);
    virtual void SetTexture(ShapeFile*);
    virtual void SetLocalToWorld(const CMatrix&);
    virtual void SetEmmisionRate(float);
    virtual void SetEmmisionDelay(float);
    virtual void SetSystemLifetime(float);
    virtual void SetParticleLifetime(float);
    virtual void SetSystemInitialVelocity(CVector3);
    virtual void SetSystemAcceleration(CVector3);
    virtual void SetParticleColor(CColor, CColor);
    virtual void SetParticleSize(CVector3, CVector3, float);
    virtual void SetParticlePosition(CVector3, CVector3);
    virtual void SetParticleVelocity(CVector3, CVector3);
    virtual void SetParticleAcceleration(CVector3);
    virtual void SetFogEnable(bool);
    virtual void UpdateSystem(float);
    virtual void RenderSystem(CDmaPacket&);
    virtual void UpdateBoundingBox();
    virtual bool IsVisible(CDrawContext&);
    virtual void ValidateBoundingBox(bool);

    CVector3 m_min;
    CVector3 m_max;
    CVector3 m_localMin;
    CVector3 m_localMax;
    CVector3 m_center;
    unsigned char unknown70[8];
    float m_startTicks;
    float m_deactivationTicks;
    float m_updateTicks;
};

static inline float Min(float a, float b) {
    return a < b ? a : b;
}

static inline float Max(float a, float b) {
    return a > b ? a : b;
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
static inline void Kin(CVector3& start, CVector3& vel, CVector3& end, const CVector3& sv, const CVector3& sa, float t, float age) {
    float t2 = t * t;
    CVector3 at(t2, t2, t2);
    MulV(at, sa);
    start.Scale(sv, t);
    start += at;
    vel.Scale(sa, 2.0f * t);
    vel += sv;
    end.Scale(vel, age);
    end += start;
    CVector3 aa;
    aa.Scale(sa, age * age);
    end += aa;
}
void CParticleSystem::UpdateBoundingBox() {
    if (!IsBoundingBoxValid()) {
        m_min = CVector3(3.4028235e38f, 3.4028235e38f, 3.4028235e38f);
        m_max = CVector3(-3.4028235e38f, -3.4028235e38f, -3.4028235e38f);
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
        m_min.x = m_min.x < p0.x ? m_min.x : p0.x;
        m_min.y = m_min.y < p0.y ? m_min.y : p0.y;
        m_min.z = m_min.z < p0.z ? m_min.z : p0.z;
        m_max.x = m_max.x > p1.x ? m_max.x : p1.x;
        m_max.y = m_max.y > p1.y ? m_max.y : p1.y;
        m_max.z = m_max.z > p1.z ? m_max.z : p1.z;
        CVector3 lo(0.0f, 0.0f, 0.0f);
        CVector3 hi(0.0f, 0.0f, 0.0f);
        if ((float)__fabs(a.x) > 1e-05f) {
            Turn(a.x, v0.x, life, lo[0], hi[0]);
            Turn(a.x, v1.x, life, lo[0], hi[0]);
        }
        if ((float)__fabs(a.y) > 1e-05f) {
            Turn(a.y, v0.y, life, lo[1], hi[1]);
            Turn(a.y, v1.y, life, lo[1], hi[1]);
        }
        if ((float)__fabs(a.z) > 1e-05f) {
            Turn(a.z, v0.z, life, lo[2], hi[2]);
            Turn(a.z, v1.z, life, lo[2], hi[2]);
        }
        m_min.x = m_min.x < lo.x ? m_min.x : lo.x;
        m_min.y = m_min.y < lo.y ? m_min.y : lo.y;
        m_min.z = m_min.z < lo.z ? m_min.z : lo.z;
        m_max.x = m_max.x > hi.x ? m_max.x : hi.x;
        m_max.y = m_max.y > hi.y ? m_max.y : hi.y;
        m_max.z = m_max.z > hi.z ? m_max.z : hi.z;
        CVector3 q0;
        CVector3 q1;
        GetParticlePosition(q0, q1);
        m_min.x += q0.x;
        m_min.y += q0.y;
        m_min.z += q0.z;
        m_max.x += q1.x;
        m_max.y += q1.y;
        m_max.z += q1.z;
        CVector3 s0;
        CVector3 s1;
        float scale;
        GetParticleSize(s0, s1, scale);
        float radius;
        if (s1.x > s1.y)
            radius = 0.5f * s1.x;
        else
            radius = 0.5f * s1.y;
        if (scale > 1.0f)
            radius *= scale;
        m_min.x -= radius;
        m_min.y -= radius;
        m_min.z -= radius;
        m_max.x += radius;
        m_max.y += radius;
        m_max.z += radius;
        m_localMin = m_min;
        m_localMax = m_max;
        m_center.x = m_max.x - m_min.x;
        m_center.y = m_max.y - m_min.y;
        m_center.z = m_max.z - m_min.z;
        m_center.x *= 0.5f;
        m_center.y *= 0.5f;
        m_center.z *= 0.5f;
        m_center.x += m_min.x;
        m_center.y += m_min.y;
        m_center.z += m_min.z;
        ValidateBoundingBox(true);
    }
    if (IsMoving()) {
        CVector3 sv;
        GetSystemInitialVelocity(sv);
        CVector3 sa;
        GetSystemAcceleration(sa);
        float t = Sec(m_updateTicks - m_startTicks);
        float age = Sec(g_ParticleSystemManager.GetCurrentTicks() - m_updateTicks);
        CVector3 start;
        CVector3 vel;
        CVector3 end;
        Kin(start, vel, end, sv, sa, t, age);
        CVector3 lo = start;
        CVector3 hi = start;
        lo.x = lo.x < end.x ? lo.x : end.x;
        lo.y = lo.y < end.y ? lo.y : end.y;
        lo.z = Min(lo.z, end.z);
        hi.x = Max(hi.x, end.x);
        hi.y = hi.y > end.y ? hi.y : end.y;
        hi.z = hi.z > end.z ? hi.z : end.z;
        CVector3 tlo = lo;
        CVector3 thi = hi;
        if ((float)__fabs(sa.x) > 1e-05f)
            Turn(sa.x, vel.x, age, tlo.x, thi.x);
        if ((float)__fabs(sa.y) > 1e-05f)
            Turn(sa.y, vel.y, age, tlo.y, thi.y);
        if ((float)__fabs(sa.z) > 1e-05f)
            Turn(sa.z, vel.z, age, tlo.z, thi.z);
        lo.x = lo.x < tlo.x ? lo.x : tlo.x;
        lo.y = lo.y < tlo.y ? lo.y : tlo.y;
        lo.z = lo.z < tlo.z ? lo.z : tlo.z;
        hi.x = Max(hi.x, thi.x);
        hi.y = hi.y > thi.y ? hi.y : thi.y;
        hi.z = hi.z > thi.z ? hi.z : thi.z;
        m_min.x = lo.x + m_localMin.x;
        m_min.y = lo.y + m_localMin.y;
        m_min.z = lo.z + m_localMin.z;
        m_max.x = hi.x + m_localMax.x;
        m_max.y = hi.y + m_localMax.y;
        m_max.z = hi.z + m_localMax.z;
        m_center.x = m_max.x - m_min.x;
        m_center.y = m_max.y - m_min.y;
        m_center.z = m_max.z - m_min.z;
        m_center.x *= 0.5f;
        m_center.y *= 0.5f;
        m_center.z *= 0.5f;
        m_center.x += m_min.x;
        m_center.y += m_min.y;
        m_center.z += m_min.z;
    }
}
