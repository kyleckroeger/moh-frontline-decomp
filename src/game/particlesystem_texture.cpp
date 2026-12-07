// A fragment of particlesystem.cpp (0x800807e0): CParticleSystem::UpdateSystem
// advances the system clock, emits the particles due since the last emission
// (each one advances the random generator eleven steps from the system's seed,
// which is then stored back), deactivates an emitting system whose lifetime is
// over and terminates an inactive one once its last particles are dead, then
// updates the bounding box; CParticleSystem::GetTexture returns the shape file
// of the system's texture bin. The class and functions are named by the
// symbols; CParticleSystem and its texture bin come from the shared headers,
// the manager view is inferred. The rest of the file is in other units.
#include "game/CVector3.h"
#include "game/CParticleSystem.h"
#include "game/CParticleSystemTextureBin.h"

extern int g_CurrentSeed;

class CPSManager {
public:
    float GetCurrentTicks() const { return m_currentTicks; }

    unsigned char unknown00[68];
    float m_currentTicks;
};

extern CPSManager g_ParticleSystemManager;

/* inferred: the C library generator kept in g_CurrentSeed */
static inline int Random() {
    g_CurrentSeed = g_CurrentSeed * 1103515245 + 12345;
    return g_CurrentSeed & 0x7fff;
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

ShapeFile* CParticleSystem::GetTexture() const {
    return m_textureBin->m_shape;
}
