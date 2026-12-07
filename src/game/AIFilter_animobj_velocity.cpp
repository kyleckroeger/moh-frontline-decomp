// A fragment of AIFilter.cpp (0x8005b480): the weak
// CAnimObject::GetWorldLinearVelocity, which returns the object's velocity
// vector (at +9160). CAnimObject and CVector3 are named by the mangled
// symbols; the class is game/CAnimObject.h. The function is weak in the
// original and its copy lies here, so the header only declares it and it is
// defined __declspec(weak) (decision (y)). The rest of the file is not part of this unit.
#include "game/CAnimObject.h"

__declspec(weak) CVector3 CAnimObject::GetWorldLinearVelocity() const {
    return m_velocity;
}
