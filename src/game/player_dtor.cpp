// A fragment of player.cpp (0x800a61bc): the CPlayerObject destructor (its
// virtual table pointer; each of the 45 weapon objects at +1120 shut down and
// released to the animated-object factory; then the members in reverse
// order: the user interface at +2672, the camera at +2000, the hearing volume
// at +704, the collision list at +680 (dwi::fast_vec<CClsnInfo>, freed when
// it owns its storage), two capsules at +512 and +432, two boxes at +352 and
// +272 and the AI doodad at +36; then the inline IMovingSceneNode and
// ISceneNode destructors and IObserver's; the object freed when asked). The
// file name is this project's; the original record is player.cpp, before
// player_init.cpp. The classes and functions are named by the mangled symbols;
// CPlayerObject comes from CPlayerObject.h. Its destructor is the key function, so
// the class's global table is emitted here: the original placed it in another
// part of player.cpp, so it is a file duplicate and the overrides it names are
// externals. IMovingSceneNode's and ISceneNode's destructors are inline and
// their tables weak in the original, so the compiler's copies are weak
// duplicates, linked to the original copies.
extern "C" void MEM_free(void*);

#include "game/ISceneNode.h"

#include "game/DwiContainers.h"

class CAnimObject;
#include "game/CPlayerWeaponObject.h"


class CAnimObjectFactory {
public:
    void ReleaseObject(CAnimObject*);

    unsigned char data[16];
};

extern CAnimObjectFactory g_AnimObjFactory;

#include "game/CPlayerObject.h"

CPlayerObject::~CPlayerObject() {
    for (int i = 0; i < 45; i++) {
        CPlayerWeaponObject* weapon = m_weapons[i];
        if (weapon) {
            weapon->Shutdown();
            g_AnimObjFactory.ReleaseObject((CAnimObject*)weapon);
        }
    }
}
