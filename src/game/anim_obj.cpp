// anim_obj.cpp: CAnimObject, the animated scene object, the whole file in one unit (it defines
// __vt__11CAnimObject and the RTTI records of CAnimObject and its bases). The functions are
// written last to first: the file is compiled with deferred inlining (FinishAnimationState
// inlines the later SetAnimationState; the original numbers the RTTI records before every
// function's exception records), which emits the definitions in reverse order.
//
// CAnimObject is the shared game/CAnimObject.h (decision (s): with its CAnimSkinned, the CAnimated
// family and CLightVolumeManager headers). The empty overrides, attach defaults and AsAnimObject
// are inline in the original (weak symbols, emitted for the table); the header only declares them
// and they are defined __declspec(weak) here, in the original's order. IsVisible's drawer is the
// world volume (IVolume's TransformedCopy and TestVisibility slots), the sphere SetCenter goes
// through the animated volume (a CVolSphere cast). CClsnInfo is a contact record (its normal and
// the other object's moving node), copied member by member. The CBullet functions emitted
// here are its weak defaults.
//
// Inferred, file-private views: the animation, light-volume, volume, collision, contact,
// draw-context, camera, shell and configuration classes declare only what these functions
// use (placeholders named by offset for the virtual slots in between). CLine3 has an inline
// destructor whose weak copy the linker took from another file. Two vector forms are file
// helpers: the constructor's three zero vectors store z first, and the collision normals are
// normalised with one divide per component.
extern "C" {
#include <math.h>
}

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/IMovingSceneNode.h"
#include "game/DwiContainers.h"
#include "game/CScene.h"

struct BSObject;
class CStaticObject;
class CThrownBullet {
public:
    void Explode();
};
class CProjectileBullet;
struct CharFrame_t;
class CObjLocationCollisionData;
class CObjLocationCollisionMap;
class CRenderList;
class CScreen;
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CCDBObject;
class CVolFiber;

extern CScene g_scene;
extern const float CONTACT_EPSILON;

void* BSEventGetEventMemoryBlock(unsigned int);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void PlayImpactSound(unsigned short, unsigned short, CVector3, bool);

#include "game/CShellMenu.h"

/* inferred: the configuration flag at +3 that stops animated objects drawing */
struct ConfigView {
    unsigned char unknown00[3];
    bool noAnimObjects;
    unsigned char unknown04[16];
};

extern ConfigView g_config;

#include "game/CCamera.h"

/* inferred: the draw context's transform pointer at +192 and camera at +212 */
#include "game/CDrawContext.h"

#include "game/CQuaternion.h"

#include "game/CLine3.h"

#include "game/IVolume.h"

#include "game/CVolFiber.h"

#include "game/CVolSphere.h"

#include "game/CSurfaceType.h"

struct SurfaceView {
    unsigned char unknown00[12];
    short m_type : 11;
};

/* inferred: a contact of a collision: its normal, position, body part or surface, and the
   next contact */
struct SClsnContact {
    CVector3 m_normal;
    CVector3 m_position;
    unsigned char unknown20[4];
    union {
        int m_part;
        SurfaceView* m_surface;
    };
    unsigned char unknown28[4];
    SClsnContact* m_next;
};

/* inferred: the collision's two objects, its time and its contact list */
#include "game/CCollision.h"

/* inferred: the bullet event block (24 bytes) passed with script event 43 */
#include "game/BS_STRUCT_HitByBulletInfo_struct.h"

#include "game/CBullet.h"

#include "game/CAnimObject.h"

/* inferred: the animated volume's flag at +32 */
#include "game/CAnimatedVolume.h"

#include "game/CCharacterShadow.h"

/* inferred: a node of the scene's extent lists, its value at +8 */
struct ExtentNodeView {
    unsigned char unknown00[8];
    float m_value;
};

// inferred: compound-copy multiply helper (keeps the product in its first operand's register)
inline float Mul(float a, float b) { float r = a; r *= b; return r; }

// inferred: a whole-vector copy as one 16-byte union (both doubles loaded, then stored), the
// form some assignments in this file have; the shared operator= stores each double after its load
union CVector3Words {
    double pair[2];
    float v[4];
};

inline void CopyWords(CVector3& to, const CVector3& from) {
    *(CVector3Words*)&to = *(const CVector3Words*)&from;
}

// inferred: the constructor's vector setter stores z first
inline void SetZYX(CVector3& v, float x, float y, float z) {
    v.d.v[2] = z;
    v.d.v[1] = y;
    v.d.v[0] = x;
}

// inferred: the collision normal is normalised with one divide per component
inline void NormalizeEach(CVector3& v) {
    float length = sqrtf(v.d.v[0] * v.d.v[0] + v.d.v[1] * v.d.v[1] + v.d.v[2] * v.d.v[2]);
    if (length != 0.0f) {
        v.d.v[0] *= 1.0f / length;
        v.d.v[1] *= 1.0f / length;
        v.d.v[2] *= 1.0f / length;
    }
}

void CAnimObject::InitClass(CRenderList*, CScreen*) {
    CAnimated::InitClass();
    CCharacterShadow::InitClass();
}

CAnimObject::CAnimObject() {
    m_volume = 0;
}

void CAnimObject::Init() {
    m_skinned.Init(this, 0, 0);
    data24 = 0;
    data28 = 0;
    data2c = 0;
    m_tm.Ident();
    SetZYX(m_velocity, 0.0f, 0.0f, 0.0f);
    SetZYX(m_lastPosition, 0.0f, 0.0f, 0.0f);
    SetZYX(m_animDelta, 0.0f, 0.0f, 0.0f);
    m_yaw = 0;
    for (int i = 0; i < 80; i++)
        m_matrices[i].Ident();
    m_localVolume3 = 0;
    m_localVolume = 0;
    m_worldVolume3 = 0;
    m_worldVolume = 0;
    m_collisionId = -1;
    m_collisions.reserve(m_collisionStorage, 128);
    m_script = 0;
    m_attached = 0;
    m_attachedToLocation = 0;
    m_useTranslation = 0;
    m_hasMoveTarget = 0;
    m_singleAnimEndsEvent = 1;
    m_finishPending = 0;
    m_keepZ = 1;
    m_detectGround = 1;
    m_falling = 0;
    m_forced = 0;
    m_onGround = 1;
    m_queued = 0;
    m_finishing = 0;
    m_flag2451 = 0;
    m_surfaceSound = 1;
    m_stopped = 0;
    m_value30d8 = 0.0f;
}

void CAnimObject::BindLocationCollision(CObjLocationCollisionData* data, CObjLocationCollisionMap* map) {
    if (m_volume)
        m_volume->Set(data, map);
}

CAnimObject::~CAnimObject() {
    if (m_volume) {
        delete m_volume;
        m_volume = 0;
    }
}

long CAnimObject::SetAnimationState(unsigned short state, float time, long value, void* data) {
    unsigned short next;
    long result = m_skinned.SetAnimationState(state, time, next, value, data);
    if (result == 0xf0f0f0f0) {
        QueueAnimationState(state, time, value, data);
        result = m_skinned.SetAnimationState(next, time, next, value, data);
    } else {
        m_queued = false;
    }
    m_finishPending = false;
    return result;
}

void CAnimObject::QueueAnimationState(unsigned short state, float time, long value, void* data) {
    m_queuedState = state;
    m_queuedTime = time;
    m_queuedValue = value;
    m_queuedData = data;
    m_queued = true;
}

bool CAnimObject::FinishAnimationState(long event, bool keep) {
    if (!m_singleAnimEndsEvent || !m_finishPending) {
        if (m_queued && !keep) {
            m_queued = false;
            m_finishing = true;
            SetAnimationState(m_queuedState, m_queuedTime, m_queuedValue, m_queuedData);
            m_singleAnimEndsEvent = true;
        } else {
            m_finishing = false;
            BSObjectTriggerEvent(m_script, event, 0, 0, false);
            if (!keep)
                m_finishPending = true;
        }
    }
    return false;
}

void CAnimObject::UpdateAnimation(float dt) {
    m_turn = 0.0f;
    m_noRotation = false;
    m_animDelta.d.v[0] = m_animDelta.d.v[1] = m_animDelta.d.v[2] = 0.0f;
    m_animScale = 1.0f;
    m_skinned.UpdateAnimation(dt);
    long rotation = 0;
    if (!m_noRotation && m_skinned.ExtractRotation(&rotation)) {
        float angle = 6.2831855f * (float)rotation / 16777216.0f;
        if (angle > 3.1415927f)
            angle -= 6.2831855f;
        else if (angle < -3.1415927f)
            angle += 6.2831855f;
        m_turn += angle;
    }
    CVector3 translation;
    bool translated = false;
    if (m_skinned.ExtractTranslation(&translation) && m_useTranslation)
        translated = true;
    float inv = 1.0f / dt;
    m_moved = false;
    if (!m_forced && !m_stopped) {
        if (translated) {
            m_velocity.d.v[0] = inv * (m_animScale * translation.d.v[0] + m_animDelta.d.v[0]);
            m_velocity.d.v[1] = inv * (m_animScale * translation.d.v[1] + m_animDelta.d.v[1]);
            if (!m_keepZ)
                m_velocity.d.v[2] = inv * translation.d.v[2];
            m_moved = true;
        } else {
            m_velocity.d.v[0] = 0.0f;
            m_velocity.d.v[1] = 0.0f;
            if (!m_keepZ)
                m_velocity.d.v[2] = 0.0f;
        }
    } else if (m_stopped) {
        m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
    }
    m_turn *= inv;
    if (m_volume)
        m_volume->m_valid = false;
}

void CAnimObject::SetMoveTarget(const CVector3& target) {
    CopyWords(m_moveTarget, target);
    m_hasMoveTarget = true;
}

void CAnimObject::SetNodeState(long node, long state) {
    m_skinned.SetGeomNodeState(node, state);
}

void CAnimObject::Draw(CDrawContext& context) {
    if (!g_config.noAnimObjects) {
        context.m_localToWorld = &m_tm;
        CVector3 min;
        CVector3 max;
        m_skinned.UpdateSkeletonMatrices(m_matrices, &min, &max);
        m_skinned.Draw(context);
        UpdateLocalBoundingVolume((EVolumeType)3, min, max);
    }
}

void CAnimObject::SetLocalBoundingVolume(EVolumeType type, IVolume* volume) {
    switch (type) {
    case 4:
        break;
    case 3:
        m_localVolume3 = volume;
        break;
    case 0:
        m_localVolume = volume;
        break;
    }
}

void CAnimObject::SetWorldBoundingVolume(EVolumeType type, IVolume* volume) {
    switch (type) {
    case 4:
        break;
    case 3:
        m_worldVolume3 = volume;
        break;
    case 0:
        m_worldVolume = volume;
        break;
    }
}

IVolume* CAnimObject::GetLocalBoundingVolume(EVolumeType type) const {
    switch (type) {
    case 3:
        return m_localVolume3;
    case 0:
    case 1:
    case 2:
        return m_localVolume;
    case 4:
        return 0;
    default:
        return 0;
    }
}

IVolume* CAnimObject::GetWorldBoundingVolume(EVolumeType type) const {
    switch (type) {
    case 3:
        return m_worldVolume3;
    case 0:
    case 1:
    case 2:
        return m_worldVolume;
    case 4:
        return 0;
    default:
        return 0;
    }
}

void CAnimObject::TriggerScriptEvent(int event, void* data, bool flag) {
    if (m_script)
        BSObjectTriggerEvent(m_script, event, data, 0, flag);
}

void CAnimObject::HandleBulletCollision(CBullet* bullet, const CCollision& collision) {
    SClsnContact* contact;
    CProjectileBullet* projectile = bullet->AsProjectile();
    CThrownBullet* thrown = bullet->AsThrown();
    if (projectile) {
        BS_STRUCT_HitByBulletInfo_struct* event = (BS_STRUCT_HitByBulletInfo_struct*)BSEventGetEventMemoryBlock(24);
        event->m_type = bullet->GetScriptBulletType();
        event->m_damage = (int)bullet->GetDamage();
        ISceneNode* shooter = bullet->GetFiredBy();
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
        contact = collision.m_contacts;
        event->m_part = contact->m_part;
        switch (event->m_part) {
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
            event->m_damage = (int)(0.5f * event->m_damage);
            break;
        case 0:
        case 1:
            event->m_damage = (int)(3.0f * event->m_damage);
            break;
        case 2:
        case 9:
        case 10:
        case 11:
        case 12:
            event->m_damage = (int)(1.0f * event->m_damage);
            break;
        }
        BSObjectTriggerEvent(m_script, 43, event, 0, false);
        if (shooter->AsPlayerObject()) {
            g_Shell.Set_hits(1, false);
            switch (event->m_part) {
            case 3:
            case 4:
            case 5:
                g_Shell.Set_shotLocation(1, (EShotLocations)1, false);
                break;
            case 6:
            case 7:
            case 8:
                g_Shell.Set_shotLocation(1, (EShotLocations)2, false);
                break;
            case 13:
            case 14:
            case 15:
                g_Shell.Set_shotLocation(1, (EShotLocations)4, false);
                break;
            case 16:
            case 17:
            case 18:
                g_Shell.Set_shotLocation(1, (EShotLocations)5, false);
                break;
            case 19:
            case 20:
                g_Shell.Set_shotLocation(1, (EShotLocations)6, false);
                break;
            case 0:
            case 1:
                g_Shell.Set_shotLocation(1, (EShotLocations)0, false);
                break;
            case 2:
            case 9:
            case 10:
            case 11:
            case 12:
                g_Shell.Set_shotLocation(1, (EShotLocations)3, false);
                break;
            }
        }
        PlayImpactSound(14, 1, contact->m_position, false);
    } else if (thrown) {
        thrown->Explode();
    }
}

float CAnimObject::DetectGround() {
    float ground = 0.0f;
    CCollision collision;
    int hit = 1;
    m_stopped = false;
    if (m_detectGround && (!m_forced || m_velocity.d.v[2] < 0.0f)) {
        IVolume* world = g_scene.m_world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 bottom = m_tm.GetPos();
        bottom.d.v[2] -= 0.05f;
        CLine3 line(CVector3(bottom.d.v[0], bottom.d.v[1], 1.0f + bottom.d.v[2]), bottom);
        CVolFiber fiber(line);
        hit = world->TestCollision(fiber, collision, true);
        if (hit == 1) {
            CLine3 up(CVector3(bottom.d.v[0], bottom.d.v[1], 100.0f + bottom.d.v[2]), CVector3(bottom.d.v[0], bottom.d.v[1], bottom.d.v[2] - 100.0f));
            CVolFiber fiber2(up);
            CCollision collision2;
            if (world->TestCollision(fiber2, collision2, true) == 1)
                m_stopped = true;
        }
    }
    if (m_stopped) {
        m_velocity.d.v[0] = 0.0f;
        m_velocity.d.v[1] = 0.0f;
        m_velocity.d.v[2] = 0.0f;
    } else if (hit != 1) {
        m_onGround = true;
        m_forced = false;
        ground = 0.99f - collision.m_scale;
        if (m_falling) {
            TriggerScriptEvent(133, 0, false);
            m_falling = false;
        }
        m_surfaceSound = 1;
        if (collision.m_contacts && collision.m_contacts->m_surface && collision.m_contacts->m_surface->m_type >= 0)
            m_surfaceSound = CSurfaceType::GetSoundIndex(collision.m_contacts->m_surface->m_type);
    }
    return ground;
}

void CAnimObject::BeginUpdate(float dt) {
    m_lightVolumes.Update(dt);
    m_lastPosition = m_tm.GetPos();
    m_lastYaw = m_yaw;
    CMatrix bone(m_matrices[1]);
    m_boneRotation.SetFromMatrix(bone);
    m_bonePosition = bone.GetPos();
    UpdateAnimation(dt);
    if (m_attached || m_stopped) {
        m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
    } else if (m_onGround && m_keepZ) {
        m_velocity.d.v[2] = 0.0f;
    } else if (m_keepZ) {
        m_velocity.d.v[2] += -0.005455351f * dt;
        float vz = m_velocity.d.v[2];
        if ((float)fabs(vz) > 1.5f) {
            if (vz > 0.0f)
                m_velocity.d.v[2] = 1.5f;
            else
                m_velocity.d.v[2] = -1.5f;
        }
        m_falling = true;
    }
    m_flag2450 = false;
}

void CAnimObject::AttemptUpdate(float dt) {
    CVector3 move;
    move.d.v[0] = dt * m_velocity.d.v[0];
    move.d.v[1] = dt * m_velocity.d.v[1];
    move.d.v[2] = dt * m_velocity.d.v[2];
    float turn = m_turn * dt;
    CMatrix bone(m_matrices[1]);
    CQuaternion rotation;
    rotation.SetFromMatrix(bone);
    CVector3 position = bone.pos;
    float pz = m_bonePosition.d.v[2];
    float py = m_bonePosition.d.v[1];
    float px = m_bonePosition.d.v[0];
    m_nextBonePosition.d.v[0] = px + dt * (position.d.v[0] - px);
    m_nextBonePosition.d.v[1] = py + dt * (position.d.v[1] - py);
    m_nextBonePosition.d.v[2] = pz + dt * (position.d.v[2] - pz);
    m_nextBoneRotation.Slerp(rotation, m_boneRotation, dt);
    m_nextBoneRotation.GetMatrix(bone);
    bone.SetPos(m_nextBonePosition);
    if (m_tm.pos.d.v[2] < -250.0f)
        BSObjectTriggerEvent(m_script, 45, 0, 0, false);
    if (!m_attached) {
        m_yaw = (m_lastYaw + ((long)(2670176.8f * turn) & 0xffffff)) & 0xffffff;
        m_tm.BuildRotZ(6.2831855f * (float)m_yaw / 16777216.0f);
        m_tm.SetPos(m_lastPosition);
        m_tm.Translate(move);
        m_skinned.SetRotation(m_yaw);
    } else if (m_attachedToLocation) {
        m_tm = m_fixedTM;
    }
    if (m_localVolume) {
        bone.Multiply(bone, m_tm);
        ((CVolSphere*)m_volume)->SetCenter(CVector3(0.0f, 0.0f, 0.0f));
        m_worldVolume->TransformedCopy(*m_localVolume, bone);
        CVector3 min;
        CVector3 max;
        m_worldVolume->GetExtents(min, max);
        ((ExtentNodeView*)m_extentMinX)->m_value = min.d.v[0] - CONTACT_EPSILON;
        ((ExtentNodeView*)m_extentMinY)->m_value = min.d.v[1] - CONTACT_EPSILON;
        ((ExtentNodeView*)m_extentMaxX)->m_value = CONTACT_EPSILON + max.d.v[0];
        ((ExtentNodeView*)m_extentMaxY)->m_value = CONTACT_EPSILON + max.d.v[1];
    } else {
        CVector3 p;
        GetPosition(p);
        ((ExtentNodeView*)m_extentMinX)->m_value = p.d.v[0] - CONTACT_EPSILON;
        ((ExtentNodeView*)m_extentMinY)->m_value = p.d.v[1] - CONTACT_EPSILON;
        ((ExtentNodeView*)m_extentMaxX)->m_value = CONTACT_EPSILON + p.d.v[0];
        ((ExtentNodeView*)m_extentMaxY)->m_value = CONTACT_EPSILON + p.d.v[1];
    }
    m_onGround = false;
    m_collisions.m_size = 0;
    m_flag2450 = false;
}

void CAnimObject::CommitUpdate() {
    ConstrainVelocity();
    m_lastPosition = m_tm.GetPos();
    m_lastYaw = m_yaw;
    CopyWords(m_bonePosition, m_nextBonePosition);
    m_boneRotation = m_nextBoneRotation;
    float ground = DetectGround();
    if (ground > 0.0f) {
        m_tm.Translate(CVector3(0.0f, 0.0f, ground));
        m_lastPosition = m_tm.GetPos();
    }
}

void CAnimObject::ConstrainVelocity() {
    if (m_collisions.m_size == 0 || m_flag2450)
        return;
    {
        CClsnInfo* it;
        CClsnInfo* begin;
        CClsnInfo* end;
        CClsnInfo* first;
        CClsnInfo* second;
        CVector3 bv;
        float best;
        float best2;
        float b;
        float a;
        float zero;
        m_flag2450 = true;
        best = 1.0f;
        best2 = best;
        zero = 0.0f;
        begin = m_collisions.m_data;
        end = m_collisions.m_data + m_collisions.m_size;
        first = end;
        second = end;
        CVector3 velocity = m_velocity;
        for (it = begin; it != end; ++it) {
            CVector3 normal = it->m_normal;
            CVector3 v = m_velocity;
            if (it->m_object)
                v -= it->m_object->GetWorldLinearVelocity();
            float d = v.d.v[0] * normal.d.v[0] + v.d.v[1] * normal.d.v[1] + v.d.v[2] * normal.d.v[2];
            if (d < zero && d < best) {
                best = d;
                first = it;
            }
        }
        bool found = first != end;
        if (found) {
            bv.Scale(first->m_normal, best);
            m_velocity.Sub(m_velocity, bv);
            for (it = begin; it != end; ++it) {
                if (it == first)
                    continue;
                CVector3 normal = it->m_normal;
                CVector3 v = m_velocity;
                if (it->m_object)
                    v -= it->m_object->GetWorldLinearVelocity();
                float d = v.d.v[0] * normal.d.v[0] + v.d.v[1] * normal.d.v[1] + v.d.v[2] * normal.d.v[2];
                if (d < -1e-6f && d < best2) {
                    best2 = d;
                    second = it;
                }
            }
            found = second != end;
        }
        if (found) {
            float det;
            float e;
            float bd;
            CVector3& n2 = second->m_normal;
            float py;
            float px;
            CVector3& n1 = first->m_normal;
            float dc;
            float d2;
            float inv;
            dc = best * (n1.d.v[0] * n2.d.v[0] + n1.d.v[1] * n2.d.v[1] + n1.d.v[2] * n2.d.v[2]);
            d2 = best2 + dc;
            px = d2 * n2.d.v[0];
            float pz;
            py = d2 * n2.d.v[1];
            pz = d2 * n2.d.v[2];
            e = px * n1.d.v[0] + py * n1.d.v[1] + pz * n1.d.v[2];
            bd = best * d2;
            det = bd - e * dc;
            bool solved;
            if ((float)fabs(det) < 1e-5f) {
                solved = false;
            } else {
                inv = 1.0f / det;
                b = inv * (d2 * best - e * d2);
                a = inv * (bd - dc * best);
                solved = true;
            }
            if (solved) {
                float ty;
                float sx;
                float sy;
                sx = Mul(b, bv.d.v[0]);
                float dx;
                float dz;
                sy = Mul(b, bv.d.v[1]);
                float ux;
                float tz;
                float tx;
                tx = Mul(px, a);
                ux = sx + tx;
                dx = Mul(ux, 1.05f);
                float uz;
                ty = Mul(py, a);
                float sz;
                float uy;
                m_velocity.d.v[0] = velocity.d.v[0] - dx;
                uy = sy + ty;
                float dy;
                dy = Mul(uy, 1.05f);
                sz = Mul(b, bv.d.v[2]);
                tz = Mul(pz, a);
                uz = sz + tz;
                dz = Mul(uz, 1.05f);
                m_velocity.d.v[1] = velocity.d.v[1] - dy;
                m_velocity.d.v[2] = velocity.d.v[2] - dz;
            }
            for (it = begin; found && it != end; ++it) {
                if (it == first || it == second)
                    continue;
                CVector3 normal = it->m_normal;
                if (m_velocity.d.v[0] * normal.d.v[0] + m_velocity.d.v[1] * normal.d.v[1] + m_velocity.d.v[2] * normal.d.v[2] < -1e-6f) {
                    m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
                    found = false;
                }
            }
        }
        if (sqrtf(m_velocity.d.v[0] * m_velocity.d.v[0] + m_velocity.d.v[1] * m_velocity.d.v[1] + m_velocity.d.v[2] * m_velocity.d.v[2]) > 0.5f)
            m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
    }
}

void CAnimObject::OnCollision(const CCollision& collision) {
    m_flag2450 = false;
    bool first = collision.m_first == this;
    ISceneNode* other = collision.m_first == this ? collision.m_second : collision.m_first;
    for (SClsnContact* contact = collision.m_contacts; contact; contact = contact->m_next) {
        CClsnInfo info;
        info.m_object = 0;
        if (m_flag2451) {
            int id = GetCollisionId();
            if ((id == 5 || id == 7) && (other->AsAnimObject() || other->AsPlayerObject()))
                info.m_object = other->AsMovingNode();
            else if (other->AsAnimObject())
                info.m_object = other->AsMovingNode();
        }
        if (first) {
            info.m_normal.d.v[0] = -contact->m_normal.d.v[0];
            info.m_normal.d.v[1] = -contact->m_normal.d.v[1];
            info.m_normal.d.v[2] = -contact->m_normal.d.v[2];
        } else {
            info.m_normal = contact->m_normal;
        }
        info.m_normal.d.v[2] = 0.0f;
        if (info.m_normal.d.v[0] * info.m_normal.d.v[0] + info.m_normal.d.v[1] * info.m_normal.d.v[1] + info.m_normal.d.v[2] * info.m_normal.d.v[2] > 0.001f) {
            NormalizeEach(info.m_normal);
            m_collisions.push_back(info);
        }
    }
}

void CAnimObject::Halt() {
    m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
    m_turn = 0.0f;
}

void CAnimObject::ApplyForceTo(CVector3 force, float strength) {
    strength *= 0.001953125f;
    CopyWords(m_velocity, force);
    NormalizeEach(m_velocity);
    m_velocity.d.v[0] *= strength;
    m_velocity.d.v[1] *= strength;
    m_velocity.d.v[2] *= strength;
    m_forced = true;
    m_onGround = false;
}

void CAnimObject::GetTMLocalToWorld(CMatrix& matrix) const {
    matrix = m_tm;
}

bool CAnimObject::IsVisible(CDrawContext& context) const {
    if (m_localVolume3)
        m_worldVolume3->TransformedCopy(*m_localVolume3, m_tm);
    if (m_worldVolume3)
        return m_worldVolume3->TestVisibility(context);
    CVector3 position;
    GetPosition(position);
    return context.m_camera->IsPointVisible(position, context);
}

bool CAnimObject::IsDrawEnabled() const {
    return true;
}

EClsnId CAnimObject::GetCollisionId() const {
    return (EClsnId)m_collisionId;
}

void CAnimObject::Reset() {
    m_tm.Ident();
    m_yaw = 0;
    m_onGround = false;
}

void CAnimObject::SetPosition(CVector3 position) {
    m_tm.SetPos(position);
}

void CAnimObject::Move(CVector3 delta) {
    m_tm.Translate(delta);
}

void CAnimObject::Yaw(float angle) {
    m_tm.RotateZ(angle);
    m_yaw = (m_yaw + (int)(2670176.75f * angle)) & 0xFFFFFF;
}

float CAnimObject::GetYaw() const {
    return 6.2831855f * m_yaw / 16777216.0f;
}

void CAnimObject::SetYaw(float yaw) {
    m_yaw = (int)(2670176.75f * yaw) & 0xFFFFFF;
    m_lastYaw = m_yaw;
}

void CAnimObject::Orthonormalize() {
    m_tm.Orthonormalize();
}

void CAnimObject::GetPosition(CVector3& v) const {
    v = GetPos();
}

void CAnimObject::GetRightward(CVector3& v) const {
    v = GetRight();
}

void CAnimObject::GetForward(CVector3& v) const {
    v = GetFwd();
}

void CAnimObject::GetUpward(CVector3& v) const {
    v = GetUp();
}

void CAnimObject::EnterLightVolume(BPDLightVolume* volume) {
    m_lightVolumes.AddVolume(volume);
}

void CAnimObject::ExitLightVolume(BPDLightVolume* volume) {
    m_lightVolumes.RemoveVolume(volume);
}

BPDLightVolume* CAnimObject::GetLightVolume() {
    return m_lightVolumes.GetVolume();
}

void CAnimObject::SetTMLocalToWorld(const CMatrix& matrix) {
    m_tm = matrix;
}

void CAnimObject::AttachToLocation(const CMatrix& location) {
    m_attached = true;
    m_attachedToLocation = true;
    m_fixedTM = location;
}

void CAnimObject::SetAttached(bool attached) {
    m_attached = attached;
    m_attachedToLocation = false;
}

void CAnimObject::MarkForDestruction(int flag) {
    // The ISubject and ISceneNode bases are at the start of the object.
    ISubject::MarkForDestruction(flag);
    g_scene.Remove(*this);
}

void CAnimObject::Destroy() {
}

__declspec(weak) void CAnimObject::SetBasis(CVector3, CVector3, CVector3) {
}

__declspec(weak) void CAnimObject::Roll(float) {
}

__declspec(weak) void CAnimObject::Pitch(float) {
}

__declspec(weak) void CAnimObject::Rotate(CVector3, float) {
}

__declspec(weak) void CAnimObject::Transform(const CMatrix&) {
}

__declspec(weak) void CAnimObject::PreTransform(const CMatrix&) {
}

__declspec(weak) void CAnimObject::DetachFloatingBone() {
}

__declspec(weak) void CAnimObject::AttachFloatingBone() {
}

__declspec(weak) bool CAnimObject::GetAttachPointMatrix(char*, CMatrix*) {
    return 0;
}

__declspec(weak) CStaticMesh* CAnimObject::DetachObject(char*) {
    return 0;
}

__declspec(weak) bool CAnimObject::AttachObject(CStaticObject*, char*, int) {
    return 0;
}

__declspec(weak) CAnimObject* CAnimObject::AsAnimObject() {
    return this;
}

__declspec(weak) const CAnimObject* CAnimObject::AsAnimObject() const {
    return this;
}

__declspec(weak) void CAnimObject::UpdateLocalBoundingVolume(EVolumeType, const CVector3&, const CVector3&) {
}
