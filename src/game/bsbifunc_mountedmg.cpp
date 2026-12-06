// A fragment of bsbifunc.cpp (0x800218d4): the script built-in that attaches
// the calling node's player to a mounted machine gun or releases it: the gun is
// the scene node (a static object in the box list or a hierarchy object in the
// tank list) whose script object has the given script object's trigger. It
// reads its arguments below the script stack top and pops the built-in's
// arguments. The file name is this project's; the original record is
// bsbifunc.cpp and the built-ins around it are not reconstructed. The
// functions, classes and globals are named by the mangled symbols; ISceneNode
// is declared with its virtual functions in the order of __vt__10ISceneNode
// (GetScriptObject at +96, AsStaticObject at +116, AsHierObject at +124,
// AsPlayerObject at +156) and BSGO_Basic in the order of __vt__10BSGO_Basic
// (the list link at +4); the node search is an inferred inline helper, and the
// script-object and built-in record views are inferred.
class CCollision;
class CDrawContext;
class CMatrix;
class CVector3;
class CBullet;
class CLight;
class CPlayerObject;
struct CAIDoodad;
struct BSObject;
class CStaticObject;

#include "game/ISceneNode.h"



class CPlayerObject {
public:
    void SetUsingMountedMachineGun(bool, CStaticObject*);
};

struct TriggerObject_struct;

struct BSObject {
    unsigned char unknown00[8];
    TriggerObject_struct* trigger;
};

class BSGO_Basic {
    unsigned char unknown00[4];

public:
    BSGO_Basic* next;
    unsigned char unknown08[4];
    virtual void Destroy();
    virtual int GetScriptData();
    virtual ISceneNode* GetSceneNode();
};

extern BSGO_Basic* g_pBoxList;
extern BSGO_Basic* g_pTankList;

struct BSBuiltinView {
    void (*function)(int**, void*);
    unsigned char unknown04[6];
    short argumentCount;
    short parameterCount;
    unsigned char unknown0e[2];
};

extern BSBuiltinView* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

inline ISceneNode* FindMMGNode(TriggerObject_struct* trigger) {
    BSGO_Basic* user;
    ISceneNode* node;
    BSObject* script;
    for (user = g_pBoxList; user; user = user->next) {
        node = user->GetSceneNode();
        if (node && node->AsStaticObject() && (script = node->GetScriptObject()) && script->trigger == trigger)
            return node;
    }
    for (user = g_pTankList; user; user = user->next) {
        node = user->GetSceneNode();
        if (node && node->AsHierObject() && (script = node->GetScriptObject()) && script->trigger == trigger)
            return node;
    }
    return 0;
}

void BIFunc_AttachPlayerToMountedMachineGun(int** stack, void* object) {
    TriggerObject_struct* trigger;
    BSObject* gun = *(BSObject**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    int attach = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 2));
    trigger = gun->trigger;
    ((ISceneNode*)object)->AsPlayerObject()->SetUsingMountedMachineGun(attach != 0, (CStaticObject*)FindMMGNode(trigger));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}
