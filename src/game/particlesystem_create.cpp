// A fragment of particlesystem.cpp (0x80080b30): the two CParticleSystem::Create
// functions. Create(void*) takes an object from the manager's property pool
// (the free list's link is stored just past the object), constructs it in
// place, sets its matrix from the data's rotation and position and turns the
// data's particle acceleration (the virtual GetParticleAcceleration) into
// local space through the matrix's fast inverse (one
// inline setup helper; that gives the original's stack slots). Create(unsigned
// long) rejects one id, then finds the registered definition with that id and
// builds an instanced system for it from the instanced pool (inline
// constructor: random seed, velocity copied from the definition; the search
// sits in an inline helper, so every result goes through one register). The
// file name is this project's; the original record is particlesystem.cpp. The
// classes, functions and globals are named by the mangled symbols;
// CParticleSystem comes from the shared header; the derived classes' members,
// the pool and manager views and the helper names are inferred.
extern "C" int rand(void);

#include "game/CVector3.h"

#include "game/CMatrix.h"

#include "game/CQuaternion.h"

#include "game/BPDFile.h"

class CDmaPacket;
class CDmaTag;

struct CVelocity {
    CVelocity() {}
    CVelocity(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
    float x, y, z;
};

#include "game/CRenderBin.h"

template <class T> class CObjectPool {
public:
    T* Alloc() {
        T* obj = m_free;
        if (!obj)
            return 0;
        m_free = Next(obj);
        Next(obj) = m_used;
        m_used = obj;
        m_count++;
        return obj;
    }
    static T*& Next(T* obj) { return *(T**)((char*)obj + sizeof(T)); }

    void* m_data;
    T* m_used;
    T* m_free;
    int unknown0c;
    int m_count;
};

class CPropertyParticleSystem;
class CInstancedParticleSystem;

struct CParticleSystemManager {
    unsigned char unknown00[72];
    MOH_particle_Struct* m_defs;
    int m_numDefs;
    unsigned char unknown50[4];
    CObjectPool<CInstancedParticleSystem> m_instanced;
    CObjectPool<CPropertyParticleSystem> m_property;
};

extern CParticleSystemManager g_ParticleSystemManager;

#include "game/CParticleSystem.h"

class CColor;

/* the overrides from __vt__23CPropertyParticleSystem (declared so the class can be constructed here) */
class CPropertyParticleSystem : public CParticleSystem {
public:
    CPropertyParticleSystem(MOH_particle_Struct*);
    virtual int Render(CDmaPacket&, void*);
    virtual ~CPropertyParticleSystem();
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual unsigned char GetRenderType() const;
    virtual int GetSeed() const;
    virtual int GetEmmisionRate() const;
    virtual int GetEmmisionDelay() const;
    virtual float GetSystemLifetime() const;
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
    virtual bool GetFogEnable() const;
    virtual void SetSeed(int);
    virtual void SetLocalToWorld(const CMatrix&);
    virtual void SetSystemInitialVelocity(CVector3);
    virtual void SetSystemAcceleration(CVector3);
    void* operator new(unsigned long, void* p) { return p; }

    CMatrix m_matrix;                           // +0x90
    unsigned char unknownD0[32];
    MOH_particle_Struct* m_props;
    unsigned char unknownF4[12];
};

class CInstancedParticleSystem : public CPropertyParticleSystem {
public:
    CInstancedParticleSystem(MOH_particle_Struct* props) : CPropertyParticleSystem(props) {
        m_seed = rand();
        m_velocity = CVelocity(props->params.values.velocity[0], props->params.values.velocity[1], props->params.values.velocity[2]);
    }
    virtual ~CInstancedParticleSystem();
    void* operator new(unsigned long, void* p) { return p; }

    int m_seed;
    unsigned char unknown104[4];
    CVelocity m_velocity;
    unsigned char unknown118[12];
};

static inline void Setup(CPropertyParticleSystem* ps) {
    ps->m_props->core.rotation.GetMatrix(ps->m_matrix);
    ps->m_matrix.SetPos(CVector3(ps->m_props->core.position[0], ps->m_props->core.position[1], ps->m_props->core.position[2]));
    CMatrix inverse;
    inverse.FastInverse(ps->m_matrix);
    CVector3 acceleration;
    ps->GetParticleAcceleration(acceleration);
    inverse.TransformVector(acceleration, acceleration);
    ps->m_props->params.system.acceleration.x = acceleration.d.v[0];
    ps->m_props->params.system.acceleration.y = acceleration.d.v[1];
    ps->m_props->params.system.acceleration.z = acceleration.d.v[2];
}

CParticleSystem* CParticleSystem::Create(void* data) {
    CPropertyParticleSystem* ps = g_ParticleSystemManager.m_property.Alloc();
    if (ps) {
        ps = new (ps) CPropertyParticleSystem((MOH_particle_Struct*)data);
        Setup(ps);
    } else {
        ps = 0;
    }
    return ps;
}

static inline CParticleSystem* CreateInstance(unsigned long id) {
    for (int i = 0; i < g_ParticleSystemManager.m_numDefs; i++) {
        if (id == g_ParticleSystemManager.m_defs[i].core.crc) {
            CParticleSystem* ps = g_ParticleSystemManager.m_instanced.Alloc();
            if (ps) {
                ps = new (ps) CInstancedParticleSystem(&g_ParticleSystemManager.m_defs[i]);
            } else {
                ps = 0;
            }
            return ps;
        }
    }
    return 0;
}

CParticleSystem* CParticleSystem::Create(unsigned long id) {
    if (id == 0x47f5df95)
        return 0;
    return CreateInstance(id);
}
