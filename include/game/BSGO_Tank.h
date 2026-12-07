// BSGO_Tank: the script game object of a tank, shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__9BSGO_Tank (global, with Destroy__9BSGO_TankFv, objcreate.cpp's fragment
// objcreate_destroy: Destroy is the key function); GetScriptData, GetSceneNode and GetProximityData are weak copies
// placed by objcreate.cpp (declared here, defined __declspec(weak) there, decision (y)).
//
// Inferred, not in any mangled name: operator new (an inline taking an element of the objcreate.cpp object pool 1;
// declared here and defined inline by objcreate_swap, which creates one), and the data members as the objcreate.cpp
// views use them: the health (+0x10; GetScriptData returns its address), the script data slot CreateBSObject fills
// (+0x14), the tank's hierarchy object (+0xe4; objcreate_swap stores a CHierObject, Destroy cleans it up as the
// tank) and the proximity record (+0xe8, four words cleared by objcreate_swap).
#ifndef GAME_BSGO_TANK_H
#define GAME_BSGO_TANK_H

#include "game/BSGO_Basic.h"

class BSGO_Tank : public BSGO_Basic {
public:
    inline static void* operator new(unsigned long);
    BSGO_Tank() {}
    virtual void Destroy();
    virtual void* GetScriptData();
    virtual ISceneNode* GetSceneNode();
    virtual _ProximityData* GetProximityData();

    int m_health;
    void* m_scriptData;
    unsigned char unknown18[204];
    ISceneNode* m_node;
    int m_proximity[4];
};

#endif
