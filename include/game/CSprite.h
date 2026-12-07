// CSprite: a render bin that draws textured polygons from a sprite file, shared by every file that
// uses it (PortReadiness step 3.3).
//
// From the original: __vt__7CSprite (0x80184d18): the destructor, Render, Init, Link, CRenderBin's
// IsUsed. Init is a weak copy (0x80081894, CRenderBin::Init's body, placed by sprite.cpp), so it is
// inline here; every other member is out of line in sprite.cpp (0x800818ec..0x80082648): Unload, Link,
// Render, DrawPolyNoTex, DrawPoly, Draw, InitClass, the destructor and the constructor. There is no
// operator new symbol: the views' inline one (DWI_alloc with flags 1024) is kept.
//
// Inferred, not in any mangled name: the sprite file at +0x20 (sprite.cpp's m_file) and the texture at
// +0x24 (a CTexture, 0x40 bytes). 0x64 bytes (17 of the matched views). DrawPolyNoTex is static, as
// sprite.cpp declares it.
#ifndef GAME_CSPRITE_H
#define GAME_CSPRITE_H

#include "game/CRenderBin.h"
#include "game/CTexture.h"

class CRenderList;
class CScreen;
struct CColor;
struct _spritepolyvert;

#ifndef GAME_ERENDERPRIORITY
#define GAME_ERENDERPRIORITY
enum ERenderPriority {};
#endif

void* DWI_alloc(const char*, int, int);

class CSprite : public CRenderBin {
public:
    enum ESpriteLoadType {};
    enum EPolyPrimType {};

    static void* operator new(unsigned long size) { return DWI_alloc(0, size, 1024); }
    // inline placement form (no symbol; decision (b)): inferred from player_respawn (the mounted-gun crosshair
    // built in its static memory)
    static void* operator new(unsigned long, void* p) { return p; }
    static void InitClass(CRenderList*, CScreen*);
    CSprite(const char*, ESpriteLoadType, ERenderPriority);
    virtual ~CSprite();
    virtual int Render(CDmaPacket&, void*);
    virtual void Init() {
        m_lastTag = 0;
        m_firstTag = 0;
        for (CRenderBin* bin = m_children; bin; bin = bin->m_next)
            bin->Init();
    }
    virtual void Link(CDmaTag*, CDmaPacket&);
    void Unload();
    static void DrawPolyNoTex(_spritepolyvert*, int, EPolyPrimType);
    void DrawPoly(_spritepolyvert*, int, EPolyPrimType);
    void Draw(float, float, CColor);

    void* m_file;
    CTexture m_texture;
};

#endif
