// A fragment of player_weapon_object.cpp (0x800a7f80):
// CPlayerWeaponObject::IsDrawEnabled (the draw flag at +12754 is set and the
// player's flag at +919 is clear) and AddAmo (adds to the weapon's reserve and
// re-enables pickup collisions of the weapon's type while it can take more).
// AddAmo passes the flag and the type through an inferred inline wrapper
// (flag first, type through the GetType accessor): CW computes value-returning
// inline arguments as temporaries, last argument first, so the type is loaded
// before the flag's compare as in the original.
// CPlayerWeaponObject, CWeapon and CPlayerObject are the shared headers
// (CWeapon's CanAddAmo and GetType are view-only inlines inferred from this
// unit); EDumpType is named by the mangled symbol. The rest of the file is not
// part of this unit.
enum EDumpType {};

void EnableDumpCollisionsByType(EDumpType, int, bool);

#include "game/CWeapon.h"
#include "game/CPlayerObject.h"
#include "game/CPlayerWeaponObject.h"

bool CPlayerWeaponObject::IsDrawEnabled() const {
    bool enabled = false;
    if (m_drawEnabled && !m_player->m_weaponHidden)
        enabled = true;
    return enabled;
}

inline void EnablePickupCollisions(bool enable, int type) {
    EnableDumpCollisionsByType((EDumpType)1, type, enable);
}

void CPlayerWeaponObject::AddAmo(int count) {
    m_weapon->AddAmo(count);
    EnablePickupCollisions(m_weapon->CanAddAmo(), m_weapon->GetType());
}
