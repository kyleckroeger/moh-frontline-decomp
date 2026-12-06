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
// Not shared yet: particlesystem_link's view, which has a CTexture image at +0x20 (a runtime
// class over file data, disc-formats.md question 7).
//
// Names from the symbols: ShapeFile (CTexture::Set, CParticleSystem::Register). Field names are
// inferred.
#ifndef GAME_SHAPEFILE_H
#define GAME_SHAPEFILE_H

struct ShapeFile {
    char tag[4];
    unsigned char unknown04[16];
    int shapeOffset;  // +0x14
};

#endif
