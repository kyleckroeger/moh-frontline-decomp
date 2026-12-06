// A texture pack file (a level's or an object's textures, loaded from the repository and
// constructed in place: `new (file) CTexturePack`, AnimObjFactory.cpp): the pack header, shared by
// the loader (texpack.cpp, the constructor and FindTexture) and its users (AnimObjFactory, dmesh,
// player_weapon_object_head) (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc. Nothing in the game swaps it.
//
// Stored offsets (from the start of the file, relocated in place by the constructor's offsetPtr
// calls, all 32 bits): the name table, the texture table and each texture-table entry; then each
// texture record's shape (CTexture::m_shape, through the shared offsetPtr<void>).
//
// Layout: 16 bytes: a word, the texture count, the name table (`count` 16-byte names sorted for
// bsearch, case-insensitive) and the parallel texture table. The texture records are CTexture
// images (game/CTexture.h) that CTexture::Set fills in at load: a runtime class over file data.
// Ruling 8 (Q7, disc-formats.md): the on-disc image is declared below as the plain CTextureRecord;
// the PC builds native CTexture objects from it at load. The game's own table stays typed
// CTexture (its offsetPtr<CTexture> and offsetPtr<CTexture*> instances are in the image).
//
// Names from the symbols: CTexturePack (its constructor and FindTexture). Field names inferred.
#ifndef GAME_CTEXTUREPACK_H
#define GAME_CTEXTUREPACK_H

#include "game/GamePtr32.h"

class CTexture;
struct ShapeFile;

typedef char CTexturePackName[16];

// The on-disc image of a CTexture (0x40 bytes; the runtime class's members as texture_load.cpp
// names them).
struct CTextureRecord {
    GAME_PTR32(ShapeFile) shape;       // +0x00 the shape file (CTexture::m_shape, a void* there)
    unsigned char unknown04[4];
    unsigned long texObj[8];           // +0x08 GXTexObj, filled in by CTexture::Set
    unsigned long tlutObj[3];          // +0x28 GXTlutObj
    int value34;                       // +0x34 palette flag
    unsigned char unknown38[4];
    unsigned int sizeBits;             // +0x3c width 10, height 10, mip count 4, flags 8 (from the top)
};

class CTexturePack {
public:
    CTexture* FindTexture(char*);
    CTexturePack();

    unsigned char unknown00[4];
    unsigned int count;
    GAME_PTR32(CTexturePackName) names;
    GAME_PTR32(GAME_PTR32(CTexture)) textures;
};

#endif
