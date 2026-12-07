// A fragment of player_weapon_object.cpp (0x800a8074):
// CPlayerWeaponObject::IsSelectable (weapon types 33 and 34 while they have
// ammunition loaded or in reserve, otherwise the selectable flag at +12754).
// CPlayerWeaponObject, CWeapon, CPlayerObject and EDumpType are named by the
// mangled symbols; the members, the weapon property record and the flag bits
// are inferred views. The rest of the file is not part of this unit.
enum EDumpType {};

void EnableDumpCollisionsByType(EDumpType, int, bool);

#include "game/WeaponProperties.h"

#include "game/CWeapon.h"


#include "game/CPlayerObject.h"


#include "game/CPlayerWeaponObject.h"


bool CPlayerWeaponObject::IsSelectable() const {
    int type = m_weapon->m_type;
    if (type == 33 || type == 34)
        return m_weapon->m_loaded + m_weapon->m_reserve != 0;
    return m_selectable;
}
