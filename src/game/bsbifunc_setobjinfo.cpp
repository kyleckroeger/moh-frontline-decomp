// A fragment of bsbifunc.cpp (0x8002be34): the built-in script function
// SetObjInfo, which sets one kind of object information (the first argument)
// from the target and value arguments and returns whether it was set: 2 adds
// the value to the player's script health, clamped to the trigger's health
// and to 0; 4 switches the soldier's weapon to the value's slot through the
// inline CSoldierObject weapon switch (as in bsbifunc_givegrenade.cpp); 5
// enables or disables dump collisions; 6 sets a soldier flag; 7 points the
// soldier's AI at the target's scene node position, raised by 0.5. The file
// name is this project's; the original record is bsbifunc.cpp. The weapon
// switch is CSoldierObject::SwitchWeapon (CSoldierObject.h, as in
// bsbifunc_givegrenade.cpp); the remaining views are inferred. The empty case
// 3 and the case order follow the dispatch, and the 'self' copy used only for
// the first call of each case and the coordinate locals reproduce the
// original's register use. The rest of the file is in other units.
#include "game/CSoldierObject.h"
#include "game/CWeapon.h"

struct ScriptDataView {
    int value;
};

#include "game/BSGO_Basic.h"
#include "game/BPDRecords.h"

struct TriggerObject_struct {
    unsigned int flags;
    MOH_core_Struct* core;
};

struct BSObject {
    unsigned char unknown00[8];
    TriggerObject_struct* trigger;
    BSGO_Basic* user;
};

#include "game/CVector3.h"


struct AIObjectView {
    unsigned char unknown000[336];
    CVector3 lookPoint;
    unsigned char unknown160[1489];
    bool lookPointSet;
};

#include "game/CAIDoodad.h"

#include "game/ISceneNode.h"


class CPlayerObject;

class CScene {
public:
    ISceneNode* GetPlayer(int) const;

    unsigned char unknown000[328];
};

extern CScene g_scene;

enum EDumpType {};
void EnableDumpCollisionsByType(EDumpType, int, bool);

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

void BIFunc_SetObjInfo(int** stack, void* object) {
    ISceneNode* self = (ISceneNode*)object;
    bool result = false;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int which = *(*stack - (count - 1));
    BSObject* target = *(BSObject**)(*stack - (count - 2));
    int value = *(*stack - (count - 3));

    switch (which) {
    case 2: {
        BSObject* script = g_scene.GetPlayer(0)->GetScriptObject();

        if (script) {
            MOH_mechanic_Struct* core = (MOH_mechanic_Struct*)script->trigger->core; // the player's record
            ScriptDataView* data = (ScriptDataView*)script->user->GetScriptData();

            if (core && data) {
                int health = data->value + value;

                if (health > core->health)
                    health = core->health;
                if (health < 0)
                    health = 0;
                data->value = health;
                result = true;
            }
        }
        break;
    }
    case 3:
        break;
    case 4:
        self->AsSoldierObject()->SwitchWeapon(value);
        result = true;
        break;
    case 5:
        EnableDumpCollisionsByType((EDumpType)0, -1, value != 0);
        break;
    case 6: {
        CSoldierObject* soldier = self->AsSoldierObject();

        if (soldier)
            soldier->m_noExplosionPush = value != 0;
        break;
    }
    case 7:
        if (self && target && self->AsSoldierObject()) {
            CAIFilterObject* holder = 0;

            if (object)
                holder = ((ISceneNode*)object)->GetAIDoodad()->m_filter;
            if (holder) {
                ISceneNode* node = 0;
                BSGO_Basic* user = 0;

                if (target)
                    user = target->user;
                if (user)
                    node = user->GetSceneNode();
                if (node) {
                    CVector3 position;
                    AIObjectView* ai;

                    node->GetPosition(position);
                    float z = position.z += 0.5f;
                    float y = position.y;
                    float x = position.x;
                    ai = (AIObjectView*)holder->m_aiObject;
                    ai->lookPoint.x = x;
                    ai->lookPoint.y = y;
                    ai->lookPoint.z = z;
                    ai->lookPointSet = true;
                }
            }
        }
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}
