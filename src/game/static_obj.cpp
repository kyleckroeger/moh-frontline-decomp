// static_obj.cpp: CStaticObject, a scene object with a mesh and a transform
// (game/CStaticObject.h): doors, props and the base of weapons, thrown objects
// and hierarchical objects.
// It moves in one of three ways. A path motion steers the transform along an AI
// spline path, with yaw and pitch rates that ease off before the target heading
// and a speed that drops while turning; when it follows the player it keeps a
// gap to them. A script motion (TranslateFromScript, RotateFromScript,
// ScaleFromScript) runs a move, a turn and a scale for a given time each and then
// triggers its event; a collision holds it unless the object moves away from the
// player. A key motion (StartMotionPlayback) interpolates between MotionFrames.
// BeginUpdate, AttemptUpdate and CommitUpdate run the active motion; the attempt
// moves the world volume and the scene's extent nodes with it.
// PlayAnimation and AnimUpdate step the mesh's own frames. HandleBulletCollision
// fills the script's hit block (shooter, damage, side hit, type, body part) and
// triggers event 43, or explodes a thrown bullet. SetAttachedLight keeps a light
// at an offset from the object.
//
// Compiled with deferred inlining and RTTI on, so the image holds the functions
// in the reverse of this order, the class's virtual table and RTTI first. The
// classes and functions are named by the symbols. Inferred: the members, the
// views and the inline helpers. GetObjectType and CThrownBullet::GetFiredBy are
// weak copies of header inlines, defined where the original has them.
extern "C" {
#include <math.h>
}
#undef fabs
inline double fabs(double x) { return __fabs(x); }

struct BSObject;
class BPDLightVolume;
class CAISplinePath;

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/SubjectEvent.h"
#include "game/CAIFilterRealVector3.h"
#include "game/CAIFilterGlobal.h"
#include "game/IVolume.h"
#include "game/CStaticMesh.h"
#include "game/CDrawContext.h"
#include "game/CShellMenu.h"
#include "game/ISceneNode.h"
#include "game/CBullet.h"
#include "game/CThrownBullet.h"
#include "game/SClsnContact.h"
#include "game/CCollision.h"
#include "game/BS_STRUCT_HitByBulletInfo_struct.h"
#include "game/BSObject.h"
#include "game/BSGO_Basic.h"
#include "game/CStaticObject.h"
#include "game/CStaticObjectFactory.h"
#include "game/CPlayerObject.h"
#include "game/CScene.h"
#include "game/Cheats.h"

void MathFunRotateAboutZ(float*, float*, float);
float MathFunAtan2F(float, float);
float MathFunNormalizeAngleNegativePiToPi(float);
float MathFunRandomReal(float, float);
unsigned long GetFrameCount();
void* BSEventGetEventMemoryBlock(unsigned int);
void SECB_NullifyPointerOnMarked(IObserver&, ISubject**, ESubjectEvent);
void DestroyDumpObject(CStaticObject*);

extern CScene g_scene;
extern bool g_bInMultiplayerMode;
extern const float CONTACT_EPSILON;

class CPublisher {
public:
    static void CancelSubscription(IObserver&, ISubject**);
    static void AddSubscription(IObserver&, ISubject**, SubjectCallback);
};

/* inferred: the collision-damage event block (script event 192) */
struct CollisionDamageEvent {
    BSObject* m_owner;  // the object's script object
    int m_value04;
    int m_value08;
    int m_value0c;
    int m_value10;
};

/* inferred: a node of the scene's extent lists, its value at +8 */
struct ExtentNodeView {
    unsigned char unknown00[8];
    float m_value;
};

// Inferred inline helpers (no symbols): a row of the transform, by value, and the scene's extent-list nodes
// that ISceneNode's words +0x0c..+0x18 point at.
static inline CVector3 UpRow(const CStaticObject* o) { return o->m_matrix.up; }
static inline CVector3 ForwardRow(const CStaticObject* o) { return o->m_matrix.front; }
static inline CVector3 RightRow(const CStaticObject* o) { return o->m_matrix.right; }
static inline CVector3 PositionRow(const CStaticObject* o) { return o->m_matrix.pos; }
static inline ExtentNodeView* MinX(const CStaticObject* o) { return (ExtentNodeView*)o->m_extentMinX; }
static inline ExtentNodeView* MaxX(const CStaticObject* o) { return (ExtentNodeView*)o->m_extentMaxX; }
static inline ExtentNodeView* MinY(const CStaticObject* o) { return (ExtentNodeView*)o->m_extentMinY; }
static inline ExtentNodeView* MaxY(const CStaticObject* o) { return (ExtentNodeView*)o->m_extentMaxY; }

CStaticObject::CStaticObject()
    : m_link(0), m_prev(0), m_next(0), m_mesh(0), m_speed(0.0f), m_acceleration(0.0f), m_deceleration(0.0f), m_pathLeader(0), m_pathGap(0.0f), m_pathState(0), m_script(0), m_drawEnabled(1),
      m_reverse(0), m_animEvent(-1), m_animStart(0), m_animLast(0), m_frameCount(0), m_ticksPerFrame(0), m_animFrame(0) {
    m_matrix.Ident();
    m_speedScale = 1.9979998f; /* bits 0x3fffbe75 */
    m_worldVolume3 = 0;
    m_worldVolume = 0;
    m_localVolume3 = 0;
    m_localVolume = 0;
    m_scriptTurn = 0;
    m_scriptMove = 0;
    m_turnTime = 0.0f;
    m_moveTime = 0.0f;
    m_collisionId = (EClsnId)-1;
    m_pathState = 0;
    m_damageable = 0;
    m_turnSlowdown = 0.5f;
    m_noSteer = 0;
    m_velocity.d.v[2] = 0.0f;
    m_velocity.d.v[1] = 0.0f;
    m_velocity.d.v[0] = 0.0f;
    m_mechFlags = 0;
    m_dumped = 0;
    m_scriptHold = 0;
}

CStaticObject::CStaticObject(CStaticMesh* mesh, int a, int b, int c, int d, int flag, MotionFrame* frame)
    : m_link(0), m_prev(0), m_next(0), m_mesh(mesh), m_script(0), m_drawEnabled(1), m_transformDelta(flag != 0),
      m_animMove(0), m_reverse(0), m_animEvent(-1), m_animStart(0), m_animLast(0), m_frameCount(a), m_animTime(0.0f), m_ticksPerFrame(b),
      m_animFrame(0), m_keyEvent(-1), m_startKey(0), m_lastKey(0), m_keyCount(c), m_keyTime(0.0f), m_keyFrames(d), m_key(0),
      m_keys(frame) {
    m_matrix.Ident();
    m_speedScale = 1.9979998f; /* bits 0x3fffbe75 */
    m_worldVolume3 = 0;
    m_worldVolume = 0;
    m_localVolume3 = 0;
    m_localVolume = 0;
    m_scriptTurn = 0;
    m_scriptMove = 0;
    m_turnTime = 0.0f;
    m_moveTime = 0.0f;
    m_collisionId = (EClsnId)-1;
    m_pathState = 0;
    m_damageable = 0;
    m_turnSlowdown = 0.5f;
    m_noSteer = 0;
    m_velocity.d.v[2] = 0.0f;
    m_velocity.d.v[1] = 0.0f;
    m_velocity.d.v[0] = 0.0f;
    m_mechFlags = 0;
    m_dumped = 0;
    m_scriptHold = 0;
}

CStaticObject::~CStaticObject() {
}

void CStaticObject::SetLocalBoundingVolume(ISceneNode::EVolumeType type, IVolume* volume) {
    switch (type) {
    case 3:
        m_localVolume3 = volume;
        break;
    case 0:
        m_localVolume = volume;
        break;
    case 4:
        break;
    }
}

void CStaticObject::SetWorldBoundingVolume(ISceneNode::EVolumeType type, IVolume* volume) {
    switch (type) {
    case 3:
        if (volume != m_worldVolume)
            volume->TransformedCopy(*volume, m_matrix);
        m_worldVolume3 = volume;
        break;
    case 0:
        if (volume != m_worldVolume3)
            volume->TransformedCopy(*volume, m_matrix);
        m_worldVolume = volume;
        if (GetCollisionId() == -1)
            SetCollisionId((EClsnId)0);
        break;
    case 4:
        break;
    }
}

IVolume* CStaticObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return m_localVolume3;
    case 0:
    case 1:
    case 2:
        return m_localVolume;
    case 4:
        return 0;
    }
    return 0;
}

IVolume* CStaticObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return m_worldVolume3;
    case 0:
    case 1:
    case 2:
        return m_worldVolume;
    case 4:
        return 0;
    }
    return 0;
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

/* inferred inline helper */
inline void LerpTo(CVector3& r, const CVector3& a, const CVector3& b, float t) {
    float fx, fy, fz;
    fx = a.d.v[0];
    fy = a.d.v[1];
    fz = a.d.v[2];
    r.d.v[0] = fx + t * (b.d.v[0] - fx);
    r.d.v[1] = fy + t * (b.d.v[1] - fy);
    r.d.v[2] = fz + t * (b.d.v[2] - fz);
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
            pos.d.v[0] += m_keyOffset.d.v[0];
            pos.d.v[1] += m_keyOffset.d.v[1];
            pos.d.v[2] += m_keyOffset.d.v[2];
            rotation.Multiply(m_keyRotation);
        }
        m_velocity.d.v[0] = pos.d.v[0] - m_position.d.v[0];
        float rate = 1.0f / dt;
        m_velocity.d.v[1] = pos.d.v[1] - m_position.d.v[1];
        m_velocity.d.v[2] = pos.d.v[2] - m_position.d.v[2];
        m_targetRotation = rotation;
        m_velocity.d.v[0] *= rate;
        m_velocity.d.v[1] *= rate;
        m_velocity.d.v[2] *= rate;
        m_rotationRate = rate;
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
        MinX(this)->m_value = min.d.v[0] - CONTACT_EPSILON;
        MinY(this)->m_value = min.d.v[1] - CONTACT_EPSILON;
        MaxX(this)->m_value = CONTACT_EPSILON + max.d.v[0];
        MaxY(this)->m_value = CONTACT_EPSILON + max.d.v[1];
    } else {
        CVector3 position;
        GetPosition(position);
        MinX(this)->m_value = position.d.v[0] - CONTACT_EPSILON;
        MinY(this)->m_value = position.d.v[1] - CONTACT_EPSILON;
        MaxX(this)->m_value = CONTACT_EPSILON + position.d.v[0];
        MaxY(this)->m_value = CONTACT_EPSILON + position.d.v[1];
    }
}

void CStaticObject::AttemptScriptMotionUpdate(float dt) {
    float moveStep = dt;
    float turnStep = dt;
    float valueStep = dt;
    float value = m_value1b4;
    CVector3 delta;
    delta.d.v[0] = delta.d.v[1] = delta.d.v[2] = 0.0f;
    if (m_scriptMove) {
        moveStep = m_moveTime < dt ? m_moveTime : dt;
        delta.d.v[0] = moveStep * m_velocity.d.v[0];
        delta.d.v[1] = moveStep * m_velocity.d.v[1];
        delta.d.v[2] = moveStep * m_velocity.d.v[2];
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
        MinX(this)->m_value = min.d.v[0];
        MinY(this)->m_value = min.d.v[1];
        MaxX(this)->m_value = max.d.v[0];
        MaxY(this)->m_value = max.d.v[1];
    } else {
        CVector3 position;
        GetPosition(position);
        MinX(this)->m_value = position.d.v[0];
        MinY(this)->m_value = position.d.v[1];
        MaxX(this)->m_value = position.d.v[0];
        MaxY(this)->m_value = position.d.v[1];
    }
}

void CStaticObject::AttemptAnimMotionUpdate(float dt) {
    if (m_keyCount && m_keyFrames) {
        CVector3 delta;
        delta.d.v[0] = dt * m_velocity.d.v[0];
        delta.d.v[1] = dt * m_velocity.d.v[1];
        delta.d.v[2] = dt * m_velocity.d.v[2];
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
        MinX(this)->m_value = min.d.v[0];
        MinY(this)->m_value = min.d.v[1];
        MaxX(this)->m_value = max.d.v[0];
        MaxY(this)->m_value = max.d.v[1];
    } else {
        CVector3 position;
        GetPosition(position);
        MinX(this)->m_value = position.d.v[0];
        MinY(this)->m_value = position.d.v[1];
        MaxX(this)->m_value = position.d.v[0];
        MaxY(this)->m_value = position.d.v[1];
    }
}

// No out-of-line copy survives; BeginUpdate inlines it.
inline void CStaticObject::BeginScriptMotionUpdate(float) {
    m_pathPosition = PositionRow(this);
    if (m_scriptMove && m_moveTime <= 0.0f) {
        TriggerScriptEvent(m_moveEvent, 0, false);
        m_moveTime = 0.0f;
        m_scriptMove = false;
        m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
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

void CStaticObject::AttemptPathMotionUpdate(float dt) {
    CVector3 dir;
    dir.d.v[0] = m_pathDest.d.v[0] - m_pathPosition.d.v[0];
    dir.d.v[1] = m_pathDest.d.v[1] - m_pathPosition.d.v[1];
    dir.d.v[2] = m_pathDest.d.v[2] - m_pathPosition.d.v[2];
    float length = sqrtf(dir.d.v[0] * dir.d.v[0] + dir.d.v[1] * dir.d.v[1] + dir.d.v[2] * dir.d.v[2]);
    if (length != 0.0f) {
        float inv = 1.0f / length;
        dir.d.v[0] *= inv;
        dir.d.v[1] *= inv;
        dir.d.v[2] *= inv;
    }
    if (!m_noSteer) {
        CVector3 right;
        CVector3 v;
        CVector3 up;
        v = m_matrix.GetFront();
        float yaw = MathFunAtan2F(v.d.v[0], v.d.v[1]);
        MathFunRotateAboutZ(&v.d.v[0], &v.d.v[1], -yaw);
        float pitch = MathFunAtan2F(-v.d.v[2], v.d.v[1]);
        v = dir;
        float targetYaw = MathFunAtan2F(v.d.v[0], v.d.v[1]);
        MathFunRotateAboutZ(&v.d.v[0], &v.d.v[1], -targetYaw);
        float targetPitch = MathFunAtan2F(-v.d.v[2], v.d.v[1]);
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
        MathFunRotateAboutZ(&right.d.v[0], &right.d.v[1], -m_yawRate);
        MathFunRotateAboutZ(&v.d.v[0], &v.d.v[1], -m_yawRate);
        MathFunRotateAboutZ(&up.d.v[0], &up.d.v[1], -m_yawRate);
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
        dir.d.v[0] *= step;
        dir.d.v[1] *= step;
        dir.d.v[2] *= step;
    } else {
        float step = m_speed * dt;
        const CVector3& front = m_matrix.GetFront();
        dir.d.v[0] = step * front.d.v[0];
        dir.d.v[1] = step * front.d.v[1];
        dir.d.v[2] = step * front.d.v[2];
    }
    dir += m_pathPosition;
    m_matrix.SetPos(dir);
    if (m_worldVolume) {
        m_worldVolume->TransformedCopy(*m_localVolume, m_matrix);
        CVector3 min;
        CVector3 max;
        m_worldVolume->GetExtents(min, max);
        MinX(this)->m_value = min.d.v[0];
        MinY(this)->m_value = min.d.v[1];
        MaxX(this)->m_value = max.d.v[0];
        MaxY(this)->m_value = max.d.v[1];
    } else {
        CVector3 position;
        GetPosition(position);
        MinX(this)->m_value = position.d.v[0];
        MinY(this)->m_value = position.d.v[1];
        MaxX(this)->m_value = position.d.v[0];
        MaxY(this)->m_value = position.d.v[1];
    }
}

void CStaticObject::AttemptUpdate(float dt) {
    if (IsFollowingPath()) {
        AttemptPathMotionUpdate(dt);
    } else if (m_scriptMove || m_scriptTurn || m_scriptValue) {
        if (!m_scriptHold)
            AttemptScriptMotionUpdate(dt);
    } else if (m_animMove) {
        AttemptAnimMotionUpdate(dt);
    }
}

void CStaticObject::CommitScriptMotionUpdate() {
    m_pathPosition = PositionRow(this);
    if (m_scriptMove) {
        m_moveTime -= m_moveStep;
        m_moveTime = m_moveTime < 0.0f ? 0.0f : m_moveTime;
    }
    if (m_scriptTurn) {
        m_animRotation = m_nextRotation;
        m_turnTime -= m_turnStep;
        m_turnTime = m_turnTime < 0.0f ? 0.0f : m_turnTime;
    }
    if (m_scriptValue) {
        m_value1b4 += m_valueStep * m_value1b0;
        m_valueTime -= m_valueStep;
        m_valueTime = m_valueTime < 0.0f ? 0.0f : m_valueTime;
    }
}

void CStaticObject::CommitAnimMotionUpdate() {
    if (m_keyCount && m_keyFrames) {
        m_position = PositionRow(this);
        m_rotation.SetFromMatrix(m_matrix);
    }
}

void CStaticObject::CommitPathMotionUpdate() {
    m_pathPosition = PositionRow(this);
    m_pathSpeed = m_speed;
    UpdatePathMotionDestAndSpeed();
}

void CStaticObject::CommitUpdate() {
    if (m_worldVolume3 != m_worldVolume)
        m_worldVolume3->TransformedCopy(*m_localVolume, m_matrix);
    if (IsFollowingPath())
        CommitPathMotionUpdate();
    else if (m_scriptMove || m_scriptTurn || m_scriptValue)
        CommitScriptMotionUpdate();
    else if (m_animMove)
        CommitAnimMotionUpdate();
    if (m_attachedLight) {
        CMatrix tm;
        GetTMLocalToWorld(tm);
        tm.PreTranslate(m_attachOffset);
        ((IMovingSceneNode*)m_attachedLight)->SetTMLocalToWorld(tm);
    }
}

void CStaticObject::Draw(CDrawContext& context) {
    if (m_drawEnabled) {
        context.m_localToWorld = &m_matrix;
        if (m_mesh->IsLightingEnabled())
            CStaticMesh::SetLightVolume(m_lightVolumes.GetVolume());
        m_mesh->Draw(context, m_animFrame);
    }
}

// The motion vector is normalized by hand around a named length: with the member
// Normalize the inlined sqrtf leaves a coalesced copy that the original does not
// have (one more interference on motion.z, which then takes f3 for f10). The
// length goes through this one-line wrapper so the sqrtf's volatile is expanded as
// deep as away.Normalize()'s and the two stack slots keep the original's order.
static inline float MotionLength(const CVector3& v) { return v.Length(); }

void CStaticObject::OnCollision(const CCollision& collision) {
    AttemptCollisionDamage(collision);
    if (IsFollowingPath()) {
        m_moveStep = 0.0f;
        m_turnStep = 0.0f;
        m_valueStep = 0.0f;
        m_nextRotation = m_animRotation;
        if (!collision.GetOther(this)->AsBullet()) {
            m_matrix.SetPos(m_pathPosition);
            m_pathSpeed = 0.0f;
            m_speed = 0.0f;
        }
    } else if (m_scriptMove || m_scriptTurn || m_scriptValue) {
        ISceneNode* other = collision.GetOther(this);
        bool stop = true;
        ISceneNode* player = other->AsPlayerObject();
        if (player && collision.m_contacts && !m_scriptValue) {
            CMatrix tm;
            CVector3 local;
            CVector3 point = collision.m_contacts->m_position;
            tm.FastInverse(m_matrix);
            tm.TransformPoint(local, point);
            m_animRotation.GetMatrix(tm);
            tm.SetPos(m_pathPosition);
            tm.TransformPoint(local, local);
            CVector3 position;
            player->GetPosition(position);
            CVector3 away;
            away.Sub(point, position);
            away.Normalize();
            CVector3 motion;
            motion.d.v[0] = point.d.v[0] - local.d.v[0];
            motion.d.v[1] = point.d.v[1] - local.d.v[1];
            motion.d.v[2] = point.d.v[2] - local.d.v[2];
            float length = MotionLength(motion);
            if (length != 0.0f) {
                float scale = 1.0f / length;
                motion.d.v[0] *= scale;
                motion.d.v[1] *= scale;
                motion.d.v[2] *= scale;
            }
            if (away.Dot(motion) > 0.0f)
                stop = false;
        }
        if (stop) {
            m_scriptHold = 1;
            m_moveStep = 0.0f;
            m_turnStep = 0.0f;
            m_valueStep = 0.0f;
            m_nextRotation = m_animRotation;
            m_animRotation.GetMatrix(m_matrix);
            m_matrix.SetPos(m_pathPosition);
            CMatrix scale;
            scale.BuildScale(m_value1b4);
            m_matrix.Multiply(scale, m_matrix);
        }
    } else if (m_animMove) {
        m_moveStep = 0.0f;
        m_turnStep = 0.0f;
        m_valueStep = 0.0f;
        m_nextRotation = m_animRotation;
        m_velocity.d.v[2] = 0.0f;
        m_velocity.d.v[1] = 0.0f;
        m_velocity.d.v[0] = 0.0f;
        m_targetRotation.SetFromMatrix(m_matrix);
    }
}

bool CStaticObject::IsVisible(CDrawContext&) const {
    return true;
}

EClsnId CStaticObject::GetCollisionId() const {
    return m_collisionId;
}

void CStaticObject::GetTMLocalToWorld(CMatrix& matrix) const {
    matrix = m_matrix;
}

void CStaticObject::GetPosition(CVector3& v) const {
    v = PositionRow(this);
}

void CStaticObject::GetRightward(CVector3& v) const {
    v = RightRow(this);
}

void CStaticObject::GetForward(CVector3& v) const {
    v = ForwardRow(this);
}

void CStaticObject::GetUpward(CVector3& v) const {
    v = UpRow(this);
}

void CStaticObject::SetTMLocalToWorld(const CMatrix& tm) {
    m_matrix = tm;
    m_animRotation.SetFromMatrix(tm);
}

void CStaticObject::SetPosition(CVector3 position) {
    m_matrix.SetPos(position);
}

void CStaticObject::SetBasis(CVector3 right, CVector3 front, CVector3 up) {
    m_matrix.SetRight(right);
    m_matrix.SetFront(front);
    m_matrix.SetUp(up);
    m_animRotation.SetFromMatrix(m_matrix);
}

void CStaticObject::EnterLightVolume(BPDLightVolume* volume) {
    m_lightVolumes.AddVolume(volume);
}

void CStaticObject::ExitLightVolume(BPDLightVolume* volume) {
    m_lightVolumes.RemoveVolume(volume);
}

BPDLightVolume* CStaticObject::GetLightVolume() {
    return m_lightVolumes.GetVolume();
}

void CStaticObject::PlayAnimation(int speed, int start, int end, EBSEventEnum event) {
    if (speed < 0 && start > end) {
        m_reverse = 1;
        speed = -speed;
    } else if (speed < 0) {
        m_reverse = 0;
        speed = 0;
    } else {
        m_reverse = 0;
    }
    if (start < 0)
        start = 0;
    if (start >= m_frameCount)
        start = m_frameCount - 1;
    if (end < 0)
        end = 0;
    if (end >= m_frameCount)
        end = m_frameCount;
    m_ticksPerFrame = speed;
    m_animStart = start;
    m_animFrame = start;
    m_animLast = end;
    m_animEvent = event;
}

void CStaticObject::StartMotionPlayback(int frame, int end, EBSEventEnum event) {
    if (!m_keys)
        return;
    if (frame < 0)
        frame = 0;
    if (frame >= m_keyCount)
        frame = m_keyCount - 1;
    if (end < 0)
        end = 0;
    if (end >= m_keyCount)
        end = m_keyCount;
    m_startKey = frame;
    m_key = frame;
    m_lastKey = end;
    m_keyEvent = event;
    m_keyRotation.SetFromMatrix(m_matrix);
    m_keyOffset = PositionRow(this);
    if (!m_transformDelta) {
        m_rotation = m_keys[m_key].m_rotation;
        m_position = m_keys[m_key].m_position;
        m_rotation.GetMatrix(m_matrix);
        m_matrix.SetPos(m_position);
    }
    m_animMove = 1;
}

void CStaticObject::StopMotionPlayback() {
    m_animMove = 0;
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

void CStaticObject::ScaleFromScript(float value, float time, EBSEventEnum event) {
    m_scriptValue = true;
    m_valueEvent = event;
    m_value1b0 = value;
    m_valueTime = time / value;
}

// The bool reaches GetSplinePath through a reference, so it is re-masked
// (clrlwi) before the call.
static inline CAISplinePath* FindSplinePath(unsigned long id, const bool& reverse) {
    return g_aigAIFilterGlobalObject.GetSplinePath(id, reverse);
}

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

__declspec(weak) ISceneNode* CThrownBullet::GetFiredBy() const {
    return m_firedBy;
}

void CStaticObject::HandleBulletCollision(CBullet* bullet, const CCollision& collision) {
    CProjectileBullet* projectile = bullet->AsProjectile();
    CThrownBullet* thrown = bullet->AsThrown();
    if (projectile) {
        if (m_script) {
            ISceneNode* shooter = bullet->GetFiredBy();
            if (shooter == (ISceneNode*)this) {
                bullet->Penetrate(collision);
            } else {
                if (m_mechFlags & 1)
                    bullet->Penetrate(collision);
                BS_STRUCT_HitByBulletInfo_struct* event = (BS_STRUCT_HitByBulletInfo_struct*)BSEventGetEventMemoryBlock(24);
                event->m_type = bullet->GetScriptBulletType();
                event->m_damage = (int)bullet->GetDamage();
                if (shooter)
                    event->m_shooter = shooter->GetScriptObject();
                else
                    event->m_shooter = 0;
                CVector3 direction;
                bullet->GetForward(direction);
                CVector3 forward;
                GetForward(forward);
                CVector3 right;
                GetRightward(right);
                float front = forward.d.v[0] * direction.d.v[0] + forward.d.v[1] * direction.d.v[1] + forward.d.v[2] * direction.d.v[2];
                float side = right.d.v[0] * direction.d.v[0] + right.d.v[1] * direction.d.v[1] + right.d.v[2] * direction.d.v[2];
                if (side < -0.7071f)
                    event->m_side = 3;
                else if (side > 0.7071f)
                    event->m_side = 2;
                else if (front < 0.0f)
                    event->m_side = 0;
                else
                    event->m_side = 1;
                event->m_part = collision.m_contacts->m_part;
                BSObjectTriggerEvent(m_script, 43, event, 0, false);
            }
        }
    } else if (thrown) {
        if (thrown->GetFiredBy() == (ISceneNode*)this) {
            thrown->Penetrate(collision);
        } else if ((thrown->m_type != 3 && thrown->m_type != 4) || ((ISceneNode*)AsHierTankObject())) {
            if (((ISceneNode*)AsHierTankObject()) && *(int*)((BSObject*)((ISceneNode*)AsHierTankObject())->GetScriptObject())->basic->GetScriptData() <= 0)
                return;
            thrown->Explode();
        }
    }
}

void CStaticObject::SetAttachedLight(CLight* light, CVector3 offset) {
    if (light != m_attachedLight) {
        if (&m_attachedLight)
            CPublisher::CancelSubscription(*(IObserver*)this, (ISubject**)&m_attachedLight);
        m_attachedLight = light;
        if (light)
            CPublisher::AddSubscription(*(IObserver*)this, (ISubject**)&m_attachedLight, SECB_NullifyPointerOnMarked);
    }
    if (m_attachedLight) {
        m_attachOffset = offset;
        CMatrix matrix;
        GetTMLocalToWorld(matrix);
        matrix.PreTranslate(m_attachOffset);
        ((IMovingSceneNode*)m_attachedLight)->SetTMLocalToWorld(matrix);
    }
}

/* inferred helper */
inline float Dot3(float a0, float a1, float b0, float b1, float c0, float c1) { return a0 * a1 + b0 * b1 + c0 * c1; }

void CStaticObject::UpdatePathMotionDestAndSpeed() {
    CAIFilterRealPosition here(m_pathPosition);
    CAIFilterRealPosition next;
    switch (m_pathState) {
    case 0:
    case 1:
    default:
        if (m_speed <= 0.0f) {
            if (m_pathState == 6)
                m_pathState = 1;
            else
                m_pathState = 0;
            m_speed = 0.0f;
            m_acceleration = 0.0f;
            m_scriptMove = false;
        }
    case 2:
    case 3: {
        CAIFilterRealPosition final;
        m_traversal.GetNextPointForward(here, &next, 0);
        m_traversal.GetFinalPointForward(&final);
        float distance = here.GetDistanceSquaredXYZReal(final);
        if (distance < 400.0f) {
            float time = m_speed / (2.0f * m_deceleration);
            float stop = 0.001 * (time * time);
            if (m_traversal.m_state == 7 || distance < stop * stop) {
                m_pathState = 4;
                here.GetDistanceSquaredXYZReal(next);
                m_traversal.GetFinalPointForward(&next);
            }
        }
        m_pathDest = *(CVector3*)&next;
        break;
    }
    case 4: {
        m_traversal.GetFinalPointForward(&next);
        if (here.GetDistanceSquaredXYZReal(next) < 4.0f) {
            TriggerScriptEvent(55, 0, false);
            m_speed = 0.0f;
            m_acceleration = 0.0f;
            m_traversal.m_path = 0;
            m_pathState = 0;
            m_scriptMove = false;
        }
        m_pathDest = *(CVector3*)&next;
        break;
    }
    }
    switch (m_pathState) {
    case 2:
        break;
    case 3: {
        CAIFilterRealPosition leader;
        m_pathLeader->GetPosition(*(CVector3*)&leader);
        float dx = next.x - here.x;
        float dy = next.y - here.y;
        float dz = next.z - here.z;
        float tx = leader.x - here.x;
        float ty = leader.y - here.y;
        float tz = leader.z - here.z;
        float along = dx * tx + dy * ty + dz * tz;
        float length = Dot3(dx, dx, dy, dy, dz, dz);
        length = sqrtf(length);
        if (length != 0.0f) {
            float scale = 1.0f / length;
            dx *= scale;
            dy *= scale;
            dz *= scale;
        }
        dx *= along;
        dy *= along;
        dz *= along;
        leader.x = here.x + dx;
        leader.y = here.y + dy;
        leader.z = here.z + dz;
        float gap = leader.GetDistanceSquaredXYZReal(here);
        if (along > 0.0f)
            gap = gap + m_pathGap;
        else
            gap = -gap + m_pathGap;
        if (g_Shell.Get_currentMission() == 4 && g_Shell.Get_currentStage() == 2 && !g_bInMultiplayerMode) {
            if (gap > 25.0f)
                m_acceleration = m_pathMaxSpeed;
            else if (gap < -25.0f)
                m_acceleration = -0.6f * m_pathMaxSpeed;
            else
                m_acceleration = 0.2f * m_pathMaxSpeed;
        } else {
            if (gap > 25.0f)
                m_acceleration = m_pathMaxSpeed;
            else if (gap < -25.0f)
                m_acceleration = 0.0f;
            else
                m_acceleration = 0.6f * m_pathMaxSpeed;
        }
        break;
    }
    case 4:
        m_acceleration = 0.0100100115f;
        break;
    case 5:
    case 6:
        m_acceleration = 0.0f;
        break;
    }
}

void CStaticObject::BeginPathMotionUpdate(float) {
    m_pathPosition = PositionRow(this);
    m_pathSpeed = m_speed;
    m_scriptMove = true;
    UpdatePathMotionDestAndSpeed();
}

void CStaticObject::AttemptCollisionDamage(const CCollision& collision) {
    if (!m_damageable)
        return;
    ISceneNode* other;
    ISceneNode* node;
    float zero = 0.0f;
    if (m_acceleration == zero && m_speed == zero)
        return;
    other = node = collision.GetOther(this);
    CollisionDamageEvent event;
    event.m_owner = m_script;
    event.m_value04 = 1;
    event.m_value10 = 9;
    event.m_value08 = 1;
    event.m_value0c = 5;
    if (g_cheats.m_invincible && node->AsPlayerObject())
        event.m_value04 = 0;
    if (other->GetScriptObject())
        BSObjectTriggerEvent(other->GetScriptObject(), 192, &event, 0, true);
}

void CStaticObject::MarkForDestruction(int flag) {
    ISubject::MarkForDestruction(flag);
    g_scene.Remove(*this);
    if (m_script)
        m_script->uniqueID = -1;
}

void CStaticObject::Destroy() {
    if (m_script && m_script->basic)
        m_script->basic->Destroy();
    else if (m_dumped)
        DestroyDumpObject(this);
    else
        CStaticObjectFactory::DeallocateStaticObject(this);
}

__declspec(weak) int CStaticObject::GetObjectType() const {
    return 0;
}
