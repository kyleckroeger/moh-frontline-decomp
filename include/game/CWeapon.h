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
// that Init takes (its layout is not shared yet: each file keeps its view). The script object at +0x2d8 is
// a BSGO_Dummy (game/BSGO_Dummy.h; Init points its scene node at the weapon); the words after it
// (+0x2f0..+0x2f8) are zeroed by Init and may belong to its proximity record. 0x2fc bytes of members, 0x300
// with the 16-byte alignment of its matrices.
#ifndef GAME_CWEAPON_H
#define GAME_CWEAPON_H

#include "game/CStaticObject.h"
#include "game/BSGO_Dummy.h"

class ISceneNode;
class CDrawContext;
struct WeaponProperties_struct;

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
    int GetWeaponSoundType() const;
    float GetBulletSpeed() const;
    void FireBullet();
    void Update(float, bool);
    void DoneReloading();
    void ReloadSingle();
    void StartReloading();
    void Empty();
    void AddAmo(short);
    void Shoot(EWeaponShootType, float, float);
    void* GetBulletSprite() const;
    void Shutdown();
    void Init(EWeaponTypes, WeaponProperties_struct*, ISceneNode*, short);
    int GetType() { return m_type; }               // name inferred from player_weapon_drawenabled
    void ClearReloading() { reloading = 0; }        // name inferred from bsbifunc_reload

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
    void* m_muzzleFlash;
    float m_weaponSpeedScale;               // +0x2d0
    ISceneNode* m_owner;
    BSGO_Dummy m_scriptObject;              // +0x2d8
    int m_unknown2f0;                       // +0x2f0
    int m_unknown2f4;
    int m_unknown2f8;
};

// CSoldierObject::SwitchWeapon needs CWeapon complete: defined by whichever of CSoldierObject.h and CWeapon.h is
// included second (the same block is in both). Bit 7 of the slot flips the weapon's hand; the dead second test of
// 'current' is the original's.
#if defined(GAME_CSOLDIEROBJECT_H) && defined(GAME_CWEAPON_H) && !defined(GAME_CSOLDIEROBJECT_SWITCHWEAPON)
#define GAME_CSOLDIEROBJECT_SWITCHWEAPON
inline void CSoldierObject::SwitchWeapon(int slot) {
    CWeapon* current = m_weapons[m_currentWeapon];
    char* bone;
    int crc;

    if (current) {
        current->Update(1.0f, false);
    } else {
        if (current) {
            if ((((slot / 128) + current->m_properties->hand) & 1) == 0)
                DetachObject("lt_hand");
            else
                DetachObject("rt_hand");
        }
        m_currentWeapon = slot & ~0x80;
        return;
    }
    m_currentWeapon = slot & ~0x80;
    if ((((slot / 128) + m_weapons[m_currentWeapon]->m_properties->hand) & 1) == 0) {
        bone = "lt_hand";
        crc = 0x4C83C769;
    } else {
        bone = "rt_hand";
        crc = 0xD58A96D3;
    }
    if (g_bInMultiplayerMode) {
        DetachObject("lt_hand");
        DetachObject("rt_hand");
    } else {
        DetachObject(bone);
    }
    AttachObject(m_weapons[m_currentWeapon], bone, crc);
    if (!g_bInMultiplayerMode)
        ((CAIFilterSoldierObject*)m_doodad.m_filter)->UpdateManualUpdateVars();
    SetBulletEmitter(m_weapons[m_currentWeapon], bone);
}
#endif

#endif
