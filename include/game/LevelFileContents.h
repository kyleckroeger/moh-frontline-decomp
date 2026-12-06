// The level contents file (levelfile.lfc in the level big file): the on-disc structs, shared by
// the loader (toilet.cpp, TLT_LoadLevelContentsFile) and the files that look resources up in it
// (research/notes/disc-formats.md).
//
// Byte order: little-endian on the disc. The GameCube loader swaps every word of the header, the
// entries and the pairs once after loading (ChangeEndian in toilet.cpp, skipped where
// GAME_LITTLE_ENDIAN is defined).
//
// Layout (offsets from the start of the file; all fields 32 bits):
//   LevelFileContentsHeader   16 bytes: version (1), checksum (0x858cd, the definition the
//                             Toilet tool generated tltheader.h from), entry count, offset of the
//                             entry table. The loader relocates the offset in place.
//   LevelFileContentsStruct_  12 bytes per entry: resource type, pair count, offset of the
//                             entry's pairs (relocated in place to a pointer).
//   TLTPair                   8 bytes: a field type and its value. A value of field type 0 or 4
//                             (strings, names) is an offset from the file's start that the loader
//                             relocates in place when it is not 0; the other types hold an int or
//                             float as is.
// Each resource type's pairs are one record (tltheader.h in the original, not recovered): the
// files that read a resource view its pairs through their own record struct, whose relocated
// fields are GAME_PTR32 (TLT_RESOURCE_DATA below).
//
// Names from the symbols: LevelFileContentsStruct_, TLTResourceID and the TLT_ functions. The
// header, pair and field names are inferred.
#ifndef GAME_LEVELFILECONTENTS_H
#define GAME_LEVELFILECONTENTS_H

#include "game/GamePtr32.h"

enum TLTResourceID {};

struct TLTPair {
    int type;
    int value;  // types 0 and 4: an offset in the file, relocated to an address (GAME_FROM_ADDR32)
};

struct LevelFileContentsStruct_ {
    TLTResourceID type;
    int count;                 // pairs
    GAME_PTR32(TLTPair) data;  // offset in the file, relocated
};

struct LevelFileContentsHeader {
    int version;
    int checksum;
    int count;                                     // entries
    GAME_PTR32(LevelFileContentsStruct_) entries;  // offset in the file, relocated
};

// An entry's pairs through a resource type's record view.
#define TLT_RESOURCE_DATA(T, entry) ((T*)(TLTPair*)(entry)->data)

// Per-type records: a resource's pairs read as one struct (tltheader.h in the original, not
// recovered). A field is a whole pair; readers use its `value`. Struct and field names are
// inferred from the readers.
struct TLTFloatPair {
    int type;
    float value;
};

struct TLTStringPair {
    int type;
    GAME_PTR32(const char) value;              // relocated by the loader
};

// Type 11 (one per level file): fonts, the weapon and bullet parameter files per difficulty,
// thrown-object and dump-object settings.
struct TLTSettingsResource {
    TLTPair pair00;
    TLTStringPair hudFont;                     // +0x08 (UserInterface_init)
    TLTStringPair subtitleFont;                // +0x10 (pumhandler, UserInterface_timestamp)
    TLTStringPair multiplayerFont;             // +0x18 (pumhandler)
    TLTStringPair easyFile;                    // +0x20 parameter files (bulletfactory,
    TLTStringPair normalFile;                  // +0x28  weaponfactory)
    TLTStringPair hardFile;                    // +0x30
    TLTPair pairs38[22];
    TLTStringPair crossHair;                   // +0xe8 the mounted gun's cross hair (player_respawn)
    TLTPair pairsf0[14];
    TLTStringPair font;                        // +0x160 (Pause, pumhandler)
    TLTPair pairs168[5];
    TLTStringPair shadowImage;                 // +0x190 the default shadow image (shadow)
    TLTPair pairs198[7];
    TLTPair maxRecycledThrown;                 // +0x1d0 (staticobjfactory)
    TLTFloatPair playerValues[3];              // +0x1d8 (player_respawn: the player's +0x6d0 vector)
    TLTFloatPair dumpCollisionRadius;          // +0x1f0 (objcreate)
    TLTFloatPair explosionVelocityScale;       // +0x1f8 on the player (player_respawn)
    TLTFloatPair explosionHeightScale;
    TLTStringPair multiplayerFile;             // +0x208
};

// A light of the type-13 record (mainloop).
struct TLTLightPairs {
    TLTFloatPair direction[3];
    TLTPair color[3];
    TLTFloatPair intensity;
};

// Type 13 (one per level file): the level's settings.
struct TLTLevelResource {
    TLTStringPair bulletTexture;               // +0x00 (projectilebullet)
    TLTStringPair skyboxFaces[6];              // +0x08 (skybox)
    TLTPair pairs38[8];
    TLTFloatPair fov;                          // +0x78 (mainloop)
    TLTFloatPair fovMultiplayer;
    TLTPair pair88;
    TLTPair fogColor[3];                       // +0x90 (mainloop, bsbifunc_fog)
    TLTFloatPair fogNear;
    TLTFloatPair fogFar;
    TLTPair clearColor[3];                     // +0xb8
    TLTPair pairsd0[2];
    TLTStringPair texturePack;                 // +0xe0 (AnimObjFactory, player_weapon_object_head)
    TLTPair ambientColor[3];                   // +0xe8
    TLTFloatPair ambientIntensity;
    TLTLightPairs lights[3];                   // +0x108
    TLTPair pairs1b0[2];
    TLTPair maxActiveSoldiers;                 // +0x1c0 (objcreate)
    TLTPair startCrouched;                     // +0x1c8 (player_respawn)
    TLTPair compassFlipped;                    // +0x1d0 (UserInterface_init)
    TLTFloatPair weaponSpeedScale;             // +0x1d8 the player's weapon, if > 0 (player_respawn)
    TLTPair staticPool;                        // +0x1e0 object pool sizes (staticobjfactory)
    TLTPair attachPool;
    TLTPair hierPool;
    TLTPair staticAIPool;
    TLTPair thrownPool;                        // +0x200
    TLTPair hasShadow;                         // +0x208 non-zero: the level's own shadow (shadow)
    TLTStringPair shadowImage;                 // +0x210
    TLTFloatPair shadowFadeDistance;
    TLTFloatPair shadowAlpha;
    TLTFloatPair shadowProjectionDistance;
    TLTFloatPair shadowScale;
    TLTFloatPair shadowProjectionHeight;
    TLTFloatPair shadowZDeltaMin;
    TLTFloatPair shadowZDeltaMax;              // +0x248
    TLTPair messageListSize;                   // +0x250 (bsutil)
    TLTPair pair258;                           // (mainloop)
};


// A name the readers pass as `char*` (CTexturePack::FindTexture, CDMesh::BindTextures).
struct TLTNamePair {
    int type;
    GAME_PTR32(char) value;                    // relocated by the loader
};

// Type 9: an animated object's definition (soldiers and the player's models; AnimObjFactory
// InitAnimObjectFromLevelContentsStruct and AllocateObject, staticobjfactory's AI templates).
struct TLTAnimObjectResource {
    TLTStringPair skeleton;                    // +0x00
    TLTStringPair mesh;                        // +0x08
    TLTNamePair texture;                       // +0x10
    TLTStringPair headMesh;                    // +0x18
    TLTNamePair headTexture;                   // +0x20
    TLTPair morphTarget;                       // +0x28 the soldier's head morph target
    TLTPair headNodeState;                     // +0x30 SetNodeState(1, ...)
    TLTStringPair helmetMesh;                  // +0x38 static mesh attached to "head"
    TLTFloatPair helmetOffset[3];              // +0x40
    TLTStringPair collisionHard;               // +0x58 location collision files per difficulty
    TLTStringPair collisionMedium;
    TLTStringPair collisionEasy;
    TLTPair id;                                // +0x70 the definitions are sorted by it
    TLTPair helmet;                            // +0x78 non-zero: the three helmet values apply
    TLTPair helmetValue;                       // +0x80 the soldier's +0x43a4
    TLTPair helmetDamagePercent;               // +0x88 /100: the soldier's helmet damage scale
    TLTPair helmetChance;                      // +0x90
    TLTPair pair98;                            // +0x98 zero: the soldier's +0x4430 flag is set
};

// Type 10: a static object's definition (staticobjfactory); thrown objects' physics (thrown_obj).
struct TLTStaticObjectResource {
    TLTStringPair mesh;                        // +0x00 (AnimObjFactory counts the ".msh" ones)
    TLTPair id;                                // +0x08 (TLT_FindNextResourceByTypeAndVal key 1)
    TLTPair flags;                             // +0x10 the template's flags (2: animated mesh)
    TLTPair noLighting;                        // +0x18
    TLTPair noFog;                             // +0x20
    TLTStringPair motion;                      // +0x28 motion data (.mvd)
    TLTFloatPair friction;                     // +0x30 (thrown_obj)
    TLTFloatPair restitution;
    TLTFloatPair minRollSpeed;
    TLTPair recycled;                          // +0x48 (staticobjfactory, thrown_obj)
    TLTPair pair50;
    TLTPair lifetime;                          // +0x58 (thrown_obj)
    TLTFloatPair impulseScale;                 // +0x60
};

// Type 19: a player weapon's definition (AnimObjFactory, staticobjfactory, player_respawn).
// Member names follow the CPlayerWeaponObject members AllocateObject copies them to.
struct TLTPlayerWeaponResource {
    TLTStringPair skeleton;                    // +0x00
    TLTStringPair mesh;                        // +0x08
    TLTStringPair staticMesh;                  // +0x10 (staticobjfactory)
    TLTStringPair scopeSprite;                 // +0x18
    TLTStringPair scopeSprite2;                // +0x20
    TLTStringPair crosshair;                   // +0x28
    TLTStringPair name;                        // +0x30
    TLTPair id;                                // +0x38 (the crc player_respawn looks up)
    TLTPair flashEffect;                       // +0x40
    TLTFloatPair offset[3];                    // +0x48
    TLTFloatPair rotation[3];                  // +0x60
    TLTFloatPair scale[3];                     // +0x78 (zero: 1)
    TLTPair value31a4;                         // +0x90
    TLTFloatPair zoom;                         // +0x98 (not > 0: 1)
    TLTPair zoomType;                          // +0xa0
    TLTFloatPair flashScale;                   // +0xa8
    TLTFloatPair value3190;                    // +0xb0
    TLTFloatPair value318c;                    // +0xb8
    TLTFloatPair recoilRecovery;               // +0xc0 (zero: 1)
    TLTFloatPair zoomFov;                      // +0xc8
    TLTFloatPair zoomTurnScale;                // +0xd0
};

// One variant of a type-21 record: three pairs.
struct TLTObjectVariant {
    TLTStringPair mesh;
    TLTPair flags;
    TLTStringPair motion;
};

// Type 21: a static object with variants (staticobjfactory; tanks among them). The readers index
// the variants' pairs from the record's start (pair 5 + 3 * i), as one TLTPair array.
struct TLTVariantObjectResource {
    TLTPair count;                             // +0x00 variants
    TLTPair id;                                // +0x08
    TLTPair hasAI;                             // +0x10 variant 0 is an AI (tank) object
    TLTPair noLighting;                        // +0x18
    TLTPair noFog;                             // +0x20
    TLTObjectVariant variants[1];              // +0x28, count of them
};

// Types 1 (the script function table, BIF: bsbifunc_schedules), 2 and 3 (the compartment database
// and header: compartment_sharedsize), 4 (the prop BSP tree), 5 (the property data) and 7 (a
// script; bsutil): one file name.
struct TLTFileResource {
    TLTNamePair file;
};

// Type 12 (one per level file): the sound system, its banks and music (sound), the event and
// animation tables (soundtable).
struct TLTSoundResource {
    TLTNamePair system;                        // +0x00
    TLTNamePair banks[5];                      // +0x08
    TLTNamePair bank30;                        // +0x30 loaded with the name below
    TLTNamePair bank30Name;
    TLTNamePair musicMap;                      // +0x40
    TLTNamePair music;
    TLTNamePair bank50;
    TLTStringPair eventFile;                   // +0x58 (soundtable)
    TLTStringPair animFile;                    // +0x60
};

// Type 20 (decal.crp): the count of decal types, then six pairs per type: the texture name (a
// TLTStringPair; decal reads it through the pair array), width, height, min and max scale and
// the angle in degrees (decal, decal_reset).
struct TLTDecalResource {
    TLTPair count;                             // +0x00
    TLTFloatPair params[6];                    // +0x08, six per decal type
};

LevelFileContentsStruct_* TLT_FindNextResourceByType(TLTResourceID, LevelFileContentsStruct_*);
LevelFileContentsStruct_* TLT_FindNextResourceByTypeAndVal(TLTResourceID, int, int, LevelFileContentsStruct_*);
void TLT_InitResourceType(void (*)(LevelFileContentsStruct_*), TLTResourceID);

#endif
