// WeaponProperties.h: the weapon parameter file's records (research/notes/disc-formats.md). The
// file (named by the level contents' type-11 resource, one per difficulty and one for
// multiplayer) is an array of these 80-byte records; CWeaponFactory::LoadWeaponParameters
// (weaponfactory.cpp) loads it, swaps each record and keeps the array as m_properties. CWeapon
// and the script built-ins read their weapon's record through CWeapon::m_properties.
//
// Byte order: little-endian on the disc; EndianSwap(WeaponProperties_struct&) swaps the words
// and shorts after loading (skipped on the PC under GAME_LITTLE_ENDIAN).
//
// Two slots hold run-time pointers the game writes after loading (32 bits in the file, so
// GAME_PTR32): +0x28 the weapon's static mesh (LoadWeaponObjects first stores a record index or
// -1 there through a pointer cast, then the mesh), +0x40 the sprite LoadMeshes creates.
//
// Names: WeaponProperties_struct is the game's (the EndianSwap symbol); field names are inferred
// from the readers (weapon.cpp's names win where readers differ).
#ifndef GAME_WEAPONPROPERTIES_H
#define GAME_WEAPONPROPERTIES_H

#include "game/GamePtr32.h"

class CStaticMesh;
class CSprite;

struct WeaponProperties_struct {
    unsigned long crc;                 // the weapon's name hash
    short clipSize;                    // +0x04 (bsbifunc_ammo: the maximum ammunition)
    short fireDelay;                   // +0x06 (bsbifunc_death: the refire rate)
    float speed;                       // +0x08
    short bulletType;                  // +0x0c
    short projectile;                  // +0x0e
    short bulletsPerShot;              // +0x10
    short maxReserve;                  // +0x12
    char meshName[20];                 // +0x14 the weapon object's mesh
    GAME_PTR32(CStaticMesh) mesh;      // +0x28 set at load (see above)
    char spriteName[20];               // +0x2c
    GAME_PTR32(CSprite) sprite;        // +0x40 set at load
    float spread;                      // +0x44
    short soundType;                   // +0x48
    short hand;                        // +0x4a (player_weapon, thrownbullet: flags)
    float noise;                       // +0x4c
};

#endif
