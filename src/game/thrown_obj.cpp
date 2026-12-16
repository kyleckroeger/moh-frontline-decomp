// thrown_obj.cpp: CThrownObject, the whole file, with its vtable and the RTTI records of its
// chain (IDestructible .. CThrownObject): the weak copies of its inline object type, cast and
// script-transform defaults; the deleted flag, Destroy, MarkForDestruction, SetVelocity,
// HandleBulletCollision and the update hooks; Draw and ConstrainVelocity; OnCollision and
// CleanUp; Init; the destructor and the two constructors.
//
// The names come from the mangled symbols; the class chain and the vtable from
// __RTTI__13CThrownObject and __vt__13CThrownObject (ISceneNode's and IMovingSceneNode's slots
// from the shared headers, CStaticObject's from +0x124 as __vt__13CStaticObject, then
// CThrownObject's CleanUp at +0x164).
//
// Inferred, not in any mangled name: the data members (named by offset or role; CStaticObject
// is hierobject.cpp's declaration, whose names the fragments' views map onto: the bounds
// entries are ISceneNode's data words at +0x0c..+0x18, the sphere and the colliders the local
// volume at +0x10c and the volumes at +0x110/+0x114, the saved position +0x120, the owner the
// collision id at +0x1dc), the result types, the inline helpers (bounds, saved state, the
// velocity clamp, the impact sound) and
// the views it needs. The unit is compiled -inline auto,deferred, which emits the functions in
// reverse source order, so they are written last to first.
#include "game/LevelFileContents.h"
#include "game/msl_sqrtf.h"

/* the shared vector and matrix */
#include "game/CVector3.h"


#include "game/CMatrix.h"

struct BSObject;

#include "game/ISceneNode.h"

struct BPDLightVolume;

#include "game/CScene.h"
#include "game/CDrawContext.h"

class CThrownObject;
class CWeapon;
class CTankObject;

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


#include "game/StaticMeshFile.h"

#include "game/CStaticMesh.h"

#include "game/CLightVolumeManager.h"

#include "game/CDBFile.h"

/* a collision contact: normal, point, surface, next contact */
#include "game/SClsnContact.h"


#include "game/CCollision.h"


#include "game/CVolSphere.h"

void* AllocateSphereVolume();
void FreeSphereVolume(void*);

class CProjectileBullet;
class CThrownObject;

/* the bullet: AsProjectile and GetVelocity at +0x140/+0x144 */
#include "game/IMovingSceneNode.h"
#include "game/CBullet.h"


#include "game/CSurfaceType.h"


extern const float CONTACT_EPSILON;
void PlayImpactSound(unsigned short, unsigned short, CVector3, bool);
void DeleteSpecialThrownObject(CThrownObject*);

#include "game/CThrownObject.h"

void ForceUpdateProximityTriggerStatus(BSGO_Basic*, bool);

inline void CThrownObject::SetBounds(const CVector3& low, const CVector3& high) {
    m_extentMinX->value = low.d.v[0];
    m_extentMinY->value = low.d.v[1];
    m_extentMaxX->value = high.d.v[0];
    m_extentMaxY->value = high.d.v[1];
}
inline CVector3 CThrownObject::PositionRow() const { return *(const CVector3*)&m_matrix.pos; }
inline void CThrownObject::SaveState() {
    m_position = PositionRow();
    m_lastVelocity = m_velocity;
}
inline void CThrownObject::ClampVelocity() {
    CVolSphere* sphere = (CVolSphere*)m_localVolume;
    if (m_collisionId != -1) {
        float speed = sqrtf(m_velocity.d.v[0] * m_velocity.d.v[0] + m_velocity.d.v[1] * m_velocity.d.v[1] + m_velocity.d.v[2] * m_velocity.d.v[2]);
        float limit = 2.0f * sphere->GetRadius();
        if (limit < speed) {
            float scale = limit / speed;
            m_velocity.d.v[0] *= scale;
            m_velocity.d.v[1] *= scale;
            m_velocity.d.v[2] *= scale;
        }
    }
}
inline void CThrownObject::PickImpactSound(ISceneNode* other, const SClsnContact* contact) {
    if (m_pendingSound == 0 && other->AsWorldObject()) {
        if (contact->m_tri && contact->m_tri->m_info.m_word.m_surface >= 0)
            m_pendingSound = CSurfaceType::GetSoundIndex(contact->m_tri->m_info.m_word.m_surface);
        else
            m_pendingSound = 1;
    }
}

CThrownObject::CThrownObject() {
    deleted = 0;
    markedForDestruction = 0;
}

CThrownObject::CThrownObject(CStaticMesh* mesh, int a, int b, int c, int d, int e, CStaticObject::MotionFrame* frames,
                             LevelFileContentsStruct_* definition)
    : CStaticObject(mesh, a, b, c, d, e, frames) {
    m_definition = definition;
    deleted = 0;
    markedForDestruction = 0;
    m_orientation.x = 0.0f;
    m_orientation.y = 0.0f;
    m_orientation.z = 0.0f;
    m_orientation.w = 1.0f;
}

CThrownObject::~CThrownObject() {
}

void CThrownObject::Init() {
    CStaticObject::Init();
    m_lifetime = TLT_RESOURCE_DATA(TLTStaticObjectResource, m_definition)->lifetime.value;
    recycled = TLT_RESOURCE_DATA(TLTStaticObjectResource, m_definition)->recycled.value != 0;
    m_lastVelocity.d.v[2] = 0.0f;
    m_lastVelocity.d.v[1] = 0.0f;
    m_lastVelocity.d.v[0] = 0.0f;
    m_step.d.v[2] = 0.0f;
    m_step.d.v[1] = 0.0f;
    m_step.d.v[0] = 0.0f;
    airborne = 1;
    onGround = 0;
    pushed = 0;
    deleted = 0;
    m_impactSound = 0;
    markedForDestruction = 0;
    m_drop = -1;
    MSHNode* root = m_mesh->m_mesh->nodes;
    CVector3 right = root->axis0;
    CVector3 front = root->axis1;
    CVector3 up = root->axis2;
    float a = right.Length();
    float b = front.Length();
    float c = up.Length();
    float radius = a > b ? a : b;
    radius = radius > c ? radius : c;
    CVolSphere* local = (CVolSphere*)AllocateSphereVolume();
    local->SetRadius(radius);
    local->SetCenter(m_mesh->m_mesh->nodes->center);
    SetLocalBoundingVolume((EVolumeType)3, (IVolume*)local);
    SetLocalBoundingVolume((EVolumeType)0, (IVolume*)local);
    CVolSphere* world = (CVolSphere*)AllocateSphereVolume();
    *world = *local;
    SetWorldBoundingVolume((EVolumeType)3, (IVolume*)world);
    SetWorldBoundingVolume((EVolumeType)0, (IVolume*)world);
    m_scriptObject.m_proximity[1] = 0;
    m_scriptObject.m_proximity[0] = 0;
    m_scriptObject.m_proximity[3] = 0;
    m_scriptObject.m_proximity[2] = 0;
    m_scriptObject.m_object = 0;
    m_scriptObject.m_sceneNode = this;
    m_pendingSound = 0;
}

void CThrownObject::CleanUp() {
    void* local = GetLocalBoundingVolume((EVolumeType)3);
    void* world;
    if (local)
        FreeSphereVolume(local);
    world = GetWorldBoundingVolume((EVolumeType)3);
    if (world && world != local)
        FreeSphereVolume(world);
    m_localVolume = 0;
    m_worldVolume = 0;
}

void CThrownObject::OnCollision(const CCollision& collision) {
    bool first = collision.m_first == this;
    ISceneNode* other;
    if (collision.m_first == this)
        other = collision.m_second;
    else
        other = collision.m_first;
    if (m_drop == -1) {
        if (!other->AsBullet()) {
            for (SClsnContact* contact = collision.m_contacts; contact; contact = contact->m_next) {
                CVector3 normal;
                if (first) {
                    normal.d.v[0] = -contact->m_normal.d.v[0];
                    normal.d.v[1] = -contact->m_normal.d.v[1];
                    normal.d.v[2] = -contact->m_normal.d.v[2];
                } else
                    normal = contact->m_normal;
                if (!(m_velocity.d.v[0] * normal.d.v[0] + m_velocity.d.v[1] * normal.d.v[1] + m_velocity.d.v[2] * normal.d.v[2] >= 0.0f)) {
                    m_push.d.v[0] += normal.d.v[0];
                    m_push.d.v[1] += normal.d.v[1];
                    m_push.d.v[2] += normal.d.v[2];
                    pushed = 1;
                }
                if (contact->m_normal.d.v[2] > 0.7f) {
                    onGround = 1;
                    PickImpactSound(other, contact);
                }
            }
        }
    } else if (m_drop != 0) {
        if (m_drop == 1 && (other->AsAnimObject() || other->AsPlayerObject())) {
            BSObjectTriggerEvent(GetScriptObject(), 231, other->GetScriptObject(), 0, false);
            g_scene.ExcludeCollision(*this, *other, -1);
        } else {
            for (SClsnContact* contact = collision.m_contacts; contact; contact = contact->m_next) {
                if (contact->m_normal.d.v[2] > 0.7f) {
                    onGround = 1;
                    if (m_drop != 2) {
                        BSObjectTriggerEvent(GetScriptObject(), 232, 0, 0, false);
                        m_drop = 2;
                    }
                    {
                        CVector3 zero;
                        zero.Set(0.0f, 0.0f, 0.0f);
                        m_velocity = zero;
                    }
                    PickImpactSound(other, contact);
                }
            }
        }
    }
}

void CThrownObject::ConstrainVelocity() {
    if (pushed) {
        CVector3 normal;
        CVector3 normalPart;
        CVector3 pos;
        float dot;
        float d;
        float tx, ty, tz;
        m_push.Unitize();
        normal = m_push;
        dot = m_velocity.Dot(normal);
        if (dot < 0.0f) {
            normal *= 2.0f * dot;
            m_velocity.d.v[0] -= normal.d.v[0];
            m_velocity.d.v[1] -= normal.d.v[1];
            m_velocity.d.v[2] -= normal.d.v[2];
        } else {
            pushed = 0;
            return;
        }
        d = m_push.Dot(m_velocity);
        normalPart.d.v[0] = d * m_push.d.v[0];
        normalPart.d.v[1] = d * m_push.d.v[1];
        normalPart.d.v[2] = d * m_push.d.v[2];
        tx = m_velocity.d.v[0] - normalPart.d.v[0];
        ty = m_velocity.d.v[1] - normalPart.d.v[1];
        tz = m_velocity.d.v[2] - normalPart.d.v[2];
        if (!m_impactSound || onGround)
            normalPart *= TLT_RESOURCE_DATA(TLTStaticObjectResource, m_definition)->restitution.value;
        if (normalPart.LengthSq() < 0.0001f) {
            normalPart.d.v[2] = 0.0f;
            normalPart.d.v[1] = 0.0f;
            normalPart.d.v[0] = 0.0f;
        }
        if (onGround) {
            float f = 1.0f - TLT_RESOURCE_DATA(TLTStaticObjectResource, m_definition)->friction.value;
            tx *= f;
            ty *= f;
            tz *= f;
        } else if (!m_impactSound) {
            float f = 1.0f - TLT_RESOURCE_DATA(TLTStaticObjectResource, m_definition)->friction.value;
            f *= f;
            f *= f;
            f *= f;
            tx *= f;
            ty *= f;
            tz *= f;
        }
        normalPart.d.v[0] += tx;
        normalPart.d.v[1] += ty;
        normalPart.d.v[2] += tz;
        m_velocity = normalPart;
        if (!onGround) {
            CVector3 row = PositionRow();
            CVector3 offset;
            float e = 2.0f * CONTACT_EPSILON;
            offset.d.v[0] = e * m_push.d.v[0];
            offset.d.v[1] = e * m_push.d.v[1];
            offset.d.v[2] = e * m_push.d.v[2];
            pos.d.v[0] = row.d.v[0] + offset.d.v[0];
            pos.d.v[1] = row.d.v[1] + offset.d.v[1];
            pos.d.v[2] = row.d.v[2] + offset.d.v[2];
            m_matrix.SetPos(pos);
        }
    }
}

void CThrownObject::Draw(CDrawContext& context) {
    CMatrix rotation;
    float minSpeed = TLT_RESOURCE_DATA(TLTStaticObjectResource, m_definition)->minRollSpeed.value;
    if (sqrtf(m_velocity.LengthSq()) > minSpeed) {
        CVector3 up;
        CVector3 axis;
        CVolSphere* sphere = (CVolSphere*)m_localVolume;
        float radius;
        CQuaternion turn;
        up.d.v[0] = 0.0f;
        up.d.v[1] = 0.0f;
        up.d.v[2] = 1.0f;
        axis.d.v[0] = up.d.v[1] * m_velocity.d.v[2] - up.d.v[2] * m_velocity.d.v[1];
        axis.d.v[1] = up.d.v[2] * m_velocity.d.v[0] - up.d.v[0] * m_velocity.d.v[2];
        axis.d.v[2] = up.d.v[0] * m_velocity.d.v[1] - up.d.v[1] * m_velocity.d.v[0];
        axis.Unitize();
        if (sphere)
            radius = sphere->GetRadius();
        else
            radius = 1.0f;
        rotation.BuildRot(axis, sqrtf(m_step.LengthSq()) / radius);
        turn.SetFromMatrix(rotation);
        m_orientation.Multiply(turn);
    }
    m_orientation.GetMatrix(rotation);
    rotation.Multiply(rotation, m_matrix);
    context.m_localToWorld = &rotation;
    if (m_mesh->IsLightingEnabled())
        CStaticMesh::SetLightVolume(m_lightVolumes.GetVolume());
    m_mesh->Draw(context, m_animFrame);
}

void CThrownObject::BeginUpdate(float dt) {
    m_lightVolumes.Update(dt);
    m_position = PositionRow();
    m_lastVelocity = m_velocity;
    ForceUpdateProximityTriggerStatus(&m_scriptObject, true);
    if (m_pendingSound > 0) {
        if (m_impactSound == 1)
            PlayImpactSound(m_pendingSound, 4, m_position, false);
        m_pendingSound = -1;
    }
    if (m_lifetime > 0.0f && m_drop) {
        m_lifetime -= (int)dt;
        if (m_lifetime < 0.0f)
            m_lifetime = 0.0f;
    }
}

void CThrownObject::AttemptUpdate(float dt) {
    if (!deleted) {
        CVector3 pos;
        CVector3 low;
        CVector3 high;
        CVector3 position;
        m_push.d.v[2] = 0.0f;
        m_push.d.v[1] = 0.0f;
        m_push.d.v[0] = 0.0f;
        if (airborne && m_drop)
            m_velocity.d.v[2] = -0.00545535097f * dt + m_lastVelocity.d.v[2];
        ClampVelocity();
        m_step.d.v[0] = dt * m_velocity.d.v[0];
        m_step.d.v[1] = dt * m_velocity.d.v[1];
        m_step.d.v[2] = dt * m_velocity.d.v[2];
        pos.d.v[0] = m_position.d.v[0] + m_step.d.v[0];
        pos.d.v[1] = m_position.d.v[1] + m_step.d.v[1];
        pos.d.v[2] = m_position.d.v[2] + m_step.d.v[2];
        m_matrix.SetPos(pos);
        if (m_worldVolume) {
            m_worldVolume->TransformedCopy(*m_localVolume, m_matrix);
            m_worldVolume->GetExtents(low, high);
            SetBounds(low, high);
        } else {
            GetPosition(position);
            SetBounds(position, position);
        }
    }
}

void CThrownObject::CommitUpdate() {
    if (!deleted) {
        if (m_lifetime > 0.0f) {
            if (m_worldVolume3 != m_worldVolume && m_worldVolume3 && m_localVolume)
                m_worldVolume3->TransformedCopy(*m_localVolume, m_matrix);
            ConstrainVelocity();
            SaveState();
            if (onGround)
                airborne = 0;
            else
                airborne = 1;
            onGround = 0;
            pushed = 0;
        } else {
            MarkForDestruction(0);
        }
    }
}

void CThrownObject::HandleBulletCollision(CBullet* bullet, const CCollision& collision) {
    if (bullet->AsProjectile() && m_drop == -1) {
        CVector3 impulse;
        SClsnContact* hit;
        bullet->GetVelocity(impulse);
        impulse *= TLT_RESOURCE_DATA(TLTStaticObjectResource, m_definition)->impulseScale.value;
        m_velocity += impulse;
        SetVelocity(m_velocity);
        hit = collision.m_contacts;
        if (m_impactSound == 1)
            PlayImpactSound(15, 1, hit->m_position, false);
    }
}

void CThrownObject::SetVelocity(CVector3& velocity) {
    m_velocity = velocity;
    if (m_collisionId != -1) {
        CVolSphere* sphere = (CVolSphere*)m_localVolume;
        float speed = sqrtf(m_velocity.d.v[0] * m_velocity.d.v[0] + m_velocity.d.v[1] * m_velocity.d.v[1] + m_velocity.d.v[2] * m_velocity.d.v[2]);
        float limit = 2.0f * sphere->GetRadius();
        if (limit < speed) {
            float scale = limit / speed;
            m_velocity.d.v[0] *= scale;
            m_velocity.d.v[1] *= scale;
            m_velocity.d.v[2] *= scale;
        }
    }
    m_lastVelocity = m_velocity;
}

void CThrownObject::MarkForDestruction(int when) {
    if (!markedForDestruction) {
        CStaticObject::MarkForDestruction(when);
        markedForDestruction = 1;
    }
}

void CThrownObject::Destroy() {
    markedForDestruction = 0;
    DeleteSpecialThrownObject(this);
}

/* ---- definitions ---- */
void CThrownObject::SetDeleted(bool deletedFlag) {
    deleted = deletedFlag;
}
