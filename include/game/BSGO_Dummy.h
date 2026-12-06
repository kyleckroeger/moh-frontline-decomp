// BSGO_Dummy: the script game object a weapon (and the thrown objects) embeds, shared by every file that
// uses it (PortReadiness step 3.3).
//
// From the original: __vt__10BSGO_Dummy (weak): BSGO_Basic's slots with GetSceneNode and GetProximityData
// overridden (GetSceneNode__10BSGO_DummyFv and GetProximityData__10BSGO_DummyFv, weak copies placed by
// objcreate.cpp).
//
// Inferred, not in any mangled name: the data members, as objcreate.cpp's view has them: the scene node
// GetSceneNode returns (+0x10; CWeapon::Init stores the weapon there) and the proximity record whose
// address GetProximityData returns (+0x14; only its first word is attested here: CWeapon::Init zeroes
// the four words from +0x14, so the record may be longer).
#ifndef GAME_BSGO_DUMMY_H
#define GAME_BSGO_DUMMY_H

#include "game/BSGO_Basic.h"

class BSGO_Dummy : public BSGO_Basic {
public:
    virtual ISceneNode* GetSceneNode() { return m_sceneNode; }
    virtual _ProximityData* GetProximityData() { return (_ProximityData*)m_proximity; }

    ISceneNode* m_sceneNode;
    unsigned char m_proximity[4];
};

#endif
