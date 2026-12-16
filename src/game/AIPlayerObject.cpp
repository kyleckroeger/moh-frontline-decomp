// AIPlayerObject.cpp: CAIPlayerObject, the AI-side view of the player. The whole file: the weak IsPlayer,
// IsCrouching, Init, Update, PreUpdate, the destructor (its table pointer, then CAIObject's destructor, and the
// object freed when asked) and the constructor (CAIObject's constructor, its table pointer, the owner kept at +8),
// with the class's virtual table and RTTI record. The class names come from the mangled symbols, the table's slot
// order from __vt__15CAIPlayerObject. IsPlayer is inline in the original (a weak symbol), so it is defined
// __declspec(weak); the destructor is the key function. The health value is rounded up to fifteenths
// of the maximum.
#include "game/CPlayerObject.h"


#include "game/CScene.h"


extern CScene g_scene;

#include "game/CAIPlayerObject.h"

__declspec(weak) bool CAIPlayerObject::IsPlayer() const {
    return true;
}

bool CAIPlayerObject::IsCrouching() const {
    return g_scene.GetPlayer(0)->IsPlayerCrouching();
}

void CAIPlayerObject::Init() {
    CAIObject::Init();
    m_status.m_values[0] = 15.0f * (m_health / m_maxHealth) + 0.999f;
    m_status.m_values[1] = m_unknown015;
    m_status.m_values[2] = m_parameters.m_unknown24;
    m_status.m_values[3] = 4;
    m_status.m_values[4] = 1;
    m_status.m_values[5] = m_team;
    m_status.m_values[8] = 0;
}

void CAIPlayerObject::Update(float) {
    m_status.m_values[0] = 15.0f * (m_health / m_maxHealth) + 0.999f;
    m_status.m_values[3] = 4;
    m_status.m_values[4] = 1;
}

void CAIPlayerObject::PreUpdate() {
}

CAIPlayerObject::~CAIPlayerObject() {
}

CAIPlayerObject::CAIPlayerObject(void* owner) {
    m_filter = (CAIFilterObject*)owner;
}
