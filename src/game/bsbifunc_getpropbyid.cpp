// A fragment of bsbifunc.cpp (0x80025174): the script built-in GetPropById,
// which finds the nearest prop with an id. It reads the id and a script
// object (the current one when null) below the script stack top, takes that
// object's position (its scene node's, or its trigger's when it has no
// user), and searches the box list and then, when no box was found, the tank
// list for the closest scene node (closer than 1000) whose script trigger has
// the id and that is not the object itself; the built-in's arguments are
// popped and the found script object (or null) is stored at the new top. The
// distance is recomputed for the new best, as in the original. The file name
// is this project's; the original record is bsbifunc.cpp, and the rest of
// the file is in other units. The functions, classes and globals are named
// by the mangled symbols; ISceneNode is declared with its virtual functions
// in the order of __vt__10ISceneNode (GetPosition at +64, GetScriptObject at
// +96); CVector3 is game/CVector3.h (the trigger's position is stored with
// Set, as a member-wise copy), the trigger (the id at +0x38),
// script-object, game-object and built-in record views are inferred (members
// at their offsets, names not original). The result is stored through its
// address, which keeps it on the stack as in the original.
#include <math.h>

#include "game/CVector3.h"


class CCollision;
class CDrawContext;
class CMatrix;
class CBullet;
class CLight;
class CSoldierObject;
class CStaticObject;
class CAIDoodad;
struct BSObject;

#include "game/ISceneNode.h"


#include "game/BPDRecords.h"

struct TriggerObject_struct {
    unsigned char unknown00[4];
    MOH_core_Struct* core;
};

#include "game/BSGO_Basic.h"


struct BSObject {
    unsigned char unknown00[8];
    TriggerObject_struct* trigger;
    BSGO_Basic* user;
};

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;
extern BSObject* g_pBSObject;
extern BSGO_Basic* g_pBoxList;
extern BSGO_Basic* g_pTankList;

void BIFunc_GetPropById(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int id = *(*stack - (count - 1));
    BSObject* self = *(BSObject**)(*stack - (count - 2));
    if (!self)
        self = g_pBSObject;
    CVector3 position;
    CVector3 delta;
    if (self->user) {
        self->user->GetSceneNode()->GetPosition(position);
    } else {
        MOH_core_Struct* core = self->trigger->core;
        position.Set(core->position[0], core->position[1], core->position[2]);
    }
    BSObject* closest = 0;
    BSGO_Basic* user = g_pBoxList;
    float best = 1000.0f;
    for (; user; user = user->m_next) {
        if (user->GetSceneNode() && user->GetSceneNode()->GetScriptObject() &&
            id == user->GetSceneNode()->GetScriptObject()->trigger->core->field38) {
            ISceneNode* node = user->GetSceneNode();
            BSObject* script = user->GetSceneNode()->GetScriptObject();
            if (script != self) {
                node->GetPosition(delta);
                delta -= position;
                if (delta.Length() < best) {
                    closest = script;
                    best = delta.Length();
                }
            }
        }
    }
    if (!closest) {
        for (user = g_pTankList; user; user = user->m_next) {
            if (user->GetSceneNode() && user->GetSceneNode()->GetScriptObject() &&
                id == user->GetSceneNode()->GetScriptObject()->trigger->core->field38) {
                ISceneNode* node = user->GetSceneNode();
                BSObject* script = user->GetSceneNode()->GetScriptObject();
                if (script != self) {
                        node->GetPosition(delta);
                    delta -= position;
                    if (delta.Length() < best) {
                        closest = script;
                        best = delta.Length();
                    }
                }
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&closest;
}
