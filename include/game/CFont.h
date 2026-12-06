// CFont: a render bin that draws text with a FONT record, shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: __vt__5CFont (0x801847a8): the destructor, Render, CRenderBin's Init, Link,
// CRenderBin's IsUsed. Every member is out of line in font.cpp (0x8007c320..0x8007d148): Link, Render,
// GetHeight, SetHeight, SetScale, GetScale, SetDepth, GetColor, SetColor, DrawTextCenteredF,
// DrawTextCentered, DrawText, InitClass, the destructor and the constructor; there are no weak copies.
// The constructor stores the FONT record FONT_create returns at +0x20; a font is 0x28 bytes (the
// views that allocate one).
//
// Inferred, not in any mangled name: the member names (font.cpp's m_font; m_texture at +0x24 as
// font_draw.cpp names it).
#ifndef GAME_CFONT_H
#define GAME_CFONT_H

#include "game/CRenderBin.h"

class CRenderList;
class CScreen;
class CTexture;
struct CColor;
struct FONT;

#ifndef GAME_ERENDERPRIORITY
#define GAME_ERENDERPRIORITY
enum ERenderPriority {};
#endif

class CFont : public CRenderBin {
public:
    static void InitClass(CRenderList*, CScreen*);
    CFont(const char*, ERenderPriority);
    virtual ~CFont();
    virtual int Render(CDmaPacket&, void*);
    virtual void Link(CDmaTag*, CDmaPacket&);

    float GetHeight();
    void SetHeight(float);
    void SetScale(float, float);
    void GetScale(float&, float&);
    void SetDepth(unsigned long);
    CColor GetColor();
    void SetColor(CColor);
    void DrawTextCenteredF(float, const char*, ...);
    void DrawTextCentered(float, const char*);
    void DrawText(float, float, const char*);

    FONT* m_font;
    CTexture* m_texture;
};

#endif
