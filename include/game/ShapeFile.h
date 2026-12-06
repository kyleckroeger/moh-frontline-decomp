// A shape file (textures for decals, skyboxes, particles, compartments and static meshes; loaded
// from the level big file, texture_load.cpp): the file header, shared by the readers that find
// its first shape (texture_load, compartment_init, staticmesh_init)
// (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc; nothing in the game swaps it.
//
// Stored offsets: the first shape's, at +0x14, from the start of the file, added on use (never
// written back), so the field stays an int.
//
// A particle shape file holds a CTexture image at +0x20 (a runtime class over file data): declared
// as the plain CTextureRecord (ruling 8, Q7); particlesystem_link loads it through a CTexture
// reference, and the PC builds the native object at load.
//
// Names from the symbols: ShapeFile (CTexture::Set, CParticleSystem::Register). Field names are
// inferred.
#ifndef GAME_SHAPEFILE_H
#define GAME_SHAPEFILE_H

#include "game/CTexturePack.h"

struct ShapeFile {
    char tag[4];
    unsigned char unknown04[16];
    int shapeOffset;  // +0x14
    unsigned char unknown18[8];
    CTextureRecord texture;  // +0x20 a particle shape file's texture (particlesystem_link)
};

#endif
