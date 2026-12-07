// CStaticObject: a scene object with a mesh, a transform, path, script and key motion (doors,
// props, the base of weapons, thrown objects and hierarchical objects), shared by every file that
// uses it (PortReadiness step 3.3).
//
// Evidence: __RTTI__13CStaticObject (IMovingSceneNode, ISceneNode, IObserver, ISubject,
// IDestructible) and __vt__13CStaticObject: IMovingSceneNode's 71 slots with the overrides
// declared below, then 16 new slots (Init .. CommitPathMotionUpdate), in order. Weak copies in the
// original, so inline here: SetCollisionId, GetScriptObject, TriggerScriptEvent, both
// AsStaticObject, IsDrawEnabled, GetAttachedLight,
// AsWeaponObject, AsHierTankObject, IsFollowingPath (bodies as the placing fragments have them:
// bsbifunc_mmg, bsbifunc_asweapon, soundschedule).
// AsThrownObject's one weak copy is placed by bsbifunc_particle (after CParticleSystem::SetLocalToWorld):
// declared here, defined __declspec(weak) there (decision (y)); likewise GetObjectType's (returns 0) in
// static_obj_type, and SetScript's in objcreate_setscript_static, the fragments that place them (hA10).
// Everything else is out of line in static_obj.cpp (0x800ae80c..0x800b2024); the parameter types
// are the mangled names'. 0x280 bytes: staticobjfactory's `new CStaticObject[n]` passes element size 640 to
// __construct_new_array (decision (am); CHierObject's own members start at +0x280, Tank_object's view).
// MotionFrame is a real nested struct (the constructor's mangled parameter, decision (an)) with MotionData.h's
// MotionKey layout: the factory passes MotionData's keys through a pointer cast.
// Inferred: the result types of the As* slots, the data members' names and types (the hierobject.cpp
// family's view, gaps named from static_obj_attempt/anim/commit and the lint's other views), the
// enumerators of EBSEventEnum (none known).
#ifndef GAME_CSTATICOBJECT_H
#define GAME_CSTATICOBJECT_H

#include "game/IMovingSceneNode.h"
#include "game/CQuaternion.h"
#include "game/CLightVolumeManager.h"
#include "game/CAISplinePathTraversal.h"

class CStaticMesh;
class CThrownObject;
class CWeapon;
class CTankObject;

#ifndef GAME_EBSEVENTENUM
#define GAME_EBSEVENTENUM
// A script event id (the mangled names' EBSEventEnum); enumerators not known.
enum EBSEventEnum {};
#endif

// bool, as bsobject.cpp defines it (decision (c); no user tests the result through this declaration)
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

class CStaticObject : public IMovingSceneNode {
public:
    // one key of the motion (32 bytes, MotionData.h's MotionKey layout; names inferred)
    struct MotionFrame {
        CVector3 m_position;
        CQuaternion m_rotation;
    };

    CStaticObject();
    CStaticObject(CStaticMesh*, int, int, int, int, int, MotionFrame*);
    virtual void MarkForDestruction(int);
    virtual ~CStaticObject();
    virtual void Destroy();
    virtual void BeginUpdate(float);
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
    virtual EClsnId GetCollisionId() const;
    virtual void SetCollisionId(EClsnId id) { m_collisionId = id; }
    virtual BSObject* GetScriptObject() const { return m_script; }
    virtual void TriggerScriptEvent(int event, void* data, bool flag) {
        BSObjectTriggerEvent(m_script, event, data, 0, flag);
    }
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    virtual CStaticObject* AsStaticObject() { return this; }
    virtual const CStaticObject* AsStaticObject() const { return this; }
    // declared after AsStaticObject: an override, so its slot is ISceneNode's; this order emits the weak copies
    // as attachobject places them (decision (x))
    virtual bool IsDrawEnabled() const { return m_drawEnabled; }
    virtual void SetAttachedLight(CLight*, CVector3);
    virtual CLight* GetAttachedLight() const { return m_attachedLight; }
    virtual void SetTMLocalToWorld(const CMatrix&);
    virtual void SetPosition(CVector3);
    virtual void SetBasis(CVector3, CVector3, CVector3);
    virtual void EnterLightVolume(BPDLightVolume*);
    virtual void ExitLightVolume(BPDLightVolume*);
    virtual BPDLightVolume* GetLightVolume();
    virtual void Init();
    virtual void SetScript(BSObject*);  // weak: defined in objcreate_setscript_static, which places it (decision (y))
    virtual int GetObjectType() const;  // weak, returns 0: defined in static_obj_type, which places it (decision (y))
    virtual void TranslateFromScript(CVector3&, CVector3&, EBSEventEnum);
    virtual void RotateFromScript(CVector3&, CVector3&, EBSEventEnum);
    virtual void ScaleFromScript(float, float, EBSEventEnum);
    virtual void StartMotionPlayback(int, int, EBSEventEnum);
    virtual CThrownObject* AsThrownObject(); // weak, returns 0: defined in bsbifunc_particle, which places it (decision (y))
    virtual CWeapon* AsWeaponObject() { return 0; }
    virtual CTankObject* AsHierTankObject() { return 0; }
    virtual void AttemptScriptMotionUpdate(float);
    virtual void AttemptAnimMotionUpdate(float);
    virtual void AttemptPathMotionUpdate(float);
    virtual void CommitScriptMotionUpdate();
    virtual void CommitAnimMotionUpdate();
    virtual void CommitPathMotionUpdate();

    // Whether a script move or turn or an animation motion is running: no symbol, name inferred from scene_visit
    // (ExcludeCollision; ruling 11).
    bool IsMoving() const { return m_scriptMove || m_scriptTurn || m_animMove; }
    bool IsFollowingPath() const {
        bool following = false;
        if (m_pathState != 0 && m_pathState != 1)
            following = true;
        return following;
    }
    void AnimUpdate(float);
    void BeginAnimMotionUpdate(float);
    void BeginPathMotionUpdate(float);
    // inline member, defined by static_obj_attempt (decision (z3)); no symbol, BeginUpdate inlines it. Name inferred
    // from BeginAnimMotionUpdate/BeginPathMotionUpdate.
    inline void BeginScriptMotionUpdate(float);
    void UpdatePathMotionDestAndSpeed();
    void AttemptCollisionDamage(const CCollision&);
    void SetLocalBoundingVolume(EVolumeType, IVolume*);
    void SetWorldBoundingVolume(EVolumeType, IVolume*);
    void SetMovementPath(int, bool, bool, float, float, float, float, BSObject*, float, bool);
    // inline member, defined by static_obj_scale (decision (z3); name as in Rising Sun's StaticObjectTranslate.cpp)
    inline float CalculateMovementTime(const CVector3&, const CVector3&);
    void PlayAnimation(int, int, int, EBSEventEnum);
    void StopMotionPlayback();

    CStaticObject* m_link;                  // +0x24 a factory's free-list link (weaponfactory chains CWeapons through it)
    CStaticObject* m_prev;                  // the scene's static list
    CStaticObject* m_next;
    CStaticMesh* m_mesh;
    unsigned char unknown034[12];
    CMatrix m_matrix;
    float m_speedScale;
    unsigned char unknown084[4];
    CAISplinePathTraversal m_lookTraversal;
    CAISplinePathTraversal m_traversal;
    float m_speed;
    float m_pathMaxSpeed;
    float m_acceleration;
    float m_deceleration;
    float m_turnSlowdown;
    CPlayerObject* m_pathLeader;   // the player a path follows (SetMovementPath: g_scene.GetPlayer(0))
    float m_pathGap;
    float m_yawRate;
    float m_pitchRate;
    float m_maxTurnRate;
    float m_turnAccel;
    int m_pathState;
    IVolume* m_localVolume3;
    IVolume* m_localVolume;
    IVolume* m_worldVolume3;                // +0x110 the type-3 world volume (static_obj_bounds)
    IVolume* m_worldVolume;
    BSObject* m_script;
    unsigned char unknown11c[4];
    CVector3 m_position;
    CVector3 m_keyOffset;
    CQuaternion m_keyRotation;
    CQuaternion m_rotation;
    CVector3 m_velocity;
    CVector3 m_pathPosition;
    CQuaternion m_animRotation;
    CQuaternion m_scriptRotation;
    CQuaternion m_nextRotation;
    float m_value1b0;
    float m_value1b4;
    float m_moveTime;
    float m_turnTime;
    float m_valueTime;
    int m_moveEvent;
    int m_turnEvent;
    int m_valueEvent;
    float m_moveStep;
    float m_turnStep;
    float m_valueStep;
    EClsnId m_collisionId;
    bool m_drawEnabled : 1;
    bool m_scriptMove : 1;
    bool m_scriptTurn : 1;
    bool m_scriptValue : 1;
    bool m_transformDelta : 1;
    bool m_animMove : 1;
    bool m_reverse : 1;      // PlayAnimation: a negative speed over a descending range (static_obj_setpos)
    bool m_damageable : 1;
    bool m_noSteer : 1;
    bool m_dumped : 1;
    bool m_scriptHold : 1;
    unsigned char m_flags1e1 : 5;
    unsigned int m_mechFlags;
    CVector3 m_pathDest;
    float m_pathSpeed;
    int m_animEvent;
    int m_animStart;
    int m_animLast;
    int m_frameCount;
    float m_animTime;
    int m_ticksPerFrame;
    int m_animFrame;         // the current frame (PlayAnimation starts it at m_animStart; static_obj_anim steps it)
    int m_keyEvent;
    int m_startKey;
    int m_lastKey;
    int m_keyCount;
    float m_keyTime;
    int m_keyFrames;
    int m_key;
    float m_rotationRate;
    CQuaternion m_targetRotation;
    MotionFrame* m_keys;
    CLight* m_attachedLight;
    CVector3 m_attachOffset;
    CLightVolumeManager m_lightVolumes;     // +0x260
    unsigned char unknown278[8];
};

#endif
