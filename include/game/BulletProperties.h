// BulletProperties.h: the bullet parameter file's records (research/notes/disc-formats.md).
// CBulletFactory::LoadBulletParameters (bulletfactory.cpp) reads the file's tagged entries: kind 2 is a
// ProjectileBulletProperties_struct (64 bytes), kind 3 a ThrownBulletProperties_struct (76 bytes), each after a
// 16-bit index into CBulletFactory's m_projectileProperties / m_thrownProperties arrays. The factory hands a bullet
// its record at Init; CProjectileBullet and CThrownBullet read it through m_properties.
//
// Byte order: little-endian on the disc; LoadBulletParameters swaps the words and shorts in place after the copy
// (the shorts at +0x34 and +0x48; every word it swaps is a field below or an unknown word).
//
// One slot holds a run-time pointer the game writes after loading (32 bits in the file, so GAME_PTR32): +0x2c
// the GUI sprite LoadBulletGUISprites creates.
//
// Names: the struct names are the game's (CBulletFactoryHelper's template arguments); field names are inferred
// from the readers. +0 is `weight` as bulletfactory.cpp (the defining file) returns it from GetBulletWeight; the
// bullets also scale their launch velocity by it.
#ifndef GAME_BULLETPROPERTIES_H
#define GAME_BULLETPROPERTIES_H

#include "game/GamePtr32.h"

class CSprite;

struct ProjectileBulletProperties_struct {
    float weight;                      // +0x00 (projectilebullet: the speed scale)
    unsigned char unknown04[20];
    char spriteName[20];               // +0x18
    GAME_PTR32(CSprite) sprite;        // +0x2c set at load
    float damage;                      // +0x30
    short life;                        // +0x34
    unsigned char unknown36[2];
    float width;                       // +0x38
    unsigned char unknown3c[4];
};

struct ThrownBulletProperties_struct {
    float weight;                      // +0x00 (thrownbullet: the speed scale)
    unsigned char unknown04[20];
    char spriteName[20];               // +0x18
    GAME_PTR32(CSprite) sprite;        // +0x2c set at load
    unsigned char unknown30[8];        // two words (swapped at load)
    float friction;                    // +0x38
    float bounce;                      // +0x3c
    float damage;                      // +0x40
    float explosionRadius;             // +0x44
    short fuse;                        // +0x48
    signed char bounces;               // +0x4a
    signed char canCook;               // +0x4b
};

#endif
