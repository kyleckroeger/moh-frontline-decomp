// CParticleSystemTextureBin: the render bin the particle system manager keeps per particle shape file (its bin list
// at +0x50); every CParticleSystem points to the bin of its texture (m_textureBin, +0x74). Shared by every file that
// uses it (PortReadiness step 3.3).
//
// From the original: __vt__25CParticleSystemTextureBin overrides only the destructor (CRenderBin's other four
// slots), so the destructor is the key function and the table is emitted with it (particlesystem_texturebin_dtor).
// The constructor has no symbol: it is inline (CParticleSystem::Register(ShapeFile*) inlines it).
// Inferred, not in any mangled name: the members (particlesystem_register sets them, particlesystem_texture reads the
// shape at +0x60, particlesystem_link loads the texture at +0x20).
#ifndef GAME_CPARTICLESYSTEMTEXTUREBIN_H
#define GAME_CPARTICLESYSTEMTEXTUREBIN_H

#include "game/CRenderBin.h"
#include "game/CTexture.h"

struct ShapeFile;

class CParticleSystemTextureBin : public CRenderBin {
public:
    virtual ~CParticleSystemTextureBin();
    CParticleSystemTextureBin(ShapeFile* shape) : m_shape(shape) { m_texture.Set(m_shape, false); }

    CTexture m_texture;                         // +0x20
    ShapeFile* m_shape;                         // +0x60
};

#endif
