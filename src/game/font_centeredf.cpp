// CFont::DrawTextCenteredF and CFont::DrawTextCentered (font.cpp, 0x8007cbb0): they centre a text (the first formats
// it) in the current viewport and draw it through DrawText, which the original inlined (same file): DrawText is
// defined here again before its callers, so its copy is a file duplicate of font.cpp's (stripped with its extab
// entries). CFont and CScreen are the shared headers; the viewport view and its field names are inferred, not original.
// Product and ViewCenter are inferred helpers: Product's two statements give the original's operand order (the
// conversion first); DrawTextCentered's viewport values are coloured as an inline's, DrawTextCenteredF's as its own
// locals.
#include "game/GameVarargs.h"
extern "C" unsigned long strlen(const char*);
struct FONT;
extern "C" int FONT_drawtexta(FONT*, float, float, const unsigned char*);
extern "C" int FONT_getrecta(FONT*, const unsigned char*, float*, float*, float*, float*);

#include "game/FontFile.h"

#include "game/CScreen.h"


struct ViewportView {
    float m_x;
    unsigned char unknown04[12];
    float m_width;
    unsigned char unknown14[92];
};

extern ViewportView g_viewport;

#include "game/CFont.h"

void CFont::DrawText(float x, float y, const char* text) {
    float scaleX = m_font->m_scaleX;
    float scaleY = m_font->m_scaleY;
    if (strlen(text)) {
        m_font->m_owner = this;
        FONT_drawtexta(m_font, x / scaleX, y / scaleY, (const unsigned char*)text);
    }
}

/* inferred: r = a * b, in two steps (a first) */
inline void Product(float a, float b, float& r) {
    r = a;
    r *= b;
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
    viewX = g_viewport.m_x;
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

/* inferred: the x position of the viewport's centre, in text units */
inline float ViewCenter(CScreen* screen) {
    float center;
    float width;
    float viewWidth = g_viewport.m_width;
    Product((float)screen->GetWidth(), viewWidth, width);
    float viewX = g_viewport.m_x;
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
