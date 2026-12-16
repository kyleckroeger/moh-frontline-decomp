// CThrownBullet: a thrown or launched grenade (CBullet subclass), shared by every file that uses it (PortReadiness
// step 3.3).
//
// From the original (mangled symbols; the class's members are out of line in thrownbullet.cpp unless listed):
// the constructor, MarkForDestruction, the destructor, Destroy, BeginUpdate, ConstrainVelocity, AttemptUpdate,
// OnCollision, CommitUpdate, Draw, IsVisible, GetCollisionId, HandleBulletCollision, Halt, ApplyForceTo, the
// light-volume callbacks, Shutdown, GetScriptBulletType, Penetrate; SomebodyCaughtYou, CheckEnemies,
// SetDetonationTime, Explode, Init and operator new[]. Inline (weak in the original), bodies as thrownbullet.cpp
// has them: Init(), the bounding volumes, IsCollisionEnabled, GetAttachedLight, GetDamage, AsThrown, GetVelocity.
// GetFiredBy is weak too, placed by static_obj.cpp: only declared here, that file defines it (decision (y)).
// GetScriptBulletType returns EScriptBulletType: CExplosion's constructor takes one (mangled name) and is given its result.
//
// Inferred, not in any mangled name: the data members, as thrownbullet.cpp names them (on the shared BSGO_Dummy.h and
// CLightVolumeManager.h sizes; thrownbullet's own views of those differ, see the members), from +0xa0 (CBullet's
// m_life at +0x90 is the detonation countdown, m_closest at +0x94). Readers: +0xa4 m_type (player_bullet, sound,
// static_obj), +0xac m_firedBy (static_obj), +0x1fc m_impacts (sound).
#ifndef GAME_CTHROWNBULLET_H
#define GAME_CTHROWNBULLET_H

#include "game/CBullet.h"
#include "game/BSGO_Dummy.h"
#include "game/CLightVolumeManager.h"
#include "game/CVolFiber.h"
#include "game/BulletProperties.h"

class CLight;
class ISubject;
class CParticleSystem;
class BPDLightVolume;
#ifndef GAME_EBULLETTYPES
#define GAME_EBULLETTYPES
enum EThrownBulletTypes {};
enum EProjectileBulletTypes {};
#endif

class CThrownBullet : public CBullet {
public:
    CThrownBullet();
    virtual void MarkForDestruction(int);
    virtual ~CThrownBullet();
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual void ConstrainVelocity();
    virtual void AttemptUpdate(float);
    virtual void OnCollision(const CCollision&);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual bool IsVisible(CDrawContext&) const;
    virtual EClsnId GetCollisionId() const;
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    virtual void Halt();
    virtual void ApplyForceTo(CVector3, float);
    virtual void EnterLightVolume(BPDLightVolume*);
    virtual void ExitLightVolume(BPDLightVolume*);
    virtual BPDLightVolume* GetLightVolume();
    virtual void Shutdown();
    virtual EScriptBulletType GetScriptBulletType() const;
    virtual void Penetrate(const CCollision&);
    virtual void Init() { CBullet::Init(); }
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const { return (IVolume*)&m_localVolume; }
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const { return (IVolume*)&m_worldVolume; }
    virtual bool IsCollisionEnabled() const { return true; }
    virtual CLight* GetAttachedLight() const { return (CLight*)m_light; }
    virtual float GetDamage() const { return m_properties->damage; }
    virtual CThrownBullet* AsThrown() { return this; }
    virtual void GetVelocity(CVector3& v) { v = m_velocity; }
    virtual ISceneNode* GetFiredBy() const;

    static void* operator new[](unsigned long);
    void SomebodyCaughtYou();
    void CheckEnemies();
    void SetDetonationTime(float);
    void Explode();
    void Init(EThrownBulletTypes, ThrownBulletProperties_struct*, const CVector3&, const CVector3&, float, EClsnId, float,
              ISceneNode*);

    CThrownBullet* m_next;                  // +0xa0 CBulletFactory's free/used list link (bulletfactory)
    int m_type;                             // +0xa4 (thrownbullet: unsigned; sound and player_bullet compare it signed)
    ThrownBulletProperties_struct* m_properties;
    ISceneNode* m_firedBy;                  // +0xac
    BSGO_Dummy m_scriptObject;              // +0xb0 (thrownbullet's m_self is its m_sceneNode, +0xc0)
    CLightVolumeManager m_lightVolumes;     // +0xd4
    unsigned char unknown0ec[4];            // thrownbullet's view gives m_lightVolumes all 0x1c bytes
    CVector3 m_velocity;
    CVector3 m_launchVelocity;
    CVector3 m_normal;
    CVector3 m_rotation;
    CVector3 m_rotationBase;
    CVector3 m_rotationRate;
    CVolFiber m_localVolume;
    CVolFiber m_worldVolume;
    ISubject* m_light;
    CParticleSystem* m_effect;
    bool m_resting : 1;
    bool m_touched : 1;
    bool m_gravity : 1;
    bool m_exploding : 1;
    bool m_noExplosion : 1;                 // caught, or a type whose properties do not set `bounces`
    bool m_flag04 : 1;
    bool m_warned : 1;
    bool m_halted : 1;
    int m_impacts;                          // +0x1fc
};

#endif
