// ConfigView: g_config, the program's switches (Moh2.cpp defines it; 20 bytes, .bss 0x80196a80). Nothing in the image
// sets a switch after the constructor, so they are the original's debug options.
//
// From the original: the global's name and size and the constructor's stores (Moh2.cpp's static initialisation).
// Inferred: the type's name, and the switches' names from the code each one turns off; the rest have no reader and
// keep their offsets.
#ifndef GAME_CONFIGVIEW_H
#define GAME_CONFIGVIEW_H

struct ConfigView {
    ConfigView() {
        value0c = 0;
        m_noStaticMeshes = false;
        m_noWorldDraw = false;
        m_noShadows = true;
        m_noAnimObjects = false;
        m_noSoldiers = false;
        m_noPlayerWeapon = false;
        m_noParticles = false;
        m_noSkyBox = false;
        m_noSprites = false;
        flag09 = false;
        flag0a = false;
    }

    bool m_noStaticMeshes;      // +0x00: staticmesh.cpp
    bool m_noWorldDraw;         // +0x01: the compartments (compartment_head.cpp)
    bool m_noShadows;           // +0x02: shadow.cpp, compartment_head.cpp
    bool m_noAnimObjects;       // +0x03: anim_obj.cpp, Soldier_object.cpp, player_weapon_object.cpp
    bool m_noSoldiers;          // +0x04: Soldier_object.cpp
    bool m_noPlayerWeapon;      // +0x05: player_weapon_object.cpp
    bool m_noParticles;         // +0x06: particlesystem.cpp
    bool m_noSkyBox;            // +0x07: skybox.cpp
    bool m_noSprites;           // +0x08: sprite.cpp
    bool flag09;
    bool flag0a;
    int value0c;
    unsigned char unknown10[4];
};

extern ConfigView g_config;

#endif
