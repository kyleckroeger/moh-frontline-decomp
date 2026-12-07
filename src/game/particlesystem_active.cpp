// A fragment of particlesystem.cpp (0x8007ea84): CParticleSystem::IsActive,
// then CParticleSystemManager's IsDrawEnabled (unless the configuration flag
// at +6 turns particles off), IsVisible (always) and Draw, which caches the
// camera axes, world-to-camera matrix and fog of the draw context, inserts
// every visible system of the manager's two lists into its depth-sorted bin
// list, renders the bins and sets the paused flag.
// CParticleSystem comes from the shared game/CParticleSystem.h (the systems'
// IsVisible slot and its m_cameraDistSq sort key). IsActive is a weak copy of a
// header inline emitted in this file, so it is defined __declspec(weak). The
// configuration view, the draw-context and camera views, the derived systems'
// link fields and the manager's members are inferred from offsets. The
// file's .bss globals are defined here so Draw addresses them from the
// section base. The rest of the file is not part of this unit.
class CDrawContext;

/* inferred: the configuration flag at +6 that turns particles off */
struct ConfigView {
    unsigned char unknown00[6];
    bool noParticles;
    unsigned char unknown07[13];
};

extern ConfigView g_config;

struct CVector3 {
    float x;
    float y;
    float z;
    float w;
};

class CMatrix {
public:
    CMatrix& operator=(const CMatrix&);

    float m[4][4];
};

/* inferred: the camera interface at +212 of the draw context */
class CameraView {
public:
    virtual void vf08();
    virtual void vf0c();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1c();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2c();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3c();
    virtual void vf40();
    virtual void GetXAxis(CVector3&);
    virtual void GetZAxis(CVector3&);
    virtual void GetYAxis(CVector3&);
};

class CDrawContext {
public:
    unsigned char unknown000[196];
    CMatrix* m_worldToCamera;
    unsigned char unknown0c8[12];
    CameraView* m_camera;
    void* m_fog;
};

#include "game/CRenderBin.h"

#include "game/CRenderList.h"
#include "game/CParticleSystem.h"

__declspec(weak) bool CParticleSystem::IsActive() const {
    return m_active;
}

/* inferred: the two derived system kinds the manager lists, linked through +0x120 and +0x100 (sizeof the base
   depends on the CVector3 view: 0x8c with this file's, 0x90 with the shared header's) */
struct SystemView : public CParticleSystem {
    unsigned char unknown[0x120 - sizeof(CParticleSystem)];
    SystemView* m_next;
};

struct OtherView : public CParticleSystem {
    unsigned char unknown[0x100 - sizeof(CParticleSystem)];
    OtherView* m_next;
};

static CMatrix g_ModelToScreenMatrix;
static CVector3 g_XAxis;
static CVector3 g_YAxis;
static CVector3 g_ZAxis;
static CMatrix g_WorldToCamera;

extern CDrawContext* g_pContext;
extern void* g_pFog;
extern bool g_bPaused;
extern CRenderList* g_pRenderList;

class CParticleSystemManager {
public:
    bool IsDrawEnabled() const;
    bool IsVisible(CDrawContext&) const;
    void Draw(CDrawContext&);
    void AddBin(CParticleSystem* bin) {
        bin->m_next = 0;
        bin->m_prev = 0;
        CParticleSystem* head = m_head;
        if (head) {
            if (head->m_cameraDistSq < bin->m_cameraDistSq) {
                bin->m_prev = head->m_prev;
                if (head->m_prev)
                    head->m_prev->m_next = bin;
                bin->m_next = head;
                head->m_prev = bin;
                m_head = bin;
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
            m_head = bin;
        }
    }

    unsigned char unknown00[8];
    CParticleSystem* m_head;
    unsigned char unknown0c[76];
    SystemView* m_systems;
    unsigned char unknown5c[16];
    OtherView* m_others;
};

bool CParticleSystemManager::IsDrawEnabled() const {
    return !g_config.noParticles;
}

bool CParticleSystemManager::IsVisible(CDrawContext&) const {
    return true;
}

void CParticleSystemManager::Draw(CDrawContext& context) {
    g_pContext = &context;
    context.m_camera->GetXAxis(g_XAxis);
    context.m_camera->GetYAxis(g_YAxis);
    context.m_camera->GetZAxis(g_ZAxis);
    g_WorldToCamera = *context.m_worldToCamera;
    g_pFog = context.m_fog;
    for (SystemView* system = m_systems; system; system = system->m_next) {
        if (system->IsVisible(context))
            AddBin(system);
    }
    for (OtherView* other = m_others; other; other = other->m_next) {
        if (other->IsVisible(context))
            AddBin(other);
    }
    for (CRenderBin* bin = m_head; bin; bin = bin->m_next)
        g_pRenderList->Render(*bin, 0);
    g_bPaused = true;
}
