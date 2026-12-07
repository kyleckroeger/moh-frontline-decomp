// A fragment of particlesystem.cpp (0x800811b4): the CParticleSystem destructor (its virtual table
// pointer, then CRenderBin's through its inline destructor, and the object freed when asked). The file
// name is this project's; the original record is particlesystem.cpp. CParticleSystem is the shared
// game/CParticleSystem.h, whose destructor is the first declared out-of-line virtual, so this unit emits
// __vt__15CParticleSystem; the original's copy sits in particlesystem.cpp's data, which no unit places yet, so
// the compiled table is a file duplicate. CRenderBin's table is weak in the original (no key function), so the
// compiler's copies of it and of the inline base destructors are weak duplicates, linked to the original copies.
#include "game/CRenderBin.h"


#include "game/CVector3.h"
#include "game/CParticleSystem.h"


CParticleSystem::~CParticleSystem() {
}
