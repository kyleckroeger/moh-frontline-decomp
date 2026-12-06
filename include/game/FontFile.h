// A font file (FONT: the header of a loaded .gfn font, passed to FONT_create and drawn through
// the current font driver, font_driver.cpp; FONTCHAR: one glyph): the on-disc structs, shared
// by font.cpp, font_centeredf.cpp, font_draw.cpp and font_driver.cpp
// (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc; nothing in the game swaps it.
//
// Stored offsets: the shape (texture) at +0x1c, an offset from the start of the font, added on
// use (never written back). The word at +0x70 is filled at run time with the CFont that draws
// the font (a 32-bit slot in the file, so GAME_PTR32).
//
// Layout: FONT 116 bytes as far as the game reads it; FONTCHAR 11 bytes read (u, v, size,
// offsets). Font_driver's and font_render's FontDataView (scale at +0x38) may be the same
// record; not merged.
//
// Names from the symbols: FONT, FONTCHAR (the CFontDriver and FONT_* functions). Field names
// are inferred.
#ifndef GAME_FONTFILE_H
#define GAME_FONTFILE_H

#include "game/GamePtr32.h"

class CFont;

struct FONT {
    unsigned char unknown00[28];
    int shapeOffset;  // +0x1c
    unsigned char unknown20[24];
    float m_scaleX;   // +0x38
    float m_scaleY;
    unsigned char unknown40[48];
    GAME_PTR32(CFont) m_owner;  // +0x70
};

struct FONTCHAR {
    unsigned char unknown00[2];
    unsigned char u;
    unsigned char v;
    unsigned short width;
    unsigned short height;
    unsigned char unknown08;
    signed char xOffset;
    signed char yOffset;
};

#endif
