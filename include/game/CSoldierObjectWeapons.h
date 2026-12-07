// CSoldierObject's weapon-switch inlines (no symbol; inlined at each use). They need CWeapon complete, so
// CSoldierObject.h and CWeapon.h both include this file at their end and the definitions appear once both
// classes are defined (this file has no include guard of its own for that reason).
// SwitchWeapon (bsbifunc_givegrenade, bsbifunc_setobjinfo; decision (k)): bit 7 of the slot flips the weapon's
// hand; the dead second test of 'current' is the original's. SelectWeapon (player_weapon; decision (ac)): the
// same without the hand bit.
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

inline void CSoldierObject::SelectWeapon(int index) {
    if (m_weapons[m_currentWeapon]) {
        m_weapons[m_currentWeapon]->Update(1.0f, false);
    } else {
        if (m_weapons[m_currentWeapon]) {
            if (!(m_weapons[m_currentWeapon]->m_properties->hand & 1))
                DetachObject("lt_hand");
            else
                DetachObject("rt_hand");
        }
        m_currentWeapon = index;
        return;
    }
    m_currentWeapon = index;
    char* bone;
    int crc;
    if (!(m_weapons[m_currentWeapon]->m_properties->hand & 1)) {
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
inline bool CSoldierObject::IsReloading() {
    CWeapon* weapon = GetCurrentWeapon();
    unsigned char reloading = false;
    if (weapon)
        reloading = weapon->reloading;
    return reloading;
}

inline void CSoldierObject::FinishReloading(int i) {
    if (GetWeapon(i)) {
        GetWeapon(i)->DoneReloading();
        GetWeapon(i)->AddAmo(20);
    }
}
#endif
