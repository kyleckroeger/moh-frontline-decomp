// A fragment of player.cpp (0x800a7528): the CPlayerObject default
// constructor. Base chain (table pointers, eight cleared words); then the
// members in order: the AI doodad at +36, two transforms, two boxes and two
// capsules (inline constructors), an empty owning collision list at +680, the
// hearing volume at +704, a word at +1084, three transforms, a word at +1780,
// a transform, the player script object at +1904 (BSGO_Player over
// BSGO_Basic, whose three words precede its table pointer, as in
// thrown_obj_ctor.cpp), the camera at +2000 (its whole constructor inline:
// scene-node bases, two identity transforms and two more, three flags, ten
// planes through the array constructor, two cleared words) and the user
// interface at +2672. The body gives the collision list 128 records from
// DWI_allocalign (freeing owned storage first) and resets the script
// object's fields. The file name is this project's; the original record is
// player.cpp. The classes and functions are named by the mangled symbols; the
// member positions come from the code, while their names, the class sizes,
// the space between members and the script object's Reset are inferred.
// Every class is the shared headers' (the collision list's reserve(128, 0) is
// DwiContainers.h's fast_vec; +1084 and +1780 are CPlayerObject.h's
// m_muzzleFlash and m_crossHair). The compiler's copies of the scene-node and
// IVolume weak tables, inline virtuals and destructors, CPlane's weak
// constructor and destructor and the collision list's weak destructor (kept
// right after this constructor in the original) are weak duplicates, linked to
// the original copies; their data (the tables, a float constant, exception
// records) is stripped.
#include "game/ISceneNode.h"

#include "game/IMovingSceneNode.h"

#include "game/DwiContainers.h"

#include "game/CPlayerWeaponObject.h"

#include "game/CVector3.h"

#include "game/CMatrix.h"

#include "game/IVolume.h"

#include "game/CVolBox.h"

#include "game/CVolCapsule.h"

#include "game/CAIPlayerDoodad.h"

#include "game/CHearingVolume.h"

#include "game/CPlane.h"

#include "game/CCamera.h"

#include "game/BSGO_Player.h"

// view-only helper (ruling 11): clears the player, then the base's three words
static inline void ResetScriptObject(BSGO_Player& script) {
    script.m_player = 0;
    script.m_object = 0;
    script.m_next = 0;
    script.m_prev = 0;
}

#include "game/UserInterface.h"

#include "game/CPlayerObject.h"

CPlayerObject::CPlayerObject() : m_muzzleFlash(0), m_crossHair(0) {
    m_collisions.reserve(128, 0);
    ResetScriptObject(m_scriptObject);
}
