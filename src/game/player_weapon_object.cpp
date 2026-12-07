// CPlayerWeaponObject's destructor (0x800a8cd0: the table pointer, then
// CAnimObject's destructor, and the object freed when asked; the class
// declares IsVisible, defined elsewhere, first so its global table is not
// emitted here), its constructor (0x800a8d30: the base constructor, the
// matrix members, zeroed words and -1 at +9108), then the static
// initialisation of player_weapon_object.cpp (0x800a8db8): the
// camera-to-clip matrix's inline constructor initialises the matrix class
// once. The rest of the file is in other units. g_Cam2clip and CMatrix are
// named by the symbols; the object size comes from the symbol.
#include "game/CMatrix.h"


// The classes are the shared headers (CPlayerWeaponObject.h on CAnimObject.h):
// the constructor clears CAnimObject's words at +0x24..+0x2c, its volumes,
// script and collision id (-1) and the weapon, sprite and +0x30f4 words.
#include "game/CPlayerWeaponObject.h"

CPlayerWeaponObject::~CPlayerWeaponObject() {
}

CPlayerWeaponObject::CPlayerWeaponObject() {
    m_prev = 0;
    m_next = 0;
    m_freeNext = 0;
    m_weapon = 0;
    m_localVolume3 = 0;
    m_localVolume = 0;
    m_worldVolume3 = 0;
    m_worldVolume = 0;
    m_script = 0;
    m_scopeSprite = 0;
    m_crosshair = 0;
    m_unknown30f4 = 0;
    m_collisionId = -1;
}

static CMatrix g_Cam2clip;
