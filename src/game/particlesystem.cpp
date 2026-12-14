// particlesystem.cpp: the particle systems. A CPropertyParticleSystem is described by a level's particle record; a
// CInstancedParticleSystem is a copy of a registered record with its own place and seed. CParticleSystemManager is both
// a render bin (drawn with the render list) and, privately, a scene node (updated and drawn with the scene); it owns a
// pool of each kind and one texture bin per particle texture. No particle is stored: RenderSystem re-creates every live
// one from its system's random seed at each frame. The functions are in reverse order of their addresses (the file was
// compiled with deferred inlining).
// Inferred: member names, the inline helpers and everything marked so; the classes and functions are named by symbols.
#include <dolphin/gx.h>
extern "C" {
#include <math.h>
}
#undef fabs
inline double fabs(double x) { return __fabs(x); }
extern "C" int rand(void);

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/CColor.h"
#include "game/BPDFile.h"
#include "game/ISceneNode.h"
#include "game/CScene.h"
#include "game/CScreen.h"
#include "game/CCamera.h"
#include "game/CDrawContext.h"
#include "game/CVolBox.h"
#include "game/CTexture.h"
#include "game/CRenderBin.h"
#include "game/CUcodeRenderBin.h"
#include "game/CRenderList.h"
#include "game/CParticleSystem.h"
#include "game/CParticleSystemTextureBin.h"
#include "game/CShellMenu.h"

void DebugMsg(const char*, ...);
void* DWI_alloc(const char*, int, int);

extern bool g_bInMultiplayerMode;

/* inferred: the configuration flag at +6 that turns particles off */
struct ConfigView {
    unsigned char unknown00[6];
    bool noParticles;
    unsigned char unknown07[13];
};
extern ConfigView g_config;

/* inferred: the fog's end distance and type */
struct FogView {
    unsigned char unknown00[0x48];
    float m_end;
    int m_type;
};

/* A particle system described by a level's particle record, which it reads (and writes) in place. */
class CPropertyParticleSystem : public CParticleSystem {
public:
    CPropertyParticleSystem(MOH_particle_Struct*);
    virtual ~CPropertyParticleSystem();
    virtual int Render(CDmaPacket&, void*);
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual int GetRenderType() const;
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

    CMatrix m_localToWorld;                     // +0x90
    CVector3 m_initialVelocity;                 // +0xd0
    CVector3 m_acceleration;
    MOH_particle_Struct* m_properties;          // +0xf0
};

struct CVelocity {
    CVelocity() {}
    CVelocity(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
    float x, y, z;
};

/* A copy of a registered system with its own place, seed and particle acceleration. */
class CInstancedParticleSystem : public CPropertyParticleSystem {
public:
    CInstancedParticleSystem(MOH_particle_Struct* props) : CPropertyParticleSystem(props) {
        m_seed = rand();
        (CVelocity&)m_particleAcceleration = CVelocity(props->params.system.acceleration.x, props->params.system.acceleration.y, props->params.system.acceleration.z);
    }
    virtual ~CInstancedParticleSystem() {}
    virtual int GetSeed() const;
    virtual void GetParticleAcceleration(CVector3&) const;
    virtual void SetSeed(int);
    virtual void SetLocalToWorld(const CMatrix&);
    void* operator new(unsigned long, void* p) { return p; }

    int m_seed;                                 // +0x100
    CVector3 m_particleAcceleration;            // +0x108
};

/* inferred: a fixed pool of particle systems with in-use and free lists; each node is an object's storage with the
   next link after it */
template <class T>
class CObjectPool {
public:
    struct Node {
        unsigned char data[sizeof(T)];
        Node* next;
        unsigned char unknown[12];
    };

    CObjectPool() : m_data(0), m_used(0), m_free(0), m_capacity(0), m_count(0) {}
    void Reset() {
        m_used = 0;
        m_free = m_data;
        m_count = 0;
        m_data[m_capacity - 1].next = 0;
        for (int i = 0; i < m_capacity - 1; i++)
            m_free[i].next = &m_free[i + 1];
    }
    void Init(int capacity) {
        m_capacity = capacity;
        m_data = (Node*)DWI_alloc(0, m_capacity * sizeof(Node), 1024);
        Reset();
    }
    T* Alloc() {
        Node* node = m_free;
        if (!node)
            return 0;
        m_free = node->next;
        node->next = m_used;
        m_used = node;
        m_count++;
        return (T*)node;
    }
    /* puts a node back and returns the one after it */
    Node* Free(Node* node) {
        Node* next = node->next;
        // no effect on the value: the compiler drops the store, but the loop below then reads node->next again
        node->next = next;
        if (node == m_used) {
            m_used = next;
        } else {
            for (Node* q = m_used; q; q = q->next) {
                if (q->next == node) {
                    q->next = node->next;
                    break;
                }
            }
        }
        m_count--;
        node->next = m_free;
        m_free = node;
        return next;
    }

    Node* m_data;
    Node* m_used;
    Node* m_free;
    int m_capacity;
    int m_count;
};

class CParticleSystemManager : public CUcodeRenderBin, private ISceneNode {
public:
    friend class CParticleSystem;

    CParticleSystemManager() { m_priority = 7; }
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual ~CParticleSystemManager() {}
    virtual void Init();
    virtual bool IsUsed();
    virtual void Draw(CDrawContext&);
    virtual bool IsVisible(CDrawContext&) const;
    virtual bool IsDrawEnabled() const;
    virtual void BeginUpdate(float);

    float GetCurrentTicks() const { return m_currentTicks; }
    void AddBin(CParticleSystem* bin) {
        bin->m_next = 0;
        bin->m_prev = 0;
        CParticleSystem* head = (CParticleSystem*)m_children;
        if (head) {
            if (head->m_cameraDistSq < bin->m_cameraDistSq) {
                bin->m_prev = head->m_prev;
                if (head->m_prev)
                    head->m_prev->m_next = bin;
                bin->m_next = head;
                head->m_prev = bin;
                m_children = bin;
            } else {
                while (head->m_next) {
                    if (bin->m_cameraDistSq > ((CParticleSystem*)head->m_next)->m_cameraDistSq)
                        break;
                    head = (CParticleSystem*)head->m_next;
                }
                bin->m_next = head->m_next;
                if (head->m_next)
                    head->m_next->m_prev = bin;
                bin->m_prev = head;
                head->m_next = bin;
            }
        } else {
            m_children = bin;
        }
    }

    float m_currentTicks;                       // +0x44
    MOH_particle_Struct* m_definitions;
    int m_definitionCount;
    CParticleSystemTextureBin* m_bins;          // +0x50
    CObjectPool<CInstancedParticleSystem> m_instanced;
    CObjectPool<CPropertyParticleSystem> m_property;
};

static bool IsBoxVisible(const CVolBox&, CDrawContext&);

static CMatrix g_ModelToScreenMatrix(true);
static CVector3 g_XAxis;
static CVector3 g_YAxis;
static CVector3 g_ZAxis;
static CMatrix g_WorldToCamera;
static CParticleSystemManager g_ParticleSystemManager;
static CVector3 vCameraForward(0.0f, 0.0f, -1.0f);

static bool g_bAllowRotation = true;

static CRenderList* g_pRenderList;
static CScreen* g_pScreen;
static CScene* g_pScene;
static CDrawContext* g_pContext;
static float g_WidthScale;
static float g_HeightScale;
static bool g_bReady;
static bool g_bPaused;
static FogView* g_pFog;
int g_RenderTypeCache;
static int g_ParticleCounter;
static int g_ParticleCounterMax;
int g_CurrentSeed;

inline CParticleSystem::CParticleSystem()
    : m_textureBin(0), m_deactivationTicks(0.0f), m_active(1), m_emitting(1), m_boundingBoxValid(0), m_moving(0),
      m_hasRotation(0) {
    float ticks = g_ParticleSystemManager.m_currentTicks;
    m_activationTicks = ticks;
    m_emitTicks = ticks;
    m_ticks = ticks;
}
inline bool CParticleSystem::IsActive() const {
    return m_active;
}
inline bool CParticleSystem::IsEmitting() const {
    return m_emitting;
}
inline bool CParticleSystem::IsBoundingBoxValid() const {
    return m_boundingBoxValid;
}
inline bool CParticleSystem::IsMoving() const {
    return m_moving;
}
inline bool CParticleSystem::HasRotation() const {
    return m_hasRotation;
}
inline void CParticleSystem::SetRenderType(ERenderType) {}
inline void CParticleSystem::SetTexture(ShapeFile*) {}
inline void CParticleSystem::SetLocalToWorld(const CMatrix&) {}
inline void CParticleSystem::SetEmmisionRate(float) {}
inline void CParticleSystem::SetEmmisionDelay(float) {}
inline void CParticleSystem::SetSystemLifetime(float) {}
inline void CParticleSystem::SetParticleLifetime(float) {}
inline void CParticleSystem::SetSystemInitialVelocity(CVector3) {}
inline void CParticleSystem::SetSystemAcceleration(CVector3) {}
inline void CParticleSystem::SetParticleColor(CColor, CColor) {}
inline void CParticleSystem::SetParticleSize(CVector3, CVector3, float) {}
inline void CParticleSystem::SetParticlePosition(CVector3, CVector3) {}
inline void CParticleSystem::SetParticleVelocity(CVector3, CVector3) {}
inline void CParticleSystem::SetParticleAcceleration(CVector3) {}
inline void CParticleSystem::SetFogEnable(bool) {}
inline void CParticleSystem::ValidateBoundingBox(bool valid) {
    m_boundingBoxValid = valid;
}


static inline short Random() {
    g_CurrentSeed = g_CurrentSeed * 1103515245 + 12345;
    return (unsigned short)(g_CurrentSeed & 0x7fff);
}

static inline CParticleSystemTextureBin* FindBin(void* shape) {
    for (CParticleSystemTextureBin* bin = g_ParticleSystemManager.m_bins; bin; bin = (CParticleSystemTextureBin*)bin->m_next) {
        if (bin->m_shape == shape)
            return bin;
    }
    return 0;
}

CParticleSystem::~CParticleSystem() {
}

void CParticleSystem::InitClass(CRenderList* list, CScreen* screen, CScene* scene) {
    g_bReady = true;
    g_pRenderList = list;
    g_pScreen = screen;
    g_pScene = scene;
    g_WidthScale = 0.5f * screen->GetWidth();
    g_HeightScale = 0.5f * g_pScreen->GetHeight();
    list->Register(g_ParticleSystemManager);
    scene->Add(g_ParticleSystemManager);
    g_ParticleSystemManager.m_property.Init(128);
    g_ParticleSystemManager.m_instanced.Init(128);
}

void CParticleSystem::Reset() {
    g_ParticleSystemManager.m_sceneNext = 0;
    g_ParticleSystemManager.m_scenePrev = 0;
    g_pScene->Add(g_ParticleSystemManager);
    g_ParticleSystemManager.m_property.Reset();
    g_ParticleSystemManager.m_instanced.Reset();
}

/* Links bin into the list after first. */
static inline void InsertAfter(CRenderBin* first, CRenderBin* bin) {
    bin->m_next = first->m_next;
    if (first->m_next)
        first->m_next->m_prev = bin;
    bin->m_prev = first;
    first->m_next = bin;
}

void CParticleSystem::Register(ShapeFile* shape) {
    if (FindBin(shape)) {
        DebugMsg("CParticleSystemManager::Register():  ALREADY REGISTERED");
        return;
    }
    CParticleSystemTextureBin* bin = new CParticleSystemTextureBin(shape);
    if (g_ParticleSystemManager.m_bins)
        InsertAfter(g_ParticleSystemManager.m_bins, bin);
    else
        g_ParticleSystemManager.m_bins = bin;
}

void CParticleSystem::Register(void* data, int value) {
    g_ParticleSystemManager.m_definitions = (MOH_particle_Struct*)data;
    g_ParticleSystemManager.m_definitionCount = value;
}

static inline CParticleSystem* CreateInstance(unsigned long id) {
    for (int i = 0; i < g_ParticleSystemManager.m_definitionCount; i++) {
        if (id == g_ParticleSystemManager.m_definitions[i].core.crc) {
            CParticleSystem* ps = g_ParticleSystemManager.m_instanced.Alloc();
            if (ps) {
                ps = new (ps) CInstancedParticleSystem(&g_ParticleSystemManager.m_definitions[i]);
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

static inline void Setup(CPropertyParticleSystem* ps) {
    ps->m_properties->core.rotation.GetMatrix(ps->m_localToWorld);
    ps->m_localToWorld.SetPos(CVector3(ps->m_properties->core.position[0], ps->m_properties->core.position[1], ps->m_properties->core.position[2]));
    CMatrix inverse;
    inverse.FastInverse(ps->m_localToWorld);
    CVector3 acceleration;
    ps->GetParticleAcceleration(acceleration);
    inverse.TransformVector(acceleration, acceleration);
    ps->m_properties->params.system.acceleration.x = acceleration.d.v[0];
    ps->m_properties->params.system.acceleration.y = acceleration.d.v[1];
    ps->m_properties->params.system.acceleration.z = acceleration.d.v[2];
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

ShapeFile* CParticleSystem::GetTexture() const {
    return m_textureBin->m_shape;
}

static inline void Emit(void* p, float dt, float lifetime, float& last) {
    CParticleSystem* ps = (CParticleSystem*)p;
    if (!(ps->m_ticks - (last = ps->m_emitTicks) > lifetime)) return;
    int delay = ps->GetEmmisionDelay();
    ps->m_emitTicks += (float)(delay * ((int)dt / delay + 1));
    int count = (int)(ps->m_emitTicks - last) / delay;
    count *= ps->GetEmmisionRate();
    int value = ps->GetSeed();
    g_CurrentSeed = value;
    for (int i = 0; i < count; i++) {
        value = Random();
        value = Random();
        value = Random();
        value = Random();
        value = Random();
        value = Random();
        value = Random();
        value = Random();
        value = Random();
        value = Random();
        value = Random();
    }
    ps->SetSeed(value);
}

void CParticleSystem::UpdateSystem(float dt) {
    float lifetime = 60.0f * GetParticleLifetime();
    m_ticks += dt;
    float last;
    Emit(this, dt, lifetime, last);
    if (m_emitting) {
        float life = GetSystemLifetime();
        if (life != 0.0f && g_ParticleSystemManager.GetCurrentTicks() >= m_activationTicks + (float)(60.0f * life))
            DeActivate();
    } else if (g_ParticleSystemManager.GetCurrentTicks() > m_deactivationTicks + lifetime) {
        Terminate();
    }
    UpdateBoundingBox();
}

void CParticleSystem::DeActivate() {
    m_emitting = 0;
    m_deactivationTicks = g_ParticleSystemManager.GetCurrentTicks();
}

void CParticleSystem::Terminate() {
    m_active = 0;
    m_emitting = 0;
}

// inferred: componentwise multiply in place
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

/* Tests a box against the camera's six frustum planes. */
static bool IsBoxVisible(const CVolBox& box, CDrawContext& context) {
    CVector3 center = box.m_center;
    CVector3 b0 = box.m_basisX;
    CVector3 b1 = box.m_basisY;
    CVector3 b2 = box.m_basisZ;
    const CPlane* plane = context.m_camera->m_planes;
    float width = box.m_halfWidth;
    float depth = box.m_halfDepth;
    float height = box.m_halfHeight;
    CVector3 a0;
    a0.d.v[0] = width * b0.d.v[0];
    a0.d.v[1] = width * b0.d.v[1];
    a0.d.v[2] = width * b0.d.v[2];
    CVector3 a1;
    a1.d.v[0] = depth * b1.d.v[0];
    a1.d.v[1] = depth * b1.d.v[1];
    a1.d.v[2] = depth * b1.d.v[2];
    CVector3 a2;
    a2.d.v[0] = height * b2.d.v[0];
    a2.d.v[1] = height * b2.d.v[1];
    a2.d.v[2] = height * b2.d.v[2];
    for (int i = 0; i < 6; i++) {
        const CVector3& n = plane->m_normal;
        float radius = (float)fabs(a0.Dot(n)) + (float)fabs(a1.Dot(n)) + (float)fabs(a2.Dot(n));
        float distance = plane->GetDistance(center);
        if (distance > radius)
            return false;
        plane++;
    }
    return true;
}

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
    context.m_camera->GetPosition(camera);
    float dx = center.d.v[0] - camera.d.v[0];
    float dy = center.d.v[1] - camera.d.v[1];
    float dz = center.d.v[2] - camera.d.v[2];
    m_cameraDistSq = dx * dx + dy * dy + dz * dz;
    return visible;
}

CPropertyParticleSystem::CPropertyParticleSystem(MOH_particle_Struct* props) {
    m_initialVelocity.Set(0.0f, 0.0f, 0.0f);
    m_acceleration.Set(0.0f, 0.0f, 0.0f);
    m_properties = props;
    m_hasRotation = 0.0f != m_properties->params.values.rotationSpeed[0] || 0.0f != m_properties->params.values.rotationSpeed[1];
    props->core.rotation.GetMatrix(m_localToWorld);
    m_localToWorld.SetPos(CVector3(props->core.position[0], props->core.position[1], props->core.position[2]));
    CMatrix inverse;
    inverse.FastInverse(m_localToWorld);
    CVector3 velocity;
    GetParticleAcceleration(velocity);
    inverse.TransformVector(velocity, velocity);
    m_properties->params.values.velocity[0] = velocity.d.v[0];
    m_properties->params.values.velocity[1] = velocity.d.v[1];
    m_properties->params.values.velocity[2] = velocity.d.v[2];
    CVector3 a(m_properties->params.values.extents[0], m_properties->params.values.extents[1], m_properties->params.values.extents[2]);
    CVector3 b(m_properties->params.values.extents[3], m_properties->params.values.extents[4], m_properties->params.values.extents[5]);
    float lx = a.d.v[0] < b.d.v[0] ? a.d.v[0] : b.d.v[0];
    float ly = a.d.v[1] < b.d.v[1] ? a.d.v[1] : b.d.v[1];
    float lz = a.d.v[2] < b.d.v[2] ? a.d.v[2] : b.d.v[2];
    float hx = a.d.v[0] > b.d.v[0] ? a.d.v[0] : b.d.v[0];
    float hy = a.d.v[1] > b.d.v[1] ? a.d.v[1] : b.d.v[1];
    float hz = a.d.v[2] > b.d.v[2] ? a.d.v[2] : b.d.v[2];
    m_properties->params.values.extents[0] = lx;
    m_properties->params.values.extents[1] = ly;
    m_properties->params.values.extents[2] = lz;
    m_properties->params.values.extents[3] = hx;
    m_properties->params.values.extents[4] = hy;
    m_properties->params.values.extents[5] = hz;
    a = CVector3(m_properties->params.values.extents[6], m_properties->params.values.extents[7], m_properties->params.values.extents[8]);
    b = CVector3(m_properties->params.values.extents[9], m_properties->params.values.extents[10], m_properties->params.values.extents[11]);
    lx = a.d.v[0] < b.d.v[0] ? a.d.v[0] : b.d.v[0];
    ly = a.d.v[1] < b.d.v[1] ? a.d.v[1] : b.d.v[1];
    lz = a.d.v[2] < b.d.v[2] ? a.d.v[2] : b.d.v[2];
    hx = a.d.v[0] > b.d.v[0] ? a.d.v[0] : b.d.v[0];
    hy = a.d.v[1] > b.d.v[1] ? a.d.v[1] : b.d.v[1];
    hz = a.d.v[2] > b.d.v[2] ? a.d.v[2] : b.d.v[2];
    m_properties->params.values.extents[6] = lx;
    m_properties->params.values.extents[7] = ly;
    m_properties->params.values.extents[8] = lz;
    m_properties->params.values.extents[9] = hx;
    m_properties->params.values.extents[10] = hy;
    m_properties->params.values.extents[11] = hz;
    m_textureBin = FindBin(m_properties->shape);
}

CPropertyParticleSystem::~CPropertyParticleSystem() {
}

int CPropertyParticleSystem::GetSeed() const {
    return m_properties->params.system.seed;
}

int CPropertyParticleSystem::GetRenderType() const {
    return m_properties->renderType;
}

int CPropertyParticleSystem::GetEmmisionRate() const {
    return m_properties->emissionRate;
}

int CPropertyParticleSystem::GetEmmisionDelay() const {
    return m_properties->emissionDelay;
}

float CPropertyParticleSystem::GetSystemLifetime() const {
    return m_properties->params.system.systemLifetime;
}

float CPropertyParticleSystem::GetParticleLifetime() const {
    return m_properties->params.system.particleLifetime;
}

void CPropertyParticleSystem::GetLocalToWorld(CMatrix& m) const {
    m = m_localToWorld;
}

void CPropertyParticleSystem::GetSystemInitialVelocity(CVector3& v) const {
    v = m_initialVelocity;
}

void CPropertyParticleSystem::GetSystemAcceleration(CVector3& v) const {
    v = m_acceleration;
}

void CPropertyParticleSystem::GetParticleRotation(float& rotation, float& rate) const {
    rotation = m_properties->params.system.rotation;
    rate = m_properties->params.system.rotationRate;
}

void CPropertyParticleSystem::GetParticleAlpha(float& alpha0, float& alpha1, float& alpha2) const {
    alpha0 = m_properties->color71.a;
    alpha1 = ((const CColor*)((const unsigned char*)&m_properties->color7a + 3))->a;
    alpha2 = m_properties->color75.a;
}

bool CPropertyParticleSystem::GetFogEnable() const {
    return !(m_properties->fogFlags & 1);
}

void CPropertyParticleSystem::GetParticleColor(CColor& color0, CColor& color1, CColor& color2, CColor& color3) const {
    color0 = m_properties->color71;
    color1 = m_properties->color7a;
    color2 = m_properties->color75;
    color3 = *(const CColor*)((const unsigned char*)&m_properties->color7a + 3);
}

void CPropertyParticleSystem::GetParticleSize(CVector3& size, CVector3& range, float& value) const {
    size.Set(m_properties->params.system.size0cc, m_properties->params.system.size0d4, 0.0f);
    range.Set(m_properties->params.system.size0d0, m_properties->params.system.size0d8, 0.0f);
    value = m_properties->params.system.size0dc;
}

void CPropertyParticleSystem::GetParticlePosition(CVector3& position, CVector3& range) const {
    position.Set(m_properties->params.system.position.x, m_properties->params.system.position.y, m_properties->params.system.position.z);
    range.Set(m_properties->params.system.positionRange.x, m_properties->params.system.positionRange.y, m_properties->params.system.positionRange.z);
}

void CPropertyParticleSystem::GetParticleVelocity(CVector3& velocity, CVector3& range) const {
    velocity.Set(m_properties->params.system.velocity.x, m_properties->params.system.velocity.y, m_properties->params.system.velocity.z);
    range.Set(m_properties->params.system.velocityRange.x, m_properties->params.system.velocityRange.y, m_properties->params.system.velocityRange.z);
}

void CPropertyParticleSystem::GetParticleAcceleration(CVector3& acceleration) const {
    acceleration.Set(m_properties->params.system.acceleration.x, m_properties->params.system.acceleration.y, m_properties->params.system.acceleration.z);
}

void CPropertyParticleSystem::SetSeed(int seed) {
    m_properties->params.system.seed = seed;
}

void CPropertyParticleSystem::SetLocalToWorld(const CMatrix&) {
}

void CPropertyParticleSystem::SetSystemInitialVelocity(CVector3 velocity) {
    m_initialVelocity = velocity;
    ValidateBoundingBox(false);
    bool moving = true;
    if (m_initialVelocity.IsZero() && m_acceleration.IsZero())
        moving = false;
    m_moving = moving;
}

void CPropertyParticleSystem::SetSystemAcceleration(CVector3 acceleration) {
    m_acceleration = acceleration;
    ValidateBoundingBox(false);
    bool moving = true;
    if (m_initialVelocity.IsZero() && m_acceleration.IsZero())
        moving = false;
    m_moving = moving;
}

int CInstancedParticleSystem::GetSeed() const {
    return m_seed;
}

void CInstancedParticleSystem::GetParticleAcceleration(CVector3& acceleration) const {
    acceleration = m_particleAcceleration;
}

void CInstancedParticleSystem::SetSeed(int seed) {
    m_seed = seed;
}

void CInstancedParticleSystem::SetLocalToWorld(const CMatrix& matrix) {
    m_localToWorld = matrix;
    CMatrix inverse;
    inverse.FastInverse(m_localToWorld);
    inverse.TransformVector(m_particleAcceleration, m_particleAcceleration);
    inverse.TransformVector(m_acceleration, m_acceleration);
    inverse.TransformVector(m_initialVelocity, m_initialVelocity);
}

CParticleSystemTextureBin::~CParticleSystemTextureBin() {
    m_shape = 0;
}

void CParticleSystemManager::Init() {
    m_lastTag = 0;
    m_firstTag = 0;
    for (CRenderBin* bin = m_children; bin; bin = bin->m_next)
        bin->Init();
    m_children = 0;
}

bool CParticleSystemManager::IsUsed() {
    return m_children != 0;
}

void CParticleSystemManager::Draw(CDrawContext& context) {
    g_pContext = &context;
    context.m_camera->GetRightward(g_XAxis);
    context.m_camera->GetUpward(g_YAxis);
    context.m_camera->GetForward(g_ZAxis);
    g_WorldToCamera = *context.m_worldToCamera;
    g_pFog = (FogView*)context.m_fog;
    for (CObjectPool<CInstancedParticleSystem>::Node* node = m_instanced.m_used; node; node = node->next) {
        if (((CParticleSystem*)node)->IsVisible(context))
            AddBin((CParticleSystem*)node);
    }
    for (CObjectPool<CPropertyParticleSystem>::Node* node2 = m_property.m_used; node2; node2 = node2->next) {
        if (((CParticleSystem*)node2)->IsVisible(context))
            AddBin((CParticleSystem*)node2);
    }
    for (CRenderBin* bin = m_children; bin; bin = bin->m_next)
        g_pRenderList->Render(*bin, 0);
    g_bPaused = true;
}

bool CParticleSystemManager::IsVisible(CDrawContext&) const {
    return true;
}

bool CParticleSystemManager::IsDrawEnabled() const {
    return !g_config.noParticles;
}

void CParticleSystemManager::BeginUpdate(float dt) {
    g_bPaused = dt > 0.0f;
    m_currentTicks += dt;
    CObjectPool<CInstancedParticleSystem>::Node* node = m_instanced.m_used;
    while (node) {
        CParticleSystem* system = (CParticleSystem*)node;
        if (system->IsActive()) {
            system->UpdateSystem(dt);
            node = node->next;
        } else {
            node = m_instanced.Free(node);
        }
    }
    CObjectPool<CPropertyParticleSystem>::Node* node2 = m_property.m_used;
    while (node2) {
        CParticleSystem* system = (CParticleSystem*)node2;
        if (system->IsActive()) {
            system->UpdateSystem(dt);
            node2 = node2->next;
        } else {
            node2 = m_property.Free(node2);
        }
    }
}

/* inferred: a 3x3 matrix view */
struct CMatrix33 {
    float* operator[](int i) { return ((float*)this) + 3 * i; }
    float e[3][3];
};

static inline float RandomFloat() {
    unsigned short n = Random();
    float r = (short)n;
    return r *= 1.0f / 32767.0f;
}

static inline void RotateByRows(CVector3& r, const CMatrix& t, CVector3 v) {
    r.d.v[0] = v.d.v[0] * t.right.d.v[0] + v.d.v[1] * t.right.d.v[1] + v.d.v[2] * t.right.d.v[2];
    r.d.v[1] = v.d.v[0] * t.front.d.v[0] + v.d.v[1] * t.front.d.v[1] + v.d.v[2] * t.front.d.v[2];
    r.d.v[2] = v.d.v[0] * t.up.d.v[0] + v.d.v[1] * t.up.d.v[1] + v.d.v[2] * t.up.d.v[2];
}

/* One textured, coloured vertex, and a quad of four: the corners are the inline's arguments, so all twelve are
   computed before the first GX write. */
static inline void Vert(float x, float y, float z, const CVector3& c, float s, float t) {
    GXPosition3f32(x, y, z);
    GXColor4u8(c.d.v[0], c.d.v[1], c.d.v[2], c.d.v[3]);
    GXTexCoord2f32(s, t);
}

#pragma inline_max_size(2000) /* the inline Quad below is over the compiler's default size limit */

/* A quad around a centre edge: the corners arrive as the left and right edge points and the half-height vector b
   is added or subtracted in place, so all twelve coordinates are computed before the first GX write. */
static inline void Quad(float x0, float y0, float z0, float x1, float y1, float z1, float x2, float y2, float z2,
                        float x3, float y3, float z3, const CVector3& b, const CVector3& c, float zero, float one) {
    x0 += b.d.v[0];
    y0 += b.d.v[1];
    z0 += b.d.v[2];
    x1 += b.d.v[0];
    y1 += b.d.v[1];
    z1 += b.d.v[2];
    x2 -= b.d.v[0];
    y2 -= b.d.v[1];
    z2 -= b.d.v[2];
    x3 -= b.d.v[0];
    y3 -= b.d.v[1];
    z3 -= b.d.v[2];
    Vert(x0, y0, z0, c, zero, zero);
    Vert(x1, y1, z1, c, one, zero);
    Vert(x2, y2, z2, c, one, one);
    Vert(x3, y3, z3, c, zero, one);
}

bool CParticleSystem::RenderSystem(CDmaPacket&) {
    CVector3 sizeLow, sizeHigh, sizeRange;
    CVector3 spawnLow, spawnHigh, spawnRange;
    CVector3 velLow, velHigh, velRange;
    CVector3 pull, accel, drift;
    CVector3 birth, deathBase, birthRange, deathRange;
    CVector3 right, up;
    CVector3 offset, force, spawn, vel, color, size, centre, a, b;
    float growth;
    bool rotate = HasRotation(); rotate &= g_bAllowRotation;
    int renderType = GetRenderType();
    if (renderType != g_RenderTypeCache) {
        g_RenderTypeCache = renderType;
        switch (renderType) {
        default:
            GXSetBlendMode((GXBlendMode)1, (GXBlendFactor)4, (GXBlendFactor)5, (GXLogicOp)5);
            break;
        case 0:
            GXSetBlendMode((GXBlendMode)1, (GXBlendFactor)4, (GXBlendFactor)1, (GXLogicOp)5);
            break;
        case 1:
            GXSetBlendMode((GXBlendMode)3, (GXBlendFactor)1, (GXBlendFactor)1, (GXLogicOp)5);
            break;
        }
    }
    GXSetCullMode(GX_CULL_NONE);
    CMatrix toWorld;

    GetLocalToWorld(toWorld);
    float life, now;
    now = g_ParticleSystemManager.m_currentTicks;
    int delay = GetEmmisionDelay();
    int count = GetEmmisionRate();
    float lifetime = GetParticleLifetime();
    life = 60.0f * lifetime;
    float endTime = m_ticks;
    if (!m_emitting && m_ticks > m_deactivationTicks)
        endTime = m_deactivationTicks;
    if (g_Shell.Get_currentMission() == 6 && !g_bInMultiplayerMode)
        count >>= 1;
    CColor c0(0, 0, 0, 0x80), c1(0, 0, 0, 0x80), c2(0, 0, 0, 0x80), c3(0, 0, 0, 0x80);

    int seed = GetSeed();
    GetParticleSize(sizeLow, sizeHigh, growth);
    GetParticlePosition(spawnLow, spawnHigh);
    GetParticleVelocity(velLow, velHigh);
    GetSystemInitialVelocity(pull);
    GetSystemAcceleration(accel);
    GetParticleAcceleration(drift);
    GetParticleColor(c0, c1, c2, c3);
    float rotLow, rotHigh;
    GetParticleRotation(rotLow, rotHigh);
    float a0, a1, a2;
    GetParticleAlpha(a0, a1, a2);

    if (g_pFog->m_type) {
        float z = g_WorldToCamera.pos.d.v[2] + (toWorld.pos.d.v[0] * g_WorldToCamera.right.d.v[2] + toWorld.pos.d.v[1] * g_WorldToCamera.front.d.v[2] + toWorld.pos.d.v[2] * g_WorldToCamera.up.d.v[2]);
        z *= -1.0f;
        float x = g_WorldToCamera.pos.d.v[0] + (toWorld.pos.d.v[0] * g_WorldToCamera.right.d.v[0] + toWorld.pos.d.v[1] * g_WorldToCamera.front.d.v[0] + toWorld.pos.d.v[2] * g_WorldToCamera.up.d.v[0]);
        x *= -1.0f;
        float fadeEnd = 2.0f * g_pFog->m_end;
        float fadeStart = (9.0f * fadeEnd) / 10.0f;
        fadeStart *= fadeStart;
        fadeEnd *= fadeEnd;
        float distance = x * x + z * z;
        if (distance > fadeStart) {
            float fade;
            if (distance < fadeEnd)
                fade = 1.0f - (distance - fadeStart) / (fadeEnd - fadeStart);
            else
                fade = 0.0f;
            if (fade == 0.0f)
                return true;
            a0 *= fade;
            a1 *= fade;
            a2 *= fade;
        }
    }

    float youth;
    float seconds;
    growth -= 1.0f;
    sizeLow.d.c.y *= 0.7f;
    sizeHigh.d.c.y *= 0.7f;
    sizeRange.Sub(sizeHigh, sizeLow);
    spawnRange.Sub(spawnHigh, spawnLow);
    velRange.Sub(velHigh, velLow);
    float spin = 3.1415927f * (2.0f * lifetime);
    rotLow *= spin;
    rotHigh *= spin;
    float rotRange = rotHigh - rotLow;
    ((float*)&birth)[0] = c0.r;
    ((float*)&birth)[1] = c0.g;
    ((float*)&birth)[2] = c0.b;
    ((float*)&birth)[3] = a0;
    float elapsed, age, secondsStep, ageStep, emitTime, emitStep;
    CVector3 birthEnd(c1.r, c1.g, c1.b);
    ((float*)&deathBase)[0] = c2.r;
    ((float*)&deathBase)[1] = c2.g;
    ((float*)&deathBase)[2] = c2.b;
    float endAlpha = a2;
    ((float*)&deathBase)[3] = endAlpha;
    CVector3 deathEnd(c3.r, c3.g, c3.b);
    birthRange.Sub(birthEnd, birth);
    ((float*)&birthRange)[3] = a1 - a0;
    deathRange.Sub(deathEnd, deathBase);
    ((float*)&deathRange)[3] = endAlpha - endAlpha;
    elapsed = now - m_emitTicks;
    age = elapsed / life;
    seconds = elapsed / 60.0f;
    secondsStep = -(float)delay / 60.0f;
    ageStep = -(float)delay / life;
    emitTime = (m_emitTicks - m_activationTicks) / 60.0f;
    emitStep = (float)delay / 60.0f;
    CMatrix toCamera(g_WorldToCamera);
    toCamera.Multiply(toWorld, toCamera);
    float gc[3][4];
    toCamera.GetGAMECUBEMatrix34(gc);
    GXLoadPosMtxImm(gc, 3);
    GXSetCurrentMtx(3);

    RotateByRows(right, toWorld, g_XAxis);
    RotateByRows(up, toWorld, g_YAxis);
    CVector3 axis;
    RotateByRows(axis, toWorld, g_ZAxis);

    g_CurrentSeed = seed;
    float zero = 0.0f, one = 1.0f;
    for (int gen = (int)m_emitTicks; (float)gen <= endTime; gen += delay) {
        float emit2 = emitTime * emitTime;
        float seconds2 = seconds * seconds;
        force.Scale(drift, seconds2);
        offset.Scale(pull, emitTime);
        CVector3 acc;
        acc.Scale(accel, emit2);
        offset += acc;
        float scale = 0.5f * (growth * age + 1.0f);
        GXBegin(GX_QUADS, GX_VTXFMT0, count * 4);
        youth = 1.0f - age;
        for (int i = 0; i < count; i++) {
            spawn.d.v[0] = spawnLow.d.v[0] + spawnRange.d.v[0] * RandomFloat();
            spawn.d.v[1] = spawnLow.d.v[1] + ((float*)&spawnRange)[1] * RandomFloat();
            spawn.d.v[2] = spawnLow.d.v[2] + spawnRange.d.v[2] * RandomFloat();
            ((float*)&vel)[0] = velLow.d.v[0] + ((float*)&velRange)[0] * RandomFloat();
            ((float*)&vel)[1] = ((float*)&velLow)[1] + ((float*)&velRange)[1] * RandomFloat();
            ((float*)&vel)[2] = ((float*)&velLow)[2] + velRange.d.v[2] * RandomFloat();
            float mixA = RandomFloat();
            float mixB = RandomFloat();
            ((float*)&color)[0] = youth * (((float*)&birth)[0] + birthRange.d.v[0] * mixA) + age * (((float*)&deathBase)[0] + ((float*)&deathRange)[0] * mixB);
            ((float*)&color)[1] = youth * (birth.d.v[1] + birthRange.d.v[1] * mixA) + age * (((float*)&deathBase)[1] + ((float*)&deathRange)[1] * mixB);
            ((float*)&color)[2] = youth * (birth.d.v[2] + ((float*)&birthRange)[2] * mixA) + age * (((float*)&deathBase)[2] + deathRange.d.v[2] * mixB);
            ((float*)&color)[3] = youth * (birth.d.v[3] + ((float*)&birthRange)[3] * mixA) + age * (((float*)&deathBase)[3] + ((float*)&deathRange)[3] * mixB);
            size.d.v[0] = sizeLow.d.v[0] + ((float*)&sizeRange)[0] * RandomFloat();
            size.d.v[1] = sizeLow.d.v[1] + sizeRange.d.v[1] * RandomFloat();
            float angle = age * (rotLow + rotRange * RandomFloat());
            ((float*)&centre)[0] = ((float*)&offset)[0] + (((float*)&spawn)[0] + (vel.d.v[0] * seconds + force.d.v[0]));
            ((float*)&centre)[1] = ((float*)&offset)[1] + (((float*)&spawn)[1] + (vel.d.v[1] * seconds + force.d.v[1]));
            ((float*)&centre)[2] = offset.d.v[2] + (spawn.d.v[2] + (((float*)&vel)[2] * seconds + ((float*)&force)[2]));
            if (!rotate) {
                float h;
                float w = scale * ((float*)&size)[0];
                ((float*)&a)[0] = ((float*)&right)[0] * w;
                ((float*)&a)[1] = ((float*)&right)[1] * w;
                ((float*)&a)[2] = ((float*)&right)[2] * w;
                h = scale * ((float*)&size)[1];
                ((float*)&b)[0] = ((float*)&up)[0] * h;
                ((float*)&b)[1] = ((float*)&up)[1] * h;
                ((float*)&b)[2] = ((float*)&up)[2] * h;
            } else {
                float s = sin(angle);
                float rx, ux, w, c, sx, sy, sz, h;
                c = cos(angle);
                float t = 1.0f - c;
                CMatrix33 m;
                sx = s * axis.d.v[0];
                sy = s * axis.d.v[1];
                sz = s * axis.d.v[2];
                float tx = t;
                tx *= axis.d.v[0];
                m[0][0] = tx * axis.d.v[0] + c;
                m[0][1] = tx * axis.d.v[1] - sz;
                m[0][2] = tx * axis.d.v[2] + sy;
                m[1][0] = tx * axis.d.v[1] + sz;
                m[1][1] = t * axis.d.v[1] * axis.d.v[1] + c;
                m[1][2] = t * axis.d.v[1] * axis.d.v[2] - sx;
                m[2][0] = tx * axis.d.v[2] - sy;
                m[2][1] = t * axis.d.v[1] * axis.d.v[2] + sx;
                m[2][2] = t * axis.d.v[2] * axis.d.v[2] + c;
                w = scale * ((float*)&size)[0];
                rx = ((float*)&right)[0];
                ((float*)&a)[0] = w * (rx * m[0][0] + ((float*)&right)[1] * m[0][1] + ((float*)&right)[2] * m[0][2]);
                ((float*)&a)[1] = w * (rx * m[1][0] + ((float*)&right)[1] * m[1][1] + ((float*)&right)[2] * m[1][2]);
                ((float*)&a)[2] = w * (rx * m[2][0] + ((float*)&right)[1] * m[2][1] + ((float*)&right)[2] * m[2][2]);
                h = scale * ((float*)&size)[1];
                ux = ((float*)&up)[0];
                ((float*)&b)[0] = h * (ux * m[0][0] + ((float*)&up)[1] * m[0][1] + ((float*)&up)[2] * m[0][2]);
                ((float*)&b)[1] = h * (ux * m[1][0] + ((float*)&up)[1] * m[1][1] + ((float*)&up)[2] * m[1][2]);
                ((float*)&b)[2] = h * (ux * m[2][0] + ((float*)&up)[1] * m[2][1] + ((float*)&up)[2] * m[2][2]);
            }
            float x1, x0, y1, y0, z1, z0;
            x0 = ((float*)&centre)[0] - ((float*)&a)[0];
            x1 = ((float*)&centre)[0] + ((float*)&a)[0];
            y0 = ((float*)&centre)[1] - ((float*)&a)[1];
            y1 = ((float*)&centre)[1] + ((float*)&a)[1];
            z0 = ((float*)&centre)[2] - ((float*)&a)[2];
            z1 = ((float*)&centre)[2] + ((float*)&a)[2];
            Quad(x0, y0, z0, x1, y1, z1, x1, y1, z1, x0, y0, z0, b, color, zero, one);

            g_ParticleCounter++;
        }
        seconds += secondsStep;
        age += ageStep;
        emitTime += emitStep;
    }
    GXSetCurrentMtx(0);
    return true;
}


int CPropertyParticleSystem::Render(CDmaPacket&, void*) {
    return 0;
}

void CPropertyParticleSystem::Link(CDmaTag*, CDmaPacket& packet) {
    bool load = true;
    if (m_prev && m_textureBin == ((CPropertyParticleSystem*)m_prev)->m_textureBin)
        load = false;
    if (load)
        m_textureBin->m_texture.Load(packet, 0);
    RenderSystem(packet);
}

void CParticleSystemManager::Link(CDmaTag*, CDmaPacket& packet) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 60, GX_FALSE, 125);
    GXSetNumTevStages(1);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    g_RenderTypeCache = -1;
    g_ParticleCounter = 0;
    for (CRenderBin* child = m_children; child; child = child->m_next)
        child->Link(0, packet);
    static int counter = 10;
    if (counter-- <= 0) {
        counter = 10;
        DebugMsg("# Particles = %d (MAX %d)\n", g_ParticleCounter, g_ParticleCounterMax);
    }
    if (g_ParticleCounter > g_ParticleCounterMax)
        g_ParticleCounterMax = g_ParticleCounter;
    m_children = 0;
}
