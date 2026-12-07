// A fragment of bsbifunc.cpp (0x8001e7b8..0x8001eae4): the scheduled target-search check:
// by mode (2 field of view, 3 line of sight) the script object's AI checks its
// match list; on a hit it stores the target's script object and a random 1 to 9
// times the trigger's search scale in the two outputs and returns 1, otherwise
// 0. DoDistanceToTarget, the scheduled distance check: the squared distance
// from the AI to its target (the player, or the target object) when it has
// one, otherwise the object leaves the distance schedule and gets script
// event 69; outside the minimum..maximum band it stores the distance (through
// the inline sqrtf) and returns 1. DoMMGPointCheck asks the AI filter whether
// the object should leave the given machine-gun point. The file name is this project's; the original record is bsbifunc.cpp and
// the functions around it are not reconstructed. The functions, classes and
// globals are named by the mangled symbols; ISceneNode is declared with its
// virtual functions in the order of __vt__10ISceneNode (GetAIDoodad at +204)
// and BSGO_Basic in the order of __vt__10BSGO_Basic; BSObject, the AI object,
// filter (CAIFilterObject, named by the ShouldILeaveMMG symbol), doodad, owner and trigger views and the script helper are inferred
// (members at their offsets, names not original), as are the AI's target
// members, the 28-byte BSSchedule view (g_DistanceToTargetSchedule is
// file-local in the original and declared extern here) and the MSL-style
// inline sqrtf (as in propdat_bsp.cpp); 0.0f, 0.5, 3.0 and the integer
// conversion bias are .sdata2 pool entries.
class CCollision;
class CDrawContext;
class CMatrix;
class CVector3;
class CBullet;
class CLight;
class CPlayerObject;
struct CAIDoodad;

#include "game/ISceneNode.h"



class BSObject;

struct AIOwnerView {
    unsigned char unknown00[12];
    BSObject* script;
};

class CAIObject {
public:
    float GetDistanceSquaredXYZReal();
    float GetDistanceSquaredXYZReal(CAIObject*);
    CAIObject* CheckFieldOfViewCorpse();
    CAIObject* CheckFieldOfViewModeList();
    CAIObject* CheckLineOfSightModeList();

    unsigned char unknown00[8];
    AIOwnerView* m_owner;
    unsigned char unknown0c[180];
    bool m_targetIsPlayer;
    unsigned char unknownc1[3];
    CAIObject* m_target;
};

#include "game/CAIFilterObject.h"


struct CAIDoodad {
    void* unknown00;
    CAIFilterObject* filter;
};

#include "game/BSGO_Basic.h"


#include "game/BPDRecords.h"

struct TriggerObject_struct {
    unsigned char unknown00[4];
    MOH_core_Struct* core;
};

class BSObject {
public:
    unsigned char unknown00[8];
    TriggerObject_struct* trigger;
    BSGO_Basic* user;
};

inline BSObject* GetScript(CAIObject* ai) {
    if (ai)
        return ai->m_owner->script;
    return 0;
}

long long MathFunRandomI64(long long, long long);

class BSSchedule {
public:
    void Unregister(BSObject*);

    unsigned char unknown00[28];
};

extern BSSchedule g_DistanceToTargetSchedule;

bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

#include "game/msl_sqrtf.h"


int DoTargetSearch(BSObject* object, int mode, int, int, int* found, int* extra) {
    BSObject* script = 0;
    CAIFilterObject* filter = object->user->GetSceneNode()->GetAIDoodad()->filter;
    switch (mode) {
    case 2:
        script = GetScript(filter->m_aiObject->CheckFieldOfViewModeList());
        break;
    case 3:
        script = GetScript(filter->m_aiObject->CheckLineOfSightModeList());
        break;
    }
    if (!script)
        return 0;
    *extra = MathFunRandomI64(1, 9) * ((MOH_enemy_Struct*)object->trigger->core)->searchScale;
    *found = (int)script;
    return 1;
}

int DoDistanceToTarget(BSObject* object, int minimum, int maximum, int, int* found, int* extra) {
    float distance = 0.0f;
    CAIObject* ai = object->user->GetSceneNode()->GetAIDoodad()->filter->m_aiObject;
    bool hasTarget = false;
    if (ai && (ai->m_targetIsPlayer || ai->m_target))
        hasTarget = true;
    if (hasTarget) {
        distance = ai->m_targetIsPlayer ? ai->GetDistanceSquaredXYZReal() : ai->GetDistanceSquaredXYZReal(ai->m_target);
    } else {
        g_DistanceToTargetSchedule.Unregister(object);
        BSObjectTriggerEvent(object, 69, 0, object, true);
    }
    if (distance > minimum && distance < maximum)
        return 0;
    int value = sqrtf(distance);
    *extra = 0;
    *found = value;
    return 1;
}

int DoMMGPointCheck(BSObject* object, int point, int, int, int*, int* extra) {
    BSObject* mmg = (BSObject*)point;
    if (!mmg)
        return 0;
    CAIFilterObject* filter = object->user->GetSceneNode()->GetAIDoodad()->filter;
    *extra = 0;
    return filter->ShouldILeaveMMG(mmg);
}
