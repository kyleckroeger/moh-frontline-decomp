// A fragment of static_obj.cpp (0x800afc08): CStaticObject's OnCollision
// (runs the collision damage event, then stops the path, script or animation
// motion; script motion is not stopped while a player pushes into the contact
// point, i.e. when the direction away from the player and the contact point's
// motion relative to the object point the same way), Draw (when
// the object is shown, points the draw context at its transform, sets the
// light volume when the mesh is lit and draws the mesh), CommitUpdate (tells
// the other matrix listener, commits the path, script or animation motion
// that is running and gives the attached object the transform moved by its
// offset), CommitPathMotionUpdate (saves the transform's position as the path
// motion's position, copies a speed value and recomputes the path destination
// and speed), CommitAnimMotionUpdate (while animation motion is active, saves
// the position and sets the rotation at +336 from the transform),
// CommitScriptMotionUpdate (saves the position, then for each active script
// motion - flag bits at +480 - steps its time down by its step, never below
// 0 (a .sdata2 pool entry), the rotation one also taking its target rotation
// and the value one advancing its value by step times rate) and
// AttemptUpdate (attempts the running motion; script motion only when the
// hold flag at +481 is clear). CStaticObject, CMatrix, CQuaternion,
// CStaticMesh, CLightVolumeManager and CDrawContext are named by the mangled
// symbols; CStaticObject is the shared header's (members and flag names
// inferred there). The other matrix listener is the type-3 world volume
// (IVolume::TransformedCopy from the local volume), the mesh's lit test is
// CStaticMesh::IsLightingEnabled, and the attached light is given its transform
// through IMovingSceneNode's SetTMLocalToWorld slot (a pointer cast, ruling 5:
// CLight has no shared header yet); those inline copies are weak duplicates. The
// by-value position getter is as in static_obj_setpos.cpp. The rest of the file
// is not part of this unit.
class BSObject;
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

#include "game/CVector3.h"


#include "game/CMatrix.h"


#include "game/CQuaternion.h"

class BPDLightVolume;


#include "game/CStaticMesh.h"


/* inferred: the draw context's transform pointer at +192 */
#include "game/CDrawContext.h"


/* inferred: the other node of a collision (slots +64, +96, +156, +188) */
#include "game/ISceneNode.h"


/* inferred: a contact (point at +16) */
#include "game/SClsnContact.h"


#include "game/CCollision.h"


/* inferred: the collision damage event block (script event 192) */
struct CollisionDamageEvent {
    BSObject* m_owner;  // the object's script object
    int m_value04;
    int m_value08;
    int m_value0c;
    int m_value10;
};

#include "game/Cheats.h"

#include "game/IVolume.h"

#include "game/CStaticObject.h"
#include "game/CPlayerObject.h"

// view-only helper (ruling 11; inline in the original): the transform's position row, by value
static inline CVector3 PositionRow(const CStaticObject* o) { return o->m_matrix.pos; }

// Placed by static_obj_pathbegin; the original's OnCollision auto-inlines it (same file), so this
// fragment compiles it too, before its use: a file duplicate linked to pathbegin's copy.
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

void CStaticObject::Draw(CDrawContext& context) {
    if (m_drawEnabled) {
        context.m_localToWorld = &m_matrix;
        if (m_mesh->IsLightingEnabled())
            CStaticMesh::SetLightVolume(m_lightVolumes.GetVolume());
        m_mesh->Draw(context, m_animFrame);
    }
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

void CStaticObject::CommitPathMotionUpdate() {
    m_pathPosition = PositionRow(this);
    m_pathSpeed = m_speed;
    UpdatePathMotionDestAndSpeed();
}

void CStaticObject::CommitAnimMotionUpdate() {
    if (m_keyCount && m_keyFrames) {
        m_position = PositionRow(this);
        m_rotation.SetFromMatrix(m_matrix);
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
