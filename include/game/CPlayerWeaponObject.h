// CPlayerWeaponObject: the first-person weapon model (CAnimObject subclass), shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: __RTTI__19CPlayerWeaponObject and __vt__19CPlayerWeaponObject: CAnimObject's 80 slots
// with the destructor, Destroy, BeginUpdate, AttemptUpdate, CommitUpdate, Draw, IsVisible, IsDrawEnabled,
// GetScriptObject, AsPlayerWeaponObject and Init overridden (no new slots). GetScriptObject, both
// AsPlayerWeaponObject and Init() are weak in the original, placed by player_weapon_object_head: only declared
// here, that fragment defines them __declspec(weak) (decision (y)); every other member is out of line
// (player_weapon*.cpp). Member functions and parameter types from the mangled names, result types from the defining
// fragments. IsVisible is declared first, so it is the key function: the table (0x80187ee8) lies in
// player_weapon_object.cpp's .data, before player_weapon_object_init's, and player_weapon_object_head, the file's
// first fragment, defines IsVisible and emits the table with its RTTI records (decision (ar)).
//
// Inferred, not in any mangled name: the data members from +0x30e0, named as most matched views name them
// (offsets are what they agree on; the weapon name's length is bounded by the flags at +0x31d2), the flag
// bits. 0x31e0 bytes (the largest matched views).
#ifndef GAME_CPLAYERWEAPONOBJECT_H
#define GAME_CPLAYERWEAPONOBJECT_H

#include "game/CAnimObject.h"

class CPlayerObject;
class CWeapon;
class CSprite;
class CTexture;

#ifndef GAME_EWEAPONTYPES
#define GAME_EWEAPONTYPES
enum EWeaponTypes {};
#endif
#ifndef GAME_EWEAPONSHOOTTYPE
#define GAME_EWEAPONSHOOTTYPE
enum EWeaponShootType {};
#endif

class CPlayerWeaponObject : public CAnimObject {
public:
    virtual bool IsVisible(CDrawContext&) const;
    CPlayerWeaponObject();
    virtual ~CPlayerWeaponObject();
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual bool IsDrawEnabled() const;
    virtual BSObject* GetScriptObject() const;
    virtual CPlayerWeaponObject* AsPlayerWeaponObject();
    virtual const CPlayerWeaponObject* AsPlayerWeaponObject() const;
    virtual void Init();

    static void InitClass();
    void Init(EWeaponTypes, int, CPlayerObject*);
    void SetSleeveTexture(char*);
    void SetWeaponName(const char*);
    void CreateEjectedShell(int);
    void AddAmo(int);
    void DoneReloading();
    void Shoot(EWeaponShootType, int);
    bool IsSelectable() const;
    // inline member, defined by player_draw (decision (z3)); no symbol. Name inferred from player_draw: the zoom
    // type, 3 under the zoom cheat.
    inline int GetZoomType() const;
    void UpdateWeaponTransforms();
    void Shutdown();

    CPlayerObject* m_player;                // +0x30e0
    CWeapon* m_weapon;
    CSprite* m_scopeSprite;
    CSprite* m_scopeSprite2;
    CSprite* m_crosshair;                   // +0x30f0
    unsigned int m_unknown30f4;             // unsigned: BeginUpdate tests it with cmplwi (player_weapon_object_init)
    CVector3 m_offset;                      // +0x30f8
    float m_rotation[3];                    // +0x3108
    unsigned char unknown3114[4];
    CVector3 m_scale;                       // +0x3118
    CVector3 m_flashPosition;               // +0x3128
    unsigned char unknown3138[8];
    CMatrix m_fireMatrix;                   // +0x3140
    float m_zoom;                           // +0x3180
    float m_zoomFov;
    float m_zoomTurnScale;
    float m_value318c;
    float m_value3190;                      // +0x3190
    float m_recoilRecovery;
    float m_flashScale;
    float m_flashAngle;
    long m_flashEffect;                     // +0x31a0
    unsigned char unknown31a4[4];
    unsigned long m_attachNode;             // the "Fire" bone; unsigned long: the attach-point search's index (player_weapon_object_init)
    int m_zoomType;
    int m_state;                            // +0x31b0
    char m_weaponName[30];
    unsigned char m_flag0 : 1;              // +0x31d2
    unsigned char m_drawEnabled : 1;
    bool m_selectable : 1;
    unsigned char m_flag3 : 1;
    unsigned char unknown31d2 : 4;
    unsigned char unknown31d3;
    int m_unknown31d4;
    CTexture* m_sleeveTexture;              // +0x31d8
    unsigned char unknown31dc[4];
};

// CPlayerObject::CurrentWeapon reads CPlayerWeaponObject::m_weapon, so the two helpers need both classes complete:
// defined by whichever of CPlayerObject.h and CPlayerWeaponObject.h is included second.
#if defined(GAME_CPLAYEROBJECT_H) && defined(GAME_CPLAYERWEAPONOBJECT_H) && !defined(GAME_CPLAYEROBJECT_CURRENTWEAPON)
#define GAME_CPLAYEROBJECT_CURRENTWEAPON
inline CPlayerWeaponObject* CPlayerObject::CurrentPlayerWeapon() const {
    if (m_usingMountedWeapon)
        return 0;
    if (m_currentWeapon >= 0)
        return m_weapons[m_currentWeapon];
    return 0;
}
inline CWeapon* CPlayerObject::CurrentWeapon() const {
    if (m_usingMountedWeapon)
        return m_mountedWeapon;
    if (m_currentWeapon >= 0)
        return m_weapons[m_currentWeapon]->m_weapon;
    return 0;
}
#endif

#endif
