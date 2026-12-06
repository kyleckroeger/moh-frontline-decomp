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
// images (game/CTexture.h) that CTexture::Set fills in at load: a runtime class over file data
// (disc-formats.md question 7), so their layout is CTexture's, not declared here.
//
// Names from the symbols: CTexturePack (its constructor and FindTexture). Field names inferred.
#ifndef GAME_CTEXTUREPACK_H
#define GAME_CTEXTUREPACK_H

#include "game/GamePtr32.h"

class CTexture;

typedef char CTexturePackName[16];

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
