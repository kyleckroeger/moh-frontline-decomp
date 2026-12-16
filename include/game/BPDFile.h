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
// The particle system's parameters (BPDParticleSystemParams) as words, for the swap and the getters.
struct BPDParticleWords {
    int systemLifetime;
    int seed;
    int positionX;
    int positionY;
    int positionZ;
    int positionRangeX;
    int positionRangeY;
    int positionRangeZ;
    int velocityX;
    int velocityY;
    int velocityZ;
    int velocityRangeX;
    int velocityRangeY;
    int velocityRangeZ;
    int accelerationX;
    int accelerationY;
    int accelerationZ;
    int size0cc;
    int size0d0;
    int size0d4;
    int size0d8;
    int size0dc;
    int particleLifetime;
    int rotation;
    int rotationRate;
};

struct BPDParticleValues {
    float systemLifetime;                     // non-zero: CreateObject creates no particle system
    int seed;
    float extents[12];                 // the box corners, local to the record
    float velocity[3];                 // +0xc0
    int size0cc;
    int size0d0;
    int size0d4;
    int size0d8;
    int size0dc;
    int particleLifetime;
    float rotationSpeed[2];            // +0xe4
};

// The same words as the particle system reads them (particlesystem.cpp).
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
    unsigned char fogFlags;            // +0x70 (particlesystem.cpp)
    CColor color71;                    // +0x71 the particle colours (GetParticleColor)
    CColor color75;
    unsigned char renderType;          // +0x79
    CColor color7a;
    unsigned char endColorG;
    unsigned char endColorB;
    unsigned char endColorA;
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
    GAME_PTR32(GAME_PTR32(void)) particleShapes;
    int particleShapeCount;
    GAME_PTR32(void) triggers;              // the trigger records (MOH_core_Struct)
    int triggerCount;
    GAME_PTR32(MOH_particle_Struct) particles;
    int particleCount;
    GAME_PTR32(MOH_animatedLight_Struct) animatedLights;
    int animatedLightCount;
    GAME_PTR32(BPDLightVolume) lightVolumes;
    int lightVolumeCount;
    GAME_PTR32(BPDParticleTweaker) field48;
    int tweakerCount48;
    GAME_PTR32(BPDParticleTweaker) field50;
    int tweakerCount50;
};

#endif
