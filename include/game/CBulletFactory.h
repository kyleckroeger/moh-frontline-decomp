// CBulletFactory: the bullet pools (g_BulletFactory, and g_pBulletFactory pointing at it; both defined in
// mainloop.cpp), shared by every file that uses it (PortReadiness step 3.3).
//
// From the original (mangled symbols, all out of line in bulletfactory.cpp): CBulletFactory's constructor and
// destructor, Init, Shutdown, Reset, LoadBulletParameters, LoadBulletGUISprites, DeleteBulletGUISprites,
// GetBulletWeight, CanBulletTypeCook, GetBulletSprite, CreateBullet and DestroyBullet; the template
// CBulletFactoryHelper<Bullet, Properties, Types> and its two instances (projectile and thrown bullets), whose
// members bulletfactory.cpp defines. No virtuals.
//
// Inferred, not in any mangled name: the data members, as bulletfactory.cpp names them.
#ifndef GAME_CBULLETFACTORY_H
#define GAME_CBULLETFACTORY_H

#include "game/CVector3.h"
#include "game/ISceneNode.h"

class CBullet;
class CProjectileBullet;
class CThrownBullet;
struct ProjectileBulletProperties_struct;
struct ThrownBulletProperties_struct;
#ifndef GAME_EBULLETTYPES
#define GAME_EBULLETTYPES
enum EThrownBulletTypes {};
enum EProjectileBulletTypes {};
#endif

template <class Bullet, class Properties, class Types>
class CBulletFactoryHelper {
public:
    CBulletFactoryHelper();
    ~CBulletFactoryHelper();
    void Init(Properties*);
    void Reset();
    void Shutdown();
    Bullet* CreateBullet(Types, CVector3, CVector3, float, EClsnId, float, ISceneNode*);
    void DestroyBullet(Bullet*);

    Bullet* m_bullets;
    Bullet* m_free;
    Bullet* m_used;
    Properties* m_properties;
    bool m_initialised;
};

class CBulletFactory {
public:
    CBulletFactory();
    ~CBulletFactory();
    float GetBulletWeight(bool, int);
    void DeleteBulletGUISprites();
    void LoadBulletGUISprites();
    void LoadBulletParameters();
    bool CanBulletTypeCook(bool, int);
    void* GetBulletSprite(bool, int);
    void DestroyBullet(CBullet*);
    CBullet* CreateBullet(int, bool, CVector3, CVector3, float, EClsnId, float, ISceneNode*);
    void Shutdown();
    void Reset();
    void Init();

    ProjectileBulletProperties_struct* m_projectileProperties;
    ThrownBulletProperties_struct* m_thrownProperties;
    CBulletFactoryHelper<CProjectileBullet, ProjectileBulletProperties_struct, EProjectileBulletTypes> m_projectiles;
    CBulletFactoryHelper<CThrownBullet, ThrownBulletProperties_struct, EThrownBulletTypes> m_thrown;
    bool m_initialised;
};

extern CBulletFactory g_BulletFactory;
extern CBulletFactory* g_pBulletFactory;

#endif
