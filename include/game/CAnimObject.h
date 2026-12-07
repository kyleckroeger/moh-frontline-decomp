// CAnimObject: the animated scene object (IMovingSceneNode subclass), shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: __RTTI__11CAnimObject and __vt__11CAnimObject: IMovingSceneNode's 71 slots and 9
// more (Init, UpdateAnimation, SetScript, UpdateLocalBoundingVolume, AttachObject, DetachObject,
// GetAttachPointMatrix, AttachFloatingBone, DetachFloatingBone). Weak in the original: the empty overrides,
// the attach defaults and the two AsAnimObject are only declared here (anim_obj.cpp places them
// __declspec(weak), in the original's order, which the class's inline order would not give); SetScript and
// GetWorldLinearVelocity are declared only too, defined __declspec(weak) by the one-function fragments that hold
// their copies (objcreate_setscript_anim, AIFilter_animobj_velocity; decision (y)); inline: GetScriptObject
// (bsbifunc_anim) and SetCollisionId (bsbifunc_attach emits it after its first use, where the original has it),
// bodies as those fragments have them; every other
// member is out of line (anim_obj.cpp). Member functions and parameter types from the mangled names.
//
// Inferred, not in any mangled name: the data members (anim_obj.cpp's names, one name where it has a
// union of two; offsets as anim_obj.cpp and the matched views agree), the row accessors (anim_obj.cpp's
// inline helpers), the result types (the attach defaults' as CSoldierObject's overrides have them). The skinned animation at +0x30 is a CAnimSkinned
// (game/CAnimSkinned.h, 0xf10 bytes, up to the bone matrices at +0xf40). 0x30e0 bytes: Soldier_object_ctor's
// CAnimObject view and the members CSoldierObject (+0x30e0) and CPlayerWeaponObject place after it.
#ifndef GAME_CANIMOBJECT_H
#define GAME_CANIMOBJECT_H

#include "game/IMovingSceneNode.h"
#include "game/CQuaternion.h"
#include "game/CLightVolumeManager.h"
#include "game/DwiContainers.h"
#include "game/CAnimSkinned.h"

struct BSObject;
class CStaticObject;
class CStaticMesh;
class CAnimatedVolume;
class CObjLocationCollisionData;
class CObjLocationCollisionMap;
class CRenderList;
class CScreen;

class CAnimObject : public IMovingSceneNode {
public:
    struct CClsnInfo {
        CClsnInfo() {}
        CClsnInfo(const CClsnInfo& o) {
            m_normal = o.m_normal;
            m_object = o.m_object;
        }

        CVector3 m_normal;
        IMovingSceneNode* m_object;
    };

    CAnimObject();
    virtual void MarkForDestruction(int);
    virtual ~CAnimObject();
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual void ConstrainVelocity();
    virtual void AttemptUpdate(float);
    virtual void OnCollision(const CCollision&);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
    virtual void GetTMLocalToWorld(CMatrix&) const;
    virtual void GetPosition(CVector3&) const;
    virtual void GetRightward(CVector3&) const;
    virtual void GetForward(CVector3&) const;
    virtual void GetUpward(CVector3&) const;
    virtual bool IsVisible(CDrawContext&) const;
    virtual bool IsDrawEnabled() const;
    virtual EClsnId GetCollisionId() const;
    virtual void SetCollisionId(EClsnId id) { m_collisionId = id; }
    virtual BSObject* GetScriptObject() const { return m_script; }
    virtual void TriggerScriptEvent(int, void*, bool);
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    virtual CAnimObject* AsAnimObject();
    virtual const CAnimObject* AsAnimObject() const;
    virtual void Reset();
    virtual void Halt();
    virtual void ApplyForceTo(CVector3, float);
    virtual void SetTMLocalToWorld(const CMatrix&);
    virtual void PreTransform(const CMatrix&);
    virtual void Transform(const CMatrix&);
    virtual void Move(CVector3);
    virtual void Rotate(CVector3, float);
    virtual void Pitch(float);
    virtual void Roll(float);
    virtual void Yaw(float);
    virtual void SetPosition(CVector3);
    virtual void SetBasis(CVector3, CVector3, CVector3);
    virtual void Orthonormalize();
    virtual CVector3 GetWorldLinearVelocity() const;  // weak: placed by AIFilter_animobj_velocity
    virtual void EnterLightVolume(BPDLightVolume*);
    virtual void ExitLightVolume(BPDLightVolume*);
    virtual BPDLightVolume* GetLightVolume();
    virtual void Init();
    virtual void UpdateAnimation(float);
    virtual void SetScript(BSObject*);           // weak: placed by objcreate_setscript_anim
    virtual void UpdateLocalBoundingVolume(EVolumeType, const CVector3&, const CVector3&);
    virtual bool AttachObject(CStaticObject*, char*, int);
    virtual CStaticMesh* DetachObject(char*);
    virtual bool GetAttachPointMatrix(char*, CMatrix*);
    virtual void AttachFloatingBone();
    virtual void DetachFloatingBone();

    static void InitClass(CRenderList*, CScreen*);
    void SetAttached(bool);
    void AttachToLocation(const CMatrix&);
    void SetYaw(float);
    float GetYaw() const;
    float DetectGround();
    void SetWorldBoundingVolume(EVolumeType, IVolume*);
    void SetLocalBoundingVolume(EVolumeType, IVolume*);
    void SetNodeState(long, long);
    void SetMoveTarget(const CVector3&);
    bool FinishAnimationState(long, bool);
    void QueueAnimationState(unsigned short, float, long, void*);
    long SetAnimationState(unsigned short, float, long, void*); // m_skinned's result (bsbifunc_anim tests it; decision (af))
    void BindLocationCollision(CObjLocationCollisionData*, CObjLocationCollisionMap*);

    CVector3 GetUp() const { return m_tm.up; }
    CVector3 GetFwd() const { return m_tm.front; }
    CVector3 GetRight() const { return m_tm.right; }
    CVector3 GetPos() const { return m_tm.pos; }
    CVector3 UpRow() const { return m_tm.up; }
    CVector3 ForwardRow() const { return m_tm.front; }
    CVector3 RightRow() const { return m_tm.right; }
    CVector3 PositionRow() const { return m_tm.pos; }

    // View-only inline accessor (no symbol; ruling 11), name inferred from Soldier_object_draw (Soldier_object_bone
    // calls it GetEmitterTable): the skinned animation's skeleton, read once into a register before a search. Used by
    // CSoldierObject and CPlayerWeaponObject code, so it sits on their common base.
    CharSkel_t* GetSkeleton() const { return m_skinned.m_skeleton; }

    CAnimObject* m_prev;                    // +0x24: the scene's animated-object list (CScene m_animHead/m_animTail;
    CAnimObject* m_next;                    //        names from scene_now)
    CAnimObject* m_freeNext;                // +0x2c: CAnimObjectFactory's free list (AnimObjFactory's view: m_next)
    CAnimSkinned m_skinned;                 // +0x30
    CMatrix m_matrices[80];                 // +0xf40
    CMatrix m_tm;                           // +0x2340
    IVolume* m_localVolume3;                // +0x2380
    IVolume* m_localVolume;
    IVolume* m_worldVolume3;
    IVolume* m_worldVolume;
    BSObject* m_script;                     // +0x2390
    int m_collisionId;
    CAnimatedVolume* m_volume;
    unsigned char unknown239c[4];
    CVector3 m_moveTarget;                  // +0x23a0
    long m_yaw;
    unsigned char unknown23b4[4];
    CVector3 m_lastPosition;                // +0x23b8
    CVector3 m_velocity;                    // +0x23c8
    CVector3 m_animDelta;                   // +0x23d8
    float m_animScale;
    long m_lastYaw;
    float m_turn;                           // +0x23f0
    unsigned char unknown23f4[4];
    CVector3 m_bonePosition;                // +0x23f8
    CQuaternion m_boneRotation;
    CVector3 m_nextBonePosition;
    CQuaternion m_nextBoneRotation;
    dwi::fast_vec<CClsnInfo> m_collisions;  // +0x2438
    bool m_flag2450;                        // +0x2450
    bool m_flag2451;
    bool m_singleAnimEndsEvent;             // +0x2452: name from BIFunc_SetSingleAnimEndsEventDelivery (bsbifunc_animevent)
    bool m_finishPending;
    bool m_onGround;
    bool m_falling;
    bool m_forced;
    bool m_noRotation;
    bool m_movePending;                     // +0x2458: a move toward m_moveTarget is pending (anim_callback_init turn_cb)
    bool m_useTranslation;
    bool m_attached;
    bool m_attachedToLocation;
    unsigned char unknown245c[4];
    CMatrix m_fixedTM;                      // +0x2460
    bool m_queued;                          // +0x24a0
    unsigned char unknown24a1;
    unsigned short m_queuedState;
    float m_queuedTime;
    long m_queuedValue;
    void* m_queuedData;
    bool m_finishing;                       // +0x24b0
    bool m_hasMoveTarget;
    bool m_keepZ;
    bool m_detectGround;
    bool m_moved;
    bool m_stopped;
    unsigned char unknown24b6[2];
    CLightVolumeManager m_lightVolumes;     // +0x24b8
    short m_surfaceSound;                   // +0x24d0
    unsigned char unknown24d2[6];
    CClsnInfo m_collisionStorage[128];      // +0x24d8
    float m_value30d8;
    unsigned char unknown30dc[4];
};

#endif
