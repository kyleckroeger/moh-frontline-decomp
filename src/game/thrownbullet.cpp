// thrownbullet.cpp: CThrownBullet, the whole file, with its vtable and the RTTI records of its
// chain (IDestructible .. CThrownBullet): the weak copies of its inline Init, bounding volumes,
// collision switch, attached light, damage, cast and velocity; the light-volume forwards and
// SomebodyCaughtYou; CheckEnemies, ApplyForceTo, Halt, the bullet hit, the detonation time,
// Explode, the script bullet type, IsVisible and Draw; the collision id; CommitUpdate,
// CreateExplosionEffect, AttemptUpdate, BeginUpdate, ConstrainVelocity and Penetrate;
// OnCollision, Destroy, MarkForDestruction, Shutdown and Init (with its function-static power
// range); the subject callback SECB_NullifyPointer, the destructor, the constructor and the
// array operator new; and the multiplayer draw delay MP_THROWNBULLET_DRAW_DELAY.
//
// The names come from the mangled symbols; the class chain and the vtable from
// __RTTI__13CThrownBullet and __vt__13CThrownBullet (ISceneNode's and IMovingSceneNode's slots
// as the shared headers, CBullet's from +0x124 as __vt__7CBullet, IVolume's as __vt__9CVolFiber).
//
// Inferred, not in any mangled name: the data members (named by offset or role), the result
// types, the inline helpers (the subscription setter, the warning loop, the team test) and the
// views of the properties, the cheats, the AI doodad, the soldier's weapons, the draw context,
// the static objects, the particle system's slots and the collision. The vector, matrix,
// scene-node, moving-node and contact classes are the shared headers'. The unit is compiled
// -inline auto,deferred, which emits the functions in reverse source order, so they are
// written last to first.
#include "game/msl_sqrtf.h"

#include "game/CVector3.h"
#include "game/CMatrix.h"

class CCollision;
class CDrawContext;
class CBullet;
class CLight;
class CStaticObject;
class CHierObject;
class CWorldObject;
class CAnimObject;
class CSoldierObject;
class CPlayerObject;
class CPlayerWeaponObject;
class CAnimatedPlayerObject;
class CCollisionVolume;
class CAIDoodad;
class IMovingSceneNode;
class IVolume;
struct BSObject;

#include "game/ISceneNode.h"


struct BPDLightVolume;

#include "game/IMovingSceneNode.h"

#include "game/CScene.h"

class CThrownBullet;
class CProjectileBullet;
class CAIDoodad;
struct TriggerObject_struct;

extern CScene g_scene;
extern bool g_bInMultiplayerMode;
extern bool g_bIsRubberGrenadeCheatEnabled;
extern const float CONTACT_EPSILON;
extern "C" int rand();
void DebugMsg(const char*, ...);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void BSSendMessage(unsigned short, BSObject*, TriggerObject_struct*, BSObject*, void*);
unsigned short GetAzimuth(CVector3, const CPlayerObject*);
long long MathFunRandomI64(long long, long long);
void AEMS_SendEvent(void*);
void* DWI_alloc(const char*, int, int);

/* IVolume's virtuals in table order (__vt__9CVolFiber); its destructor and constructor are
   inline (weak in the original) */
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CCDBObject;
class CVolFiber;
class CAnimatedVolume;
class CWorldVolume;
class CLine3;
class CPlane;
class CTriangle;
class CCSGVolume;

#include "game/IVolume.h"

#include "game/CVolFiber.h"

#include "game/CLightVolumeManager.h"

#include "game/CLight.h"

#include "game/CParticleSystem.h"

#include "game/CDrawContext.h"

#include "game/CStaticMesh.h"
#include "game/CStaticObject.h"

extern CStaticObject* g_pStaticObjectGrenade;
extern CStaticObject* g_pStaticObjectStickGrenade;
extern CStaticObject* g_pStaticObjectKnife;
extern CStaticObject* g_pStaticObjectWrench;
extern CStaticObject* g_pStaticObjectBazooka;

#include "game/CAIStatus.h"

#include "game/CAIObject.h"

#include "game/CAIFilterObject.h"

#include "game/CAIDoodad.h"

#include "game/WeaponProperties.h"

#include "game/CSoldierObject.h"
#include "game/CWeapon.h"

/* a script game object: three words before its table pointer */
#include "game/BSGO_Basic.h"

extern BSGO_Basic* g_pGermanList;
void ForceUpdateProximityTriggerStatus(BSGO_Basic*, bool);

/* inferred: a vector built from its components, for the one place that assigns a constructed
   temporary (the vector view itself declares no constructors) */
struct CVector3Value : public CVector3 {
    CVector3Value(float x, float y, float z) { Set(x, y, z); }
};

inline float DotXYZ(float x, float y, float z, const CVector3& v) { return x * v.d.v[0] + y * v.d.v[1] + z * v.d.v[2]; }

/* the grenade warning's event block */
struct GrenadeWarningInfo {
    BSObject* m_firedBy;
    CThrownBullet* m_bullet;
    int m_count;
};

/* whether two AI teams are enemies */
inline bool AreEnemies(unsigned char team, unsigned char other) {
    switch (team) {
    case 1:
        switch (other) {
        case 0:
        case 1:
            return false;
        case 2:
            return true;
        }
        break;
    case 2:
        switch (other) {
        case 0:
        case 2:
            return false;
        case 1:
            return true;
        }
        break;
    case 0:
        switch (other) {
        case 0:
            return false;
        case 1:
        case 2:
            return true;
        }
        break;
    }
    return false;
}

#include "game/Cheats.h"

/* the thrown bullet's properties */
#include "game/BulletProperties.h"

/* a contact of the collision: normal first, chained at +44 */
#include "game/SClsnContact.h"

#include "game/CCollision.h"

#include "game/CExplosion.h"

class IObserver;
typedef void (*SubjectCallback)(IObserver&, ISubject**, ESubjectEvent);

class CPublisher {
public:
    static void CancelSubscription(IObserver&, ISubject**);
    static void AddSubscription(IObserver&, ISubject**, SubjectCallback);
};

static void SECB_NullifyPointer(IObserver&, ISubject**, ESubjectEvent);
void SECB_NullifyPointerOnMarked(IObserver&, ISubject**, ESubjectEvent);

// publisher.cpp has the out-of-line copy; here it is inlined.
template <class T> inline void IObserver::SetSubject(T** slot, T* subject, SubjectCallback callback) {
    if (subject != *slot) {
        if (slot)
            CPublisher::CancelSubscription(*this, (ISubject**)slot);
        *slot = subject;
        if (subject)
            CPublisher::AddSubscription(*this, (ISubject**)slot, callback);
    }
}

#include "game/CBulletFactory.h"

extern CBulletFactory* g_pBulletFactory;

#include "game/CThrownBullet.h"

float MP_THROWNBULLET_DRAW_DELAY = 2.0f;
void* CThrownBullet::operator new[](unsigned long size) {
    return DWI_alloc(0, size, 1024);
}

CThrownBullet::CThrownBullet() {
    m_kind = 2;
}

CThrownBullet::~CThrownBullet() {
}

static void SECB_NullifyPointer(IObserver& observer, ISubject** subject, ESubjectEvent) {
    if (*subject) {
        if (subject)
            CPublisher::CancelSubscription(observer, subject);
        *subject = 0;
    }
}

inline double fabs(double x) { return __fabs(x); }
#define RANDF ((float)rand() / 32767.0f)

void CThrownBullet::Init(EThrownBulletTypes type, ThrownBulletProperties_struct* properties, const CVector3& position,
                         const CVector3& direction, float speed, EClsnId clsnId, float power, ISceneNode* firedBy) {
    CBullet::Init();
    m_type = type;
    m_properties = properties;
    m_life = properties->fuse;
    m_position = position;
    m_collisionId = clsnId;
    m_resting = false;
    m_touched = false;
    m_exploding = false;
    m_flag04 = false;
    m_warned = false;
    m_halted = false;
    m_noExplosion = !properties->bounces;
    SetSubject(&m_light, (ISubject*)0, SECB_NullifyPointerOnMarked);
    m_effect = 0;
    m_impacts = 0;
    SetSubject((ISubject**)&m_firedBy, (ISubject*)firedBy, SECB_NullifyPointer);
    power *= 0.001953125f;
    static float maxPower = 1.0f;
    static float minPower = 0.1f;
    if (m_firedBy && m_firedBy->AsSoldierObject()) {
        switch (type) {
        case 0:
        case 1:
        case 2:
            power = 0.25f * maxPower;
            break;
        case 10:
            power = 0.5f * maxPower;
            break;
        default:
            power = maxPower * power;
            break;
        }
    } else {
        power = minPower + power * (maxPower - minPower);
    }
    m_velocity = direction;
    m_velocity.Unitize();
    m_velocity *= power * (speed * m_properties->weight);
    m_launchVelocity = m_velocity;
    m_tm.BuildTrans(position);
    CVector3 front = direction;
    CVector3 right;
    CVector3 up;
    front.Unitize();
    if (fabs(front.d.v[2]) < fabs(front.d.v[0])) {
        up.Set(0.0f, 0.0f, 1.0f);
        right.Cross(front, up);
        up.Cross(right, front);
    } else {
        if (front.d.v[1] < 0.0f)
            right.Set(-1.0f, 0.0f, 0.0f);
        else
            right.Set(1.0f, 0.0f, 0.0f);
        up.Cross(right, front);
        right.Cross(front, up);
    }
    m_tm.SetFront(front);
    m_tm.SetRight(right);
    m_tm.SetUp(up);
    g_scene.Add(*(ISceneNode*)this);
    CVector3 top;
    top.Set(0.0f, -m_velocity.Length(), 0.0f);
    CVector3 bottom;
    bottom.Set(0.0f, 0.0f, 0.0f);
    m_localVolume.Set(top, bottom);
    switch (m_type) {
    case 5:
        m_gravity = false;
        m_rotation.Set(0.0f, 0.0f, 0.0f);
        {
            float x, y, z;
            z = RANDF;
            y = RANDF;
            x = RANDF;
            m_rotationRate.Set(-1.3962634f * x, -1.3962634f * y, -1.3962634f * z);
        }
        break;
    case 4:
        m_rotation.Set(0.0f, 0.0f, 0.0f);
        m_rotationRate = CVector3Value(0.0f, 1.3962634f, 1.3962634f);
        break;
    case 3:
    case 6:
    case 9:
        m_rotation.Set(0.0f, 0.0f, 0.0f);
        {
            float x, y, z;
            z = RANDF;
            y = RANDF;
            x = RANDF;
            m_rotationRate.Set(-0.41887903f * x, -0.41887903f * y, -0.41887903f * z);
        }
        break;
    case 0:
    case 1:
    case 2:
    case 10: {
        m_gravity = false;
        m_rotation.Set(0.0f, 0.0f, 0.0f);
        m_rotationRate.Set(0.0f, 0.0f, 0.0f);
        CLight* light = CLight::Create(0xA2401755);
        if (light) {
            light->SetTMLocalToWorld(m_tm);
            SetSubject(&m_light, (ISubject*)light, SECB_NullifyPointerOnMarked);
        }
        m_effect = CParticleSystem::Create(0xA23FD6BD);
        if (m_effect) {
            CVector3 velocity;
            velocity.Set(60.0f * m_velocity.d.v[0], 60.0f * m_velocity.d.v[1], 60.0f * m_velocity.d.v[2]);
            m_effect->SetSystemInitialVelocity(velocity);
            m_effect->SetLocalToWorld(m_tm);
        }
        break;
    }
    case 8: {
        m_gravity = false;
        m_rotation.Set(0.0f, 0.0f, 0.0f);
        m_rotationRate.Set(0.0f, 0.0f, 0.0f);
        CLight* light = CLight::Create(0xA2401755);
        if (light) {
            light->SetTMLocalToWorld(m_tm);
            SetSubject(&m_light, (ISubject*)light, SECB_NullifyPointerOnMarked);
        }
        m_effect = CParticleSystem::Create(0xA23FD6BD);
        if (m_effect) {
            CVector3 velocity;
            velocity.Set(60.0f * m_velocity.d.v[0], 60.0f * m_velocity.d.v[1], 60.0f * m_velocity.d.v[2]);
            m_effect->SetSystemInitialVelocity(velocity);
            m_effect->SetLocalToWorld(m_tm);
        }
        break;
    }
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in Init.  Type %d\n", m_type);
        break;
    }
    m_rotationBase = m_rotation;
    m_scriptObject.m_proximity[1] = 0;
    m_scriptObject.m_proximity[0] = 0;
    m_scriptObject.m_proximity[3] = 0;
    m_scriptObject.m_proximity[2] = 0;
    m_scriptObject.m_object = 0;
    m_scriptObject.m_sceneNode = this;
    CSoldierObject* owner = m_firedBy ? m_firedBy->AsSoldierObject() : 0;
    if (owner) {
        for (BSGO_Basic* german = g_pGermanList; german; german = german->m_next) {
            if (german->GetSceneNode()->AsSoldierObject() == owner) {
                BSObjectTriggerEvent(german->m_object, 264, this, 0, true);
                break;
            }
        }
    }
    if (g_bIsRubberGrenadeCheatEnabled || g_cheats.m_keepGrenadeSpeed) {
        m_properties->friction = 0.0f;
        m_properties->bounce = 1.0f;
    }
}

void CThrownBullet::Shutdown() {
    CBullet::Shutdown();
    m_lightVolumes.Reset();
}

void CThrownBullet::MarkForDestruction(int flag) {
    ISubject::MarkForDestruction(flag);
    if (m_light) {
        m_light->MarkForDestruction(flag);
        if (m_light) {
            if (&m_light)
                CPublisher::CancelSubscription(*(IObserver*)this, &m_light);
            m_light = 0;
        }
    }
    if (m_effect) {
        m_effect->DeActivate();
        m_effect = 0;
    }
    m_halted = true;
    g_scene.Remove(*(ISceneNode*)this);
    m_collisionId = (EClsnId)-1;
}

void CThrownBullet::Destroy() {
    g_pBulletFactory->DestroyBullet(this);
}

void CThrownBullet::OnCollision(const CCollision& collision) {
    if (m_halted || m_exploding)
        return;
    switch (m_type) {
    case 5:
        m_gravity = true;
    case 3:
    case 4:
    case 9:
        m_normal.d.v[0] = m_normal.d.v[1] = m_normal.d.v[2] = 0.0f;
        for (SClsnContact* contact = collision.m_contacts; contact; contact = contact->m_next) {
            if (contact->m_normal.d.v[2] > 0.7f && contact->m_normal.d.v[0] * m_velocity.d.v[0] + contact->m_normal.d.v[1] * m_velocity.d.v[1] + contact->m_normal.d.v[2] * m_velocity.d.v[2] <= 0.0f)
                m_resting = true;
            m_normal.d.v[0] += contact->m_normal.d.v[0];
            m_normal.d.v[1] += contact->m_normal.d.v[1];
            m_normal.d.v[2] += contact->m_normal.d.v[2];
            m_touched = true;
        }
        break;
    case 0:
    case 1:
    case 2:
    case 8:
    case 10:
        for (SClsnContact* contact = collision.m_contacts; contact; contact = contact->m_next) {
            if (contact->m_normal.d.v[2] > 0.7f)
                m_resting = true;
            m_touched = true;
        }
        if (m_touched)
            m_exploding = !m_noExplosion;
        break;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in OnCollision.  Type %d\n", m_type);
        break;
    }
    if (m_touched) {
        ISceneNode* other = collision.m_first;
        if (other == (ISceneNode*)this)
            other = collision.m_second;
        other->HandleBulletCollision(this, collision);
    }
}

void CThrownBullet::Penetrate(const CCollision& collision) {
    const CVector3* normal = (const CVector3*)collision.m_contacts;
    CVector3 offset;
    GetForward(offset);
    float along = offset.Dot(*normal);
    if ((float)__fabs(along) > 1e-05f) {
        offset *= CONTACT_EPSILON / (float)__fabs(along);
    } else if (along > 0.0f) {
        offset.d.v[0] = CONTACT_EPSILON * normal->d.v[0];
        offset.d.v[1] = CONTACT_EPSILON * normal->d.v[1];
        offset.d.v[2] = CONTACT_EPSILON * normal->d.v[2];
    } else {
        offset.d.v[0] = -CONTACT_EPSILON * normal->d.v[0];
        offset.d.v[1] = -CONTACT_EPSILON * normal->d.v[1];
        offset.d.v[2] = -CONTACT_EPSILON * normal->d.v[2];
    }
    const CVector3& current = m_tm.GetPos();
    CVector3 position;
    position.d.v[0] = current.d.v[0] + offset.d.v[0];
    position.d.v[1] = current.d.v[1] + offset.d.v[1];
    position.d.v[2] = current.d.v[2] + offset.d.v[2];
    m_tm.SetPos(position);
    m_touched = 0;
    m_exploding = 0;
}

void CThrownBullet::ConstrainVelocity() {
    if (m_touched) {
        float speed;
        float along;
        float into;
        CVector3 normal;
        CVector3 normalPart;
        float tangentX;
        float tangentY;
        float tangentZ;
        float up;
        float steep;
        float keep;
        float newSpeed;
        float ratio;
        float push;
        CVector3 position;
        speed = 1.0f;
        if (g_cheats.m_keepGrenadeSpeed)
            speed = m_velocity.Length();
        m_normal.Unitize();
        normal = m_normal;
        along = m_velocity.Dot(normal);
        if (along > 0.0f) {
            m_normal.d.v[0] = -m_normal.d.v[0];
            m_normal.d.v[1] = -m_normal.d.v[1];
            m_normal.d.v[2] = -m_normal.d.v[2];
            normal = m_normal;
            along = m_velocity.Dot(normal);
        }
        normal *= 2.0f * along;
        m_velocity.d.v[0] -= normal.d.v[0];
        m_velocity.d.v[1] -= normal.d.v[1];
        m_velocity.d.v[2] -= normal.d.v[2];
        into = m_normal.d.v[0] * m_velocity.d.v[0] + m_normal.d.v[1] * m_velocity.d.v[1] + m_normal.d.v[2] * m_velocity.d.v[2];
        normalPart.d.v[0] = into * m_normal.d.v[0];
        normalPart.d.v[1] = into * m_normal.d.v[1];
        normalPart.d.v[2] = into * m_normal.d.v[2];
        tangentX = m_velocity.d.v[0] - normalPart.d.v[0];
        tangentY = m_velocity.d.v[1] - normalPart.d.v[1];
        tangentZ = m_velocity.d.v[2] - normalPart.d.v[2];
        normalPart.d.v[0] *= m_properties->bounce;
        normalPart.d.v[1] *= m_properties->bounce;
        normalPart.d.v[2] *= m_properties->bounce;
        if (normalPart.LengthSquared() < 0.0001f && m_resting) {
            normalPart.d.v[2] = 0.0f;
            normalPart.d.v[1] = 0.0f;
            normalPart.d.v[0] = 0.0f;
        }
        up = DotXYZ(0.0f, 0.0f, 1.0f, m_normal);
        if (up <= 0.0f)
            steep = 0.0f;
        else
            steep = up * (up * up);
        keep = 1.0f - steep * m_properties->friction;
        tangentX *= keep;
        tangentY *= keep;
        tangentZ *= keep;
        normalPart.d.v[0] += tangentX;
        normalPart.d.v[1] += tangentY;
        normalPart.d.v[2] += tangentZ;
        m_velocity = normalPart;
        if (g_cheats.m_keepGrenadeSpeed) {
            newSpeed = m_velocity.Length();
            if (newSpeed > 0.01 && speed > 0.01) {
                ratio = speed / newSpeed;
                m_velocity.d.v[0] *= ratio;
                m_velocity.d.v[1] *= ratio;
                m_velocity.d.v[2] *= ratio;
            }
        }
        CVector3 offset;
        if (m_resting) {
            offset.d.v[0] = CONTACT_EPSILON * m_normal.d.v[0];
            offset.d.v[1] = CONTACT_EPSILON * m_normal.d.v[1];
            offset.d.v[2] = CONTACT_EPSILON * m_normal.d.v[2];
        } else {
            push = 2.0f * CONTACT_EPSILON;
            offset.d.v[0] = push * m_normal.d.v[0];
            offset.d.v[1] = push * m_normal.d.v[1];
            offset.d.v[2] = push * m_normal.d.v[2];
        }
        const CVector3& current = m_tm.GetPos();
        position.d.v[0] = current.d.v[0] + offset.d.v[0];
        position.d.v[1] = current.d.v[1] + offset.d.v[1];
        position.d.v[2] = current.d.v[2] + offset.d.v[2];
        m_tm.SetPos(position);
    }
}

void CThrownBullet::BeginUpdate(float elapsed) {
    m_lightVolumes.Update(elapsed);
    CheckEnemies();
    m_position = m_tm.GetPos();
    switch (m_type) {
    case 0:
    case 1:
    case 2:
    case 8:
    case 10:
        break;
    case 3:
    case 4:
    case 5:
    case 9:
        if (!m_resting && m_velocity.Length() > CONTACT_EPSILON) {
            CVector3 front = m_velocity;
            front.Unitize();
            CVector3 right;
            GetRightward(right);
            CVector3 up;
            up.Cross(right, front);
            right.Cross(front, up);
            right.Unitize();
            up.Unitize();
            m_tm.SetFront(front);
            m_tm.SetRight(right);
            m_tm.SetUp(up);
        }
        break;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in BeginUpdate.  Type %d\n", m_type);
        break;
    }
    m_launchVelocity = m_velocity;
    m_rotationBase = m_rotation;
    ForceUpdateProximityTriggerStatus(&m_scriptObject, true);
    if (m_life > 0.0f) {
        m_life -= elapsed;
        if (m_life < 0.0f)
            m_life = 0.0f;
    }
    m_closest = 3.4028235e+38f;
}

void CThrownBullet::AttemptUpdate(float elapsed) {
    if (!m_halted) {
        m_closest = 3.4028235e+38f;
        m_velocity = m_launchVelocity;
        if (m_gravity)
            m_velocity.d.v[2] += -0.005455351f * elapsed;
        CVector3 step;
        step.d.v[0] = elapsed * m_velocity.d.v[0];
        step.d.v[1] = elapsed * m_velocity.d.v[1];
        step.d.v[2] = elapsed * m_velocity.d.v[2];
        float distance = step.Length();
        m_rotation.d.v[0] = distance * m_rotationRate.d.v[0];
        m_rotation.d.v[1] = distance * m_rotationRate.d.v[1];
        m_rotation.d.v[2] = distance * m_rotationRate.d.v[2];
        m_rotation.d.v[0] = m_rotation.d.v[0] + m_rotationBase.d.v[0];
        m_rotation.d.v[1] = m_rotation.d.v[1] + m_rotationBase.d.v[1];
        m_rotation.d.v[2] = m_rotation.d.v[2] + m_rotationBase.d.v[2];
        step.d.v[0] = step.d.v[0] + m_position.d.v[0];
        step.d.v[1] = step.d.v[1] + m_position.d.v[1];
        step.d.v[2] = step.d.v[2] + m_position.d.v[2];
        m_tm.SetPos(step);
        m_worldVolume.Set(m_position, step);
        CVector3 min;
        CVector3 max;
        m_worldVolume.GetExtents(min, max);
        m_extentMinX->value = min.d.v[0] - CONTACT_EPSILON;
        m_extentMinY->value = min.d.v[1] - CONTACT_EPSILON;
        m_extentMaxX->value = CONTACT_EPSILON + max.d.v[0];
        m_extentMaxY->value = CONTACT_EPSILON + max.d.v[1];
    }
}

void CreateExplosionEffect(const CMatrix& matrix, bool extra, bool alternative) {
    if (!alternative) {
        CParticleSystem* system = CParticleSystem::Create(0xFB394D09);
        if (system)
            system->SetLocalToWorld(matrix);
        system = CParticleSystem::Create(0x4F2B8179);
        if (system)
            system->SetLocalToWorld(matrix);
        system = CParticleSystem::Create(0x1CD6E4B5);
        if (system)
            system->SetLocalToWorld(matrix);
        if (extra) {
            system = CParticleSystem::Create(0x4822CD8F);
            if (system)
                system->SetLocalToWorld(matrix);
        }
        CLight* light = CLight::Create(0x9BCE1511);
        if (light) {
            CVector3 position = matrix.GetPos();
            position.d.v[2] += 0.5f;
            light->SetPosition(position);
        }
    } else {
        CParticleSystem* system = CParticleSystem::Create(0xABD02935);
        if (system)
            system->SetLocalToWorld(matrix);
        system = CParticleSystem::Create(0x6BD7A8DB);
        if (system)
            system->SetLocalToWorld(matrix);
        system = CParticleSystem::Create(0x28E4D6EF);
        if (system)
            system->SetLocalToWorld(matrix);
        system = CParticleSystem::Create(0xFF8E1F13);
        if (system)
            system->SetLocalToWorld(matrix);
        CLight* light = CLight::Create(0x9BCE1511);
        if (light) {
            CVector3 position = matrix.GetPos();
            position.d.v[2] += 0.5f;
            light->SetPosition(position);
        }
    }
}

void CThrownBullet::CommitUpdate() {
    if (m_halted)
        return;
    switch ((int)m_type) {
    case 3:
    case 4:
    case 5:
    case 9:
        if (m_life > 0.0f && (!m_exploding || m_noExplosion)) {
            ConstrainVelocity();
            m_position = m_tm.GetPos();
            m_launchVelocity = m_velocity;
            if ((int)m_type != 5)
                m_gravity = !m_resting;
            m_resting = 0;
            m_touched = 0;
        } else {
            if (!m_noExplosion) {
                CVector3 position = m_tm.GetRow(3);
                CExplosion explosion(g_scene, position, m_properties->explosionRadius, 1.0f, GetDamage(),
                                     GetScriptBulletType(), GetFiredBy(), false);
                CMatrix tm;
                tm.BuildTrans(position);
                CreateExplosionEffect(tm, m_resting, g_cheats.m_noMuzzleFlash);
                CPlayerObject* player;
                if (g_bInMultiplayerMode)
                    player = g_scene.FindClosestPlayer(position);
                else
                    player = g_scene.GetPlayer(0);
                CVector3 delta;
                ((ISceneNode*)player)->GetPosition(delta);
                delta.d.v[0] = delta.d.v[0] - position.d.v[0];
                delta.d.v[1] = delta.d.v[1] - position.d.v[1];
                delta.d.v[2] = delta.d.v[2] - position.d.v[2];
                int event[10];
                event[0] = 7;
                event[1] = 3;
                event[2] = MathFunRandomI64(16, 17);
                event[3] = MathFunRandomI64(3600, 4600);
                event[4] = GetAzimuth(position, player);
                event[5] = 256.0f * delta.Length();
                event[6] = 0;
                event[7] = 24999;
                event[8] = 0;
                event[9] = 32000;
                AEMS_SendEvent(event);
                BSSendMessage(180, GetScriptObject(), 0, 0, this);
            }
            MarkForDestruction(0);
        }
        break;
    case 0:
    case 1:
    case 2:
    case 8:
    case 10:
        if (m_life > 0.0f && (!m_exploding || m_noExplosion)) {
            ConstrainVelocity();
            m_position = m_tm.GetPos();
            m_launchVelocity = m_velocity;
        } else {
            CVector3 position = m_tm.GetRow(3);
            float speed = m_velocity.Length();
            if (speed > CONTACT_EPSILON) {
                float back = -0.05f / speed;
                float backX = back * m_velocity.d.v[0];
                float backY = back * m_velocity.d.v[1];
                float backZ = back * m_velocity.d.v[2];
                position.d.v[0] = position.d.v[0] + backX;
                position.d.v[1] = position.d.v[1] + backY;
                position.d.v[2] = position.d.v[2] + backZ;
            }
            CExplosion explosion(g_scene, position, m_properties->explosionRadius, 1.0f, GetDamage(),
                                 GetScriptBulletType(), GetFiredBy(), false);
            CMatrix tm;
            tm.BuildTrans(position);
            CreateExplosionEffect(tm, m_life > 0.0f, g_cheats.m_noMuzzleFlash);
            CPlayerObject* player = g_scene.GetPlayer(0);
            CVector3 delta;
            ((ISceneNode*)player)->GetPosition(delta);
            delta.d.v[0] = delta.d.v[0] - position.d.v[0];
            delta.d.v[1] = delta.d.v[1] - position.d.v[1];
            delta.d.v[2] = delta.d.v[2] - position.d.v[2];
            int event[10];
            event[0] = 7;
            event[1] = 3;
            event[2] = MathFunRandomI64(34, 35);
            event[3] = MathFunRandomI64(3600, 4600);
            event[4] = GetAzimuth(position, player);
            event[5] = 256.0f * delta.Length();
            event[6] = 0;
            event[7] = 24999;
            event[8] = 0;
            event[9] = 32000;
            AEMS_SendEvent(event);
            BSSendMessage(180, GetScriptObject(), 0, 0, this);
            MarkForDestruction(0);
        }
        break;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in CommitUpdate.  Type %d\n", m_type);
        break;
    }
    if (m_light) {
        CMatrix tm;
        GetTMLocalToWorld(tm);
        ((CLight*)m_light)->SetTMLocalToWorld(tm);
    }
}

EClsnId CThrownBullet::GetCollisionId() const {
    return (EClsnId)m_collisionId;
}

void CThrownBullet::Draw(CDrawContext& context) {
    if (g_bInMultiplayerMode && m_firedBy && m_firedBy->AsPlayerObject()) {
        if (m_life > (float)m_properties->fuse - MP_THROWNBULLET_DRAW_DELAY)
            return;
    }
    CStaticObject* object = 0;
    switch (m_type) {
    case 3:
        object = g_pStaticObjectGrenade;
        break;
    case 4:
        object = g_pStaticObjectStickGrenade;
        break;
    case 5:
        object = g_pStaticObjectKnife;
        break;
    case 9:
        object = g_pStaticObjectWrench;
        break;
    case 0:
    case 1:
    case 2:
    case 8:
    case 10:
        object = g_pStaticObjectBazooka;
        break;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in Draw.  Type %d\n", m_type);
        break;
    }
    if (object) {
        CMatrix world;
        CMatrix rotation;
        rotation.BuildRotX(m_rotation.d.v[0]);
        rotation.RotateY(m_rotation.d.v[1]);
        rotation.RotateZ(m_rotation.d.v[2]);
        world.Multiply(rotation, m_tm);
        CStaticMesh* mesh = object->m_mesh;
        if (mesh) {
            context.m_localToWorld = &world;
            if (mesh->IsLightingEnabled())
                CStaticMesh::SetLightVolume(GetLightVolume());
            mesh->Draw(context, 0);
        }
    }
}

bool CThrownBullet::IsVisible(CDrawContext& context) const {
    return m_worldVolume.TestVisibility(context);
}

EScriptBulletType CThrownBullet::GetScriptBulletType() const {
    switch (m_type) {
    case 3:
        return (EScriptBulletType)3;
    case 0:
    case 8:
    case 10:
        return (EScriptBulletType)21;
    case 1:
        return (EScriptBulletType)23;
    case 2:
        return (EScriptBulletType)22;
    case 4:
        return (EScriptBulletType)24;
    case 5:
        return (EScriptBulletType)24;
    case 9:
        return (EScriptBulletType)24;
    case 6:
        return (EScriptBulletType)26;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in GetScriptBulletType.  Type %d\n", m_type);
        return (EScriptBulletType)3;
    }
}

void CThrownBullet::Explode() {
    m_exploding = !m_noExplosion;
}

void CThrownBullet::SetDetonationTime(float time) {
    if (m_properties->bounces)
        m_life = time;
}

void CThrownBullet::HandleBulletCollision(CBullet* bullet, const CCollision&) {
    if (bullet->AsProjectile())
        m_exploding = !m_noExplosion;
}

void CThrownBullet::Halt() {
    m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
    m_launchVelocity.d.v[0] = m_launchVelocity.d.v[1] = m_launchVelocity.d.v[2] = 0.0f;
}

void CThrownBullet::ApplyForceTo(CVector3 force, float scale) {
    float strength = scale / 512.0f;
    m_velocity = force;
    m_velocity.Unitize();
    m_velocity *= m_properties->weight * strength;
    m_launchVelocity = m_velocity;
}

inline void WarnOthers(CThrownBullet* self, BSGO_Basic* best, GrenadeWarningInfo& info, CVector3& delta, CSoldierObject*& soldier, CAIObject*& target) {
    BSGO_Basic* other;
    CAIFilterObject* doodad;
    target = best->GetSceneNode()->GetAIDoodad()->m_filter->m_aiObject;
    for (other = g_pGermanList; other; other = other->m_next) {
        soldier = other->GetSceneNode()->AsSoldierObject();
        if (self->m_firedBy && soldier == self->m_firedBy->AsSoldierObject())
            continue;
        if (other == best)
            continue;
        doodad = soldier->GetAIDoodad()->m_filter;
        if (doodad->m_aiObject->m_status.GetVarValue((aistatus_var)0) <= 0)
            continue;
        soldier->GetPosition(delta);
        delta.d.v[0] = self->m_position.d.v[0] - delta.d.v[0];
        delta.d.v[1] = self->m_position.d.v[1] - delta.d.v[1];
        delta.d.v[2] = self->m_position.d.v[2] - delta.d.v[2];
        if (delta.d.v[0] * delta.d.v[0] + delta.d.v[1] * delta.d.v[1] < 36.0f) {
            BSObjectTriggerEvent(other->m_object, 174, &info, 0, true);
            if (!AreEnemies(target->m_team, doodad->m_aiObject->m_team))
                info.m_count++;
        }
    }
}

void CThrownBullet::CheckEnemies() {
    BSGO_Basic* node;
    CSoldierObject* soldier;
    float bestDistance;
    BSGO_Basic* best;
    int event;
    bestDistance = 0.0f;
    best = 0;
    event = -1;
    if (m_warned || m_type == 0 || (unsigned int)m_type - 1 <= 1 || (unsigned int)m_type - 5 <= 5 || m_type == 8)
        return;
    CVector3 delta;
    CVector3 direction;
    for (node = g_pGermanList; node; node = node->m_next) {
        soldier = node->GetSceneNode()->AsSoldierObject();
        if (m_firedBy && soldier == m_firedBy->AsSoldierObject())
            continue;
        if (soldier->GetAIDoodad()->m_filter->m_aiObject->m_status.GetVarValue((aistatus_var)0) <= 0)
            continue;
        soldier->GetPosition(delta);
        delta.d.v[0] = m_position.d.v[0] - delta.d.v[0];
        delta.d.v[1] = m_position.d.v[1] - delta.d.v[1];
        delta.d.v[2] = m_position.d.v[2] - delta.d.v[2];
        float speed = sqrtf(m_velocity.LengthSq());
        if (delta.d.v[2] > 1.3f && delta.d.v[2] < 1.9f) {
            soldier->GetForward(direction);
            float facing = direction.d.v[0] * delta.d.v[0] + direction.d.v[1] * delta.d.v[1] + direction.d.v[2] * delta.d.v[2];
            if (facing < 1.0f && facing > 0.0f) {
                float low = -0.1f;
                float high = 0.5f;
                CWeapon* weapon = soldier->m_weapons[soldier->m_currentWeapon];
                if (weapon && weapon->m_properties->hand) {
                    low = -0.3f;
                    high = 0.2f;
                }
                soldier->GetRightward(direction);
                float side = direction.d.v[0] * delta.d.v[0] + direction.d.v[1] * delta.d.v[1] + direction.d.v[2] * delta.d.v[2];
                if (side < high && side > low) {
                    m_warned = 1;
                    best = node;
                    event = 163;
                    break;
                }
            }
        } else if (delta.d.v[2] < 0.05f && speed < 0.05f) {
            float distance = delta.d.v[0] * delta.d.v[0] + delta.d.v[1] * delta.d.v[1];
            if (distance < 9.0f) {
                if (!best || distance < bestDistance) {
                    m_warned = 1;
                    bestDistance = distance;
                    best = node;
                    event = 172;
                }
            } else if (distance < 36.0f) {
                if (!best || distance < bestDistance) {
                    m_warned = 1;
                    bestDistance = distance;
                    best = node;
                    event = 173;
                }
            }
        }
    }
    if (best) {
        GrenadeWarningInfo info;
        if (m_firedBy)
            info.m_firedBy = m_firedBy->GetScriptObject();
        else
            info.m_firedBy = 0;
        info.m_bullet = this;
        info.m_count = 0;
        CAIObject* target;
        WarnOthers(this, best, info, delta, soldier, target);
        BSObjectTriggerEvent(best->m_object, (unsigned short)event, &info, 0, true);
    }
}

void CThrownBullet::SomebodyCaughtYou() {
    if (!m_exploding && !m_halted) {
        m_exploding = 0;
        m_noExplosion = 1;
        MarkForDestruction(0);
    }
}

void CThrownBullet::EnterLightVolume(BPDLightVolume* volume) {
    m_lightVolumes.AddVolume(volume);
}

void CThrownBullet::ExitLightVolume(BPDLightVolume* volume) {
    m_lightVolumes.RemoveVolume(volume);
}

/* ---- definitions ---- */
BPDLightVolume* CThrownBullet::GetLightVolume() {
    return m_lightVolumes.GetVolume();
}
