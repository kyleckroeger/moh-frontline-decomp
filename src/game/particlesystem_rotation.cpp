// A fragment of particlesystem.cpp (0x8007e8b8): CParticleSystem::HasRotation.
// CParticleSystem is named by the mangled symbols; it is a non-virtual view
// and its flag bits at +136 are inferred (named after the accessors). The
// function is a weak copy of a header inline emitted in this file, so it is
// defined __declspec(weak). The rest of the file is not part of this unit.
#include "game/CVector3.h"
#include "game/CParticleSystem.h"


__declspec(weak) bool CParticleSystem::HasRotation() const {
    return m_hasRotation;
}
