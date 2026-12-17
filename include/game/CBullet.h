// CBullet: a bullet in flight (IMovingSceneNode subclass), shared by every file that uses it (PortReadiness
// step 3.3).
//
// From the original: __RTTI__7CBullet and __vt__7CBullet: IMovingSceneNode's 71 slots and 11 more (Init,
// Shutdown, GetUp, GetDamage, GetScriptBulletType, GetFiredBy, AsThrown, AsProjectile, GetVelocity,
// SetExclusionPair, Penetrate), in bullet.cpp's declaration order. Inline as the original's weak copies,
// bodies as in the files that place them: GetForward, GetDamage, GetScriptBulletType, GetFiredBy, AsThrown,
// AsProjectile (anim_obj.cpp). Only declared, their weak copies defined by
// the file that places them (decision (y)): IsDrawEnabled, GetRightward, GetUp, GetTMLocalToWorld and both
// AsBullet (bullet.cpp, in that order), GetPosition (bsbifunc.cpp), GetVelocity (Soldier_object),
// SetExclusionPair and Penetrate (hearingvolume). The destructor, Draw, Init, Shutdown and the constructor are out of line (bullet.cpp).
//
// Inferred, not in any mangled name: the data members (bullet.cpp's, with the two vectors other views name at
// +0x30/+0x40), the row accessors (inline helpers of bullet.cpp and the files that place the weak copies; GetForward reads the
// front row, anim_obj.cpp's GetVelocity() helper). 0x98 bytes of members (the constructor sets
// +0x90 and +0x94), 0xa0 with the matrix's 16-byte alignment (projectilebullet's derived members start at +0xa4).
#ifndef GAME_CBULLET_H
#define GAME_CBULLET_H

#include "game/IMovingSceneNode.h"

class CThrownBullet;
class CProjectileBullet;

#ifndef GAME_ESCRIPTBULLETTYPE
#define GAME_ESCRIPTBULLETTYPE
enum EScriptBulletType {};
#endif

class CBullet : public IMovingSceneNode {
public:
    virtual ~CBullet();
    virtual void Draw(CDrawContext&);
    virtual void GetTMLocalToWorld(CMatrix&) const;
    virtual void GetPosition(CVector3&) const;      // weak: placed by bsbifunc.cpp (decision (y))
    virtual void GetRightward(CVector3&) const;
    virtual void GetForward(CVector3& forward) const { forward = FrontRow(); }
    virtual bool IsDrawEnabled() const;
    virtual CBullet* AsBullet();
    virtual const CBullet* AsBullet() const;
    virtual void Init();
    virtual void Shutdown();
    virtual void GetUp(CVector3&) const;
    virtual float GetDamage() const { return 0.0f; }
    virtual EScriptBulletType GetScriptBulletType() const { return (EScriptBulletType)-1; }
    virtual ISceneNode* GetFiredBy() const { return 0; }
    virtual CThrownBullet* AsThrown() { return 0; }
    virtual CProjectileBullet* AsProjectile() { return 0; }
    virtual void GetVelocity(CVector3&);              // weak: placed by Soldier_object (decision (y))
    virtual void SetExclusionPair(ISceneNode*);
    virtual void Penetrate(const CCollision&);
    CBullet();

    CVector3 UpRow() const { return m_tm.GetUp(); }
    CVector3 RightRow() const { return m_tm.GetRight(); }
    CVector3 FrontRow() const { return m_tm.GetFront(); }
    CVector3 PositionRow() const { return m_tm.GetPos(); }

    EClsnId m_collisionId;
    int m_kind;                             // +0x28 1 projectile, 2 thrown (their constructors)
    unsigned char unknown2c[4];
    CVector3 m_position;                    // +0x30
    CVector3 m_prevPosition;                // +0x40
    CMatrix m_tm;                           // +0x50
    float m_life;                           // +0x90 a countdown (projectilebullet m_life, thrownbullet m_detonationTime)
    float m_closest;                        // +0x94 the nearest hit so far (scene.cpp; FLT_MAX after Shutdown)
};

#endif
