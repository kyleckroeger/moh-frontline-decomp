// A fragment of bsbifunc.cpp (0x80027e94): the script built-in
// GetWayPointInfo. Its arguments name a waypoint (kind 0: a trigger table
// index, 1: a script object's trigger) and the information wanted: 0 a
// quadrant code (3, 2, 0 or 1) from the normalized direction's dot products
// with the script object's node's rightward and forward vectors, 1 the
// distance to it, 2 the angle of its flat offset in the node's frame, 3 the
// calling AI's angle difference to its target, 4 false, 5 the angle of the
// waypoint's flat facing in the node's frame, 6 2 or 1 by its flag 0x04, 7
// whether its mounted gun is used, 8 its value, 9 the angle between the
// waypoint's reversed facing and the node, clamped to +-pi/2 and printed, 10
// a kind (4, 1, 2 or 0) from its flag bits. Floats are returned as their
// bit patterns below the popped arguments.
// The file name is this project's; the original record is bsbifunc.cpp and
// the built-ins around this one are in other units. The classes and
// functions are named by the symbols; the members, the trigger and AI views,
// the angle-difference inline and the two function-level floats shared by
// cases 2 and 9 are inferred (the shared floats reproduce the original's
// callee-saved float registers). The constants and printf strings are .sdata2
// and .rodata pool entries; the switch's jump table is this unit's.
#include <math.h>



#include "game/CVector3.h"


class CMatrix;

#include "game/CQuaternion.h"


#include "game/CMatrix.h"


class CCollision;
class CDrawContext;
class CBullet;
class CLight;
class CPlayerObject;
class CStaticObject;
struct BSObjectView;

class CAIFilterRealPosition;
class CAIFilterRealEulerDirection {
public:
    void CalculateAngleDiff(const CAIFilterRealPosition&, const CAIFilterRealPosition&, float*, float*) const;
};

struct AIFilterView {
    unsigned char unknown000[24];
    unsigned char position[72];
    unsigned char direction[568];
    unsigned char target[4];
};

struct AIObjectView {
    unsigned char unknown00[8];
    AIFilterView* filter;
};

class CAIDoodad {
public:
    unsigned char unknown00[4];
    AIObjectView* ai;
};

#include "game/ISceneNode.h"


#include "game/BPDRecords.h"

struct TriggerObject_struct {
    unsigned char unknown00[4];
    MOH_core_Struct* core;
    unsigned char unknown08[4];
};

#include "game/BSGO_Basic.h"


struct BSObjectView {
    unsigned char unknown00[8];
    TriggerObject_struct* trigger;
    BSGO_Basic* user;
};

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;
extern BSObjectView* g_pBSObject;
extern TriggerObject_struct g_pTriggerObjects[];

bool IsMGUsed(TriggerObject_struct*);
float MathFunAtan2F(float, float);
float MathFunNormalizeAngleNegativePiToPi(float);
extern "C" int printf(const char*, ...);

static inline float GetAngleDiff(AIFilterView* filter) {
    float diff;
    float unused;
    ((CAIFilterRealEulerDirection*)filter->direction)->CalculateAngleDiff(*(CAIFilterRealPosition*)filter->position, *(CAIFilterRealPosition*)filter->target, &diff, &unused);
    return diff;
}

void BIFunc_GetWayPointInfo(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int arg = *(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    int info = *(*stack - (count - 3));
    MOH_wayPoint_Struct* waypoint = 0;
    int result = 0;
    float v;
    float u;
    switch (type) {
    case 0:
        waypoint = (MOH_wayPoint_Struct*)g_pTriggerObjects[arg].core;
        break;
    case 1:
        waypoint = (MOH_wayPoint_Struct*)((BSObjectView*)arg)->trigger->core;
        break;
    }
    switch (info) {
    case 0: {
        CVector3 front;
        CVector3 right;
        CVector3 position;
        g_pBSObject->user->GetSceneNode()->GetForward(front);
        g_pBSObject->user->GetSceneNode()->GetRightward(right);
        g_pBSObject->user->GetSceneNode()->GetPosition(position);
        CVector3 dir(waypoint->core.position[0], waypoint->core.position[1], waypoint->core.position[2]);
        dir -= position;
        dir.Normalize();
        float ahead = front.Dot(dir);
        float side = right.Dot(dir);
        if (side < 0.7071f)
            result = 3;
        else if (side > -0.7071f)
            result = 2;
        else if (ahead >= 0.0f)
            result = 0;
        else
            result = 1;
        break;
    }
    case 1: {
        float x = waypoint->core.position[0];
        float y = waypoint->core.position[1];
        float z = waypoint->core.position[2];
        CVector3 position;
        g_pBSObject->user->GetSceneNode()->GetPosition(position);
        x -= position.x;
        y -= position.y;
        z -= position.z;
        float distance = sqrtf(x * x + y * y + z * z);
        result = *(int*)&distance;
        break;
    }
    case 2: {
        CVector3 front;
        CVector3 right;
        CVector3 position;
        g_pBSObject->user->GetSceneNode()->GetPosition(position);
        float x;
        float z = 0.0f;
        x = waypoint->core.position[0];
        u = waypoint->core.position[1];
        x -= position.x;
        u -= position.y;
        g_pBSObject->user->GetSceneNode()->GetForward(front);
        g_pBSObject->user->GetSceneNode()->GetRightward(right);
        float angle = MathFunAtan2F(x * right.x + u * right.y + z * right.z,
                                    x * front.x + u * front.y + z * front.z);
        result = *(int*)&angle;
        break;
    }
    case 3: {
        float angle = GetAngleDiff(((ISceneNode*)object)->GetAIDoodad()->ai->filter);
        result = *(int*)&angle;
        break;
    }
    case 4: {
        ((ISceneNode*)object)->GetAIDoodad();
        bool flag = false;
        result = *(int*)&flag;
        break;
    }
    case 5: {
        CMatrix matrix;
        waypoint->core.rotation.GetMatrix(matrix);
        CVector3 direction;
        direction = matrix.GetFront();
        CVector3 front;
        CVector3 right;
        g_pBSObject->user->GetSceneNode()->GetForward(front);
        g_pBSObject->user->GetSceneNode()->GetRightward(right);
        direction.z = 0.0f;
        float x = direction.Dot(front);
        float y = direction.Dot(right);
        float angle = MathFunAtan2F(y, x);
        result = *(int*)&angle;
        break;
    }
    case 6:
        if (waypoint->wayFlags.bits.flag04)
            result = 2;
        else
            result = 1;
        break;
    case 7:
        result = IsMGUsed(((BSObjectView*)arg)->trigger);
        break;
    case 8:
        if (waypoint)
            result = waypoint->core.field3a;
        else
            result = 0;
        break;
    case 9: {
        CMatrix matrix;
        waypoint->core.rotation.GetMatrix(matrix);
        CVector3 inverse;
        CVector3 position;
        v = waypoint->core.position[1];
        u = waypoint->core.position[0];
        g_pBSObject->user->GetSceneNode()->GetPosition(position);
        position.z = 0.0f;
        position -= CVector3(u, v, 0.0f);
        inverse = matrix.GetFront();
        inverse.x = -inverse.x;
        inverse.y = -inverse.y;
        inverse.z = 0.0f;
        float coverAngle = MathFunAtan2F(inverse.x, inverse.y);
        float targetAngle = MathFunAtan2F(position.x, position.y);
        float diff = MathFunNormalizeAngleNegativePiToPi(targetAngle - coverAngle);
        if (diff > 1.5707964f)
            diff = 1.5707964f;
        if (diff < -1.5707964f)
            diff = -1.5707964f;
        printf("******WAYPOINTINFO_TARGET_ANGLE_TO_COVER *****\n");
        printf("CoverInvAngle: %f, CoverToTargAngle: %f, AngleDiff: %f\n", coverAngle, targetAngle, diff);
        result = *(int*)&diff;
        break;
    }
    case 10:
        if (waypoint->wayFlags.bits.flag04 || waypoint->wayFlags.bits.flag08)
            result = 4;
        else if (waypoint->wayFlags.bits.flag01 || waypoint->wayFlags.bits.flag10 || waypoint->wayFlags.bits.flag40)
            result = 1;
        else if (waypoint->wayFlags.bits.flag02 || waypoint->wayFlags.bits.flag20 || waypoint->wayFlags.bits.flag80)
            result = 2;
        else
            result = 0;
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&result;
}
