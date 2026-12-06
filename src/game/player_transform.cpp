// A fragment of player.cpp (0x800a0350): CPlayerObject's Transform and
// PreTransform, forwarding to the object's transform (a CMatrix at +128),
// then Halt (zeroes the velocity, the vector after it and the value at
// +676), Reset (identity transforms, zeroed vectors, angles and values, a
// few defaults, every weapon slot emptied and, in multiplayer, the soldier's
// weapons removed on each step, as compiled), GetCollisionId, IsDrawEnabled
// (always) and IsVisible (submits the draw data at +256 with the transform
// through the virtual at +16 of the object at +260, sets the context's value
// at +256 to 63). The file name is this project's; the original record is
// player.cpp. CPlayerObject, CMatrix's methods and the other functions are
// named by the mangled symbols; CPlayerObject, CDrawContext and the draw
// object are inferred views (members at their offsets, names not original),
// as is CVector3's chained zeroing helper.
#include "game/CVector3.h"


#include "game/CMatrix.h"


#include "game/CPlayerObject.h"
#include "game/IVolume.h"

class CDrawContext {
public:
    unsigned char unknown000[256];
    int m_value100;
};

class CSoldierObject {
public:
    void RemoveWeapons();
};

class CPlayerWeaponObject;

extern bool g_bInMultiplayerMode;



void CPlayerObject::Transform(const CMatrix& matrix) {
    m_tm.Multiply(m_tm, matrix);
}

void CPlayerObject::PreTransform(const CMatrix& matrix) {
    m_tm.Multiply(matrix, m_tm);
}

void CPlayerObject::Halt() {
    m_localVelocity.Zero();
    m_velocity.Zero();
    m_heightSpeed = 0.0f;
}

void CPlayerObject::Reset() {
    m_tm.Ident();
    m_cameraTM.Ident();
    m_localVelocity.Zero();
    m_velocity.Zero();
    m_position.Zero();
    m_yaw = 0.0f;
    m_pitch = 0.0f;
    m_onFloor = 0;
    m_onGround = 0;
    m_deathTime = 0.0f;
    m_highestContact = 0.0f;
    m_fallScale = 1.0f;
    m_crouchHeight = 1.1f;
    m_heightSpeed = 0.0f;
    m_scriptPosition.Zero();
    for (int i = 0; i < 45; i++) {
        m_weapons[i] = 0;
        m_soldierWeapons[i] = -1;
        if (g_bInMultiplayerMode && m_soldier)
            m_soldier->RemoveWeapons();
    }
    m_mgWeaponA = 0;
    m_mgWeaponB = 0;
    m_lastWeapon = 0;
}

EClsnId CPlayerObject::GetCollisionId() const {
    return m_collisionId;
}

bool CPlayerObject::IsDrawEnabled() const {
    return true;
}

bool CPlayerObject::IsVisible(CDrawContext& context) const {
    if (m_localVolume3)
        m_worldVolume3->TransformedCopy(*m_localVolume3, m_tm);
    context.m_value100 = 63;
    return true;
}
