// CFont, a render bin that draws text, and CFontDriver, the font library's driver callbacks.
//
// InitClass keeps the render list and screen, the screen offsets (2048 less half the screen's size) and starts
// the font library with g_FontDriver. The constructor creates the font from its name (CreateFont, called back
// meanwhile, builds the texture for the font under construction, g_pCurrentFont) and registers the bin.
// DrawText divides the position by the font's scale and hands the text to FONT_drawtexta, which calls
// StartDraw, Draw for each character and EndDraw: they batch the characters in stringPacket and pass it to the
// render list with the font's colour and scale. DrawTextCentered and DrawTextCenteredF centre the text in the
// current viewport first. Render copies the run into the render packet; Link sets up an orthographic projection
// and the texture stages, then draws every queued run as quads (positions scaled, texture coordinates from the
// character's cell over the texture size, the colour doubled and clamped) and restores the projection.
//
// The classes, functions and globals are named by the symbols; the members, SFontRender and SFontChar, the
// CFontTexture class and the helpers Product, ViewCenter and GetColor are inferred.
//
// This is the whole of font.cpp, from the last function to the first: the original was compiled with deferred
// inlining, which emits functions in reverse source order.
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#ifdef GAME_HOST_LIBC
#include <cstring>  // memcpy: on the GameCube the 2001 SDK's types.h includes string.h
#endif
#include "game/CColor.h"
#include "game/CDmaPacket.h"
#include "game/CDmaTag.h"
#include "game/CFont.h"
#include "game/CFontDriver.h"
#include "game/CRenderBin.h"
#include "game/CRenderList.h"
#include "game/CScreen.h"
#include "game/CTexture.h"
#include "game/CViewport.h"
#include "game/FontFile.h"
#include "game/GameVarargs.h"

struct Shape;
struct FONTDRIVER;

extern "C" {
FONT* FONT_create(const char*);
void FONT_destroy(void*);
void FONT_installdriver(FONTDRIVER*);
void FONT_init();
int FONT_drawtexta(FONT*, float, float, const unsigned char*);
int FONT_getrecta(FONT*, const unsigned char*, float*, float*, float*, float*);
}

template <class T> T MathFunClamp(T, T, T);

extern CViewport g_viewport;

/* inferred: the font's texture, a CTexture followed by its font and font record (0x48 bytes, zeroed by its inline
   constructor); the class name is this project's, not attested */
class CFontTexture : public CTexture {
public:
    CFontTexture() { memset(this, 0, sizeof(CFontTexture)); }

    CFont* m_font;                          // +0x40
    FONT* m_owner;                          // +0x44
};

/* inferred: one character of a text run, as the driver batches it and as the bin's packet holds it */
struct SFontChar {
    unsigned char m_width;
    unsigned char m_height;
    unsigned short m_u;
    unsigned short m_v;
    unsigned char unknown06[2];
    float m_x;
    float m_y;
};

/* inferred: a text run: its character count, scale and colour, then its characters (the type's name is this
   project's) */
struct SFontRender {
    SFontRender() : m_color(0, 0, 0, 128) {}

    int m_count;
    float m_scaleX;
    float m_scaleY;
    CColor m_color;
    SFontChar m_chars[256];
};

static SFontRender stringPacket;
static CFontDriver g_FontDriver;
static CRenderList* g_pRenderList;
static CScreen* g_pScreen;
static bool g_bReady;
static CFont* g_pCurrentFont;
static float g_ScreenXOffset;
static float g_ScreenYOffset;

CFont::CFont(const char* name, ERenderPriority priority) {
    m_priority = priority;
    g_pCurrentFont = this;
    m_font = FONT_create(name);
    g_pCurrentFont = 0;
    g_pRenderList->Register(*this);
}

CFont::~CFont() {
    g_pRenderList->UnRegister(*this);
    FONT_destroy(m_font);
    m_font = 0;
}

void CFont::InitClass(CRenderList* list, CScreen* screen) {
    g_pRenderList = list;
    g_pScreen = screen;
    g_ScreenXOffset = 2048.0f - (float)(g_pScreen->GetWidth() >> 1);
    g_ScreenYOffset = 2048.0f - (float)(g_pScreen->GetHeight() >> 1);
    FONT_installdriver((FONTDRIVER*)&g_FontDriver);
    FONT_init();
    g_bReady = true;
}

void CFont::DrawText(float x, float y, const char* text) {
    float scaleX = m_font->m_scaleX;
    float scaleY = m_font->m_scaleY;
    if (strlen(text)) {
        m_font->m_owner = this;
        FONT_drawtexta(m_font, x / scaleX, y / scaleY, (const unsigned char*)text);
    }
}

/* inferred: r = a * b, in two steps (a first), which gives the original's operand order */
inline void Product(float a, float b, float& r) {
    r = a;
    r *= b;
}

/* inferred: the x position of the viewport's centre, in text units */
inline float ViewCenter(CScreen* screen) {
    float center;
    float width;
    float viewWidth = g_viewport.m_width;
    Product((float)screen->GetWidth(), viewWidth, width);
    float viewX = g_viewport.m_left;
    float scale = screen->GetWidthScale();
    Product((float)screen->GetWidth(), viewX, center);
    center = (width / 2.0f + center) / scale;
    return center;
}

void CFont::DrawTextCentered(float y, const char* text) {
    CScreen* screen = CScreen::GetCurrent();
    float center = ViewCenter(screen);
    float left;
    float top;
    float right;
    float bottom;
    FONT_getrecta(m_font, (const unsigned char*)text, &left, &top, &right, &bottom);
    left = (center - right / 2.0f) * screen->GetWidthScale();
    DrawText(left, y, text);
}

void CFont::DrawTextCenteredF(float y, const char* format, ...) {
    std::va_list args;
    char text[1024];

    GAME_VA_START(args, format);
    vsprintf(text, format, args);
    GAME_VA_END(args);
    CScreen* screen = CScreen::GetCurrent();
    float viewX;
    float viewWidth = g_viewport.m_width;
    float width;
    Product((float)screen->GetWidth(), viewWidth, width);
    viewX = g_viewport.m_left;
    float scale = screen->GetWidthScale();
    float center;
    Product((float)screen->GetWidth(), viewX, center);
    center = (width / 2.0f + center) / scale;
    float bottom;
    float right;
    float top;
    float left;
    FONT_getrecta(m_font, (const unsigned char*)text, &left, &top, &right, &bottom);
    left = (center - right / 2.0f) * screen->GetWidthScale();
    DrawText(left, y, text);
}

void CFont::SetColor(CColor color) {
    *(unsigned int*)&m_font->m_color = *(unsigned int*)&color;
}

CColor CFont::GetColor() {
    CColor color;
    *(unsigned int*)&color = *(unsigned int*)&m_font->m_color;
    return CColor(color.r, color.g, color.b, color.a);  // the original returns it byte by byte
}

void CFont::SetDepth(unsigned long depth) {
    m_font->m_depth = *(float*)&depth;
}

void CFont::GetScale(float& x, float& y) {
    x = m_font->m_scaleX;
    y = m_font->m_scaleY;
}

void CFont::SetScale(float x, float y) {
    m_font->m_scaleX = x;
    m_font->m_scaleY = y;
}

void CFont::SetHeight(float height) {
    m_font->m_height = height;
}

float CFont::GetHeight() {
    return m_font->m_height;
}

int CFont::Render(CDmaPacket& packet, void* data) {
    SFontRender* render = (SFontRender*)data;
    packet.Add(render->m_count);
    packet.Add(render->m_scaleX);
    packet.Add(render->m_scaleY);
    packet.Add(render->m_color);
    int size = render->m_count * 16;
    memcpy(packet.m_cur, render->m_chars, size);
    packet.m_cur += size;
    return 0;
}

void CFont::Link(CDmaTag* tag, CDmaPacket& packet) {
    unsigned char r;
    float scaleX;
    int count;
    unsigned char g;
    float scaleY;
    unsigned char b;
    unsigned char a;
    SFontRender* render;
    CDmaTag* current = tag;
    if (tag) {
        Mtx view;
        Mtx44 ortho;
        float projection[GX_PROJECTION_SZ];
        GXGetProjectionv(projection);
        C_MTXOrtho(ortho, 448.0f * g_viewport.m_top, 448.0f * g_viewport.m_bottom, 640.0f * g_viewport.m_left,
                   640.0f * g_viewport.m_right, 5.0f, 2000.0f);
        GXSetProjection(ortho, GX_ORTHOGRAPHIC);
        PSMTXIdentity(view);
        view[2][3] = -1200.0f;
        GXLoadPosMtxImm(view, GX_PNMTX0);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetNumChans(1);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXSetNumTevStages(2);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEX_DISABLE, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
        m_texture->Load(packet, 0);
        while (current) {
            render = (SFontRender*)current->m_data;
            count = render->m_count;
            if (count == 0) {
                current = current->m_next;
            } else {
                scaleX = render->m_scaleX;
                scaleY = render->m_scaleY;
                r = render->m_color.r;
                g = render->m_color.g;
                b = render->m_color.b;
                a = render->m_color.a;
                GXBegin(GX_QUADS, GX_VTXFMT0, count * 4);
                SFontChar* chars = render->m_chars;
                for (int i = 0; i < count; i++) {
                    SFontChar* c = &chars[i];
                    float x0 = scaleX * c->m_x;
                    float y0 = scaleY * c->m_y;
                    float x1 = scaleX * (c->m_x + (float)c->m_width);
                    float y1 = scaleY * (c->m_y + (float)c->m_height);
                    float u0 = (float)c->m_u / (float)m_texture->m_width;
                    float u1 = (float)(c->m_u + c->m_width) / (float)m_texture->m_width;
                    float v0 = (float)c->m_v / (float)m_texture->m_height;
                    float v1 = (float)(c->m_v + c->m_height) / (float)m_texture->m_height;
                    GXPosition3s16(x0, y0, 0);
                    GXColor4u8(MathFunClamp<int>(r * 2, 0, 255), MathFunClamp<int>(g * 2, 0, 255),
                               MathFunClamp<int>(b * 2, 0, 255), MathFunClamp<int>(a * 2, 0, 255));
                    GXTexCoord2f32(u0, v0);
                    GXPosition3s16(x1, y0, 0);
                    GXColor4u8(MathFunClamp<int>(r * 2, 0, 255), MathFunClamp<int>(g * 2, 0, 255),
                               MathFunClamp<int>(b * 2, 0, 255), MathFunClamp<int>(a * 2, 0, 255));
                    GXTexCoord2f32(u1, v0);
                    GXPosition3s16(x1, y1, 0);
                    GXColor4u8(MathFunClamp<int>(r * 2, 0, 255), MathFunClamp<int>(g * 2, 0, 255),
                               MathFunClamp<int>(b * 2, 0, 255), MathFunClamp<int>(a * 2, 0, 255));
                    GXTexCoord2f32(u1, v1);
                    GXPosition3s16(x0, y1, 0);
                    GXColor4u8(MathFunClamp<int>(r * 2, 0, 255), MathFunClamp<int>(g * 2, 0, 255),
                               MathFunClamp<int>(b * 2, 0, 255), MathFunClamp<int>(a * 2, 0, 255));
                    GXTexCoord2f32(u0, v1);
                }
                current = current->m_next;
            }
        }
        GXSetProjectionv(projection);
    }
}

CFontDriver::~CFontDriver() {
}

void CFontDriver::Draw(FONT*, const FONTCHAR* c, float x, float y) {
    stringPacket.m_chars[stringPacket.m_count].m_width = c->width;
    stringPacket.m_chars[stringPacket.m_count].m_height = c->height;
    stringPacket.m_chars[stringPacket.m_count].m_u = c->u;
    stringPacket.m_chars[stringPacket.m_count].m_v = c->v;
    stringPacket.m_chars[stringPacket.m_count].m_x = x + c->xOffset;
    stringPacket.m_chars[stringPacket.m_count].m_y = y + c->yOffset;
    stringPacket.m_count++;
}

void CFontDriver::StartDraw(FONT*) {
    stringPacket.m_count = 0;
}

/* inferred: copies the font's colour as one word through a local (the original's stack word) */
static inline CColor GetColor(const FONT* font) { unsigned int w = *(unsigned int*)&font->m_color; return *(CColor*)&w; }

void CFontDriver::EndDraw(FONT* font) {
    CFont* renderFont = font->m_owner;
    stringPacket.m_color = GetColor(renderFont->m_font);
    stringPacket.m_scaleX = renderFont->m_font->m_scaleX;
    stringPacket.m_scaleY = renderFont->m_font->m_scaleY;
    g_pRenderList->Render(*renderFont, &stringPacket);
}

void CFontDriver::CreateFont(FONT* font) {
    if (g_pCurrentFont) {
        Shape* shape = (Shape*)((char*)font + font->shapeOffset);
        CFontTexture* texture = new CFontTexture;
        texture->Set(shape, false);
        texture->m_owner = font;
        g_pCurrentFont->m_texture = texture;
        texture->m_font = g_pCurrentFont;
        font->m_owner = g_pCurrentFont;
    }
}

void CFontDriver::DestroyFont(FONT*) {
}
