// A fragment of bsbifunc.cpp (0x8002587c): script built-ins that attach a
// script object's scene node to the calling soldier's empty hand (if the node
// is in the scene, try "rt_hand" then "lt_hand", returning 1, 0 or -1 and
// removing an attached node from the scene; otherwise report the trigger's id),
// attach a script object's scene node to the calling soldier
// (CSoldierObject::AttachObject, to "lt_hand" for mode 0 or "rt_hand" for mode
// 1) and remove it from the scene, detach the first player from a prop (the
// given script object's, otherwise the running script object's) and reset a
// float of the player (+4660) to 1,
// detach a scene node (a given script object's, otherwise the calling node)
// from a prop, attach the first player to a prop (the given script object's,
// otherwise the running script object's), detach a node from a waypoint
// (restoring collision id 5 from 27; the header's inline
// CAnimObject::SetCollisionId is emitted weak after it, where the original
// has its copy), attach a node to a waypoint's trigger position and rotation
// (switching collision id 5 to 27) and attach a node to a prop as a player,
// animated or static object. Each reads its arguments below the script stack
// top and pops the built-in's arguments. The file name is this project's; the
// original record is bsbifunc.cpp and the built-ins around these are not
// reconstructed. The functions, classes and globals are named by the mangled
// symbols; the classes are the shared headers (CSoldierObject.h,
// CPlayerObject.h, BSGO_Basic.h), the first collision id test goes through
// ISceneNode so its weak GetCollisionId is emitted (decision (n)); the prop's
// scene node is used as the CAttachableObject, and the player field, the
// trigger, script-object, scene and built-in record views, the vector view
// (four floats, 8-byte aligned) and the boolean argument helper are inferred.
#include "game/CSoldierObject.h"
#include "game/CPlayerObject.h"
#include "game/CStaticObject.h"


class CAttachableObject {
public:
    void DetachObject(ISceneNode*);
    void AttachObject(CPlayerObject*, int, bool);
    void AttachObject(CAnimObject*, int);
    void AttachObject(CStaticObject*, int);
};

#include "game/BSGO_Basic.h"


#include "game/BPDRecords.h"

struct TriggerObject_struct {
    unsigned char unknown00[4];
    MOH_core_Struct* core;
};

struct BSObjectView {
    unsigned char unknown00[8];
    TriggerObject_struct* trigger;
    BSGO_Basic* user;
};

#include "game/CScene.h"


extern CScene g_scene;
extern BSObjectView* g_pBSObject;



void DebugMsg(const char*, ...);

union BSValueView {
    int i;
    float f;
};

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

inline int BSArgBool(int** stack, int index) {
    return *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - index)) != 0;
}

void BIFunc_AttachToSoldierEmptyHand(int** stack, void* object) {
    BSValueView value;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    value.i = -1;
    BSObjectView* prop = *(BSObjectView**)(*stack - (count - 1));
    int arg = *(*stack - (count - 2));
    CSoldierObject* soldier = (CSoldierObject*)object;
    ISceneNode* node = prop->user->GetSceneNode();
    if (!g_scene.IsNodeInScene(node)) {
        if (prop)
            DebugMsg("Prop %d has already been attached or destroyed. "
                     "Check with Designers for possible duplicate ID.\n",
                     prop->trigger->core->field38);
    } else {
        if (!soldier->AttachObject((CStaticObject*)node, "rt_hand", arg)) {
            if (!soldier->AttachObject((CStaticObject*)node, "lt_hand", arg))
                goto done;
            value.i = 0;
        } else {
            value.i = 1;
        }
        g_scene.Remove(*node);
    }
done:
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_AttachToSoldier(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObjectView* prop = *(BSObjectView**)(*stack - (count - 1));
    int mode = *(*stack - (count - 2));
    int arg = *(*stack - (count - 3));
    CSoldierObject* soldier = (CSoldierObject*)object;
    ISceneNode* node = prop->user->GetSceneNode();
    switch (mode) {
    case 0:
        soldier->AttachObject((CStaticObject*)node, "lt_hand", arg);
        break;
    case 1:
        soldier->AttachObject((CStaticObject*)node, "rt_hand", arg);
        break;
    }
    g_scene.Remove(*node);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DetachPlayerFromProp(int** stack, void*) {
    BSObjectView* prop = *(BSObjectView**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (!prop)
        prop = g_pBSObject;
    CAttachableObject* attachable = (CAttachableObject*)prop->user->GetSceneNode();
    CPlayerObject* player = g_scene.GetPlayer(0);
    attachable->DetachObject(player);
    player = g_scene.GetPlayer(0);
    player->m_ui.m_fadeIn = 1.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DetachFromProp(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObjectView* other = *(BSObjectView**)(*stack - (count - 1));
    CAttachableObject* prop = (CAttachableObject*)(*(BSObjectView**)(*stack - (count - 2)))->user->GetSceneNode();
    ISceneNode* node;
    if (other)
        node = other->user->GetSceneNode();
    else
        node = (ISceneNode*)object;
    prop->DetachObject(node);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachPlayerToProp(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int slot = *(*stack - (count - 1));
    bool flag = BSArgBool(stack, 2);
    BSObjectView* prop = *(BSObjectView**)(*stack - (count - 3));
    if (!prop)
        prop = g_pBSObject;
    CAttachableObject* attachable = (CAttachableObject*)prop->user->GetSceneNode();
    CPlayerObject* player = g_scene.GetPlayer(0);
    attachable->AttachObject(player, slot, flag);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DetachFromWaypoint(int** stack, void* object) {
    BSObjectView* other = *(BSObjectView**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ISceneNode* node;
    if (other)
        node = other->user->GetSceneNode();
    else
        node = (ISceneNode*)object;
    CAnimObject* anim = node->AsAnimObject();
    if (((const ISceneNode*)anim)->GetCollisionId() == 27) // through the base: the original emits its weak copy (decision (n))
        anim->SetCollisionId((EClsnId)5);
    anim->SetAttached(false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachToWaypoint(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObjectView* other = *(BSObjectView**)(*stack - (count - 1));
    BSObjectView* waypoint = *(BSObjectView**)(*stack - (count - 2));
    ISceneNode* node;
    if (other)
        node = other->user->GetSceneNode();
    else
        node = (ISceneNode*)object;
    CAnimObject* anim = node->AsAnimObject();
    CMatrix matrix;
    if (waypoint) {
        MOH_core_Struct* core = waypoint->trigger->core;
        CVector3 position(core->position[0], core->position[1], core->position[2]);
        core->rotation.GetMatrix(matrix);
        matrix.SetPos(position);
        if (anim->GetCollisionId() == 5)
            anim->SetCollisionId((EClsnId)27);
        anim->AttachToLocation(matrix);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachToProp(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObjectView* other = *(BSObjectView**)(*stack - (count - 1));
    int slot = *(*stack - (count - 2));
    bool flag = BSArgBool(stack, 3);
    BSObjectView* prop = *(BSObjectView**)(*stack - (count - 4));
    ISceneNode* node;
    if (other)
        node = other->user->GetSceneNode();
    else
        node = (ISceneNode*)object;
    CAttachableObject* attachable = (CAttachableObject*)prop->user->GetSceneNode();
    bool isAnim = node->AsAnimObject() != 0;
    bool isPlayer = node->AsPlayerObject() != 0;
    if (isPlayer)
        attachable->AttachObject(node->AsPlayerObject(), slot, flag);
    else if (isAnim)
        attachable->AttachObject(node->AsAnimObject(), slot);
    else
        attachable->AttachObject(node->AsStaticObject(), slot);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}
