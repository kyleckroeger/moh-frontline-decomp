// CProjectileBullet: a bullet that flies a straight path (CBullet subclass), shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original (mangled symbols, all out of line in projectilebullet.cpp): InitClass, operator new[], the
// constructor, MarkForDestruction, the destructor, Destroy, BeginUpdate, AttemptUpdate, OnCollision, CommitUpdate,
// Draw, the bounding volumes, IsVisible, GetCollisionId, Init() and Init(...), Shutdown, GetDamage,
// GetScriptBulletType, GetFiredBy, AsProjectile, GetVelocity, SetExclusionPair and Penetrate.
//
// Inferred, not in any mangled name: the data members, as projectilebullet.cpp names them, from +0xa0 (CBullet's
// m_life at +0x90 is the bullet's life): +0xa0 m_next, CBulletFactory's free/used list link (bulletfactory), +0xa4
// the type, the property record, the owner and the excluded node, speed and offset, flags, two fibers and the
// attached effect. SetPosition is projectilebullet's inline helper.
#ifndef GAME_CPROJECTILEBULLET_H
#define GAME_CPROJECTILEBULLET_H

#include "game/CBullet.h"
#include "game/CVolFiber.h"
#include "game/BulletProperties.h"

class CRenderList;
class CScreen;
class CParticleSystem;
#ifndef GAME_EBULLETTYPES
#define GAME_EBULLETTYPES
enum EThrownBulletTypes {};
enum EProjectileBulletTypes {};
#endif

class CProjectileBullet : public CBullet {
public:
    static void InitClass(CRenderList*, CScreen*);
    static void* operator new[](unsigned long);
    CProjectileBullet();
    virtual void MarkForDestruction(int);
    virtual ~CProjectileBullet();
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual void AttemptUpdate(float);
    virtual void OnCollision(const CCollision&);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
    virtual bool IsVisible(CDrawContext&) const;
    virtual EClsnId GetCollisionId() const;
    virtual void Init();
    virtual void Shutdown();
    virtual float GetDamage() const;
    virtual EScriptBulletType GetScriptBulletType() const;
    virtual ISceneNode* GetFiredBy() const;
    virtual CProjectileBullet* AsProjectile();
    virtual void GetVelocity(CVector3&);
    virtual void SetExclusionPair(ISceneNode*);
    virtual void Penetrate(const CCollision&);
    void Init(EProjectileBulletTypes, ProjectileBulletProperties_struct*, const CVector3&, const CVector3&, float, EClsnId,
              float, ISceneNode*);
    void SetPosition(const CVector3& p) { m_tm.SetPos(p); }

    CProjectileBullet* m_next;              // +0xa0
    EProjectileBulletTypes m_type;          // +0xa4
    ProjectileBulletProperties_struct* m_properties;
    ISceneNode* m_owner;
    ISceneNode* m_excluded;
    float m_speed;
    float m_offset;
    bool m_dead : 1;
    bool m_shutdown : 1;
    unsigned char m_flags0bc : 6;
    unsigned char unknown0bd[3];
    CVolFiber m_fiberA;
    CVolFiber m_fiberB;
    CParticleSystem* m_effect;
};

#endif
