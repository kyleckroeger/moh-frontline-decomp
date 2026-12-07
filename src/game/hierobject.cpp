// hierobject.cpp: CHierObject, the whole file, with its vtable and the RTTI records of its
// chain (IDestructible .. CHierObject): the weak copies of its inline Init, object type and
// casts; the bullet-damage ranges; motion playback, the light volume and SwapOut; Draw, the
// inherited matrix and the bounding volumes; ConstrainVelocity and OnCollision; the
// collision state and the animated motion; the script motion; CommitUpdate, AttemptUpdate
// and the linear velocity; the per-frame begin update (with the weak copies of
// CMatrix::PostMultiply and CStaticObject::IsFollowingPath) and CleanUp; the hierarchy tree,
// the attach-point matrix, Init, the destructor and the constructors.
//
// The names come from the mangled symbols; the class chain and the vtable from
// __RTTI__11CHierObject and __vt__11CHierObject (ISceneNode's and IMovingSceneNode's slots
// from the shared headers, CStaticObject's from +0x124 as __vt__13CStaticObject, then
// CHierObject's CleanUp, BeginScriptMotionUpdate and BeginAnimMotionUpdate).
//
// Inferred, not in any mangled name: the data members (named by offset or role; this file's
// CStaticObject is the shared declaration of src/game/attachobject.cpp with the motion,
// path, script-event and light-volume members this file uses named in its padding), the
// result types, the inline helpers (damage ranges, the attached list, ResetPathMotion,
// LerpTo) and the views of the mesh data, the box volume, the motion record, the volumes'
// virtual slots and the collision. The extent nodes are ISceneNode's data words at +0x0c..
// +0x18, reached through a view. The unit is compiled -inline auto,deferred, which emits the
// functions in reverse source order, so they are written last to first.
/* inferred: this file's CVector3 is the shared game/CVector3.h with the assignment through the
   double-pair union (both doublewords loaded before either is stored) */
#include "game/msl_sqrtf.h"

#include "game/CVector3.h"











#include "game/CPlayerObject.h"
#include "game/CScene.h"

class CThrownObject;
class CWeapon;
class CTankObject;
#include "game/CStaticObject.h"

extern CScene g_scene;
void DebugMsg(const char*, ...);
extern "C" void MEM_free(void*);
void FreeBoxVolume(void*);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

/* inferred views */
#include "game/BSObject.h"


#include "game/CQuaternion.h"



/* inferred: the volumes' virtual slots used here (TransformedCopy +0x10, GetExtents +0x48) */
#include "game/IVolume.h"

#include "game/CVolBox.h"


class CHierObject;

#include "game/CCSGVolume.h"


#include "game/StaticMeshFile.h"

class CStaticMesh {
public:
    unsigned char unknown00[4];
    StaticMesh* data;
};

class CStaticAnimMesh {
public:
    int numFrames() const;
    int ticksPerFrame() const;
};

#include "game/MotionData.h"

/* a node of the scene's extent lists, its value at +8 */
struct ExtentNodeView {
    unsigned char unknown00[8];
    float m_value;
};



/* a collision contact: position, collision state, next contact */
struct SClsnContact {
    unsigned char unknown00[16];
    CVector3 m_position;
    unsigned char unknown20[4];
    int m_state;
    unsigned char unknown28[4];
    SClsnContact* m_next;
};

#include "game/CCollision.h"




#include "game/CAttachableObject.h"


#include "game/CStaticObjectFactory.h"




#include "game/CHierObject.h"
CHierObject::CHierObject() {
}

CHierObject::CHierObject(CStaticMesh* mesh, int a, int b, int c, int d, int e, CStaticObject::MotionFrame* frame)
    : CAttachableObject(mesh, a, b, c, d, e, frame) {
}

CHierObject::~CHierObject() {
}

void CHierObject::Init(CHierObject* root, int index, int parentIndex, int attachPoint, CVector3& offset) {
    CStaticObject::Init();
    m_isRoot = this == root;
    m_root = root;
    m_firstChild = 0;
    m_nextSibling = 0;
    m_active = false;
    m_paused = false;
    if (m_isRoot) {
        for (int i = 0; i < 20; i++)
            m_subObjects[i] = 0;
    }
    m_mountMatrix.Ident();
    m_index = index;
    if (!m_isRoot) {
        CMatrix attach;
        root->m_subObjects[parentIndex]->GetAttachPointMatrix(attachPoint, attach);
        m_matrix630 = attach;
        root->m_subObjects[index] = this;
        CHierObject* parent = root->m_subObjects[parentIndex];
        if (parent->m_firstChild)
            m_nextSibling = parent->m_firstChild;
        parent->m_firstChild = this;
    } else {
        m_matrix630.Ident();
    }
    m_animPosition = offset;
    if (m_isRoot) {
        m_subObjects[0] = this;
        m_volume.Init(20, this);
    }
    m_buffer.reserve(m_inline, 32);
    m_damageRanges[0].minimum = -1;
    m_damageRanges[1].minimum = -1;
}

void CHierObject::SetRotation(CQuaternion& rotation) {
    m_animRotation = rotation;
}

CHierObject* CHierObject::GetSubObject(int index) {
    return m_subObjects[index];
}

void CHierObject::GetAttachPointMatrix(int id, CMatrix& matrix) {
    StaticMesh* table = m_mesh->data;
    MSHAttachNode* point = table->attachNodes;
    for (int i = 0; i < table->attachNodeCount; i++, point++) {
        if (point->m_crc == id) {
            matrix = point->m_matrix;
            return;
        }
    }
    DebugMsg("The specified attachpoint %d was not found\n", id);
}

bool CHierObject::RemoveObjectFromTree(CHierObject* object, int index) {
    if (m_isRoot)
        m_subObjects[index] = 0;
    if (object == m_firstChild) {
        m_firstChild = object->m_nextSibling;
        return true;
    }
    CHierObject* previous = 0;
    for (CHierObject* child = m_firstChild; child; previous = child, child = child->m_nextSibling) {
        if (child == object) {
            previous->m_nextSibling = child->m_nextSibling;
            return true;
        }
        if (child->RemoveObjectFromTree(object, index))
            return true;
    }
    return false;
}

void CHierObject::CleanUp() {
    CHierObject* child = m_firstChild;
    while (child) {
        CHierObject* next = child->m_nextSibling;
        child->CleanUp();
        child = next;
    }
    if (m_isRoot)
        m_subObjects[0] = 0;
    else
        m_root->RemoveObjectFromTree(this, m_index);
    FreeBoxVolume(m_worldVolume);
    FreeBoxVolume(m_localVolume);
    CStaticObjectFactory::DeallocateStaticObject(this);
}

void CHierObject::BeginUpdate(float time) {
    if (!m_paused)
        DoBeginUpdate(time, true);
}

void CHierObject::DoBeginUpdate(float time, bool child) {
    if (child && m_independent)
        return;
    AnimUpdate(time);
    if (IsFollowingPath()) {
        BeginPathMotionUpdate(time);
    } else if (m_scriptMove || m_scriptTurn || m_scriptValue) {
        BeginScriptMotionUpdate(time);
    } else if (m_animMove) {
        BeginAnimMotionUpdate(time);
    } else {
        m_animRotation.GetMatrix(m_matrix);
        m_matrix.SetPos(m_animPosition);
        m_matrix.PostMultiply(m_matrix630);
        m_matrix.PostMultiply(m_mountMatrix);
        if (m_worldVolume && m_localVolume)
            m_worldVolume->TransformedCopy(*m_localVolume, m_matrix);
    }
    UpdateAttachedObjects();
    for (CHierObject* child = m_firstChild; child; child = child->m_nextSibling) {
        child->SetInheritedMatrix(m_matrix);
        child->DoBeginUpdate(time, true);
    }
}

CVector3 CHierObject::GetWorldLinearVelocity() const {
    if (IsFollowingPath())
        return CVector3(m_speed * m_matrix.GetFront());
    return m_velocity;
}

void CHierObject::AttemptUpdate(float dt) {
    if (IsFollowingPath()) {
        AttemptPathMotionUpdate(dt);
    } else if (m_scriptMove || m_scriptTurn || m_scriptValue) {
        AttemptScriptMotionUpdate(dt);
    } else if (m_animMove) {
        AttemptAnimMotionUpdate(dt);
    } else {
        m_animRotation.GetMatrix(m_matrix);
        m_matrix.SetPos(m_animPosition);
        m_matrix.Multiply(m_matrix, m_matrix630);
        m_matrix.Multiply(m_matrix, m_mountMatrix);
    }
    for (CHierObject* child = m_firstChild; child; child = child->m_nextSibling) {
        child->m_mountMatrix = m_matrix;
        child->AttemptUpdate(dt);
    }
    if (m_independent)
        g_scene.GetPlayer(0)->SetPlayersMountedMGPositions(&m_matrix);
    if (m_isRoot) {
        CVector3 min;
        CVector3 max;
        ((IVolume*)&m_volume)->GetExtents(min, max);
        ((ExtentNodeView*)m_extentMinX)->m_value = min.d.v[0];
        ((ExtentNodeView*)m_extentMinY)->m_value = min.d.v[1];
        ((ExtentNodeView*)m_extentMaxX)->m_value = max.d.v[0];
        ((ExtentNodeView*)m_extentMaxY)->m_value = max.d.v[1];
    }
}

void CHierObject::CommitUpdate() {
    ConstrainVelocity();
    if (m_worldVolume3 != m_worldVolume)
        m_worldVolume3->TransformedCopy(*m_localVolume, m_matrix);
    if (IsFollowingPath()) {
        CommitPathMotionUpdate();
        m_animPosition = m_matrix.GetPos();
        m_animRotation.SetFromMatrix(m_matrix);
    } else if (m_scriptMove || m_scriptTurn || m_scriptValue) {
        CommitScriptMotionUpdate();
    } else if (m_animMove) {
        CommitAnimMotionUpdate();
    }
    for (CHierObject* child = m_firstChild; child; child = child->m_nextSibling)
        child->CommitUpdate();
    m_active = false;
}

void CHierObject::BeginScriptMotionUpdate(float) {
    if (m_scriptMove && m_moveTime <= 0.0f) {
        TriggerScriptEvent(m_moveEvent, (void*)m_index, false);
        m_moveTime = 0.0f;
        m_scriptMove = false;
        m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
    }
    if (m_scriptTurn) {
        m_animRotation.Normalize();
        if (m_turnTime <= 0.0f) {
            TriggerScriptEvent(m_turnEvent, (void*)m_index, false);
            m_turnTime = 0.0f;
            m_scriptTurn = false;
            m_scriptRotation.Set(0.0f, 0.0f, 0.0f, 1.0f);
        }
    }
}

void CHierObject::AttemptScriptMotionUpdate(float dt) {
    float moveStep = dt;
    float turnStep = dt;
    if (m_scriptTurn) {
        turnStep = m_turnTime < dt ? m_turnTime : dt;
        if (turnStep < 1.0f) {
            CQuaternion identity(0.0f, 0.0f, 0.0f, 1.0f);
            m_nextRotation.Slerp(m_scriptRotation, identity, turnStep);
        }
        else
            m_nextRotation = m_scriptRotation;
        m_nextRotation.Multiply(m_animRotation);
    } else {
        m_nextRotation = m_animRotation;
    }
    m_nextRotation.GetMatrix(m_matrix);
    if (m_scriptMove) {
        moveStep = m_moveTime < dt ? m_moveTime : dt;
        m_animDelta.d.v[0] = moveStep * m_velocity.d.v[0];
        m_animDelta.d.v[1] = moveStep * m_velocity.d.v[1];
        m_animDelta.d.v[2] = moveStep * m_velocity.d.v[2];
        m_matrix.TransformPoint(m_animDelta, m_animDelta);
    } else {
        m_animDelta.d.v[0] = m_animDelta.d.v[1] = m_animDelta.d.v[2] = 0.0f;
    }
    m_matrix.SetPos(m_animDelta);
    m_matrix.Translate(m_animPosition);
    m_matrix.Multiply(m_matrix, m_matrix630);
    m_matrix.Multiply(m_matrix, m_mountMatrix);
    m_moveStep = moveStep;
    m_turnStep = turnStep;
    if (m_worldVolume && m_localVolume)
        m_worldVolume->TransformedCopy(*m_localVolume, m_matrix);
}

void CHierObject::CommitScriptMotionUpdate() {
    if (m_scriptMove) {
        float zero = 0.0f;
        m_moveTime -= m_moveStep;
        m_moveTime = m_moveTime < zero ? zero : m_moveTime;
        m_animPosition += m_animDelta;
    }
    if (m_scriptTurn) {
        float zero = 0.0f;
        m_animRotation = m_nextRotation;
        m_turnTime -= m_turnStep;
        m_turnTime = m_turnTime < zero ? zero : m_turnTime;
    }
}

inline void LerpTo(CVector3& r, const CVector3& a, const CVector3& b, float t) {
    float fx, fy, fz;
    fx = a.d.v[0];
    fy = a.d.v[1];
    fz = a.d.v[2];
    r.d.v[0] = fx + t * (b.d.v[0] - fx);
    r.d.v[1] = fy + t * (b.d.v[1] - fy);
    r.d.v[2] = fz + t * (b.d.v[2] - fz);
}

void CHierObject::BeginAnimMotionUpdate(float dt) {
    if (m_keyCount && m_keyFrames) {
        m_position = m_animPosition;
        m_rotation = m_animRotation;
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

void CHierObject::AttemptAnimMotionUpdate(float dt) {
    if (m_keyCount && m_keyFrames) {
        m_animDelta.d.v[0] = dt * m_velocity.d.v[0];
        m_animDelta.d.v[1] = dt * m_velocity.d.v[1];
        m_animDelta.d.v[2] = dt * m_velocity.d.v[2];
        CQuaternion rotation;
        rotation.Slerp(m_targetRotation, m_rotation, dt * m_rotationRate);
        m_nextRotation = rotation;
        rotation.GetMatrix(m_matrix);
        if (m_transformDelta)
            m_matrix.TransformPoint(m_animDelta, m_animDelta);
        m_matrix.SetPos(m_position);
        m_matrix.Translate(m_animDelta);
        m_matrix.Multiply(m_matrix, m_matrix630);
        m_matrix.Multiply(m_matrix, m_mountMatrix);
    }
    if (m_worldVolume && m_localVolume)
        m_worldVolume->TransformedCopy(*m_localVolume, m_matrix);
}

void CHierObject::CommitAnimMotionUpdate() {
    if (!m_keyCount)
        return;
    if (!m_keyFrames)
        return;
    m_animRotation = m_nextRotation;
    m_animPosition += m_animDelta;
    m_position = m_animPosition;
    m_rotation = m_animRotation;
}

bool CHierObject::SetHierCollisionState(int state) {
    if (state == m_index) {
        m_active = 1;
        return true;
    }
    for (CHierObject* child = m_firstChild; child; child = child->m_nextSibling) {
        if (child->SetHierCollisionState(state)) {
            m_active = 1;
            return true;
        }
    }
    return false;
}

void CHierObject::OnCollision(const CCollision& collision) {
    if (m_paused)
        return;
    ISceneNode* other = collision.m_first == (ISceneNode*)this ? collision.m_second : collision.m_first;
    if (other->AsBullet())
        return;
    if (m_isRoot) {
        for (SClsnContact* contact = collision.m_contacts; contact; contact = contact->m_next)
            SetHierCollisionState(contact->m_state);
        AttemptCollisionDamage(collision);
    }
    if (m_active) {
        if (m_isRoot && other->AsPlayerObject()) {
            CVector3 contactPos = collision.m_contacts->m_position;
            CVector3 otherPos;
            other->GetPosition(otherPos);
            CVector3 push(contactPos.d.v[0] - otherPos.d.v[0], contactPos.d.v[1] - otherPos.d.v[1], contactPos.d.v[2] - otherPos.d.v[2]);
            push.Normalize();
            CVector3 normal;
            if (IsFollowingPath()) {
                const CVector3& pos = m_matrix.GetPos();
                normal.d.v[0] = pos.d.v[0] - m_pathPosition.d.v[0];
                normal.d.v[1] = pos.d.v[1] - m_pathPosition.d.v[1];
                normal.d.v[2] = pos.d.v[2] - m_pathPosition.d.v[2];
                normal.Normalize();
            } else if (m_scriptMove || m_scriptTurn || m_scriptValue) {
                CMatrix inverse;
                inverse.FastInverse(m_matrix);
                CVector3 local;
                inverse.TransformPoint(local, contactPos);
                m_animRotation.GetMatrix(inverse);
                inverse.SetPos(m_pathPosition);
                inverse.TransformPoint(local, local);
                normal.d.v[0] = contactPos.d.v[0] - local.d.v[0];
                normal.d.v[1] = contactPos.d.v[1] - local.d.v[1];
                normal.d.v[2] = contactPos.d.v[2] - local.d.v[2];
                normal.Normalize();
            }
            if (push.Dot(normal) < 0.0f) {
                m_moveStep = 0.0f;
                m_turnStep = 0.0f;
                m_nextRotation = m_animRotation;
                m_animDelta.d.v[0] = m_animDelta.d.v[1] = m_animDelta.d.v[2] = 0.0f;
                if (IsFollowingPath()) {
                    ResetPathMotion();
                } else if (m_scriptMove || m_scriptTurn) {
                    m_animRotation.GetMatrix(m_matrix);
                    m_matrix.Translate(m_animPosition);
                    m_matrix.Multiply(m_matrix, m_matrix630);
                    m_matrix.Multiply(m_matrix, m_mountMatrix);
                } else if (m_animMove) {
                    m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
                    m_targetRotation = m_rotation;
                }
                for (CHierObject* child = m_firstChild; child; child = child->m_nextSibling) {
                    child->m_mountMatrix = m_matrix;
                    child->OnCollision(collision);
                }
            }
            m_active = 0;
            return;
        }
        for (SClsnContact* contact = collision.m_contacts; contact; contact = contact->m_next)
            AddAttached(AttachedEntry((ISceneNode*)other->AsAnimObject()));
    }
    for (CHierObject* child = m_firstChild; child; child = child->m_nextSibling)
        child->OnCollision(collision);
}

void CHierObject::ConstrainVelocity() {
    if (m_active) {
        ISceneNode** end = m_buffer.m_data + m_buffer.m_size;
        for (ISceneNode** it = m_buffer.m_data; it != end; ++it) {
            if (*it)
                (*it)->ConstrainVelocity();
        }
        m_moveStep = 0.0f;
        m_turnStep = 0.0f;
        m_nextRotation = m_animRotation;
        m_animDelta.d.v[0] = m_animDelta.d.v[1] = m_animDelta.d.v[2] = 0.0f;
        if (IsFollowingPath()) {
            ResetPathMotion();
        } else if (m_scriptMove || m_scriptTurn) {
            m_animRotation.GetMatrix(m_matrix);
            m_matrix.Translate(m_animPosition);
            m_matrix.Multiply(m_matrix, m_matrix630);
            m_matrix.Multiply(m_matrix, m_mountMatrix);
        } else if (m_animMove) {
            m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
            m_targetRotation = m_rotation;
        }
    }
    for (CHierObject* child = m_firstChild; child; child = child->m_nextSibling) {
        child->m_mountMatrix = m_matrix;
        child->ConstrainVelocity();
    }
}

IVolume* CHierObject::GetSubVolume(int index) const {
    if (m_isRoot && index > 0) {
        if (m_subObjects[index])
            return m_subObjects[index]->GetSubVolume(index);
        return 0;
    }
    return m_worldVolume;
}

IVolume* CHierObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        if (m_isRoot)
            return (IVolume*)&m_volume;
        return m_worldVolume;
    case 0:
    case 1:
    case 2:
        if (m_isRoot)
            return (IVolume*)&m_volume;
        return m_worldVolume;
    case 4:
        return 0;
    }
    return 0;
}

void CHierObject::SetInheritedMatrix(CMatrix& matrix) {
    m_mountMatrix = matrix;
}

void CHierObject::Draw(CDrawContext& context) {
    CStaticObject::Draw(context);
    for (CHierObject* child = m_firstChild; child; child = child->m_nextSibling)
        child->Draw(context);
}

void CHierObject::SwapOut(CStaticMesh* mesh, MotionData* motion) {
    m_mesh = mesh;
    if (motion) {
        CStaticAnimMesh* anim = (CStaticAnimMesh*)mesh;
        m_frameCount = anim->numFrames();
        m_ticksPerFrame = anim->ticksPerFrame();
        m_keyCount = motion->count;
        m_keyFrames = motion->ticks;
        m_transformDelta = motion->transform != 0;
        m_keys = (CStaticObject::MotionFrame*)motion->keys;
    } else {
        m_frameCount = 0;
        m_ticksPerFrame = 0;
        m_keyCount = 0;
        m_keyFrames = 0;
        m_transformDelta = 0;
        m_keys = 0;
    }
    MSHNode* source = m_mesh->data->nodes;
    CVector3 a(source->axis0);
    CVector3 b(source->axis1);
    CVector3 c(source->axis2);
    CVector3 center(source->center);
    CVolBox* box = (CVolBox*)m_localVolume;
    if (m_root->AsHierTankObject()) {
        center.d.v[0] += 0.0f * a.Length();
        center.d.v[1] += 0.1f * c.Length();
        center.d.v[2] += -0.1f * b.Length();
        box->SetWidth(1.6f * a.Length());
        box->SetHeight(1.7f * c.Length());
        box->SetDepth(1.4f * b.Length());
    } else {
        box->SetWidth(2.0f * a.Length());
        box->SetHeight(2.0f * c.Length());
        box->SetDepth(2.0f * b.Length());
    }
    a.Normalize();
    b.Normalize();
    c.Normalize();
    box->SetBasis(a, b, c);
    box->SetCenter(center);
}

BPDLightVolume* CHierObject::GetLightVolume() {
    if (m_isRoot)
        return m_lightVolumes.GetVolume();
    return m_root->GetLightVolume();
}

void CHierObject::StartMotionPlayback(int frame, int end, EBSEventEnum event) {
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
    m_keyRotation = m_animRotation;
    m_keyOffset = m_animPosition;
    m_animMove = true;
}

void CHierObject::RegisterBulletDamage(int part, int minimum, int maximum, float multiplier) {
    if (part > 0)
        m_subObjects[part]->AddDamageRange(minimum, maximum, multiplier);
    else
    for (int i = 0; i < 2; i++) {
        if (m_damageRanges[i].minimum == -1) {
            m_damageRanges[i].minimum = minimum;
            m_damageRanges[i].maximum = maximum;
            m_damageRanges[i].multiplier = multiplier;
            return;
        }
    }

}

/* ---- definitions ---- */
float CHierObject::GetBulletDamageMultiplierByClass(int part, int bulletClass) {
    if (part > 0)
        return m_subObjects[part]->DamageMultiplier(bulletClass);
    return DamageMultiplier(bulletClass);
}
