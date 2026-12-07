// BSGO_Soldier: the script game object of a soldier, shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__12BSGO_Soldier (global, with Destroy__12BSGO_SoldierFv, objcreate.cpp's fragment
// objcreate_destroy: Destroy is the key function); GetScriptData, GetSceneNode, GetProximityData and
// GetEmbeddedHitReactionInfo are weak copies placed by objcreate.cpp (declared here, defined __declspec(weak) there,
// decision (y)).
//
// Inferred, not in any mangled name: operator new (an inline taking an element of the objcreate.cpp object pool 1;
// declared here and defined inline by the objcreate.cpp fragments that create one), and the data members as the
// objcreate.cpp views use them: the health (+0x10; GetScriptData returns its address), the script data slot
// CreateBSObject fills (+0x14), the embedded hit-reaction record GetEmbeddedHitReactionInfo returns (+0x98, 76
// bytes), the soldier (+0xe4) and the proximity record (+0xe8, four words cleared by objcreate_german).
#ifndef GAME_BSGO_SOLDIER_H
#define GAME_BSGO_SOLDIER_H

#include "game/BSGO_Basic.h"

class CSoldierObject;

class BSGO_Soldier : public BSGO_Basic {
public:
    inline static void* operator new(unsigned long);
    BSGO_Soldier() {}
    virtual void Destroy();
    virtual void* GetScriptData();
    virtual ISceneNode* GetSceneNode();
    virtual _ProximityData* GetProximityData();
    virtual void* GetEmbeddedHitReactionInfo();

    int m_health;
    void* m_scriptData;
    unsigned char unknown18[128];
    unsigned char m_hitReaction[76];
    CSoldierObject* m_soldier;
    int m_proximity[4];
};

#endif
