// BPDFile.h: the level property data file (BPD), as propdat.cpp's LoadPropertyData loads it:
// the file header, the particle record and the particle tweakers, whose untyped slots are
// GAME_PTR32(void). The other records are in game/BPDRecords.h, kept apart so that units
// reading only those don't instantiate GAME_PTR32(void) (the PC's Ptr32<void> doesn't compile
// yet; research/notes/disc-formats.md question 8). BPDHeader is the game's name (the
// EndianSwap symbol).
#ifndef GAME_BPDFILE_H
#define GAME_BPDFILE_H

#include "game/BPDRecords.h"
#include "game/CColor.h"

// A particle record's +0x88..+0xeb: propdat swaps the words one by one, the particle
// system reads them as floats.
struct BPDParticleWords {
    int field88;
    int field8c;
    int field90;
    int field94;
    int field98;
    int field9c;
    int fielda0;
    int fielda4;
    int fielda8;
    int fieldac;
    int fieldb0;
    int fieldb4;
    int fieldb8;
    int fieldbc;
    int fieldc0;
    int fieldc4;
    int fieldc8;
    int fieldcc;
    int fieldd0;
    int fieldd4;
    int fieldd8;
    int fielddc;
    int fielde0;
    int fielde4;
    int fielde8;
};

struct BPDParticleValues {
    float field88;                     // non-zero: CreateObject creates no particle system
    int field8c;
    float extents[12];                 // the box corners, local to the record
    float velocity[3];                 // +0xc0
    int fieldcc;
    int fieldd0;
    int fieldd4;
    int fieldd8;
    int fielddc;
    int fielde0;
    float rotationSpeed[2];            // +0xe4
};

// The same words as the particle system reads them (particlesystem_property, _emit).
struct BPDParticleVector {
    float x;
    float y;
    float z;
};

struct BPDParticleSystemParams {
    float systemLifetime;              // +0x88
    int seed;
    BPDParticleVector position;        // +0x90
    BPDParticleVector positionRange;
    BPDParticleVector velocity;
    BPDParticleVector velocityRange;
    BPDParticleVector acceleration;    // +0xc0
    float size0cc;
    float size0d0;
    float size0d4;
    float size0d8;
    float size0dc;
    float particleLifetime;            // +0xe0
    float rotation;
    float rotationRate;
};

union BPDParticleParams {
    BPDParticleWords words;
    BPDParticleValues values;
    BPDParticleSystemParams system;
};

struct MOH_particle_Struct {
    MOH_core_Struct core;
    unsigned char fogFlags;            // +0x70 (particlesystem_color)
    CColor color71;                    // +0x71 the particle colours (GetParticleColor)
    CColor color75;
    unsigned char renderType;          // +0x79
    CColor color7a;
    unsigned char field7e;
    unsigned char field7f;
    unsigned char field80;
    unsigned char unknown81[1];
    short emissionRate;                // +0x82
    short emissionDelay;
    unsigned char unknown86[2];
    BPDParticleParams params;          // +0x88
    GAME_PTR32(void) shape;            // +0xec, relocated by propdat. Points at a ShapeFile (the particle
                                       // system's texture bin is looked up by it; CParticleSystem::Register
                                       // takes the BPD header's shape list as ShapeFile*), but void in the
                                       // original: propdat instantiates only offsetPtr<void> for it
};

struct BPDPathFindingNode;

struct BPDParticleTweaker {
    GAME_PTR32(char) field00;
    GAME_PTR32(void) field04;
};

struct BPDHeader {
    int field00;
    int field04;
    int field08;
    int field0c;
    GAME_PTR32(BPDPolyPath) paths;
    int pathCount;
    GAME_PTR32(BPDPathFindingNode) nodes;
    int nodeCount;
    GAME_PTR32(GAME_PTR32(void)) field20;  // particle shapes
    int field24;
    GAME_PTR32(void) field28;              // the trigger records
    int field2c;
    GAME_PTR32(MOH_particle_Struct) field30;
    int field34;
    GAME_PTR32(MOH_animatedLight_Struct) field38;
    int field3c;
    GAME_PTR32(BPDLightVolume) field40;
    int field44;
    GAME_PTR32(BPDParticleTweaker) field48;
    int field4c;
    GAME_PTR32(BPDParticleTweaker) field50;
    int field54;
};

#endif
