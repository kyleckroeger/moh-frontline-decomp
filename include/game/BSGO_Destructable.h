// BSGO_Destructable: the script game object of a destructable object (a collision volume, a static object or a
// thrown object), shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__17BSGO_Destructable (global, with Destroy__17BSGO_DestructableFv, objcreate.cpp's
// fragment objcreate_destroy: Destroy is the key function); GetScriptData, GetSceneNode and GetProximityData are
// weak copies placed by objcreate.cpp (declared here, defined __declspec(weak) there, decision (y)).
//
// Inferred, not in any mangled name: operator new (an inline taking an element of the objcreate.cpp object pool 0;
// declared here and defined inline by the objcreate.cpp fragments that create one, since the pools are that file's
// statics), and the data members as the objcreate.cpp views use them: the health (+0x10; GetScriptData returns its
// address, so the script data starts there), the script data slot CreateBSObject fills (+0x18), the scene node
// (+0x1c: a collision volume, a static object or a thrown object; Destroy frees it by kind) and the proximity record
// whose address GetProximityData returns (+0x20, four words cleared by objcreate_thrown).
#ifndef GAME_BSGO_DESTRUCTABLE_H
#define GAME_BSGO_DESTRUCTABLE_H

#include "game/BSGO_Basic.h"

class BSGO_Destructable : public BSGO_Basic {
public:
    inline static void* operator new(unsigned long);
    BSGO_Destructable() {}
    virtual void Destroy();
    virtual void* GetScriptData();
    virtual ISceneNode* GetSceneNode();
    virtual _ProximityData* GetProximityData();

    int m_health;
    unsigned char unknown14[4];
    void* m_scriptData;
    ISceneNode* m_node;
    int m_proximity[4];
};

#endif
