// Soldier_object.cpp: CSoldierObject, a soldier (game/CSoldierObject.h).
// Init sets the soldier's state, volumes, aim matrix and defaults; CleanUp frees
// the volumes and weapons and an attached helmet object.
// UpdateAnimation runs CAnimObject's, turns the root motion of the "VisionCone"
// node into velocity, turns the head bone toward player 0's camera (held in
// front of the body and within 30 degrees of level, blended in over time), then
// updates the face state, expression blends, blinking and jaw.
// Draw binds the model's and head's textures; past half a fade it lowers both
// materials' alpha and, past three quarters, removes the weapons once. It draws
// the object and head, each skeleton node's attachment, the floating-bone object
// and the shadow. DrawMuzzleFlash places the weapon's flash object at the hand
// node, or, for the mounted gun, at its attach node 0xe6e804d5, with a random spin.
// OnCollision maps both collision ids of soldier and player pairs to classes and
// the class pair to a script event (188-190), pushes a player along the summed,
// flattened contact normals, and triggers 169 for world objects and 133 or 191
// for static or hierarchy objects (a contact facing up or not).
// HandleBulletCollision fills the script's hit block (type, damage, shooter,
// side, body part, hit count), scales the damage by body part (a half for limbs,
// 3 for the head, where the helmet may be knocked off and then scale it), fires
// script event 43, counts a player's hits in g_Shell, plays the impact sound and
// starts the blood particles; a thrown bullet explodes instead. EjectHelmet
// throws the helmet off and returns whether its type stops bullets.
// FireWeapon shoots from the bullet emitter's matrix, the direction held near
// the emitter's front (cosine 0.9848), or without an emitter from bone 15, held
// near the soldier's forward vector (0.766). FireMMG fires the mounted gun from
// its attach node toward the target, the aim turned from the gun's front by a
// slerp limited to 0.9848. AttachObject and AttachMesh attach a static object or
// a mesh at a named skeleton node, placed by the node's own matrix or by the
// inverse of the mesh's attach node with the given CRC; the floating-bone
// functions do the same for one free object. SetBulletEmitter finds the node and
// matrix the current weapon fires from.
//
// Compiled with deferred inlining and RTTI on, so the image holds the functions
// in the reverse of this order. AttachObject is the class's key function. The
// classes, functions and globals are named by the symbols. Inferred: the views
// below, the members, the event and collision tables' layout and the inline
// helpers. The weak copies defined here (CBullet::GetVelocity, the AI doodad
// accessor and the identity casts) lie where the original has them.
extern "C" {
double acos(double);
double sin(double);
int rand();
void* memset(void*, int, unsigned long);
int stricmp(const char*, const char*);
}

class CStaticObject;
class CAIDoodad;
class CTexture;
class CWeapon;
struct BPDLightVolume;
struct CharFrame_t;

#include "game/DwiHashMap.h"
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/IVolume.h"
#include "game/CVolBox.h"
#include "game/CSoldierObject.h"
#include "game/CPlayerObject.h"
#include "game/CBullet.h"
#include "game/CLight.h"
#include "game/StaticMeshFile.h"
#include "game/CharSkel.h"
#include "game/CStaticMesh.h"
#include "game/CStaticObject.h"
#include "game/CThrownObject.h"
#include "game/CStaticObjectFactory.h"
#include "game/CWeapon.h"
#include "game/CWeaponFactory.h"
#include "game/CDrawContext.h"
#include "game/CShellMenu.h"
#include "game/CRenderBin.h"
#include "game/CParticleSystem.h"
#include "game/SClsnContact.h"
#include "game/CCollision.h"
#include "game/BSGO_Basic.h"
#include "game/BSObject.h"
#include "game/TriggerObject_struct.h"
#include "game/BS_STRUCT_HitByBulletInfo_struct.h"
#include "game/CAIStatus.h"
#include "game/Cheats.h"
#include "game/CScene.h"

class CThrownBullet {
public:
    void Explode();
};

struct ConfigView {
    unsigned char unknown00[3];
    bool m_flag3;
    bool m_flag4;
    unsigned char unknown05[15];
};

/* inferred: the script object's chain to the soldier's data: the class
   record (name at +8) and the trigger's data (position at +16, kind at +53,
   helmet type at +72) */
struct SoldierClassView {
    unsigned char unknown00[8];
    char m_name[1];
};

struct SoldierDataView {
    unsigned char unknown00[16];
    float x;
    float y;
    float z;
    unsigned char unknown1c[25];
    unsigned char m_kind;
    unsigned char unknown36[18];
    int m_helmetType;
};

/* inferred: the AI object's status */
struct AIObjectView {
    unsigned char unknown000[436];
    CAIStatus m_status;
};

/* inferred: collision id to class, and class pair to script event */
struct CollisionClassView {
    int m_id;
    int m_class;
};

struct CollisionEventView {
    int m_class0;
    int m_class1;
    int m_event;
};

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

/* inferred: the soldier's animated sphere volume, its owner at +1968 */
class CAnimatedSphereView {
public:
    unsigned char unknown000[1968];
    CAnimObject* m_owner;
};

void DebugMsg(const char*, ...);
float MathFunRandomReal(float, float);
long long MathFunRandomI64(long long, long long);
void* AllocateAnimatedVolume();
void* AllocateBoxVolume();
void FreeAnimatedVolume(void*);
void FreeBoxVolume(void*);
void* BSEventGetEventMemoryBlock(unsigned int);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void PlayImpactSound(unsigned short, unsigned short, CVector3, bool);
CThrownObject* CreateSpecialThrownObject(TriggerObject_struct*, int, int);

extern ConfigView g_config;
extern CScene g_scene;

// Keeps a soldier's head in front of its body and within 30 degrees of level.
static bool g_bConstraint = true;

/* inferred: the index of the named bone node, or -1 */
static inline unsigned int FindBone(const CharSkel_t* skeleton, const char* name) {
    for (unsigned int i = 0; i < skeleton->bonecount; i++) {
        if (stricmp(skeleton->bones[i].name, name) == 0)
            return i;
    }
    return (unsigned int)-1;
}

CSoldierObject::CSoldierObject() {
}

/* inferred helpers: the matrix's axes and translation set through by-value copies */
inline void SetAxes(CMatrix& m, const CVector3& right, CVector3 front, CVector3 up) {
    m.SetRight(right);
    m.SetFront(front);
    m.SetUp(up);
}
inline void SetTranslation(CMatrix& m, const CVector3& p) { m.SetPos(p); }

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

void CSoldierObject::InitAI() {
    m_doodad.Init(this);
}

CSoldierObject::~CSoldierObject() {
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

int CSoldierObject::SetFaceAnimationState(unsigned short state, long) {
    m_faceState = state;
    m_faceStateSet = true;
    return 0;
}

/* inferred: CVector3::Cross written out with right.x read once into a
   local after the x component (its load is then numbered as an inline
   local and coloured first, as in the original) */
static inline void UpCross(CVector3& up, const CVector3& right, const CVector3& dir) {
    up.d.v[0] = right.d.v[1] * dir.d.v[2] - right.d.v[2] * dir.d.v[1];
    float rx = right.d.v[0];
    up.d.v[1] = right.d.v[2] * dir.d.v[0] - rx * dir.d.v[2];
    up.d.v[2] = rx * dir.d.v[1] - right.d.v[1] * dir.d.v[0];
}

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
                parent.SetPos(CVector3(0.0f, 0.0f, 0.0f));
                parent.Transpose();
                if (g_bConstraint) {
                    CMatrix body;
                    float scale = -1.0f;
                    body.Multiply(m_matrices[4], m_tm);
                    body.SetPos(CVector3(0.0f, 0.0f, 0.0f));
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

/* inferred: a material's alpha override (the animated mesh's flags and alpha) */
inline void SetAlphaOverride(CAnimated& a, int value) {
    a.m_flags = (a.m_flags & ~0x100) | 0x100;
    a.m_alpha = value;
}

inline void SetMeshLight(BPDLightVolume* v) { CStaticMesh::SetLightVolume(v); }
inline void DrawAnimObject(CSoldierObject* o, CDrawContext& c) { o->CAnimObject::Draw(c); }

/* inferred: the static-object attachment case */
inline void DrawAttached(CSoldierObject* self, CDrawContext& local, CMatrix& matrix, CharSkel_t* skeleton, unsigned int i) {
    matrix.Multiply(self->m_matrices[skeleton->bones[i].boneIndex], self->m_tm);
    matrix.Multiply(self->m_handMatrices[i], matrix);
    CStaticObject* object = (CStaticObject*)self->m_attachments[i];
    object->SetTMLocalToWorld(matrix);
    CStaticMesh* mesh = ((CStaticObject*)self->m_attachments[i])->m_mesh;
    if (mesh->IsLightingEnabled())
        SetMeshLight(local.m_lightVolume);
    local.m_localToWorld = &matrix;
    if (((CStaticObject*)self->m_attachments[i])->IsDrawEnabled())
        mesh->Draw(local, 0);
    CStaticObject* weapon = (CStaticObject*)self->m_weapons[self->m_currentWeapon];
    if (weapon && mesh == weapon->m_mesh)
        self->DrawMuzzleFlash(local, (CWeapon*)weapon, false);
}

void CSoldierObject::Draw(CDrawContext& context) {
    CDrawContext local = context;
    if (g_config.m_flag3 || g_config.m_flag4)
        return;
    m_skinned.BindTexture(m_modelTexture, m_modelTextureFlag);
    m_head.BindTexture(m_headTexture, -1);
    if (m_fading && m_fadeTime > 0.5f * m_fadeDuration) {
        if (!m_weaponsRemoved && m_fadeTime > 0.75f * m_fadeDuration) {
            m_weaponsRemoved = true;
            RemoveWeapons();
        }
        float t = (m_fadeTime - 0.5f * m_fadeDuration) / (0.5f * m_fadeDuration);
        if (t >= 1.0f)
            t = 1.0f;
        float alpha = 1.0f - t;
        int value = 128.0f * alpha;
        SetAlphaOverride(m_skinned, value);
        SetAlphaOverride(m_head, value);
        m_shadow.m_alpha = alpha;
    }
    if (g_cheats.m_invisibleSoldiers) {
        SetAlphaOverride(m_skinned, 0);
        SetAlphaOverride(m_head, 0);
    }
    DrawAnimObject(this, local);
    m_head.Draw(local);
    CharSkel_t* skeleton = GetSkeleton();
    CMatrix matrix;
    for (unsigned int i = 0; i < skeleton->bonecount; i++) {
        if (m_attachTypes[i])
        switch (m_attachTypes[i]) {
        case 1:
            DrawAttached(this, local, matrix, skeleton, i);
            break;
        case 2:
            matrix.Multiply(m_matrices[skeleton->bones[i].boneIndex], m_tm);
            matrix.Multiply(m_handMatrices[i], matrix);
            local.m_localToWorld = &matrix;
            if (((CStaticMesh*)m_attachments[i])->IsLightingEnabled())
                SetMeshLight(local.m_lightVolume);
            ((CStaticMesh*)m_attachments[i])->Draw(local, 0);
            break;
        }
    }
    if (m_floatingBoneAttached && m_floatingObject) {
        CMatrix floating;
        floating = m_tm;
        floating.PreTranslate(m_skinned.m_headOffset);
        floating.RotateZ(-m_skinned.m_headAngleZ);
        floating.RotateY(-m_skinned.m_headAngleY);
        floating.RotateX(-m_skinned.m_headAngleX);
        floating.Multiply(m_floatingMatrix, floating);
        m_floatingObject->SetTMLocalToWorld(floating);
        if (m_firingMMG)
            DrawMuzzleFlash(local, m_mmgWeapon, true);
    }
    m_firingMMG = false;
    m_mmg = 0;
    m_shadow.Draw(context);
}

void CSoldierObject::DrawMuzzleFlash(CDrawContext& context, CWeapon* weapon, bool force) {
    CDrawContext flashContext(context);
    CStaticObject* flash = weapon->m_muzzleFlash;
    if (!flash)
        return;
    if (!weapon->GetMuzzleFlashStatus() && !force)
        return;
    float angle = MathFunRandomReal(0.0f, 6.28f);
    if (((int)weapon->m_flashTime & 3) && !force)
        return;
    CMatrix matrix;
    if (!force) {
        CMatrix bone = m_matrices[GetSkeleton()->bones[m_emitterIndex].boneIndex];
        matrix.Multiply(bone, m_tm);
        CMatrix hand = m_handMatrices[m_emitterIndex];
        matrix.Multiply(hand, matrix);
        CMatrix rotation = m_emitterMatrix;
        rotation.RotateY(angle);
        matrix.Multiply(rotation, matrix);
    } else {
        StaticMesh* list = m_mmg->m_mesh->m_mesh;
        int count = list->attachNodeCount;
        MSHAttachNode* point = list->attachNodes;
        matrix = m_mmg->m_matrix;
        for (int i = 0; i < count; i++, point++) {
            if (point->m_crc == 0xe6e804d5) {
                matrix.Multiply(point->m_matrix, matrix);
                break;
            }
        }
        matrix.RotateY(angle);
    }
    flash->SetTMLocalToWorld(matrix);
    flash->Draw(flashContext);
}

void CSoldierObject::BeginUpdate(float dt) {
    float seconds = dt / 60.0f;
    CAnimObject::BeginUpdate(dt);
    m_doodad.PreUpdate();
    if (m_weapons[m_currentWeapon]) {
        m_weapons[m_currentWeapon]->Update(dt, false);
        m_mmgWeapon->Update(dt, false);
    }
    if (m_fading) {
        m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
        m_fadeTime += seconds;
    }
    if (m_hitTimer > 0.0f) {
        m_hitTimer -= seconds;
    } else if (m_hitTimer < 0.0f) {
        m_hitTimer = 0.0f;
        m_hitCount = 0;
    }
}

void CSoldierObject::UpdateAI(float dt) {
    CVector3 right;
    right = m_aimMatrix.GetRight();
    CVector3 front;
    front = m_aimMatrix.GetFront();
    CVector3 up;
    up = m_aimMatrix.GetUp();
    CVector3 pos;
    GetPosition(pos);
    right *= m_aimOffset.d.v[0];
    front *= m_aimOffset.d.v[1];
    up *= m_aimOffset.d.v[2];
    pos += right;
    pos += front;
    pos += up;
    m_aimMatrix.SetPos(pos);
    m_doodad.Update(dt);
}

void CSoldierObject::AttemptUpdate(float dt) {
    CAnimObject::AttemptUpdate(dt);
    CSoldierObject::GetWorldBoundingVolume((EVolumeType)1)->TransformedCopy(*CSoldierObject::GetLocalBoundingVolume((EVolumeType)1), m_tm);
    CSoldierObject::GetWorldBoundingVolume((EVolumeType)2)->TransformedCopy(*CSoldierObject::GetLocalBoundingVolume((EVolumeType)2), m_tm);
}

void CSoldierObject::CommitUpdate() {
    CAnimObject::CommitUpdate();
}

void CSoldierObject::UpdateLocalBoundingVolume(ISceneNode::EVolumeType type, const CVector3& min, const CVector3& max) {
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

IVolume* CSoldierObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return m_localVolume3;
    case 0:
        return m_localVolume;
    case 1:
        return (IVolume*)&m_localVolume1;
    case 2:
        return (IVolume*)&m_localVolume2;
    case 4:
        return 0;
    }
    return 0;
}

IVolume* CSoldierObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return m_worldVolume3;
    case 0:
        return m_worldVolume;
    case 1:
        return (IVolume*)&m_worldVolume1;
    case 2:
        return (IVolume*)&m_worldVolume2;
    case 4:
        return 0;
    }
    return 0;
}

static inline void FindClasses(CollisionClassView* classes, int id, int otherId, int& myClass, int& otherClass) {
    int mine = -1;
    int theirs = -1;
    for (int i = 0; i < 7; i++) {
        if (id == classes[i].m_id)
            mine = classes[i].m_class;
        if (otherId == classes[i].m_id)
            theirs = classes[i].m_class;
    }
    myClass = mine;
    otherClass = theirs;
}
void CSoldierObject::OnCollision(const CCollision& collision) {
    CAnimObject::OnCollision(collision);
    ISceneNode* other = collision.m_first == this ? collision.m_second : collision.m_first;
    if (other->AsSoldierObject() || other->AsPlayerObject()) {
        int id = GetCollisionId();
        int otherId = other->GetCollisionId();
        CollisionClassView classes[7] = {{2, 0}, {13, 0}, {1, 1}, {5, 1}, {7, 2}, {25, 2}, {-1, 2}};
        int otherClass;
        int myClass;
        FindClasses(classes, id, otherId, myClass, otherClass);
        CollisionEventView events[9] = {{0, 0, 189}, {0, 1, 188}, {0, 2, 190}, {1, 0, 188}, {1, 1, 189},
                                        {1, 2, 190}, {2, 0, 190}, {2, 1, 190}, {2, 2, 190}};
        int event = -1;
        for (int j = 0; j < 9; j++) {
            if (myClass == events[j].m_class0 && otherClass == events[j].m_class1) {
                event = events[j].m_event;
                break;
            }
        }
        if (!other->AsPlayerObject())
            BSObjectTriggerEvent(m_script, event, other->GetScriptObject(), 0, true);
        ISceneNode* player = other->AsPlayerObject();
        if (player) {
            if (((AIObjectView*)player->GetAIDoodad()->m_filter->m_aiObject)->m_status.GetVarValue((aistatus_var)5) == 1)
                BSObjectTriggerEvent(m_script, event, other->GetScriptObject(), 0, true);
            bool first = collision.m_first == this;
            CVector3 normal;
            normal.d.v[0] = normal.d.v[1] = normal.d.v[2] = 0.0f;
            for (SClsnContact* contact = collision.m_contacts; contact; contact = contact->m_next) {
                normal.d.v[0] += contact->m_normal.d.v[0];
                normal.d.v[1] += contact->m_normal.d.v[1];
                normal.d.v[2] += contact->m_normal.d.v[2];
            }
            if (!first) {
                normal.d.v[0] *= -1.0f;
                normal.d.v[1] *= -1.0f;
                normal.d.v[2] *= -1.0f;
            }
            float force = 30.0f * (float)__fabs(normal.d.v[2]);
            normal.d.v[2] = 0.0f;
            if (force > 1.0f && sqrtf(normal.d.v[0] * normal.d.v[0] + normal.d.v[1] * normal.d.v[1] + normal.d.v[2] * normal.d.v[2]) > 0.0001f) {
                float length = sqrtf(normal.d.v[0] * normal.d.v[0] + normal.d.v[1] * normal.d.v[1] + normal.d.v[2] * normal.d.v[2]);
                if (length != 0.0f) {
                    normal.d.v[0] *= 1.0f / length;
                    normal.d.v[1] *= 1.0f / length;
                    normal.d.v[2] *= 1.0f / length;
                }
                other->AsMovingNode()->ApplyForceTo(normal, force);
            }
        }
    } else if (other->AsWorldObject()) {
        BSObjectTriggerEvent(m_script, 169, (void*)&collision, 0, true);
    } else if (other->AsStaticObject() || other->AsHierObject()) {
        bool up = false;
        CVector3 vertical;
        vertical.d.v[0] = 0.0f;
        vertical.d.v[1] = 0.0f;
        vertical.d.v[2] = 1.0f;
        for (SClsnContact* contact = collision.m_contacts; contact; contact++) {
            if (contact->m_normal.d.v[0] * vertical.d.v[0] + contact->m_normal.d.v[1] * vertical.d.v[1] + contact->m_normal.d.v[2] * vertical.d.v[2] > 0.8f) {
                up = true;
                break;
            }
        }
        if (up)
            BSObjectTriggerEvent(m_script, 133, (void*)&collision, 0, true);
        else
            BSObjectTriggerEvent(m_script, 191, (void*)&collision, 0, true);
    }
}

void CSoldierObject::SetAttachedLight(CLight* light, CVector3 offset) {
    if (light) {
        CMatrix matrix;
        GetTMLocalToWorld(matrix);
        matrix.PreTranslate(offset);
        light->SetTMLocalToWorld(matrix);
    }
}

bool CSoldierObject::AddWeapon(int slot, int crc) {
    if (m_weapons[slot])
        g_WeaponFactory.DestroyWeapon(m_weapons[slot]);
    if (crc == (int)0xfb9630c9) {
        m_weapons[slot] = 0;
        return true;
    }
    return (m_weapons[slot] = g_WeaponFactory.CreateWeaponByCRC(crc, (ISceneNode*)this, 999)) != 0;
}

void CSoldierObject::GetLookMatrix(CMatrix& matrix) {
    CharSkel_t* skeleton = GetSkeleton();
    unsigned int node = FindBone(skeleton, "VisionCone");
    matrix = m_tm;
    if (node != (unsigned int)-1) {
        matrix.Multiply(m_matrices[skeleton->bones[node].boneIndex], matrix);
        matrix.Multiply(*skeleton->bones[node].matrix, matrix);
    }
}

/* inferred: clears the named node's attachment */
inline void RemoveAttachment(CSoldierObject* self, const char* name) {
    CharSkel_t* skeleton = self->GetSkeleton();
    unsigned int i;
    for (i = 0; i < skeleton->bonecount; i++) {
        if (stricmp(skeleton->bones[i].name, name) == 0)
            break;
    }
    if (i != skeleton->bonecount) {
        self->m_attachments[i] = 0;
        self->m_attachTypes[i] = 0;
    }
}

/* inferred: knocks the helmet off with the bullet's velocity; whether
   the helmet type stops bullets */
inline bool KnockOffHelmet(CSoldierObject* self, CBullet* bullet) {
    bool stops = true;
    CharSkel_t* skeleton = self->GetSkeleton();
    unsigned int node = FindBone(skeleton, "head");
    if (node == (unsigned int)-1)
        return false;
    if (!self->m_attachTypes[node])
        return false;
    int type = ((SoldierDataView*)self->m_script->triggerObject->core)->m_helmetType;
    CThrownObject* helmet = CreateSpecialThrownObject(0, type, -1);
    if (!helmet)
        return false;
    RemoveAttachment(self, "head");
    if (!CStaticObjectFactory::DoesHelmetTypeStopBullets(type)) {
        helmet->m_impactSound = 2;
        stops = false;
    } else {
        helmet->m_impactSound = 1;
    }
    CMatrix matrix;
    matrix.Multiply(self->m_matrices[skeleton->bones[node].boneIndex], self->m_tm);
    matrix.Multiply(self->m_handMatrices[node], matrix);
    helmet->SetTMLocalToWorld(matrix);
    CVector3 velocity;
    bullet->GetVelocity(velocity);
    float scale = MathFunRandomReal(0.002f, 0.01f);
    velocity.d.v[0] *= scale;
    velocity.d.v[1] *= scale;
    velocity.d.v[2] *= scale;
    velocity.d.v[2] = MathFunRandomReal(0.005f, 0.065f);
    helmet->SetVelocity(velocity);
    helmet->BeginUpdate(1.0f);
    return stops;
}

void CSoldierObject::HandleBulletCollision(CBullet* bullet, const CCollision& collision) {
    CProjectileBullet* projectile = bullet->AsProjectile();
    CThrownBullet* thrown = bullet->AsThrown();
    if (projectile) {
        BS_STRUCT_HitByBulletInfo_struct* event = (BS_STRUCT_HitByBulletInfo_struct*)BSEventGetEventMemoryBlock(24);
        event->m_type = bullet->GetScriptBulletType();
        event->m_damage = (int)bullet->GetDamage();
        if (event->m_type == 1 && m_hitTimer == 0.0f)
            m_hitTimer = 0.25f;
        if (m_hitTimer > 0.0f)
            event->m_hitCount = ++m_hitCount;
        else
            event->m_hitCount = 1;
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
        SClsnContact* contact = collision.GetContact();
        bool stopped = false;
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
        case 1: {
            float scale = 1.0f;
            if (MathFunRandomI64(0, 100) < m_helmetChance) {
                stopped = KnockOffHelmet(this, bullet);
                if (stopped)
                    scale = m_helmetDamageScale;
            }
            event->m_damage = (int)(scale * (3.0f * event->m_damage));
            break;
        }
        case 2:
        case 9:
        case 10:
        case 11:
        case 12:
            event->m_damage = (int)(1.0f * event->m_damage);
            break;
        }
        if (g_cheats.m_bigDamage && ((SoldierDataView*)m_script->triggerObject->core)->m_kind == 2)
            event->m_damage = 1000;
        if (g_cheats.m_headShotsOnly && event->m_part != 0 && event->m_part != 1)
            event->m_damage = 0;
        BSObjectTriggerEvent(m_script, 43, event, 0, false);
        if (shooter && shooter->AsPlayerObject() && ((SoldierDataView*)m_script->triggerObject->core)->m_kind == 2 && event->m_hitCount < 2) {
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
        int sound = 14;
        if (stopped)
            sound = 15;
        PlayImpactSound(sound, 1, contact->m_position, false);
        CParticleSystem* blood = CParticleSystem::Create(0x6da45fe8);
        if (blood) {
            CMatrix matrix;
            matrix.Ident();
            CVector3 right;
            CVector3 front;
            if ((float)__fabs(contact->m_normal.Dot(CVector3(1.0f, 0.0f, 0.0f))) <= 0.9999f) {
                front.Cross(contact->m_normal, CVector3(1.0f, 0.0f, 0.0f));
                front.Unitize();
                right.Cross(front, contact->m_normal);
                right.Unitize();
            } else {
                right.Cross(contact->m_normal, CVector3(0.0f, 0.0f, 1.0f));
                right.Unitize();
                front.Cross(contact->m_normal, right);
                front.Unitize();
            }
            matrix.SetRight(right);
            matrix.SetFront(front);
            matrix.SetUp(contact->m_normal);
            matrix.SetPos(contact->m_position);
            blood->SetLocalToWorld(matrix);
        }
    } else if (thrown) {
        thrown->Explode();
    }
}

__declspec(weak) void CBullet::GetVelocity(CVector3&) {
}

bool CSoldierObject::EjectHelmet(CVector3* direction) {
    bool stops = true;
    CharSkel_t* skeleton = GetSkeleton();
    unsigned int node = FindBone(skeleton, "head");
    if (node == (unsigned int)-1)
        return false;
    if (!m_attachTypes[node])
        return false;
    int type = ((SoldierDataView*)m_script->triggerObject->core)->m_helmetType;
    CThrownObject* helmet = CreateSpecialThrownObject(0, type, -1);
    if (!helmet)
        return false;
    if (!CStaticObjectFactory::DoesHelmetTypeStopBullets(type))
        stops = false;
    CMatrix matrix;
    matrix.Multiply(m_matrices[skeleton->bones[node].boneIndex], m_tm);
    matrix.Multiply(m_handMatrices[node], matrix);
    helmet->SetTMLocalToWorld(matrix);
    float scale = MathFunRandomReal(0.002f, 0.01f);
    direction->d.v[0] *= scale;
    direction->d.v[1] *= scale;
    direction->d.v[2] *= scale;
    direction->d.v[2] = MathFunRandomReal(0.005f, 0.065f);
    helmet->SetVelocity(*direction);
    helmet->BeginUpdate(1.0f);
    RemoveAttachment(this, "head");
    return stops;
}

void CSoldierObject::GetBulletEmitterMatrix(CMatrix& matrix) {
    if (m_emitterValid && m_attachTypes[m_emitterIndex]) {
        matrix.Multiply(m_matrices[GetSkeleton()->bones[m_emitterIndex].boneIndex], m_tm);
        matrix.Multiply(m_handMatrices[m_emitterIndex], matrix);
        matrix.Multiply(m_emitterMatrix, matrix);
    } else {
        matrix = m_aimMatrix;
    }
}

bool CSoldierObject::FireWeapon(int weapon, CVector3&, CVector3& target, float speed) {
    if (!m_weapons[m_currentWeapon]) {
        DebugMsg("WEAPON WARNING WEAPON WARNING WEAPON WARNING\n");
        DebugMsg("WEAPON WARNING WEAPON WARNING WEAPON WARNING\n");
        DebugMsg("WEAPON WARNING WEAPON WARNING WEAPON WARNING\n");
        DebugMsg("A person is trying to fire a weapon from script although the person's property\n");
        DebugMsg("data says that the person is not supposed to have a weapon!!\n");
        DebugMsg("Persons Class: %s", ((SoldierClassView*)m_script->scriptClass)->m_name);
        SoldierDataView* placement = ((SoldierDataView*)m_script->triggerObject->core);
        DebugMsg("Persons Trigger Location: x: %d, y: %d, z: %d\n", (int)placement->x, (int)placement->y, (int)placement->z);
        return false;
    }
    if (m_emitterValid) {
        CMatrix matrix;
        m_weapons[m_currentWeapon]->muzzleFlash = true;
        GetBulletEmitterMatrix(matrix);
        CVector3 origin;
        CVector3 front;
        front = matrix.front;
        origin = matrix.pos;
        CVector3 direction;
        direction = target;
        direction.Unitize();
        direction.Constrain(front, 0.9848f);
        m_weapons[weapon]->m_direction = direction;
        m_weapons[weapon]->m_weaponPosition = origin;
        m_weapons[weapon]->Shoot((EWeaponShootType)2, speed, -1.0f);
        return true;
    }
    CMatrix matrix = m_matrices[15];
    CVector3 origin;
    origin = matrix.pos;
    m_tm.TransformPoint(origin, origin);
    CVector3 direction;
    direction = target;
    direction.Unitize();
    CVector3 forward;
    GetForward(forward);
    direction.Constrain(forward, 0.766f);
    m_weapons[weapon]->m_direction = direction;
    m_weapons[weapon]->m_weaponPosition = origin;
    m_weapons[weapon]->Shoot((EWeaponShootType)2, speed, -1.0f);
    return true;
}

bool CSoldierObject::FireMMG(CVector3& target, CStaticObject* gun) {
    StaticMesh* list = gun->m_mesh->m_mesh;
    int count = list->attachNodeCount;
    MSHAttachNode* point = list->attachNodes;
    CMatrix matrix;
    matrix = gun->m_matrix;
    for (int i = 0; i < count; i++, point++) {
        if (point->m_crc == 0xE6E804D5) {
            matrix.Multiply(point->m_matrix, matrix);
            break;
        }
    }
    CVector3 origin;
    origin = matrix.pos;
    CVector3 forward;
    forward = matrix.front;
    CVector3 direction;
    direction = target;
    direction -= origin;
    CVector3 aim;
    aim = direction;
    aim.Unitize();
    float cosine = forward.Dot(aim);
    const float limit = 0.9848f;
    if (cosine < limit) {
        float maxAngle = acos(limit);
        float angle = acos(cosine);
        float sinAngle = sin(angle);
        float a = (float)sin(angle - maxAngle) / sinAngle;
        float b = (float)sin(maxAngle) / sinAngle;
        aim *= b;
        forward *= a;
        aim += forward;
    }
    m_mmgWeapon->m_direction = aim;
    m_mmgWeapon->m_weaponPosition = origin;
    m_mmgWeapon->Shoot((EWeaponShootType)2, 0.0f, -1.0f);
    m_firingMMG = true;
    m_mmg = gun;
    return true;
}

bool CSoldierObject::AttachObject(CStaticObject* object, char* name, int crc) {
    CharSkel_t* skeleton = GetSkeleton();
    if (!object)
        return false;
    unsigned int node = FindBone(skeleton, name);
    if (node == (unsigned int)-1)
        return false;
    if (m_attachTypes[node])
        return false;
    m_attachments[node] = object;
    m_attachTypes[node] = 1;
    CStaticMesh* mesh = object->m_mesh;
    if (mesh)
        mesh->EnableLighting(true);
    CMatrix inverse;
    if (crc) {
        int i;
        StaticMesh* list = mesh->m_mesh;
        int count = list->attachNodeCount;
        MSHAttachNode* point = list->attachNodes;
        for (i = 0; i < count; i++, point++) {
            if (point->m_crc == crc) {
                inverse.Inverse(point->m_matrix);
                break;
            }
        }
        m_handMatrices[node] = *skeleton->bones[node].matrix;
        if (i < count)
            m_handMatrices[node].Multiply(inverse, m_handMatrices[node]);
    } else {
        m_handMatrices[node] = *skeleton->bones[node].matrix;
    }
    return true;
}

CStaticMesh* CSoldierObject::DetachObject(char* name) {
    CharSkel_t* skeleton = GetSkeleton();
    unsigned int i;
    for (i = 0; i < skeleton->bonecount; i++) {
        if (stricmp(skeleton->bones[i].name, name) == 0)
            break;
    }
    if (i == skeleton->bonecount)
        return 0;
    CStaticMesh* mesh = (CStaticMesh*)m_attachments[i];
    m_attachments[i] = 0;
    m_attachTypes[i] = 0;
    if (m_emitterIndex == i)
        m_emitterValid = false;
    return mesh;
}

bool CSoldierObject::AttachMesh(CStaticMesh* mesh, char* name, int crc) {
    CharSkel_t* skeleton = GetSkeleton();
    if (!mesh)
        return false;
    unsigned int node = FindBone(skeleton, name);
    if (node == (unsigned int)-1)
        return false;
    if (m_attachTypes[node])
        return false;
    m_attachments[node] = mesh;
    m_attachTypes[node] = 2;
    ((CStaticMesh*)m_attachments[node])->EnableLighting(true);
    CMatrix inverse;
    if (crc) {
        int i;
        StaticMesh* list = mesh->m_mesh;
        int count = list->attachNodeCount;
        MSHAttachNode* point = list->attachNodes;
        for (i = 0; i < count; i++, point++) {
            if (point->m_crc == crc) {
                i = count;
                inverse.Inverse(point->m_matrix);
            }
        }
        m_handMatrices[node].Multiply(inverse, *skeleton->bones[node].matrix);
    } else {
        m_handMatrices[node] = *skeleton->bones[node].matrix;
    }
    return true;
}

void CSoldierObject::SetHelmetOffset(CVector3& offset) {
    unsigned int head = FindBone(m_skinned.m_skeleton, "head");
    CMatrix& matrix = m_handMatrices[head];
    CVector3 pos;
    pos = matrix.GetPos();
    CVector3 move;
    matrix.TransformVector(move, offset);
    pos += move;
    matrix.SetPos(pos);
}

bool CSoldierObject::GetAttachPointMatrix(char* name, CMatrix* matrix) {
    CharSkel_t* table = GetSkeleton();
    unsigned int i;

    for (i = 0; i < table->bonecount; i++) {
        if (!stricmp(table->bones[i].name, name))
            break;
    }
    if (i == table->bonecount)
        return false;
    *matrix = *table->bones[i].matrix;
    return true;
}

bool CSoldierObject::AttachObjectToFloatingBone(CStaticObject* object, char* name, int id) {
    CharSkel_t* table = GetSkeleton();
    unsigned int i;

    if (!object)
        return false;
    for (i = 0; i < table->bonecount; i++) {
        if (!stricmp(table->bones[i].name, name))
            break;
    }
    if (i == table->bonecount)
        return false;
    if (m_floatingObject)
        return false;
    m_floatingObject = object;
    CMatrix matrix;
    if (id) {
        StaticMesh* model = object->m_mesh->m_mesh;
        int j;
        int count = model->attachNodeCount;
        MSHAttachNode* point = model->attachNodes;
        for (j = 0; j < count; j++, point++) {
            if (point->m_crc == id) {
                j = count;
                matrix.Inverse(point->m_matrix);
            }
        }
        m_floatingMatrix = matrix;
    } else {
        m_floatingMatrix = *table->bones[i].matrix;
    }
    return true;
}

void CSoldierObject::DetachObjectFromFloatingBone() {
    m_floatingBoneAttached = false;
    m_floatingObject = 0;
}

void CSoldierObject::AttachFloatingBone() {
    if (m_floatingObject)
        m_floatingBoneAttached = true;
}

void CSoldierObject::DetachFloatingBone() {
    if (m_floatingObject)
        m_floatingBoneAttached = false;
}

void CSoldierObject::SetBulletEmitter(CStaticObject* object, char* name) {
    if (!m_weapons[m_currentWeapon]->m_muzzleFlash) {
        m_emitterValid = false;
        return;
    }
    int j;
    int count;
    CharSkel_t* table = GetSkeleton();
    unsigned int i;
    for (i = 0; i < table->bonecount; i++) {
        if (stricmp(table->bones[i].name, name) == 0)
            break;
    }
    StaticMesh* model = object->m_mesh->m_mesh;
    count = model->attachNodeCount;
    if (count > 0) {
        MSHAttachNode* point = model->attachNodes;
        for (j = 0; j < count; j++, point++) {
            if (point->m_crc == 0xE6E804D5) {
                m_emitterIndex = i;
                m_emitterMatrix = point->m_matrix;
                m_emitterValid = true;
                break;
            }
        }
        if (j >= count) {
            m_emitterIndex = 0;
            m_emitterValid = false;
        }
    }
}

void CSoldierObject::FadeOut(float duration) {
    m_fading = true;
    m_fadeTime = 0.0f;
    m_fadeDuration = duration;
    m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
    m_weaponsRemoved = false;
}

void CSoldierObject::SetHeadTrackPlayer(bool track, int target) {
    if (track != m_headTrackPlayer) {
        m_headTrackPlayer = track;
        m_headTrackTarget = target;
        m_headTrackChanged = 1;
    }
}

void CSoldierObject::SetHeadTrans(bool trans) {
    if (m_headTransState <= 1)
        m_headTransState = trans;
    else if (m_headTransState == 2 && !trans)
        m_headTransState = 3;
}

void CSoldierObject::Destroy() {
    if (m_script && m_script->basic)
        m_script->basic->Destroy();
}

__declspec(weak) CSoldierObject* CSoldierObject::AsSoldierObject() {
    return this;
}

__declspec(weak) const CSoldierObject* CSoldierObject::AsSoldierObject() const {
    return this;
}

__declspec(weak) const CAIDoodad* CSoldierObject::GetAIDoodad() const {
    return &m_doodad;
}

