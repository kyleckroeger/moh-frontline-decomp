// CHearingVolume: a scene node that hears bullets passing its owner (the player's at CPlayerObject
// +0x2c0), shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__14CHearingVolume (ISceneNode's slots, the overrides declared below in
// hearingvolume.cpp's order); the destructor is the key function (hearingvolume.cpp, which defines the
// table). GetCollisionId/SetCollisionId are weak in the original (copies placed in hearingvolume.cpp).
// 0xd0 bytes as compiled (the members end at +0xc8; CPlayerObject's next member is at +0x390).
//
// Inferred, not in any mangled name: the member names and offsets (hearingvolume.cpp's view: owner
// +0x24, matrix +0x30, last position +0x70, local and world spheres +0x80/+0xa0, collision id +0xc0,
// bullet handler +0xc4). The owner is the IMovingSceneNode that Init receives (hearingvolume.cpp reads its
// GetWorldLinearVelocity through it).
#ifndef GAME_CHEARINGVOLUME_H
#define GAME_CHEARINGVOLUME_H

#include "game/IMovingSceneNode.h"
#include "game/CVolSphere.h"

class CBullet;
class CCollision;

class CHearingVolume : public ISceneNode {
public:
    virtual ~CHearingVolume();
    virtual void BeginUpdate(float);
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
    virtual void GetTMLocalToWorld(CMatrix&) const;
    virtual void GetPosition(CVector3&) const;
    virtual void GetRightward(CVector3&) const;
    virtual void GetForward(CVector3&) const;
    virtual void GetUpward(CVector3&) const;
    virtual EClsnId GetCollisionId() const;
    virtual void SetCollisionId(EClsnId);
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    CHearingVolume();
    void Init(IMovingSceneNode*, EClsnId, float, float, void (*)(IMovingSceneNode*, CBullet*));

    IMovingSceneNode* m_owner;                          // +0x24
    unsigned char unknown28[8];
    CMatrix m_tm;                                       // +0x30
    CVector3 m_lastPosition;                            // +0x70
    CVolSphere m_localVolume;                           // +0x80
    CVolSphere m_worldVolume;                           // +0xa0
    EClsnId m_collisionId;                              // +0xc0
    void (*m_onBullet)(IMovingSceneNode*, CBullet*);    // +0xc4
};

#endif
