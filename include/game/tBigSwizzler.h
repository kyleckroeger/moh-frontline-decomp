// tBigSwizzler: a large texture drawn as tiles (the tile map and its texture, the pixel map and its texture; the movie
// and front-end backgrounds, NEW_/DELETE_tBigSwizzler); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name (DELETE_tBigSwizzler__FP12tBigSwizzler). Inferred: the members and their names
// (bigswizzler.cpp). The texture objects are the SDK's GXTexObj where the including file has it (dolphin/gx.h first),
// else word arrays of the same size (as CMSHMatBin.h: a game header doesn't include the SDK).
#ifndef GAME_TBIGSWIZZLER_H
#define GAME_TBIGSWIZZLER_H

struct tBigSwizzler {
    unsigned int tileWidth;
    unsigned int tileHeight;
    unsigned int mapWidth;
    unsigned int mapHeight;
    void* tileMap;                          // +0x10
#ifdef _DOLPHIN_GX_GXSTRUCT_H_
    GXTexObj tileTexture;
#else
    unsigned long tileTexture[8];
#endif
    unsigned int pixWidth;
    unsigned int pixHeight;
    void* pixMap;
#ifdef _DOLPHIN_GX_GXSTRUCT_H_
    GXTexObj pixTexture;
#else
    unsigned long pixTexture[8];
#endif
};

#endif
