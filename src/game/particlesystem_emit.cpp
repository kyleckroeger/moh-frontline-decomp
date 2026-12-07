// A fragment of particlesystem.cpp (0x8007ee14): CInstancedParticleSystem's
// SetLocalToWorld (keeps the transform and takes the particle acceleration,
// system acceleration and initial velocity into its inverse's frame),
// SetSeed, GetParticleAcceleration and GetSeed (members inferred, the
// transform at +144 within the base data), then
// CPropertyParticleSystem's
// SetSystemAcceleration (stores +224, then the same flag update as below), the
// weak CParticleSystem::ValidateBoundingBox (a header inline emitted after its
// first caller; the base class holds the vtable and the flag bits, the split
// at the bits is inferred), SetSystemInitialVelocity (stores the velocity at +208, invalidates the
// bounding box through the virtual ValidateBoundingBox, and keeps the moving
// flag unless both the velocity and the acceleration at +224 are below 1e-6
// in squared length; the constant is an entry of the file's .sdata2 pool),
// the empty SetLocalToWorld, SetSeed and the particle acceleration, velocity
// and position getters (each vector set from the particle-property record
// through an inline three-float setter, which explains the reversed loads),
// and GetParticleSize (two vectors with a zero z, 0.0f being an entry of the
// file's .sdata2 pool, and a fifth value). The file name is this project's;
// the original record is particlesystem.cpp. The class names come from the
// mangled symbols; the members, the property-record view and the setter are
// inferred (what the size values mean is unknown). CParticleSystem is the
// shared game/CParticleSystem.h (0x90 bytes with its 8-byte alignment, so the
// derived members start at +0x90); the derived classes declare their
// destructors (defined in their own fragments, so no table is emitted here).

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CColor.h"
#include "game/BPDFile.h"  // MOH_particle_Struct
#include "game/CParticleSystem.h"

class CPropertyParticleSystem : public CParticleSystem {
public:
    virtual ~CPropertyParticleSystem();
    void SetLocalToWorld(const CMatrix&);
    void SetSeed(int);
    void SetSystemAcceleration(CVector3);
    void SetSystemInitialVelocity(CVector3);
    void GetParticleAcceleration(CVector3&) const;
    void GetParticleVelocity(CVector3&, CVector3&) const;
    void GetParticlePosition(CVector3&, CVector3&) const;
    void GetParticleSize(CVector3&, CVector3&, float&) const;
    void GetParticleColor(CColor&, CColor&, CColor&, CColor&) const;
    bool GetFogEnable() const;

    unsigned char data090[64];
    CVector3 m_velocity;
    CVector3 m_acceleration;
    MOH_particle_Struct* m_properties;
};

class CInstancedParticleSystem : public CParticleSystem {
public:
    virtual ~CInstancedParticleSystem();
    void SetLocalToWorld(const CMatrix&);
    void SetSeed(int);
    void GetParticleAcceleration(CVector3&) const;
    int GetSeed() const;

    CMatrix m_localToWorld;
    CVector3 m_velocity;
    CVector3 m_acceleration;
    unsigned char data0f0[16];
    int m_seed;
    unsigned char data104[4];
    CVector3 m_particleAcceleration;
};

void CInstancedParticleSystem::SetLocalToWorld(const CMatrix& matrix) {
    m_localToWorld = matrix;
    CMatrix inverse;
    inverse.FastInverse(m_localToWorld);
    inverse.TransformVector(m_particleAcceleration, m_particleAcceleration);
    inverse.TransformVector(m_acceleration, m_acceleration);
    inverse.TransformVector(m_velocity, m_velocity);
}

void CInstancedParticleSystem::SetSeed(int seed) {
    m_seed = seed;
}

void CInstancedParticleSystem::GetParticleAcceleration(CVector3& acceleration) const {
    acceleration = m_particleAcceleration;
}

int CInstancedParticleSystem::GetSeed() const {
    return m_seed;
}

void CPropertyParticleSystem::SetSystemAcceleration(CVector3 acceleration) {
    m_acceleration = acceleration;
    ValidateBoundingBox(false);
    bool moving = true;
    if (m_velocity.IsZero() && m_acceleration.IsZero())
        moving = false;
    m_moving = moving;
}

__declspec(weak) void CParticleSystem::ValidateBoundingBox(bool valid) {
    m_boundingBoxValid = valid;
}

void CPropertyParticleSystem::SetSystemInitialVelocity(CVector3 velocity) {
    m_velocity = velocity;
    ValidateBoundingBox(false);
    bool moving = true;
    if (m_velocity.IsZero() && m_acceleration.IsZero())
        moving = false;
    m_moving = moving;
}

void CPropertyParticleSystem::SetLocalToWorld(const CMatrix&) {
}

void CPropertyParticleSystem::SetSeed(int seed) {
    m_properties->params.system.seed = seed;
}

void CPropertyParticleSystem::GetParticleAcceleration(CVector3& acceleration) const {
    acceleration.Set(m_properties->params.system.acceleration.x, m_properties->params.system.acceleration.y, m_properties->params.system.acceleration.z);
}

void CPropertyParticleSystem::GetParticleVelocity(CVector3& velocity, CVector3& range) const {
    velocity.Set(m_properties->params.system.velocity.x, m_properties->params.system.velocity.y, m_properties->params.system.velocity.z);
    range.Set(m_properties->params.system.velocityRange.x, m_properties->params.system.velocityRange.y, m_properties->params.system.velocityRange.z);
}

void CPropertyParticleSystem::GetParticlePosition(CVector3& position, CVector3& range) const {
    position.Set(m_properties->params.system.position.x, m_properties->params.system.position.y, m_properties->params.system.position.z);
    range.Set(m_properties->params.system.positionRange.x, m_properties->params.system.positionRange.y, m_properties->params.system.positionRange.z);
}

void CPropertyParticleSystem::GetParticleSize(CVector3& size, CVector3& range, float& value) const {
    size.Set(m_properties->params.system.size0cc, m_properties->params.system.size0d4, 0.0f);
    range.Set(m_properties->params.system.size0d0, m_properties->params.system.size0d8, 0.0f);
    value = m_properties->params.system.size0dc;
}
