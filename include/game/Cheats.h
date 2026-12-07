// Cheats: the cheat switches, g_cheats (0x14 bytes, defined in Moh2.cpp), shared by every file that reads them
// (PortReadiness step 3.3).
//
// Nothing here is in a mangled name: the type, member and method names are inferred. CShellMenu::
// SetGlobalCheatStructure (ShellMenu_gallery) sets them from the ten gallery secrets; mainloop clears them in
// multiplayer and Moh2's static initialiser at start-up, both with Reset's store order (+0x0d, +0x0e, then +0x0c).
// Member names follow the readers (decision (c); Moh2's own names are placeholders apart from slowmo).
#ifndef GAME_CHEATS_H
#define GAME_CHEATS_H

struct Cheats {
    Cheats() { Reset(); }
    void Reset() {
        m_invincible = false;
        m_infiniteAmmo = false;
        m_zoomCheat = false;
        m_slowmoOnJump = false;
        m_slowmo = 0.0f;
        m_bulletShield = false;
        m_randomStaticMeshes = false;
        m_keepGrenadeSpeed = false;
        m_noMuzzleFlash = false;
        m_headShotsOnly = false;
        m_oneHitKills = false;
        m_bigDamage = false;
        m_invisibleSoldiers = false;
        m_flag10 = false;
    }

    bool m_invincible;                   // +0x00 the player takes no damage (bullets, explosions)
    bool m_infiniteAmmo;                 // +0x01 weapon.cpp
    bool m_zoomCheat;                    // +0x02 every player weapon zooms as type 3 (sniper)
    bool m_slowmoOnJump;                 // +0x03 a jump starts m_slowmo (player_beginupdate)
    float m_slowmo;                      // +0x04 seconds of slow motion left; the frame delta is scaled by 0.1
    bool m_bulletShield;                 // +0x08 Pause, hearingvolume
    bool m_randomStaticMeshes;           // +0x09 AnimObjFactory picks random static meshes
    bool m_keepGrenadeSpeed;             // +0x0a grenades bounce without friction and keep their speed
    bool m_noMuzzleFlash;                // +0x0b also: big grenade explosions, projectile bullets not drawn
    bool m_bigDamage;                    // +0x0c a hit on a soldier does 1000 damage
    bool m_headShotsOnly;                // +0x0d only head/neck hits damage soldiers
    bool m_oneHitKills;                  // +0x0e a hit on the player does 1000 damage
    bool m_invisibleSoldiers;            // +0x0f soldiers drawn with alpha 0
    bool m_flag10;                       // +0x10 only cleared
};

extern Cheats g_cheats;

#endif
