// BPDFile.h: the level property data file (BPD), as propdat.cpp's LoadPropertyData loads it.
//
// Byte order: little-endian on the disc; the game swaps every field after loading
// (propdat.cpp's EndianSwap overloads, skipped on the PC under GAME_LITTLE_ENDIAN).
// Offsets: the header's table fields are offsets from the header, a record's list and
// string fields offsets from the record; PatchUpAllPropertyData and PatchUpCore turn them
// into pointers in place. Those fields are GAME_PTR32 (32 bits in the file;
// research/notes/ptr32.md).
//
// The trigger records (header +0x28) each start with a MOH_core_Struct; the record type
// follows from the core's type and name hash. Record names are the game's (MOH_*_Struct,
// from the _LoadPropertyData overloads); field names are inferred.
#ifndef GAME_BPDFILE_H
#define GAME_BPDFILE_H

#include "game/GamePtr32.h"
#include "game/CQuaternion.h"

// Every trigger record starts with this core (0x70 bytes).
struct MOH_core_Struct {
    unsigned char unknown00[4];
    unsigned long field04;
    unsigned char unknown08[4];
    int type;                          // +0x0c record type (2 player start, 5 machine-gun waypoint, ...)
    float position[3];
    CQuaternion rotation;
    short field2c;
    short field2e;
    short field30;
    short field32;
    unsigned char flags;
    unsigned char team;               // soldier records
    short field36;
    short field38;
    short field3a;
    short field3c;
    unsigned char unknown3e[2];
    GAME_PTR32(char) field40;          // trigger script name (CreateBSObject in propdat)
    GAME_PTR32(unsigned long) field44; // counted list (message groups in bsmessage)
    int crc;                           // +0x48 name hash
    GAME_PTR32(char) scriptName;       // object script name (objcreate_*)
    unsigned long createArgument;      // passed to CreateObject (bsbifunc_mpweapons)
    GAME_PTR32(char) field54;
    GAME_PTR32(unsigned long) field58; // message lists (proxtrig_messages: enter, leave,
    GAME_PTR32(unsigned long) field5c; // restore enter, restore leave;
    GAME_PTR32(unsigned long) field60; // proxtrig_point: deactivate, activate)
    GAME_PTR32(unsigned long) field64;
    GAME_PTR32(unsigned long) field68;
    GAME_PTR32(unsigned long) field6c;
};

struct MOH_fogParams_Struct {
    MOH_core_Struct core;
    short field70;
    short field72;
    short field74;
    unsigned char unknown76[2];
    int field78;
    int field7c;
};

struct MOH_animatedLight_Struct {
    MOH_core_Struct core;
    unsigned char field70;
    unsigned char unknown71[1];
    short field72;
    GAME_PTR32(unsigned long) field74; // colour frames (light.cpp)
    GAME_PTR32(float) field78;         // intensity frames
};

struct MOH_playerPathController_Struct {
    MOH_core_Struct core;
    unsigned char field70;
    unsigned char field71;
    short field72;
    short field74;
    unsigned char unknown76[2];
    unsigned long field78;
    int field7c;
};

struct MOH_cameraShaker_Struct {
    MOH_core_Struct core;
    unsigned char field70;
    unsigned char field71;
    unsigned char unknown72[2];
    int field74;
    int field78;
    int field7c;
    int field80;
    int field84;
};

struct MOH_projectileGeneratorTarget_Struct {
    MOH_core_Struct core;
    unsigned char field70;
    unsigned char field71;
    short field72;
    unsigned long field74;
    unsigned long field78;
    unsigned long field7c;
    unsigned long field80;
    unsigned long field84;
    int field88;
};

struct MOH_projectileGenerator_Struct {
    MOH_core_Struct core;
    unsigned char field70;
    unsigned char field71;
    short field72;
    unsigned long field74;
    unsigned long field78;
    unsigned long field7c;
    unsigned long field80;
    unsigned long field84;
    unsigned long field88;
    unsigned long field8c;
    int field90;
    int field94;
};

struct MOH_particle_Struct {
    MOH_core_Struct core;
    unsigned char field70;
    unsigned char field71;
    unsigned char field72;
    unsigned char field73;
    unsigned char field74;
    unsigned char field75;
    unsigned char field76;
    unsigned char field77;
    unsigned char field78;
    unsigned char field79;
    unsigned char field7a;
    unsigned char field7b;
    unsigned char field7c;
    unsigned char field7d;
    unsigned char field7e;
    unsigned char field7f;
    unsigned char field80;
    unsigned char unknown81[1];
    short field82;
    short field84;
    unsigned char unknown86[2];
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
    GAME_PTR32(void) fieldec;          // the particle shape
};

struct MOH_mechanicEnvMod_Struct {
    MOH_core_Struct core;
    unsigned char field70;
    unsigned char field71;
    unsigned char unknown72[2];
    int field74;
    int field78;
};

struct MOH_envMod_Struct {
    MOH_core_Struct core;
    int field70;
};

struct MOH_pathPoint_Struct {
    MOH_core_Struct core;
};

struct MOH_wayPoint_Struct {
    MOH_core_Struct core;
    unsigned char field70;
};

struct MOH_powerup_Struct {
    MOH_core_Struct core;
    unsigned char field70;
};

struct MOH_enemy_Struct {
    MOH_core_Struct core;
    unsigned char field70;
    unsigned char field71;
    unsigned char field72;
    unsigned char field73;
    unsigned char field74;
    unsigned char field75;
    unsigned char field76;
    unsigned char field77;
    unsigned char field78;
    unsigned char field79;
    unsigned char field7a;
    unsigned char field7b;
    unsigned char field7c;
    unsigned char unknown7d[1];
    short field7e;
    short field80;
    short field82;
    short field84;
    short field86;
    short field88;
    short field8a;
    short field8c;
    short field8e;
    int field90;
    int field94;
    int field98;
    int field9c;
    int fielda0;
    int fielda4;
    int fielda8;
    int fieldac;
};

struct MOH_mechanic_Struct {
    MOH_core_Struct core;
    unsigned char field70;
    unsigned char field71;
    unsigned char unknown72[2];
    int field74;
};

struct xyzProperty_Struct {
    int field00;
    unsigned long field04;
    int field08;
    int field0c;
    float field10;
    float field14;
    float field18;
    unsigned long field1c;
    float field20;
    float field24;
    float field28;
};

struct PropPlane4 {
    float x, y, z, d;
};

// Inferred: three floats swapped as one value (a vector type of its own).
struct PropVector3 {
    float x, y, z;
};

struct BPDLight {
    int field00;
    PropVector3 field04;
    PropVector3 field10;
    float field1c;
    float field20;
    float field24;
    unsigned long field28;
    int field2c;
};

struct BPDLightVolume {
    PropVector3 field00;
    float field0c;
    float field10;
    float field14;
    int planeCount;
    GAME_PTR32(PropPlane4) planes;
    int lightCount;
    GAME_PTR32(BPDLight) lights;
    int field28;
    int field2c;
};

// A spline path's point (the paths table at header +0x10).
struct BPDPolyPath {
    int field00;
    int field04;
    float field08;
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
