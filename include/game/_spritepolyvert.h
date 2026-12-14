// _spritepolyvert: one vertex of a sprite polygon (texture coordinates, screen position, depth and colour;
// CSprite::DrawPoly and DrawPolyNoTex take arrays of them); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name (DrawPoly__7CSpriteFP15_spritepolyvertiQ27CSprite13EPolyPrimType). Inferred: the
// members (24 bytes; sprite.cpp, which defines DrawPoly). The colour is its four RGBA bytes, also as one word: the users
// initialise vertex tables as aggregates ({u, v, x, y, z, 0x80808080}), which a CColor member (it has constructors)
// would not allow, and the HUD sets single components (UserInterface.cpp); files that handle it as a CColor cast.
#ifndef GAME__SPRITEPOLYVERT_H
#define GAME__SPRITEPOLYVERT_H

struct _spritepolyvert {
    float u;
    float v;
    float x;                                // +0x08
    float y;
    float z;                                // +0x10
    union {
        unsigned long color;                // +0x14: r, g, b, a
        struct {
            unsigned char r, g, b, a;
        } rgba;
    };
};

#endif
