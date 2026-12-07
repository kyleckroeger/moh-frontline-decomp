// CBulletDecalTextureBin: the render bin that draws the bullet decals of one decal texture; shared by every file that
// uses it (PortReadiness step 3.3).
//
// From the original: the name, the base (CUcodeRenderBin), the functions and the table (mangled names). Inferred: the
// members and the inline Init (no symbol; decal.cpp).
#ifndef GAME_CBULLETDECALTEXTUREBIN_H
#define GAME_CBULLETDECALTEXTUREBIN_H

#include "game/CUcodeRenderBin.h"
#include "game/CTexture.h"

class CDmaPacket;
class CDmaTag;
class BulletDecal;
struct ShapeFile;

class CBulletDecalTextureBin : public CUcodeRenderBin {
public:
    virtual ~CBulletDecalTextureBin();
    virtual int Render(CDmaPacket&, void*);
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual bool IsUsed();
    CBulletDecalTextureBin();
    void Init(ShapeFile* shape) {
        m_decals = 0;
        m_count = 0;
        m_shape = shape;
        m_texture.Set(m_shape, false);
    }

    int m_count;
    BulletDecal* m_decals;
    CTexture m_texture;
    ShapeFile* m_shape;
};

#endif
