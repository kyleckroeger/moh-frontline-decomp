// A font file (FONT: the header of a loaded .gfn font, passed to FONT_create and drawn through
// the current font driver, font_driver.cpp; FONTCHAR: one glyph): the on-disc structs, shared
// by EA's font library (fontdraw.cpp, fontkern.cpp) and the game's font.cpp, font_centeredf.cpp,
// font_draw.cpp, font_driver.cpp and font_render.cpp (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc; nothing in the game swaps it.
//
// Stored offsets: the glyph table (+0x14), the kerning data (+0x18) and the shape (texture,
// +0x1c), offsets from the start of the font, added on use (never written back). The word at
// +0x70 is filled at run time with the CFont that draws the font (a 32-bit slot in the file, so
// GAME_PTR32); +0x20..+0x2b (colour, line height, depth) and the scale are written by CFont.
//
// Layout: FONT 116 bytes as far as the game reads it. FONTCHAR 12 bytes, 16 when the font's
// flags have 0x40000 (then +0xc is the glyph's index into its kerning list and +0xe a wide
// advance). Glyph fields: +2/+3 are the glyph's size (fontdraw's rectangle, font_render's quad)
// and +4/+6 its texture position (font_render divides them by the texture size).
//
// Names from the symbols: FONT, FONTCHAR (the CFontDriver and FONT_* functions). Field names
// are inferred.
#ifndef GAME_FONTFILE_H
#define GAME_FONTFILE_H

#include "game/GamePtr32.h"

class CFont;

struct FONT {
    unsigned char unknown00[10];
    unsigned short count;      // +0x0a glyphs
    unsigned int flags;        // +0x0c 0x40000: 16-byte glyphs
    unsigned char unknown10[2];
    unsigned char descent;     // +0x12
    unsigned char ascent;      // +0x13
    int table;                 // +0x14 glyph table
    int kernOffset;            // +0x18 kerning data
    int shapeOffset;           // +0x1c
    unsigned char m_color[4];  // +0x20 r, g, b, a (a CColor, copied as one word)
    float m_height;            // +0x24
    float m_depth;             // +0x28
    unsigned char unknown2c[12];
    float m_scaleX;            // +0x38
    float m_scaleY;
    unsigned char unknown40[48];
    GAME_PTR32(CFont) m_owner;  // +0x70
};

struct FONTCHAR {
    unsigned short code;
    unsigned char width;
    unsigned char height;
    unsigned short u;
    unsigned short v;
    signed char advance;
    signed char xOffset;
    signed char yOffset;
    unsigned char kernCount;
    unsigned short kernIndex;  // 16-byte glyphs only
    short wideAdvance;         // 16-byte glyphs only
};

#endif
