// A fragment of player_weapon_object.cpp (0x800a800c):
// CPlayerWeaponObject::DoneReloading forwards to the weapon, and Shoot fires
// it with the count as a float and -1.0f (its constants are entries of the
// file's .sdata2 pool; the meaning of the second value is unknown).
// CPlayerWeaponObject, CWeapon, CPlayerObject and EDumpType are named by the
// mangled symbols; the members, the weapon property record and the flag bits
// are inferred views. The rest of the file is not part of this unit.
enum EDumpType {};
#include "game/CWeapon.h"

void EnableDumpCollisionsByType(EDumpType, int, bool);

struct WeaponProperties_struct {
    unsigned char unknown00[18];
    short maxReserve;
};



#include "game/CPlayerObject.h"


#include "game/CPlayerWeaponObject.h"


void CPlayerWeaponObject::DoneReloading() {
    m_weapon->DoneReloading();
}

void CPlayerWeaponObject::Shoot(EWeaponShootType type, int count) {
    m_weapon->Shoot(type, count, -1.0f);
}
