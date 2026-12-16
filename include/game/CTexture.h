// CTexture: a GX texture (with its palette) set from a shape, shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: no table. Out of line in texture.cpp (0x80082a60..0x80082d6c): Load, Set(Shape*,
// bool), Set(ShapeFile*, bool). The default constructor is a weak empty copy (0x800a9234), so it is
// inline here. 0x40 bytes (14 matched views).
//
// Inferred, not in any mangled name: the members, as texture_load.cpp (the matched Load/Set) names
// them: the shape at +0 (texpack.cpp), the GXTexObj at +8, the GXTlutObj at +0x28, the palette flag at
// +0x34 and the size bits of +0x3c (width 10, height 10, mip count 4, flags 8, from the top). Load's
// int result is texture_load.cpp's. The GX objects are the SDK's types where the including file has
// them (dolphin/gx.h first), else word arrays of the same size.
#ifndef GAME_CTEXTURE_H
#define GAME_CTEXTURE_H

class CDmaPacket;
class CRenderList;
struct Shape;
struct ShapeFile;

class CTexture {
public:
    CTexture() {}
    int Load(CDmaPacket&, CRenderList*);
    void Set(Shape*, bool);
    void Set(ShapeFile*, bool);

    void* m_shape;
    unsigned char unknown04[4];
#ifdef _DOLPHIN_GX_GXSTRUCT_H_
    GXTexObj m_texObj;
    GXTlutObj m_tlutObj;
#else /* files without the SDK's GX types: the same bytes */
    unsigned long m_texObj[8];
    unsigned long m_tlutObj[3];
#endif
    int m_hasPalette;
    unsigned char unknown38[4];
    int m_width : 10;
    int m_height : 10;
    int m_mips : 4;
    unsigned int m_flags : 8;
};

#endif
