// A fragment of static_obj.cpp (0x800af260-0x800af7c0): CStaticObject::SetMovementPath,
// ScaleFromScript, RotateFromScript and TranslateFromScript.
// SetMovementPath (a script call) picks a spline path by id and starts the
// traversal (optionally also the look traversal and following the player),
// or stops/finishes the movement for the negative ids -1/-2. Class and
// function names are from the symbols; the member meanings are inferred.
// ScaleFromScript starts a scripted value change: the script-value flag is
// set, the event to fire is kept, and the target value and the time divided
// by it are stored. RotateFromScript and TranslateFromScript start a scripted
// rotation / translation: flag, event, the time until the first axis arrives
// (CalculateMovementTime, an inline member as in Rising Sun's
// StaticObjectTranslate.cpp; FLT_MAX when every rate is zero), and the
// rotation target as a quaternion / the velocity. The rest of the file is in
// other units. CStaticObject is the shared header's; CalculateMovementTime is declared
// inline there and defined here.


#include "game/CVector3.h"


class BSObject;
class CAISplinePath;

#include "game/CAIFilterGlobal.h"


// The bool reaches GetSplinePath through a reference, so it is re-masked
// (clrlwi) before the call.
static inline CAISplinePath* FindSplinePath(unsigned long id, const bool& reverse) {
    return g_aigAIFilterGlobalObject.GetSplinePath(id, reverse);
}

#include "game/CScene.h"


extern CScene g_scene;

#include "game/CMatrix.h"


#include "game/CQuaternion.h"


#include "game/CStaticObject.h"

void CStaticObject::SetMovementPath(int path, bool flag, bool follow, float maxSpeed, float acceleration,
                                    float f3, float f4, BSObject*, float followDistance, bool keepSpeed) {
    if (path > 0) {
        CAISplinePath* spline = FindSplinePath(path, flag);
        if (spline != m_traversal.m_path) {
            m_traversal.PrepareForTraversalForward(spline, false, 0);
            if (follow) {
                m_lookTraversal.PrepareForTraversalForward(spline, false, 0);
                m_lookTraversal.m_state = 3;
            }
        } else if (m_traversal.m_state == 0 || m_pathState == 0) {
            return;
        }
        if (!keepSpeed)
            m_speed = 0.0f;
        m_pathMaxSpeed = maxSpeed;
        m_acceleration = maxSpeed;
        m_deceleration = acceleration;
        m_yawRate = 0.0f;
        m_pitchRate = 0.0f;
        m_maxTurnRate = f3;
        m_turnAccel = f4;
        if (follow) {
            m_pathState = 3;
            m_pathLeader = g_scene.GetPlayer(0);
            m_pathGap = followDistance * followDistance;
        } else {
            m_pathState = 2;
        }
    } else if (path == -1) {
        if (m_pathState == 0)
            m_traversal.m_state = 0;
        else
            m_pathState = 6;
    } else if (path == -2) {
        m_speed = 0.0f;
        m_acceleration = 0.0f;
        m_pathState = 0;
        m_traversal.m_state = 0;
    } else {
        if (m_pathState == 0)
            m_traversal.m_state = 0;
        else
            m_pathState = 5;
    }
}

void CStaticObject::ScaleFromScript(float value, float time, EBSEventEnum event) {
    m_scriptValue = true;
    m_valueEvent = event;
    m_value1b0 = value;
    m_valueTime = time / value;
}

// Seconds until the first axis with a non-zero rate and distance arrives
// (zero times are ignored).
inline float CStaticObject::CalculateMovementTime(const CVector3& rate, const CVector3& distance) {
    float tx = 0.0f;
    float ty = 0.0f;
    float tz = 0.0f;
    if (rate.d.v[0] != 0.0f && distance.d.v[0] != 0.0f)
        tx = distance.d.v[0] / rate.d.v[0];
    if (rate.d.v[1] != 0.0f && distance.d.v[1] != 0.0f)
        ty = distance.d.v[1] / rate.d.v[1];
    if (rate.d.v[2] != 0.0f && distance.d.v[2] != 0.0f)
        tz = distance.d.v[2] / rate.d.v[2];
    float t = ((tx < ty && tx > 0.0f) || ty == 0.0f) ? tx : ty;
    return ((t < tz && t > 0.0f) || tz == 0.0f) ? t : tz;
}

void CStaticObject::RotateFromScript(CVector3& angles, CVector3& rates, EBSEventEnum event) {
    CVector3 a = angles;
    CVector3 b = rates;
    a.d.v[0] = -a.d.v[0];
    a.d.v[1] = -a.d.v[1];
    a.d.v[2] = -a.d.v[2];
    b.d.v[0] = -b.d.v[0];
    b.d.v[1] = -b.d.v[1];
    b.d.v[2] = -b.d.v[2];
    m_scriptTurn = true;
    m_turnEvent = event;
    if (b.d.v[0] == 0.0f && b.d.v[1] == 0.0f && b.d.v[2] == 0.0f) {
        m_turnTime = 3.4028235e38f;
    } else {
        m_turnTime = CalculateMovementTime(a, b);
    }
    CMatrix m;
    m.BuildRotX(a.d.v[0]);
    m.RotateY(a.d.v[1]);
    m.RotateZ(a.d.v[2]);
    m_scriptRotation.SetFromMatrix(m);
}

void CStaticObject::TranslateFromScript(CVector3& velocity, CVector3& distance, EBSEventEnum event) {
    m_scriptMove = 1;
    m_moveEvent = event;
    if (distance.d.v[0] == 0.0f && distance.d.v[1] == 0.0f && distance.d.v[2] == 0.0f) {
        m_moveTime = 3.4028235e38f;
    } else {
        m_moveTime = CalculateMovementTime(velocity, distance);
    }
    m_velocity = velocity;
}
