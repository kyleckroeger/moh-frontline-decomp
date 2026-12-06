// A fragment of bsbifunc.cpp (0x80020ab0): script built-ins that disable and
// enable a soldier's floating bone, detach the object attached to it, and
// attach a script object's scene node to it (the node is found by searching
// the box list for static objects and the tank list for hierarchical objects
// whose script object has the argument's trigger; the bone is "lt_hand" for
// mode 0 and "rt_hand" for mode 1). Each pops the built-in's arguments. The
// file name is this project's; the original record is bsbifunc.cpp and the
// built-ins around these are not reconstructed. The functions, globals and
// CSoldierObject's methods are named by the mangled symbols; CSoldierObject
// is a view whose virtual functions are AttachFloatingBone and
// DetachFloatingBone at +320 and +324 of __vt__14CSoldierObject, with
// placeholders for the 78 entries before them (their names are in that table
// and not needed here). The scene-node, script-object and box-list views are
// as in bsbifunc_mountedmg.cpp; the search helper, the built-in record view
// and the argument roles are inferred.
class CStaticObject;
class CVector3;
class CMatrix;

class CCollision;
class CDrawContext;
class CBullet;
class CLight;
class CPlayerObject;
struct CAIDoodad;
struct BSObject;

#include "game/ISceneNode.h"



struct TriggerObject_struct;

struct BSObject {
    unsigned char unknown00[8];
    TriggerObject_struct* trigger;
};

#include "game/BSGO_Basic.h"


extern BSGO_Basic* g_pBoxList;
extern BSGO_Basic* g_pTankList;

#include "game/CSoldierObject.h"


struct BSBuiltinView {
    void (*function)(int**, void*);
    unsigned char unknown04[6];
    short argumentCount;
    short parameterCount;
    unsigned char unknown0e[2];
};

extern BSBuiltinView* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;


inline ISceneNode* FindNode(TriggerObject_struct* trigger) {
    BSGO_Basic* user;
    ISceneNode* node;
    BSObject* script;
    for (user = g_pBoxList; user; user = user->m_next) {
        node = user->GetSceneNode();
        if (node && node->AsStaticObject() && (script = node->GetScriptObject()) && script->trigger == trigger)
            return node;
    }
    for (user = g_pTankList; user; user = user->m_next) {
        node = user->GetSceneNode();
        if (node && node->AsHierObject() && (script = node->GetScriptObject()) && script->trigger == trigger)
            return node;
    }
    return 0;
}

void BIFunc_DisableFloatingBone(int** stack, void* object) {
    ((CSoldierObject*)object)->DetachFloatingBone();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_EnableFloatingBone(int** stack, void* object) {
    ((CSoldierObject*)object)->AttachFloatingBone();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DetachObjectFromFloatingBone(int** stack, void* object) {
    ((CSoldierObject*)object)->DetachObjectFromFloatingBone();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachObjectToFloatingBone(int** stack, void* object) {
    char* name = 0;
    TriggerObject_struct* trigger;
    BSObject* target = *(BSObject**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    int mode = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 2));
    int arg = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 3));
    CSoldierObject* soldier = (CSoldierObject*)object;
    trigger = target->trigger;
    ISceneNode* node = FindNode(trigger);
    switch (mode) {
    case 0:
        name = "lt_hand";
        break;
    case 1:
        name = "rt_hand";
        break;
    }
    soldier->AttachObjectToFloatingBone((CStaticObject*)node, name, arg);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}
