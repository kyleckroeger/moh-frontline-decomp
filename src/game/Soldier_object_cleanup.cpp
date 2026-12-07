// A fragment of Soldier_object.cpp (0x800acfb8): CSoldierObject's
// UpdateAnimation (CAnimObject's, then the root motion of the "VisionCone"
// node turned into velocity, the head bone turned toward player 0's camera,
// held in front of the body and within 30 degrees of level when
// g_bConstraint is set, blended in over time; then the face state, head
// blends, blinking and jaw), SetFaceAnimationState (stores the face state at +17182 and flags it as set
// at +17180), RemoveWeapons (detaches the hand objects "lt_hand" and
// "rt_hand", removes each of the nine weapons from g_scene when it is in the
// scene and returns it to g_WeaponFactory, then the other weapon at +17548)
// and CleanUp (frees the animated volumes at +9092/+9100 and the box volumes
// at +9088/+9096, removes the weapons, frees the static object attached at
// the "head" node when it is of attachment type 1, and cleans up the AI
// doodad at +12512), the destructor (the character shadow, the four
// bounding spheres, the head morph and the AI doodad destroyed in reverse,
// then CAnimObject's), InitAI (initialises the AI doodad for this soldier)
// and Init (the soldier's state, volumes, aim matrix and defaults; see the
// function). The classes are the shared game/CSoldierObject.h (decision
// (s)): its table and weak copies are placed by the Soldier_object fragment
// (Destroy, declared first); this fragment's weak copy of CAnimObject's
// SetCollisionId links to the original's. The joint data view, the node
// search (FindBone) and the matrix's SetAxes and SetTranslation are inferred
// inline helpers (their by-value argument copies take the original's stack
// slots: an inline's temporaries are placed by inline depth). The rest of
// the file is not part of this unit.
#include "game/CVector3.h"
#include "game/CSoldierObject.h"
#include "game/CVolBox.h"
#include "game/CPlayerObject.h"
#include "game/CScene.h"

class ISceneNode;
class CWeapon;
class CStaticObject;
struct CharFrame_t;

float MathFunRandomReal(float, float);
void* AllocateAnimatedVolume();
void* AllocateBoxVolume();
extern "C" int rand();
extern "C" void* memset(void*, int, unsigned long);
extern "C" int stricmp(const char*, const char*);
void FreeAnimatedVolume(void*);
void FreeBoxVolume(void*);

/* inferred helpers: the matrix's axes and translation set through by-value copies */
inline void SetAxes(CMatrix& m, const CVector3& right, CVector3 front, CVector3 up) {
    m.SetRight(right);
    m.SetFront(front);
    m.SetUp(up);
}
inline void SetTranslation(CMatrix& m, const CVector3& p) { m.SetPos(p); }

extern CScene g_scene;
/* inferred: CVector3::Cross written out with right.x read once into a
   local after the x component (its load is then numbered as an inline
   local and coloured first, as in the original) */
static inline void UpCross(CVector3& up, const CVector3& right, const CVector3& dir) {
    up.d.v[0] = right.d.v[1] * dir.d.v[2] - right.d.v[2] * dir.d.v[1];
    float rx = right.d.v[0];
    up.d.v[1] = right.d.v[2] * dir.d.v[0] - rx * dir.d.v[2];
    up.d.v[2] = rx * dir.d.v[1] - right.d.v[1] * dir.d.v[0];
}



#include "game/CWeaponFactory.h"


#include "game/CStaticObjectFactory.h"


/* inferred: a joint's target (the address a skeleton joint holds); its parent's index at +2 of
   the info */
struct BoneInfoView {
    unsigned char unknown0[2];
    unsigned char m_parent;
};

struct BoneDataView {
    unsigned char unknown0[4];
    BoneInfoView* m_info;
};

/* inferred: the index of the named bone node, or -1 */
static inline unsigned int FindBone(const CharSkel_t* skeleton, const char* name) {
    for (unsigned int i = 0; i < skeleton->bonecount; i++) {
        if (stricmp(skeleton->bones[i].name, name) == 0)
            return i;
    }
    return (unsigned int)-1;
}

// Soldier_object.cpp's first .sdata item (a file static only this part reads; on).
static bool g_bConstraint = true;
/* inferred: the soldier's animated sphere volume, its owner at +1968 */
class CAnimatedSphereView {
public:
    unsigned char unknown000[1968];
    CAnimObject* m_owner;
};

#define X_ZERO CVector3(0.0f, 0.0f, 0.0f)

void CSoldierObject::UpdateAnimation(float dt) {
    CMatrix boneWorld;
    CAnimObject::UpdateAnimation(dt);
    if (m_headTrackPlayer || m_headTrackTarget > m_headTrackChanged || m_headTransState) {
        CharSkel_t* skeleton = m_skinned.m_skeleton;
        unsigned int node = FindBone(skeleton, "VisionCone");
        if (node != (unsigned int)-1) {
            if (m_headTransState) {
                CVector3 offset;
                CVector3 back;
                CVector3 velocity;
                CVector3 previous;
                previous = m_rootMotion;
                offset = m_matrices[skeleton->bones[node].boneIndex].GetPos();
                offset -= m_matrices[0].GetPos();
                offset.d.v[2] = 0.0f;
                m_tm.TransformVector(velocity, offset);
                m_rootMotion = velocity;
                if (m_headTransState == 1) {
                    velocity *= 1.0f / dt;
                    m_velocity += velocity;
                    if ((int)*(unsigned short*)m_skinned.m_weightList != 0) {
                        back.SetNegative(offset);
                        m_skinned.AdjustRootTrans(back);
                    }
                    m_headTransState = 2;
                } else if (m_headTransState == 2) {
                    velocity -= previous;
                    velocity *= 1.0f / dt;
                    m_velocity += velocity;
                    if ((int)*(unsigned short*)m_skinned.m_weightList != 0) {
                        back.SetNegative(offset);
                        m_skinned.AdjustRootTrans(back);
                    }
                } else if (m_headTransState == 3) {
                    velocity *= 1.0f / dt;
                    back.SetNegative(velocity);
                    m_velocity += back;
                    m_headTransState = 0;
                }
            }
            if (m_headTrackPlayer || m_headTrackTarget > m_headTrackChanged) {
                CMatrix result;
                CMatrix parent;
                float t = (float)m_headTrackChanged / (float)m_headTrackTarget;
                if (!m_headTrackPlayer)
                    t = 1.0f - t;
                int bone = skeleton->bones[node].boneIndex;
                int parentBone = GAME_FROM_ADDR32(BoneDataView, skeleton->joints[bone].offset)->m_info->m_parent;
                boneWorld.Multiply(m_matrices[bone], m_tm);
                CVector3 dir;
                CVector3 right;
                CVector3 up;
                g_scene.GetPlayer(0)->m_camera.GetPosition(dir);
                dir -= boneWorld.GetPos();
                dir.Normalize();
                parent.Multiply(m_matrices[parentBone], m_tm);
                parent.SetPos(X_ZERO);
                parent.Transpose();
                if (g_bConstraint) {
                    CMatrix body;
                    float scale = -1.0f;
                    body.Multiply(m_matrices[4], m_tm);
                    body.SetPos(X_ZERO);
                    CVector3 side;
                    CVector3 flat;
                    CVector3 front;
                    front = body.GetFront();
                    flat = dir;
                    flat.d.v[2] = 0.0f;
                    front.d.v[2] = 0.0f;
                    front.Normalize();
                    flat.Normalize();
                    /* the reflection of flat off the body's front: the dot product is
                       written out through a const reference (flat is reloaded for the
                       sum, as in the original) and front.x is kept in fx from the test */
                    const CVector3& cf = flat;
                    float fx;
                    if (cf.d.v[0] * (fx = front.d.v[0]) + cf.d.v[1] * front.d.v[1] + cf.d.v[2] * front.d.v[2] < 0.0f) {
                        flat += ((cf.d.v[0] * fx + cf.d.v[1] * front.d.v[1] + cf.d.v[2] * front.d.v[2]) * -2.0f) * CVector3(fx, front.d.v[1], front.d.v[2]);
                        scale = dir.d.v[0] * dir.d.v[0] + dir.d.v[1] * dir.d.v[1];
                    }
                    front = body.GetUp();
                    side = dir;
                    side.d.v[0] = 0.0f;
                    float e = front.Dot(side);
                    if (e > 0.8660254f) {
                        scale = 0.8660254f;
                        dir.d.v[2] = 0.5f;
                    } else if (e < -0.8660254f) {
                        scale = 0.8660254f;
                        dir.d.v[2] = -0.5f;
                    }
                    if (scale > -1.0f) {
                        dir.d.v[0] = scale * flat.d.v[0];
                        dir.d.v[1] = scale * flat.d.v[1];
                    }
                }
                up.d.v[0] = 0.0f;
                up.d.v[1] = 0.0f;
                up.d.v[2] = 1.0f;
                right.Cross(dir, up);
                right.Normalize();
                UpCross(up, right, dir);
                up.Normalize();
                result.Ident();
                result.SetRight(right);
                result.SetFront(dir);
                result.SetUp(up);
                result.Multiply(result, parent);
                float ax;
                float az;
                float ay;
                result.ToEulerXZY(ax, az, ay);
                short dx = (int)(2670176.8f * (ax - 0.34906584f)) >> 8;
                short dy = (int)(2670176.8f * az) >> 8;
                short dz = (int)(2670176.8f * ay) >> 8;
                short* angles = m_skinned.m_boneOffsets[bone];
                int x = angles[0];
                int y = angles[1];
                int z = angles[2];
                dx = dx - x;
                short sx = dx * t;
                angles[0] = sx + x;
                dy = dy - y;
                short sy = dy * t;
                angles[1] = sy + y;
                dz = dz - z;
                short sz = dz * t;
                angles[2] = sz + z;
                if (m_headTrackChanged < m_headTrackTarget)
                    m_headTrackChanged++;
            }
        }
    }
    if (m_faceStateSet) {
        m_faceStateSet = false;
        if (m_head.ValidState(m_faceState)) {
            unsigned short next;
            m_head.SetAnimationState(m_faceState, 1.0f, next, -1, 0);
        }
    }
    m_head.UpdateAnimation(dt);
    if (m_morphTarget != -1)
        m_head.SetBlendTargetWeight(m_morphTarget + 28, 1.0f);
    if (m_expression >= 0) {
        m_head.SetBlendTargetWeight(m_expression + 11, m_weight);
        if (m_nextExpression >= 0)
            m_head.SetBlendTargetWeight(m_nextExpression + 11, m_nextWeight);
        if (m_weight == 0.0f && m_nextExpression >= 0) {
            m_expression = m_nextExpression;
            m_weight = m_nextWeight;
            m_weightRate = 0.0f;
            m_weightMax = m_nextWeightMax;
            m_nextExpression = -1;
        }
        for (int i = 0; i < 2; i++) {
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
    float blink = 0.0f;
    if (m_blinkTimer >= m_blinkStart && m_blinkTimer <= m_blinkShut)
        blink = 1.0f;
    else if (m_blinkTimer > m_blinkShut && m_blinkTimer < m_blinkEnd)
        blink = 1.0f - (m_blinkTimer - m_blinkShut) / (m_blinkEnd - m_blinkShut);
    else if (m_blinkTimer < m_blinkStart)
        blink = m_blinkTimer / m_blinkStart;
    m_head.SetBlendTargetWeight(13, blink);
    if (m_jaw.m_value24 >= 0)
        m_head.SetBlendTargetWeight(m_jaw.m_value24, 0.0f);
    m_jaw.Update((int)dt);
    m_head.SetBlendTargetWeight(m_jaw.m_value28, m_jaw.m_value30);
}

int CSoldierObject::SetFaceAnimationState(unsigned short state, long) {
    m_faceState = state;
    m_faceStateSet = true;
    return 0;
}

void CSoldierObject::RemoveWeapons() {
    DetachObject("lt_hand");
    DetachObject("rt_hand");
    for (int i = 0; i < 9; i++) {
        if (m_weapons[i]) {
            if (g_scene.IsNodeInScene((ISceneNode*)m_weapons[i]))
                g_scene.Remove(*(ISceneNode*)m_weapons[i]);
            g_WeaponFactory.DestroyWeapon(m_weapons[i]);
            m_weapons[i] = 0;
        }
    }
    if (m_mmgWeapon) {
        g_WeaponFactory.DestroyWeapon(m_mmgWeapon);
        m_mmgWeapon = 0;
    }
}

void CSoldierObject::CleanUp() {
    if (m_localVolume)
        FreeAnimatedVolume(m_localVolume);
    if (m_worldVolume)
        FreeAnimatedVolume(m_worldVolume);
    if (m_localVolume3)
        FreeBoxVolume(m_localVolume3);
    if (m_worldVolume3)
        FreeBoxVolume(m_worldVolume3);
    RemoveWeapons();
    unsigned int head = FindBone(m_skinned.m_skeleton, "head");
    if (head != (unsigned int)-1 && m_attachTypes[head]) {
        switch (m_attachTypes[head]) {
        case 2:
            break;
        case 1:
            CStaticObjectFactory::DeallocateStaticObject((CStaticObject*)m_attachments[head]);
            break;
        }
    }
    m_doodad.CleanUp();
}

CSoldierObject::~CSoldierObject() {
}

void CSoldierObject::InitAI() {
    m_doodad.Init(this);
}

void CSoldierObject::Init() {
    m_floatingObject = 0;
    CAnimObject::Init();
    m_head.Init(this, 0, (CharFrame_t*)m_skinned.m_frame);
    m_morphTarget = -1;
    m_expression = m_nextExpression = -1;
    m_weight = m_nextWeight = 0.0f;
    m_weightMax = m_nextWeightMax = 0.0f;
    m_weightRate = m_nextWeightRate = 0.0f;
    SetMood((EMoodType)0);
    int roll = rand() % 100;
    if (roll < 25)
        m_mood = 13;
    else if (roll < 50)
        m_mood = 6;
    else if (roll < 75)
        m_mood = 7;
    else
        m_mood = 5;
    m_faceStateSet = false;
    SetCollisionId((EClsnId)2);
    m_currentWeapon = 0;
    memset(m_attachments, 0, sizeof(m_attachments));
    memset(m_attachTypes, 0, sizeof(m_attachTypes));
    memset(m_weapons, 0, sizeof(m_weapons));
    CVolSphere* sphere = (CVolSphere*)AllocateAnimatedVolume();
    sphere->SetRadius(1.2f);
    sphere->SetCenter(CVector3(0.0f, 0.0f, 0.9f));
    ((CAnimatedSphereView*)sphere)->m_owner = this;
    m_volume = (CAnimatedVolume*)sphere;
    m_localVolume = sphere;
    m_worldVolume = (IVolume*)AllocateAnimatedVolume();
    m_localVolume1.SetRadius(0.25f);
    m_localVolume1.SetCenter(CVector3(0.0f, 0.0f, 0.55f));
    m_localVolume2.SetRadius(1.0f);
    m_localVolume2.SetCenter(CVector3(0.0f, 0.0f, 0.9f));
    CVolBox* box = (CVolBox*)AllocateBoxVolume();
    box->SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    box->SetWidth(0.75f);
    box->SetHeight(1.6f);
    box->SetDepth(0.6f);
    box->SetCenter(CVector3(0.0f, 0.0f, 0.8f));
    m_localVolume3 = box;
    m_worldVolume3 = (IVolume*)AllocateBoxVolume();
    CVector3 right;
    CVector3 front;
    CVector3 up;
    GetRightward(right);
    GetForward(front);
    GetUpward(up);
    SetAxes(m_aimMatrix, right, front, up);
    CVector3 pos;
    GetPosition(pos);
    right *= m_aimOffset.d.v[0];
    front *= m_aimOffset.d.v[1];
    up *= m_aimOffset.d.v[2];
    pos += right;
    pos += front;
    pos += up;
    SetTranslation(m_aimMatrix, pos);
    m_floatingBoneAttached = false;
    m_emitterValid = 0;
    m_voice = -1;
    m_helmetValue = 1;
    m_helmetChance = 40;
    m_helmetDamageScale = 0.75f;
    m_fading = false;
    m_value43bc = 0.0f;
    m_shadow.m_owner = this;
    m_shadow.m_alpha = 1.0f;
    m_headTrackPlayer = 0;
    m_headTrackTarget = 0;
    m_headTrackChanged = 0;
    m_soundInfo.m_value1c = 1;
    m_soundInfo.m_value10 = 0.0f;
    m_soundInfo.m_vector.x = 0.0f;
    m_soundInfo.m_vector.y = 0.0f;
    m_soundInfo.m_vector.z = 0.0f;
    m_soundInfo.m_value0c = 0;
    m_soundInfo.m_value14 = 0;
    m_flag3160 = false;
    m_noExplosionPush = false;
    m_firingMMG = false;
    m_mmg = 0;
    m_mmgWeapon = g_WeaponFactory.CreateWeapon((EWeaponTypes)26, (ISceneNode*)this, 999);
    m_hitTimer = 0.0f;
    m_hitCount = 0;
    m_headTransState = false;
    m_rootMotion.d.v[0] = m_rootMotion.d.v[1] = m_rootMotion.d.v[2] = 0.0f;
}
