// CWeapon: a weapon object (CStaticObject subclass), shared by every file that uses it (PortReadiness
// step 3.3).
//
// From the original: __RTTI__7CWeapon (IDestructible .. CStaticObject .. CWeapon) and __vt__7CWeapon:
// CStaticObject's 87 slots with the destructor, BeginUpdate, Draw, GetPosition, Init and AsWeaponObject
// overridden. GetPosition, Init and AsWeaponObject are inline (weak copies placed by weapon.cpp, bodies as
// weapon.cpp has them); every other member is out of line (weapon.cpp). Member functions and parameter
// types from the mangled names.
//
// Inferred, not in any mangled name: GetType and ClearReloading (view-only inline accessors, ruling 11; no
// symbol), the data members (weapon.cpp's names; offsets from weapon.cpp and the
// 41 matched views), the result types, the bitfields at +0x2c0. m_properties is the WeaponProperties_struct
// that Init takes (game/WeaponProperties.h). CanAddAmo is a view-only inline too (ruling 11). The script object at +0x2d8 is
// a BSGO_Dummy (game/BSGO_Dummy.h; Init points its scene node at the weapon); the words after it
// (+0x2f0..+0x2f8) are zeroed by Init and may belong to its proximity record. 0x2fc bytes of members, 0x300
// with the 16-byte alignment of its matrices.
#ifndef GAME_CWEAPON_H
#define GAME_CWEAPON_H

#include "game/CStaticObject.h"
#include "game/BSGO_Dummy.h"
#include "game/WeaponProperties.h"

class ISceneNode;
class CDrawContext;
class CSprite;

#ifndef GAME_EWEAPONTYPES
#define GAME_EWEAPONTYPES
enum EWeaponTypes {};
#endif
#ifndef GAME_EWEAPONSHOOTTYPE
#define GAME_EWEAPONSHOOTTYPE
enum EWeaponShootType {};
#endif

class CWeapon : public CStaticObject {
public:
    CWeapon();
    virtual ~CWeapon();
    virtual void BeginUpdate(float);
    virtual void Draw(CDrawContext&);
    virtual CWeapon* AsWeaponObject() { return this; }
    virtual void GetPosition(CVector3& v) const { v = m_weaponPosition; }
    virtual void Init() { CStaticObject::Init(); }

    static void* operator new[](unsigned long, char*);
    unsigned char GetMuzzleFlashStatus();
    void SetInfiniteAmo(bool);
    bool CanCook() const;
    short GetWeaponSoundType() const;      // short: its callers sign-extend the result (player_weapon, bsbifunc_grenade)
    float GetBulletSpeed() const;
    void FireBullet();
    void Update(float, bool);
    void DoneReloading();
    void ReloadSingle();
    void StartReloading();
    void Empty();
    void AddAmo(short);
    void Shoot(EWeaponShootType, float, float);
    CSprite* GetBulletSprite() const;      // the player's GetBulletSprite returns it as a CSprite* (player_weapon)
    void Shutdown();
    void Init(EWeaponTypes, WeaponProperties_struct*, ISceneNode*, short);
    int GetType() { return m_type; }               // name inferred from player_weapon_drawenabled
    bool CanAddAmo() { return (unsigned int)m_properties->maxReserve > (unsigned int)m_reserve; } // name inferred from player_weapon_drawenabled
    void ClearReloading() { reloading = 0; }        // name inferred from bsbifunc_reload
    CStaticObject* GetMuzzleFlash() { return m_muzzleFlash; }   // name inferred from Tank_object

    WeaponProperties_struct* m_properties;  // +0x280
    short m_reserve;
    short m_loaded;
    float m_fireTimer;
    int m_reloadState;
    float m_shootValue;                     // +0x290
    int m_clsnId;
    EWeaponTypes m_type;
    float m_cookTime;
    CVector3 m_direction;                   // +0x2a0
    CVector3 m_weaponPosition;              // +0x2b0
    unsigned char reloading : 1;            // +0x2c0
    unsigned char fired : 1;
    unsigned char falling : 1;
    unsigned char infiniteAmmo : 1;
    unsigned char flashShown : 1;
    unsigned char muzzleFlash : 1;
    unsigned char unknown2c0 : 2;
    unsigned char unknown2c1[3];
    float m_flashTime;                      // +0x2c4
    float m_flashDuration;
    CStaticObject* m_muzzleFlash;           // +0x2cc: weaponfactory's g_pStaticObjectMuzzleFlashNPC
    float m_weaponSpeedScale;               // +0x2d0
    ISceneNode* m_owner;
    BSGO_Dummy m_scriptObject;              // +0x2d8
    int m_unknown2f0;                       // +0x2f0
    int m_unknown2f4;
    int m_unknown2f8;
};

#include "game/CSoldierObjectWeapons.h"

#endif
