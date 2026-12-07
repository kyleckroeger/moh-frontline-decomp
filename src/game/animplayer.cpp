// animplayer.cpp: CAnimatedPlayer, the whole file, with its vtable and the RTTI records of its
// chain (IDestructible .. CAnimatedPlayer): the weak copies of its empty UpdateAI and its
// AsAnimatedPlayerObject casts; CommitUpdate, AttemptUpdate, BeginUpdate, the bounding
// volumes, the flocking parameters and UpdateAnimation; Draw and HandleBulletCollision; InitAI
// and Init; the destructor and the constructor.
//
// The names come from the mangled symbols; the class chain and the vtable from
// __RTTI__15CAnimatedPlayer and __vt__15CAnimatedPlayer (ISceneNode's and IMovingSceneNode's
// slots from the shared headers, CAnimObject's from +0x124 and CSoldierObject's InitAI at
// +0x148, as __vt__11CAnimObject and __vt__14CSoldierObject).
//
// CAnimObject and CSoldierObject are the shared game/CAnimObject.h and game/CSoldierObject.h
// (decision (s)); the weak copies of their inline members the table brings link to the
// original's. Inferred, not in any mangled name: CAnimatedPlayer's reset helpers (its own members
// start at +0x44b0 since its constructor sets only that word), the result types, and the views of
// the weapon, the animated sphere volume and the draw context; the extent nodes are
// ISceneNode's data words at +0x0c..+0x18. CVector3 is the shared header with the assignment
// through the double-pair union (both doublewords loaded before either is stored). The unit is
// compiled -inline auto,deferred, which emits the functions in reverse source order, so they
// are written last to first.
/* inferred: this file's CVector3 is the shared game/CVector3.h with the assignment through the
   double-pair union */
#include "game/msl_sqrtf.h"

#include "game/CVector3.h"











#include "game/CPlayerObject.h"
#include "game/CScene.h"

class CThrownBullet;
class CProjectileBullet;
class CStaticObject;
struct CharFrame_t;
#include "game/CSoldierObject.h"
enum EScriptBulletType {};

extern CScene g_scene;
extern bool g_bInMultiplayerMode;
extern const float CONTACT_EPSILON;
extern "C" void* memset(void*, int, unsigned long);
extern "C" int rand();
float MathFunRandomReal(float, float);
void BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void* AllocateBoxVolume();
void* AllocateAnimatedVolume();

/* inferred views */
#include "game/CQuaternion.h"


/* the volumes' virtual slots used here (TransformedCopy +0x10, GetExtents +0x48) */
#include "game/IVolume.h"


#include "game/CVolSphere.h"

/* inferred: the owner word of the animated volume the sphere is allocated as */
struct AnimatedVolumeView {
    unsigned char unknown000[1968];
    void* m_owner;
};

#include "game/CVolBox.h"










/* a node of the scene's extent lists, its value at +8 */
struct ExtentNodeView {
    unsigned char unknown00[8];
    float m_value;
};

class CWeapon {
public:
    unsigned char GetMuzzleFlashStatus();

    unsigned char unknown000[480];
    unsigned char m_flag1e0 : 1;
    unsigned char unknown1e0 : 7;
    unsigned char unknown1e1[167];
    float m_value288;
    unsigned char unknown28c[12];
    int m_type;
    unsigned char unknown29c[36];
    unsigned char unknown2c0a : 5;
    unsigned char muzzleFlash : 1;
    unsigned char unknown2c0b : 2;
};



/* the draw context's value at +0x114 */
class CDrawContext {
public:
    unsigned char unknown000[0x114];
    int m_value114;
};

/* a collision contact: normal and position */
#include "game/SClsnContact.h"


#include "game/CCollision.h"


/* the particle system: 28 bytes of members before its table pointer; SetLocalToWorld at +0x8c */
#include "game/CParticleSystem.h"


/* the bullet's slots used here (from +0x124 as __vt__7CBullet) */
#include "game/CBullet.h"






class CAnimatedPlayer : public CSoldierObject {
public:
    CAnimatedPlayer();
    virtual ~CAnimatedPlayer();
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float) {}
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    virtual CAnimatedPlayerObject* AsAnimatedPlayerObject() { return (CAnimatedPlayerObject*)this; }
    virtual const CAnimatedPlayerObject* AsAnimatedPlayerObject() const { return (const CAnimatedPlayerObject*)this; }
    virtual void Init();
    virtual void UpdateAnimation(float);
    virtual void UpdateLocalBoundingVolume(ISceneNode::EVolumeType, const CVector3&, const CVector3&);
    virtual void InitAI();

    void GetFlocoParams(float&, long&);
    void SetFlocoParams(float, long);
    void ResetState4498() {
        m_headTransState = false;
        m_rootMotion.x = m_rootMotion.y = m_rootMotion.z = 0.0f;
    }
    void ResetState() {
        m_floatingBoneAttached = false;
        m_emitterValid = false;
        m_voice = -1;
        m_value43a4 = 1;
        m_helmetChance = 40;
        m_helmetDamageScale = 0.75f;
        m_fading = false;
        m_value43bc = 0.0f;
        m_shadow.m_owner = this;
        m_shadow.m_alpha = 1.0f;
        m_headTrackPlayer = false;
        m_headTrackTarget = 0;
        m_headTrackChanged = 0;
        m_value315c = 1;
        m_value3150 = 0.0f;
        m_value3140 = 0.0f;
        m_value3144 = 0.0f;
        m_value3148 = 0.0f;
        m_value314c = 0;
        m_value3154 = 0;
        m_flag3160 = false;
        m_noExplosionPush = false;
        m_firingMMG = false;
        m_mmg = 0;
        m_mmgWeapon = 0;
        m_hitTimer = 0.0f;
        m_hitCount = 0;
        ResetState4498();
    }

    CPlayerObject* m_player;
    float m_flocoParam;
    long m_flocoCount;
};
CAnimatedPlayer::CAnimatedPlayer() {
    m_player = 0;
}

CAnimatedPlayer::~CAnimatedPlayer() {
}

void CAnimatedPlayer::Init() {
    CAnimObject::Init();
    memset(m_attachments, 0, sizeof(m_attachments));
    memset(m_attachTypes, 0, sizeof(m_attachTypes));
    memset(m_weapons, 0, sizeof(m_weapons));
    m_floatingObject = 0;
    m_head.Init((CAnimObject*)this, 0, (CharFrame_t*)m_skinned.m_frame);
    m_morphTarget = -1;
    m_nextExpression = -1;
    m_expression = -1;
    m_nextWeight = 0.0f;
    m_weight = 0.0f;
    m_nextWeightMax = 0.0f;
    m_weightMax = 0.0f;
    m_nextWeightRate = 0.0f;
    m_weightRate = 0.0f;
    int roll = rand() % 100;
    if (roll < 25)
        m_mood = 13;
    else if (roll < 50)
        m_mood = 6;
    else if (roll < 75)
        m_mood = 7;
    else
        m_mood = 5;
    if (g_bInMultiplayerMode)
        ((CSoldierObject*)this)->SetMood((EMoodType)2);
    else
        ((CSoldierObject*)this)->SetMood((EMoodType)0);
    m_faceStateSet = false;
    CVolSphere* sphere = (CVolSphere*)AllocateAnimatedVolume();
    sphere->SetRadius(1.2f);
    sphere->SetCenter(CVector3(0.0f, 0.0f, 0.0f));
    ((AnimatedVolumeView*)sphere)->m_owner = this;
    m_volume = (CAnimatedVolume*)sphere;
    m_localVolume = (IVolume*)sphere;
    m_worldVolume = (IVolume*)AllocateAnimatedVolume();
    CVolBox* box = (CVolBox*)AllocateBoxVolume();
    box->SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    box->SetWidth(0.75f);
    box->SetHeight(1.6f);
    box->SetDepth(0.6f);
    box->SetCenter(CVector3(0.0f, 0.0f, 0.8f));
    m_localVolume3 = (IVolume*)box;
    m_worldVolume3 = (IVolume*)AllocateBoxVolume();
    SetCollisionId((EClsnId)28);
    m_currentWeapon = 0;
    ResetState4498();
    ResetState();
    ResetState();
    m_flocoParam = 0.0f;
    m_flocoCount = 0;
}

void CAnimatedPlayer::InitAI() {
}

void CAnimatedPlayer::HandleBulletCollision(CBullet* bullet, const CCollision& collision) {
    if (m_player == (CPlayerObject*)bullet->GetFiredBy()) {
        g_scene.ExcludeCollision(*(ISceneNode*)this, *(ISceneNode*)bullet, 5);
        bullet->Penetrate(collision);
        return;
    }
    if (bullet->AsProjectile()) {
        SClsnContact* contact = collision.m_contacts;
        CParticleSystem* blood = CParticleSystem::Create(0x6da45fe8);
        if (blood) {
            CMatrix matrix;
            matrix.Ident();
            CVector3 right;
            CVector3 front;
            if ((float)__fabs(contact->m_normal.Dot(CVector3(1.0f, 0.0f, 0.0f))) <= 0.9999f) {
                front.Cross(contact->m_normal, CVector3(1.0f, 0.0f, 0.0f));
                front.Normalize();
                right.Cross(front, contact->m_normal);
                right.Normalize();
            } else {
                right.Cross(contact->m_normal, CVector3(0.0f, 0.0f, 1.0f));
                right.Normalize();
                front.Cross(contact->m_normal, right);
                front.Normalize();
            }
            matrix.SetRight(right);
            matrix.SetFront(front);
            matrix.SetUp(contact->m_normal);
            matrix.SetPos(contact->m_position);
            blood->SetLocalToWorld(matrix);
        }
    }
    m_player->HandleBulletCollision(bullet, collision);
}

void CAnimatedPlayer::Draw(CDrawContext& context) {
    if (context.m_value114 != m_player->m_viewport)
        CSoldierObject::Draw(context);
}

void CAnimatedPlayer::UpdateAnimation(float dt) {
    CMatrix unused;
    CAnimObject::UpdateAnimation(dt);
    m_value30d8 = m_player->m_pitch;
    if (m_faceStateSet) {
        m_faceStateSet = false;
        if (m_head.ValidState(m_faceState)) {
            unsigned short result;
            m_head.SetAnimationState(m_faceState, 1.0f, result, -1, 0);
        }
    }
    m_head.UpdateAnimation(dt);
    if (m_morphTarget != -1)
        m_head.SetBlendTargetWeight(m_morphTarget + 28, 1.0f);
    if (m_expression >= 0) {
        int i;
        m_head.SetBlendTargetWeight(m_expression + 11, m_weight);
        if (m_nextExpression >= 0)
            m_head.SetBlendTargetWeight(m_nextExpression + 11, m_nextWeight);
        if (0.0f == m_weight && m_nextExpression >= 0) {
            m_expression = m_nextExpression;
            m_weight = m_nextWeight;
            m_weightRate = 0.0f;
            m_weightMax = m_nextWeightMax;
            m_nextExpression = -1;
        }
        for (i = 0; i < 2; i++) {
            (&m_weight)[i] += (&m_weightRate)[i];
            if ((&m_weight)[i] < 0.0f) {
                (&m_weight)[i] = 0.0f;
                (&m_weightRate)[i] = 0.0f;
            } else if ((&m_weight)[i] > (&m_weightMax)[i]) {
                (&m_weight)[i] = (&m_weightMax)[i];
                (&m_weightRate)[i] = 0.0f;
            }
        }
    }
    m_blinkTimer -= dt / 59.94f;
    if (m_blinkTimer <= 0.0f) {
        m_blinkStart = m_blinkDelay;
        m_blinkShut = m_blinkStart + m_blinkClose;
        m_blinkEnd = m_blinkShut + m_blinkOpen;
        m_blinkTimer = m_blinkEnd + MathFunRandomReal(m_blinkMin, m_blinkMax);
    }
    float weight = 0.0f;
    if (m_blinkTimer >= m_blinkStart && m_blinkTimer <= m_blinkShut)
        weight = 1.0f;
    else if (m_blinkTimer > m_blinkShut && m_blinkTimer < m_blinkEnd)
        weight = 1.0f - (m_blinkTimer - m_blinkShut) / (m_blinkEnd - m_blinkShut);
    else if (m_blinkTimer < m_blinkStart)
        weight = m_blinkTimer / m_blinkStart;
    m_head.SetBlendTargetWeight(13, weight);
    if (m_jaw.m_value24 >= 0)
        m_head.SetBlendTargetWeight(m_jaw.m_value24, 0.0f);
    m_jaw.Update((int)dt);
    m_head.SetBlendTargetWeight(m_jaw.m_value28, m_jaw.m_value30);
}

void CAnimatedPlayer::SetFlocoParams(float param, long count) {
    m_flocoParam = param;
    m_flocoCount = count;
}

void CAnimatedPlayer::GetFlocoParams(float& param, long& count) {
    param = m_flocoParam;
    count = m_flocoCount;
}

IVolume* CAnimatedPlayer::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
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

IVolume* CAnimatedPlayer::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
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

void CAnimatedPlayer::UpdateLocalBoundingVolume(ISceneNode::EVolumeType type, const CVector3& min, const CVector3& max) {
    switch (type) {
    case 3:
        {
            CVolBox* box = (CVolBox*)m_localVolume3;
            box->SetCorners(min, max);
        }
        break;
    case 0:
        break;
    case 1:
        break;
    case 4:
        break;
    }
}

void CAnimatedPlayer::BeginUpdate(float dt) {
    m_lightVolumes.Update(dt);
    m_lastPosition = m_tm.GetPos();
    m_lastYaw = m_yaw;
    CMatrix bone(m_matrices[1]);
    m_boneRotation.SetFromMatrix(bone);
    m_bonePosition = bone.GetPos();
    UpdateAnimation(dt);
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
    m_flag2450 = false;
}

void CAnimatedPlayer::AttemptUpdate(float dt) {
    CVector3 move;
    move.x = dt * m_velocity.x;
    move.y = dt * m_velocity.y;
    move.z = dt * m_velocity.z;
    float turn = m_turn * dt;
    CMatrix bone(m_matrices[1]);
    CQuaternion rotation;
    rotation.SetFromMatrix(bone);
    CVector3 position = bone.pos;
    float pz = m_bonePosition.z;
    float py = m_bonePosition.y;
    float px = m_bonePosition.x;
    m_nextBonePosition.x = px + dt * (position.x - px);
    m_nextBonePosition.y = py + dt * (position.y - py);
    m_nextBonePosition.z = pz + dt * (position.z - pz);
    m_nextBoneRotation.Slerp(rotation, m_boneRotation, dt);
    m_nextBoneRotation.GetMatrix(bone);
    bone.SetPos(m_nextBonePosition);
    if (m_tm.pos.z < -250.0f)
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
        ((ExtentNodeView*)m_extentMinX)->m_value = min.x - CONTACT_EPSILON;
        ((ExtentNodeView*)m_extentMinY)->m_value = min.y - CONTACT_EPSILON;
        ((ExtentNodeView*)m_extentMaxX)->m_value = CONTACT_EPSILON + max.x;
        ((ExtentNodeView*)m_extentMaxY)->m_value = CONTACT_EPSILON + max.y;
    } else {
        CVector3 p;
        GetPosition(p);
        ((ExtentNodeView*)m_extentMinX)->m_value = p.x - CONTACT_EPSILON;
        ((ExtentNodeView*)m_extentMinY)->m_value = p.y - CONTACT_EPSILON;
        ((ExtentNodeView*)m_extentMaxX)->m_value = CONTACT_EPSILON + p.x;
        ((ExtentNodeView*)m_extentMaxY)->m_value = CONTACT_EPSILON + p.y;
    }
    m_onGround = false;
    m_collisions.m_size = 0;
    m_flag2450 = false;
    CWeapon* weapon = m_player->GetCurrentWeapon();
    if (m_player->m_dead) {
        m_weapons[m_currentWeapon]->muzzleFlash = 0;
        m_weapons[m_currentWeapon]->m_flag1e0 = 0;
    } else {
        m_weapons[m_currentWeapon]->muzzleFlash = weapon->GetMuzzleFlashStatus();
        if (weapon->m_value288 > 60.0f &&
            (m_weapons[m_currentWeapon]->m_type == 33 || m_weapons[m_currentWeapon]->m_type == 34))
            m_weapons[m_currentWeapon]->m_flag1e0 = 0;
        else
            m_weapons[m_currentWeapon]->m_flag1e0 = 1;
    }
}

/* ---- definitions ---- */
void CAnimatedPlayer::CommitUpdate() {
    ConstrainVelocity();
    CVector3 pos = m_tm.pos;
    m_lastPosition = pos;
    m_lastYaw = m_yaw;
    m_bonePosition = m_nextBonePosition;
    m_boneRotation = m_nextBoneRotation;
}
