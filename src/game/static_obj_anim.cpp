// A fragment of static_obj.cpp (0x800b194c): CStaticObject's AnimUpdate
// (advances the frame counter at +532 - backwards when the reverse flag is
// set - by whole frame times; at the last frame it fires the animation's
// script event once and stops, otherwise it wraps around the frame count)
// and Init (takes the script rotation from the transform, sets the scale
// value to 1 and a value at +232 to 0.5, shows the object, clears the
// script motions, velocity, path state and two flags). CStaticObject,
// CMatrix and CQuaternion are named by the mangled symbols; CStaticObject is
// the shared header's (its members and flag names are inferred there). The
// rest of the file is not part of this unit.


#include "game/CVector3.h"

#include "game/CMatrix.h"


#include "game/CQuaternion.h"


class BPDLightVolume;

#include "game/CStaticObject.h"

#include "game/MotionData.h"


void CStaticObject::AnimUpdate(float dt) {
    if (m_frameCount && m_ticksPerFrame) {
        m_animTime += dt;
        while (m_animTime >= (float)m_ticksPerFrame) {
            m_animTime -= (float)m_ticksPerFrame;
            if (m_reverse)
                m_animFrame--;
            else
                m_animFrame++;
        }
        if (m_animLast) {
            if (m_animFrame >= m_animLast && !m_reverse) {
                if (m_animEvent != -1) {
                    TriggerScriptEvent(m_animEvent, 0, false);
                    m_animEvent = -1;
                }
                m_animFrame = m_animLast - 1;
                m_ticksPerFrame = 0;
            } else if (m_animFrame <= m_animLast && m_reverse) {
                if (m_animEvent != -1) {
                    TriggerScriptEvent(m_animEvent, 0, false);
                    m_animEvent = -1;
                }
                m_animFrame = m_animLast;
                m_ticksPerFrame = 0;
            }
        } else if (m_reverse) {
            while (m_animFrame < 0)
                m_animFrame += m_frameCount;
        } else {
            while (m_animFrame >= m_frameCount)
                m_animFrame -= m_frameCount;
        }
    }
}

void CStaticObject::Init() {
    m_animRotation.SetFromMatrix(m_matrix);
    m_value1b4 = 1.0f;
    m_drawEnabled = true;
    m_scriptValue = false;
    m_scriptMove = false;
    m_scriptTurn = false;
    m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
    m_pathState = 0;
    m_damageable = false;
    m_turnSlowdown = 0.5f;
    m_noSteer = false;
}
