// CWeaponFactory: the weapon pool (g_WeaponFactory, and g_pWeaponFactory pointing at it; both defined in mainloop.cpp),
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original (mangled symbols, all out of line in weaponfactory.cpp): the constructor and destructor, Init,
// Shutdown, Reset, LoadWeaponParameters, LoadWeaponObjects, GetWeaponPropertiesByCRC, CreateWeapon,
// CreateWeaponByCRC and DestroyWeapon. No virtuals.
//
// Inferred, not in any mangled name: the data members, as weaponfactory.cpp names them (0x1c bytes, the size every
// view gives): the weapon property records loaded from disc, the meshes, the weapon array and its free and active
// lists (linked through CWeapon +0x24), the loaded flag and the record count.
#ifndef GAME_CWEAPONFACTORY_H
#define GAME_CWEAPONFACTORY_H

class CWeapon;
class CStaticMesh;
class ISceneNode;
struct WeaponProperties_struct;
#ifndef GAME_EWEAPONTYPES
#define GAME_EWEAPONTYPES
enum EWeaponTypes {};
#endif

class CWeaponFactory {
public:
    WeaponProperties_struct* GetWeaponPropertiesByCRC(int, int*);
    CWeapon* CreateWeapon(EWeaponTypes, ISceneNode*, int);
    void Shutdown();
    void Reset();
    void Init();
    CWeaponFactory();
    ~CWeaponFactory();
    void LoadWeaponParameters();
    void LoadWeaponObjects();
    void DestroyWeapon(CWeapon*);
    CWeapon* CreateWeaponByCRC(int, ISceneNode*, int);

    WeaponProperties_struct* m_properties;  // +0x00
    CStaticMesh* m_meshes;
    CWeapon* m_weapons;
    CWeapon* m_free;
    CWeapon* m_active;                      // +0x10
    bool m_loaded;
    int m_count;                            // +0x18
};

extern CWeaponFactory g_WeaponFactory;
extern CWeaponFactory* g_pWeaponFactory;

#endif
