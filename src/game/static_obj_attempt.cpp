// A fragment of static_obj.cpp (0x800b0560): CStaticObject's
// AttemptPathMotionUpdate (steers the transform toward the path destination
// with yaw and pitch rates that ease off before the target heading, and
// slows the path speed while turning), AttemptAnimMotionUpdate (while animation motion is active, turns the
// transform part way to the target rotation and moves it by the velocity
// from the animated position), AttemptScriptMotionUpdate (steps each active
// script motion - move, turn, scale value - by at most its remaining time,
// rebuilds the transform from the turned rotation, the moved position and a
// scale, and records the steps) and BeginUpdate (updates the light volumes
// and animation, then begins the running path, script or animation motion;
// the script begin ends finished motions with their script events); each
// tells the matrix listener and sets the extent nodes from the listener's
// extents or the position (the begin widens them by 1/64). BeginAnimMotionUpdate
// advances the key time, steps the key (stopping with the key event at the last
// key, else wrapping) and lerps/slerps between the two keys (through an
// inferred inline LerpTo), applying the key offset and rotation for delta
// motion, then sets the velocity and target rotation. CStaticObject,
// CMatrix, CQuaternion, CLightVolumeManager and CDrawContext are named by
// the mangled symbols;
// CStaticObject is the shared header's (members and flags inferred there) and the
// keys MotionData.h's; the "matrix listener" is the world volume, told through
// IVolume::TransformedCopy/GetExtents (their inline copies, and
// TriggerScriptEvent's, are weak duplicates); the extent-node view is inferred.
// The rest of the file is not part of this unit.
extern "C" {
#include <math.h>
}
#undef fabs
inline double fabs(double x) { return __fabs(x); }

void MathFunRotateAboutZ(float*, float*, float);
float MathFunAtan2F(float, float);
float MathFunNormalizeAngleNegativePiToPi(float);
float MathFunRandomReal(float, float);
unsigned long GetFrameCount();


#include "game/CVector3.h"


#include "game/CMatrix.h"


#include "game/CQuaternion.h"


class BPDLightVolume;


/* inferred: the draw context's transform pointer at +192 */
#include "game/CDrawContext.h"


/* inferred: a node of the scene's extent lists, its value at +8 */
struct ExtentNodeView {
    unsigned char unknown00[8];
    float m_value;
};

#include "game/IVolume.h"

#include "game/MotionData.h"

#include "game/CStaticObject.h"

// view-only helpers (ruling 11; inline in the original): the transform's position row, by value, and the
// scene's extent-list nodes ISceneNode's words +0x0c..+0x18 point at
static inline CVector3 PositionRow(const CStaticObject* o) { return o->m_matrix.pos; }
static inline ExtentNodeView* MinX(const CStaticObject* o) { return (ExtentNodeView*)o->m_extentMinX; }
static inline ExtentNodeView* MaxX(const CStaticObject* o) { return (ExtentNodeView*)o->m_extentMaxX; }
static inline ExtentNodeView* MinY(const CStaticObject* o) { return (ExtentNodeView*)o->m_extentMinY; }
static inline ExtentNodeView* MaxY(const CStaticObject* o) { return (ExtentNodeView*)o->m_extentMaxY; }

// No out-of-line copy survives (declared inline in the header, decision (z3)); BeginUpdate inlines it.
inline void CStaticObject::BeginScriptMotionUpdate(float) {
    m_pathPosition = PositionRow(this);
    if (m_scriptMove && m_moveTime <= 0.0f) {
        TriggerScriptEvent(m_moveEvent, 0, false);
        m_moveTime = 0.0f;
        m_scriptMove = false;
        m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
    }
    if (m_scriptTurn) {
        m_animRotation.Normalize();
        if (m_turnTime <= 0.0f) {
            TriggerScriptEvent(m_turnEvent, 0, false);
            m_turnTime = 0.0f;
            m_scriptTurn = false;
            m_scriptRotation.Set(0.0f, 0.0f, 0.0f, 1.0f);
        }
    }
    if (m_scriptValue && m_valueTime <= 0.0f) {
        TriggerScriptEvent(m_valueEvent, 0, false);
        m_valueTime = 0.0f;
        m_scriptValue = false;
        m_value1b0 = 0.0f;
    }
    m_scriptHold = false;
}

// Placed by static_obj_pathbegin; the original's BeginUpdate auto-inlines it (same file), so this fragment
// compiles it too, before its use: a file duplicate linked to pathbegin's copy.
void CStaticObject::BeginPathMotionUpdate(float) {
    m_pathPosition = PositionRow(this);
    m_pathSpeed = m_speed;
    m_scriptMove = true;
    UpdatePathMotionDestAndSpeed();
}


void CStaticObject::AttemptPathMotionUpdate(float dt) {
    CVector3 dir;
    dir.x = m_pathDest.x - m_pathPosition.x;
    dir.y = m_pathDest.y - m_pathPosition.y;
    dir.z = m_pathDest.z - m_pathPosition.z;
    float length = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (length != 0.0f) {
        float inv = 1.0f / length;
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
    }
    if (!m_noSteer) {
        CVector3 right;
        CVector3 v;
        CVector3 up;
        v = m_matrix.GetFront();
        float yaw = MathFunAtan2F(v.x, v.y);
        MathFunRotateAboutZ(&v.x, &v.y, -yaw);
        float pitch = MathFunAtan2F(-v.z, v.y);
        v = dir;
        float targetYaw = MathFunAtan2F(v.x, v.y);
        MathFunRotateAboutZ(&v.x, &v.y, -targetYaw);
        float targetPitch = MathFunAtan2F(-v.z, v.y);
        float turn = MathFunNormalizeAngleNegativePiToPi(targetYaw - yaw);
        if (turn < -0.008726646f) {
            if (m_yawRate > 0.0f) {
                if ((float)(fabs(m_yawRate / m_turnAccel) + 2.0) >= (float)fabs(turn / m_yawRate)) {
                    m_yawRate -= m_turnAccel;
                } else {
                    m_yawRate += m_turnAccel;
                    if (m_yawRate > m_maxTurnRate)
                        m_yawRate = m_maxTurnRate;
                }
            } else {
                m_yawRate += m_turnAccel;
                if (m_yawRate > m_maxTurnRate)
                    m_yawRate = m_maxTurnRate;
            }
        } else if (turn > 0.008726646f) {
            if (m_yawRate < 0.0f) {
                if ((float)(fabs(m_yawRate / m_turnAccel) + 2.0) >= (float)fabs(turn / m_yawRate)) {
                    m_yawRate += m_turnAccel;
                } else {
                    m_yawRate -= m_turnAccel;
                    if (m_yawRate < -m_maxTurnRate)
                        m_yawRate = -m_maxTurnRate;
                }
            } else {
                m_yawRate -= m_turnAccel;
                if (m_yawRate < -m_maxTurnRate)
                    m_yawRate = -m_maxTurnRate;
            }
        } else {
            m_yawRate = 0.6f * m_yawRate;
        }
        turn = MathFunNormalizeAngleNegativePiToPi(targetPitch - pitch);
        if (turn < -0.008726646f) {
            if (m_pitchRate > 0.0f) {
                if ((float)(fabs(m_pitchRate / m_turnAccel) + 2.0) >= (float)fabs(turn / m_pitchRate)) {
                    m_pitchRate -= m_turnAccel;
                } else {
                    m_pitchRate += m_turnAccel;
                    if (m_pitchRate > m_maxTurnRate)
                        m_pitchRate = m_maxTurnRate;
                }
            } else {
                m_pitchRate += m_turnAccel;
                if (m_pitchRate > m_maxTurnRate)
                    m_pitchRate = m_maxTurnRate;
            }
        } else if (turn > 0.008726646f) {
            if (m_pitchRate < 0.0f) {
                if ((float)(fabs(m_pitchRate / m_turnAccel) + 2.0) >= (float)fabs(turn / m_pitchRate)) {
                    m_pitchRate += m_turnAccel;
                } else {
                    m_pitchRate -= m_turnAccel;
                    if (m_pitchRate < -m_maxTurnRate)
                        m_pitchRate = -m_maxTurnRate;
                }
            } else {
                m_pitchRate -= m_turnAccel;
                if (m_pitchRate < -m_maxTurnRate)
                    m_pitchRate = -m_maxTurnRate;
            }
        } else {
            m_pitchRate = 0.6f * m_pitchRate;
        }
        m_matrix.RotateX(m_pitchRate);
        right = m_matrix.GetRight();
        v = m_matrix.GetFront();
        up = m_matrix.GetUp();
        MathFunRotateAboutZ(&right.x, &right.y, -m_yawRate);
        MathFunRotateAboutZ(&v.x, &v.y, -m_yawRate);
        MathFunRotateAboutZ(&up.x, &up.y, -m_yawRate);
        m_matrix.SetRight(right);
        m_matrix.SetFront(v);
        m_matrix.SetUp(up);
        if (GetFrameCount() & 0x20)
            m_matrix.Orthonormalize();
    }
    float speed;
    if (m_turnSlowdown != 0.0f) {
        speed = m_acceleration * (1.0 - m_turnSlowdown / m_maxTurnRate * fabs(m_yawRate));
    } else
        speed = m_acceleration;
    float limit = MathFunRandomReal(0.8f * speed, speed);
    if (m_speed > limit) {
        m_speed = m_pathSpeed - 2.0f * m_deceleration * dt;
        if (m_speed < limit)
            m_speed = limit;
    } else {
        m_speed = m_deceleration * dt + m_pathSpeed;
        if (m_speed > limit)
            m_speed = limit;
    }
    if (m_noSteer) {
        float step = m_speed * dt;
        dir.x *= step;
        dir.y *= step;
        dir.z *= step;
    } else {
        float step = m_speed * dt;
        const CVector3& front = m_matrix.GetFront();
        dir.x = step * front.x;
        dir.y = step * front.y;
        dir.z = step * front.z;
    }
    dir += m_pathPosition;
    m_matrix.SetPos(dir);
    if (m_worldVolume) {
        m_worldVolume->TransformedCopy(*m_localVolume, m_matrix);
        CVector3 min;
        CVector3 max;
        m_worldVolume->GetExtents(min, max);
        MinX(this)->m_value = min.x;
        MinY(this)->m_value = min.y;
        MaxX(this)->m_value = max.x;
        MaxY(this)->m_value = max.y;
    } else {
        CVector3 position;
        GetPosition(position);
        MinX(this)->m_value = position.x;
        MinY(this)->m_value = position.y;
        MaxX(this)->m_value = position.x;
        MaxY(this)->m_value = position.y;
    }
}

void CStaticObject::AttemptAnimMotionUpdate(float dt) {
    if (m_keyCount && m_keyFrames) {
        CVector3 delta;
        delta.x = dt * m_velocity.x;
        delta.y = dt * m_velocity.y;
        delta.z = dt * m_velocity.z;
        CQuaternion rotation;
        rotation.Slerp(m_targetRotation, m_rotation, dt * m_rotationRate);
        rotation.GetMatrix(m_matrix);
        m_matrix.SetPos(m_position);
        m_matrix.Translate(delta);
    }
    if (m_worldVolume) {
        m_worldVolume->TransformedCopy(*m_localVolume, m_matrix);
        CVector3 min;
        CVector3 max;
        m_worldVolume->GetExtents(min, max);
        MinX(this)->m_value = min.x;
        MinY(this)->m_value = min.y;
        MaxX(this)->m_value = max.x;
        MaxY(this)->m_value = max.y;
    } else {
        CVector3 position;
        GetPosition(position);
        MinX(this)->m_value = position.x;
        MinY(this)->m_value = position.y;
        MaxX(this)->m_value = position.x;
        MaxY(this)->m_value = position.y;
    }
}

void CStaticObject::AttemptScriptMotionUpdate(float dt) {
    float moveStep = dt;
    float turnStep = dt;
    float valueStep = dt;
    float value = m_value1b4;
    CVector3 delta;
    delta.x = delta.y = delta.z = 0.0f;
    if (m_scriptMove) {
        moveStep = m_moveTime < dt ? m_moveTime : dt;
        delta.x = moveStep * m_velocity.x;
        delta.y = moveStep * m_velocity.y;
        delta.z = moveStep * m_velocity.z;
    }
    if (m_scriptTurn) {
        turnStep = m_turnTime < dt ? m_turnTime : dt;
        if (turnStep < 1.0f) {
            CQuaternion identity(0.0f, 0.0f, 0.0f, 1.0f);
            m_nextRotation.Slerp(m_scriptRotation, identity, turnStep);
        } else {
            m_nextRotation = m_scriptRotation;
        }
        m_nextRotation.Multiply(m_animRotation);
    } else {
        m_nextRotation = m_animRotation;
    }
    if (m_scriptValue) {
        valueStep = m_valueTime < dt ? m_valueTime : dt;
        value += m_value1b0 * valueStep;
    }
    m_nextRotation.GetMatrix(m_matrix);
    m_matrix.SetPos(m_pathPosition);
    m_matrix.TransformPoint(delta, delta);
    m_matrix.SetPos(delta);
    CMatrix scale;
    scale.BuildScale(value);
    m_matrix.Multiply(scale, m_matrix);
    m_moveStep = moveStep;
    m_turnStep = turnStep;
    m_valueStep = valueStep;
    if (m_worldVolume) {
        m_worldVolume->TransformedCopy(*m_localVolume, m_matrix);
        CVector3 min;
        CVector3 max;
        m_worldVolume->GetExtents(min, max);
        MinX(this)->m_value = min.x;
        MinY(this)->m_value = min.y;
        MaxX(this)->m_value = max.x;
        MaxY(this)->m_value = max.y;
    } else {
        CVector3 position;
        GetPosition(position);
        MinX(this)->m_value = position.x;
        MinY(this)->m_value = position.y;
        MaxX(this)->m_value = position.x;
        MaxY(this)->m_value = position.y;
    }
}

void CStaticObject::BeginUpdate(float dt) {
    m_lightVolumes.Update(dt);
    AnimUpdate(dt);
    if (IsFollowingPath()) {
        BeginPathMotionUpdate(dt);
    } else if (m_scriptMove || m_scriptTurn || m_scriptValue) {
        BeginScriptMotionUpdate(dt);
    } else if (m_animMove) {
        BeginAnimMotionUpdate(dt);
    } else if (m_worldVolume) {
        CVector3 min;
        CVector3 max;
        m_worldVolume->GetExtents(min, max);
        MinX(this)->m_value = min.x - 0.015625f;
        MinY(this)->m_value = min.y - 0.015625f;
        MaxX(this)->m_value = 0.015625f + max.x;
        MaxY(this)->m_value = 0.015625f + max.y;
    } else {
        CVector3 position;
        GetPosition(position);
        MinX(this)->m_value = position.x - 0.015625f;
        MinY(this)->m_value = position.y - 0.015625f;
        MaxX(this)->m_value = 0.015625f + position.x;
        MaxY(this)->m_value = 0.015625f + position.y;
    }
}

/* inferred inline helper */
inline void LerpTo(CVector3& r, const CVector3& a, const CVector3& b, float t) {
    float fx, fy, fz;
    fx = a.x;
    fy = a.y;
    fz = a.z;
    r.x = fx + t * (b.x - fx);
    r.y = fy + t * (b.y - fy);
    r.z = fz + t * (b.z - fz);
}

void CStaticObject::BeginAnimMotionUpdate(float dt) {
    if (m_keyCount && m_keyFrames) {
        m_position = PositionRow(this);
        m_rotation.SetFromMatrix(m_matrix);
        m_keyTime += dt;
        while (m_keyTime >= (float)m_keyFrames) {
            m_keyTime -= (float)m_keyFrames;
            m_key++;
        }
        int next = m_key + 1;
        if (m_lastKey) {
            if (next >= m_lastKey)
                next = m_lastKey - 1;
            if (m_key >= m_lastKey) {
                if (m_keyEvent != -1) {
                    TriggerScriptEvent(m_keyEvent, 0, false);
                    m_keyEvent = -1;
                }
                m_key = m_lastKey - 1;
                m_animMove = false;
            }
        } else {
            m_key %= m_keyCount;
            next %= m_keyCount;
        }
        CVector3 from = m_keys[m_key].m_position;
        CVector3 to = m_keys[next].m_position;
        float t = m_keyTime / (float)m_keyFrames;
        if (t < 0.0f)
            t = 0.0f;
        if (t > 1.0f)
            t = 1.0f;
        CVector3 pos;
        LerpTo(pos, from, to, t);
        CQuaternion current;
        current = m_keys[m_key].m_rotation;
        CQuaternion target;
        target = m_keys[next].m_rotation;
        CQuaternion rotation;
        rotation.Slerp(target, current, t);
        if (m_transformDelta) {
            m_keyRotation.Rotate(pos, pos);
            pos.x += m_keyOffset.x;
            pos.y += m_keyOffset.y;
            pos.z += m_keyOffset.z;
            rotation.Multiply(m_keyRotation);
        }
        m_velocity.x = pos.x - m_position.x;
        float rate = 1.0f / dt;
        m_velocity.y = pos.y - m_position.y;
        m_velocity.z = pos.z - m_position.z;
        m_targetRotation = rotation;
        m_velocity.x *= rate;
        m_velocity.y *= rate;
        m_velocity.z *= rate;
        m_rotationRate = rate;
    }
}
