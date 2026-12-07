// CBullet: a bullet in flight (IMovingSceneNode subclass), shared by every file that uses it (PortReadiness
// step 3.3).
//
// From the original: __RTTI__7CBullet and __vt__7CBullet: IMovingSceneNode's 71 slots and 11 more (Init,
// Shutdown, GetUp, GetDamage, GetScriptBulletType, GetFiredBy, AsThrown, AsProjectile, GetVelocity,
// SetExclusionPair, Penetrate), in bullet.cpp's declaration order. Inline as the original's weak copies,
// bodies as the placing fragments have them: AsBullet, GetTMLocalToWorld, GetUp, GetRightward,
// IsDrawEnabled (bullet.cpp), GetForward, GetDamage, GetScriptBulletType,
// GetFiredBy, AsThrown, AsProjectile (anim_obj.cpp), GetVelocity (Soldier_object_attach). Only declared, their
// weak copies defined by the fragment that places them (decision (y)): GetPosition (bsbifunc_debug),
// SetExclusionPair and Penetrate (hearingvolume). The destructor, Draw, Init, Shutdown and the constructor are out of line
// (bullet.cpp).
//
// Inferred, not in any mangled name: the data members (bullet.cpp's, with the two vectors other views name at
// +0x30/+0x40), the row accessors (inline helpers of bullet.cpp and the placing fragments; GetForward reads the
// front row, anim_obj.cpp's GetVelocity() helper). 0x98 bytes of members (the constructor sets
// +0x90 and +0x94), 0xa0 with the matrix's 16-byte alignment (projectilebullet's derived members start at +0xa4).
#ifndef GAME_CBULLET_H
#define GAME_CBULLET_H

#include "game/IMovingSceneNode.h"

class CThrownBullet;
class CProjectileBullet;

class CBullet : public IMovingSceneNode {
public:
    virtual ~CBullet();
    virtual void Draw(CDrawContext&);
    virtual void GetTMLocalToWorld(CMatrix& matrix) const { matrix = m_tm; }
    virtual void GetPosition(CVector3&) const;      // weak: placed by bsbifunc_debug (decision (y))
    virtual void GetRightward(CVector3& v) const { v = RightRow(); }
    virtual void GetForward(CVector3& forward) const { forward = FrontRow(); }
    virtual bool IsDrawEnabled() const { return true; }
    virtual CBullet* AsBullet() { return this; }
    virtual const CBullet* AsBullet() const { return this; }
    virtual void Init();
    virtual void Shutdown();
    virtual void GetUp(CVector3& v) const { v = UpRow(); }
    virtual float GetDamage() const { return 0.0f; }
    virtual int GetScriptBulletType() const { return -1; }
    virtual ISceneNode* GetFiredBy() const { return 0; }
    virtual CThrownBullet* AsThrown() { return 0; }
    virtual CProjectileBullet* AsProjectile() { return 0; }
    virtual void GetVelocity(CVector3&) {}
    virtual void SetExclusionPair(ISceneNode*);
    virtual void Penetrate(const CCollision&);
    CBullet();

    CVector3 UpRow() const { return m_tm.up; }
    CVector3 RightRow() const { return m_tm.right; }
    CVector3 FrontRow() const { return m_tm.front; }
    CVector3 PositionRow() const { return m_tm.pos; }

    int data24;
    int data28;
    unsigned char unknown2c[4];
    CVector3 m_position;                    // +0x30
    CVector3 m_prevPosition;                // +0x40
    CMatrix m_tm;                           // +0x50
    float data90;                           // +0x90
    float data94;
};

#endif
