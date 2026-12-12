// A fragment of bsbifunc.cpp (0x8001e59c..0x8001eae4). DoTargetCheck, the scheduled target check: by mode
// 1 the result is whether the target node lies farther than the distance in the plane, 2 / 3 / 5 test the AI's
// field-of-view and line-of-sight object checks, 4 returns the vision-seeking check (the result starts true, the
// extra output is cleared). In mode 1 the other node's position is converted into a CAIFilterRealPosition that
// is never read (the distance uses the position itself); the original keeps that copy's stores, so the inferred
// single-use helper writes it through a float pointer. Then the scheduled target-search check:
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
class CAIDoodad;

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
    CAIObject* CheckFieldOfViewModeObject();
    CAIObject* CheckLineOfSightModeObject();
    CAIObject* CheckVisionSeekingMode();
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


#include "game/CAIDoodad.h"

#include "game/BSGO_Basic.h"


#include "game/BPDRecords.h"

#include "game/TriggerObject_struct.h"


#include "game/BSObject.h"


inline BSObject* GetScript(CAIObject* ai) {
    if (ai)
        return ai->m_owner->script;
    return 0;
}

long long MathFunRandomI64(long long, long long);

#include "game/BSSchedule.h"


extern BSSchedule g_DistanceToTargetSchedule;

bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

#include "game/msl_sqrtf.h"


#include "game/CAIFilterRealPosition.h"

/* inferred: single-use helper that converts the other node's position into the AI filter's position type; the
   position is written through a float pointer (ruling 5 cast family, decision (de)), so the local stays in memory */
inline void ToFilterPosition(CAIFilterRealPosition& out, CVector3 v) {
    ((float*)&out)[0] = v.d.v[0];
    ((float*)&out)[1] = v.d.v[1];
    ((float*)&out)[2] = v.d.v[2];
}

bool DoTargetCheck(BSObject* object, int mode, int distance, int target, int*, int* extra) {
    ISceneNode* node;
    bool result;
    result = 1;
    node = object->basic->GetSceneNode();
    CAIFilterObject* filter = node->GetAIDoodad()->m_filter;
    switch (mode) {
    case 1: {
        ISceneNode* other = ((BSObject*)target)->basic->GetSceneNode();
        if (other) {
            CVector3 position;
            CVector3 otherPosition;
            other->GetPosition(otherPosition);
            // the converted copy is never read: the distance uses the node's own position (the original keeps
            // the dead copy's stores)
            CAIFilterRealPosition targetPosition;
            ToFilterPosition(targetPosition, otherPosition);
            node->GetPosition(position);
            float dx = position.d.v[0] - otherPosition.d.v[0];
            float dy = position.d.v[1] - otherPosition.d.v[1];
            result = dx * dx + dy * dy > distance * distance;
        }
        break;
    }
    case 2:
        if (GetScript(filter->m_aiObject->CheckFieldOfViewModeObject()))
            result = 0;
        break;
    case 3:
        if (GetScript(filter->m_aiObject->CheckLineOfSightModeObject()))
            result = 0;
        break;
    case 4:
        result = GetScript(filter->m_aiObject->CheckVisionSeekingMode());
        break;
    case 5:
        if (!GetScript(filter->m_aiObject->CheckLineOfSightModeObject()))
            result = 0;
        break;
    }
    *extra = 0;
    return result;
}

int DoTargetSearch(BSObject* object, int mode, int, int, int* found, int* extra) {
    BSObject* script = 0;
    CAIFilterObject* filter = object->basic->GetSceneNode()->GetAIDoodad()->m_filter;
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
    *extra = MathFunRandomI64(1, 9) * ((MOH_enemy_Struct*)object->triggerObject->core)->searchScale;
    *found = (int)script;
    return 1;
}

int DoDistanceToTarget(BSObject* object, int minimum, int maximum, int, int* found, int* extra) {
    float distance = 0.0f;
    CAIObject* ai = object->basic->GetSceneNode()->GetAIDoodad()->m_filter->m_aiObject;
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
    CAIFilterObject* filter = object->basic->GetSceneNode()->GetAIDoodad()->m_filter;
    *extra = 0;
    return filter->ShouldILeaveMMG(mmg);
}
