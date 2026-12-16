// CCollisionVolume: a scene node that is only a volume to collide with (collisionvolume.cpp; objcreate.cpp makes them).
//
// From the original: the class and function names and the virtual table. Inferred: the members, from the functions.
#ifndef GAME_CCOLLISIONVOLUME_H
#define GAME_CCOLLISIONVOLUME_H

#include "game/ISceneNode.h"
#include "game/CMatrix.h"

class CCollisionVolume : public ISceneNode {
public:
    virtual void MarkForDestruction(int);
    virtual ~CCollisionVolume();
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual IVolume* GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual void GetTMLocalToWorld(CMatrix&) const;
    virtual void GetPosition(CVector3&) const;
    virtual void GetRightward(CVector3&) const;
    virtual void GetForward(CVector3&) const;
    virtual void GetUpward(CVector3&) const;
    virtual EClsnId GetCollisionId() const;
    virtual void SetCollisionId(EClsnId);
    virtual BSObject* GetScriptObject() const;
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    virtual CCollisionVolume* AsCollisionVolume();
    virtual const CCollisionVolume* AsCollisionVolume() const;
    virtual void SetScript(BSObject*);   // weak: defined in objcreate.cpp, which places it
    CCollisionVolume();
    void Init(IVolume*, CMatrix*, EClsnId);

    CVector3 GetUp() const { return m_tm.up; }
    CVector3 GetFwd() const { return m_tm.front; }
    CVector3 GetRight() const { return m_tm.right; }
    CVector3 GetPos() const { return m_tm.pos; }

    unsigned char unknown24[12];
    CMatrix m_tm;
    IVolume* m_volume;
    EClsnId m_collisionId;
    BSObject* m_script;
};

#endif
