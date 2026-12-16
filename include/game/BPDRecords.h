// BPDRecords.h: the property data file's (BPD) trigger records and light/path records;
// game/BPDFile.h adds the file header and the records with untyped slots. The format:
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
// from the _LoadPropertyData overloads); field names are inferred from use;
// a fieldNN is one only the property getters (bsmachin.cpp) read.
#ifndef GAME_BPDRECORDS_H
#define GAME_BPDRECORDS_H

#include "game/GamePtr32.h"
#include "game/CQuaternion.h"

// BPDLight, BPDLightVolume, xyzProperty_Struct and the MOH_* records are the game's
// names (the out-of-line EndianSwap and _LoadPropertyData overloads' symbols).

// A record's message list: the count, then that many message ids.
struct BPDMessageList {
    unsigned int count;
    unsigned int messages[1];
};

// The core's +0x35: a soldier record's team, a player record's created flag (set when the
// player is created from it).
union BPDCoreState {
    unsigned char team;
    bool created;
};

// Every trigger record starts with this core (0x70 bytes).
struct MOH_core_Struct {
    int id;                            // the record class hash (propdat switches on it)
    unsigned long recordSize;          // +0x04: to the next trigger record (propdat)
    unsigned char unknown08[4];
    int type;                          // +0x0c record type (2 player start, 5 machine-gun waypoint, ...)
    float position[3];
    CQuaternion rotation;
    short shape;                       // trigger volume shape (proxtrig, objcreate_*)
    short size[3];
    unsigned char flags;               // +0x34 read as bits 0 and 1 (bsmachin, bsbifunc.cpp); a
                                       // mounted gun's bit 1: it has its own weapon (player_mmg)
    BPDCoreState state;                // +0x35
    short field36;
    short propId;                      // +0x38: the "ID" of bsbifunc.cpp's duplicate message; a player start's
                                       // player number in multiplayer
    short field3a;
    short field3c;
    unsigned char unknown3e[2];
    GAME_PTR32(char) triggerScriptName; // +0x40 (CreateBSObject in propdat)
    GAME_PTR32(unsigned long) properties; // +0x44 counted list: the count, then (key << 16) | value
                                       // words (message groups in bsmessage, the sound type
                                       // and bank in bsbifunc.cpp)
    int crc;                           // +0x48 name hash
    GAME_PTR32(char) scriptName;       // object script name (objcreate_*)
    unsigned long createArgument;      // passed to CreateObject (bsbifunc.cpp)
    GAME_PTR32(char) field54;
    GAME_PTR32(BPDMessageList) enter;  // the message lists sent to the trigger's script
    GAME_PTR32(BPDMessageList) leave;  // (proxtrig)
    GAME_PTR32(BPDMessageList) restoreEnter;
    GAME_PTR32(BPDMessageList) restoreLeave;
    GAME_PTR32(BPDMessageList) deactivate;
    GAME_PTR32(BPDMessageList) activate;
};

// The records of class 0x4d078f23 (core +0): propdat swaps only the eight halfwords at
// +0x2c; +0x34..+0x3a are the acquire set proxtrig passes to CWorldObject. The
// record's name is unknown.
struct BPDAcquireRecord {
    unsigned char unknown00[44];
    short field2c;
    short field2e;
    short field30;
    short field32;
    short acquire[4];                  // +0x34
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

// An animated light's colour frames: propdat relocates and swaps them as words, light.cpp
// reads each frame's four bytes.
typedef unsigned char BPDColorFrame[4];
union BPDLightFrames {
    GAME_PTR32(unsigned long) words;
    GAME_PTR32(BPDColorFrame) frames;
};

struct MOH_animatedLight_Struct {
    MOH_core_Struct core;
    unsigned char mode;
    unsigned char unknown71[1];
    short frameCount;
    BPDLightFrames colors;             // one 4-byte colour per frame
    GAME_PTR32(float) intensities;     // one per frame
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


struct MOH_mechanicEnvMod_Struct {      // type 8: collision volumes
    MOH_core_Struct core;
    unsigned char health;              // objcreate.cpp
    unsigned char dumpFlag;           // bsbifunc.cpp
    unsigned char unknown72[2];
    int dumpType;
    int field78;
};

struct MOH_envMod_Struct {
    MOH_core_Struct core;
    int field70;
};

struct MOH_pathPoint_Struct {
    MOH_core_Struct core;
};

// A waypoint's +0x70: eight flags (bsbifunc.cpp reads them one by one).
struct BPDWayPointBits {
    unsigned char flag80 : 1;
    unsigned char flag40 : 1;
    unsigned char flag20 : 1;
    unsigned char flag10 : 1;
    unsigned char flag08 : 1;
    unsigned char flag04 : 1;
    unsigned char flag02 : 1;
    unsigned char flag01 : 1;
};

union BPDWayPointFlags {
    unsigned char byte;
    BPDWayPointBits bits;
};

struct MOH_wayPoint_Struct {
    MOH_core_Struct core;
    BPDWayPointFlags wayFlags;
};

struct MOH_powerup_Struct {
    MOH_core_Struct core;
    unsigned char field70;
};

struct MOH_enemy_Struct {              // type 3: soldiers (objcreate.cpp)
    MOH_core_Struct core;
    unsigned char health;
    unsigned char dumpFlag;           // bsbifunc.cpp
    unsigned char field72;
    unsigned char trackSpreadLevel;     // +0x73: 0..2, a narrower spread each (AIFilter.cpp)
    unsigned char field74;
    unsigned char trackPeriodLevel;     // +0x75: 0..2, half, one or two seconds
    unsigned char field76;
    unsigned char field77;
    unsigned char field78;
    unsigned char searchScale;         // bsbifunc.cpp
    unsigned char field7a;
    unsigned char field7b;
    unsigned char field7c;
    unsigned char unknown7d[1];
    short field7e;
    short sightDistance;               // +0x80, in sixteenths, as the hearing distance
    short hearing;
    short state;                       // +0x84: the script data's starting state
    short field86;
    short field88;
    short field8a;
    short field8c;
    short field8e;
    int dumpType;
    int field94;
    int weapons[3];                    // +0x98, the soldier's three weapon ids
    int fielda4;
    int fielda8;
    int fieldac;
};

// A tank's trigger record (objcreate.cpp CreateRootHierObject). No reader names a tank kind of its
// own: the layout is inferred from the soldier record's health (+0x70) and weapons[3] (+0x98),
// the two fields the tank code reads at the same offsets (decision (h)).
typedef MOH_enemy_Struct MOH_tank_Struct;

struct MOH_mechanic_Struct {           // type 2: unique objects, the player starts among them
    MOH_core_Struct core;
    unsigned char health;              // objcreate.cpp
    unsigned char dumpFlag;           // bsbifunc.cpp
    unsigned char unknown72[2];
    int dumpType;
};

// A mounted machine gun's record (player_mmg): the record class of MOH_mechanic_Struct (type 2),
// whose +0x70/+0x71 the gun reads as its turn rate (/ 20) and clip size (decision (g): per kind).
// The gun's turn limits are the core's field3a/field3c (degrees), its weapon crc the core's crc,
// and the core's flags bit 1 says it has its own weapon.
struct MOH_mechanicGun_Struct {
    MOH_core_Struct core;
    unsigned char turnRate;
    unsigned char clipSize;
    unsigned char unknown72[2];
    int dumpType;
};

// The start of any trigger record (MOH_core_Struct), as the swap and the walk over the records
// read it.
struct xyzProperty_Struct {
    int id;
    unsigned long recordSize;
    int field08;
    int type;
    float positionX;
    float positionY;
    float positionZ;
    unsigned long rotationW;           // a float, swapped as a word
    float rotationX;
    float rotationY;
    float rotationZ;
};

struct PropPlane4 {
    float x, y, z, d;
};

// A light's intensity: a float (light.cpp, lightvolman_volumes, staticmesh) that propdat
// swaps as a word.
union BPDLightIntensity {
    float value;
    unsigned long bits;
};

struct BPDLight {
    int type;                          // 1: the volume's ambient light
    float position[3];
    float direction[3];
    float color[3];
    BPDLightIntensity intensity;
    int field2c;
};

struct BPDLightVolume {
    float centre[3];
    float field0c;
    float field10;
    float field14;
    int planeCount;
    GAME_PTR32(PropPlane4) planes;
    int lightCount;
    GAME_PTR32(BPDLight) lights;
    int priority;                      // lightvolman_volumes
    int field2c;
};

struct _aifilter_simple_v3;           // a path point (x, y, z; AIFilter.cpp)

// A spline path (the paths table at header +0x10).
struct BPDPolyPath {
    int id;
    int count;
    GAME_PTR32(_aifilter_simple_v3) points; // relocated by AIFilter.cpp
};

#endif
