// CFontDriver: the font library's driver callbacks (draw, start and end a draw, create and destroy a font) as a table of
// function pointers to its own static functions (g_FontDriver); shared by every file that uses it (PortReadiness step
// 3.3).
//
// From the original: the name and the functions (mangled names), the size (20 bytes, g_FontDriver). Inferred: the
// members and the inline constructor (no symbol; font.cpp, which constructs g_FontDriver).
#ifndef GAME_CFONTDRIVER_H
#define GAME_CFONTDRIVER_H

struct FONT;
struct FONTCHAR;

class CFontDriver {
public:
    CFontDriver()
        : m_draw(Draw), m_startDraw(StartDraw), m_endDraw(EndDraw), m_createFont(CreateFont),
          m_destroyFont(DestroyFont) {}
    ~CFontDriver();
    static void Draw(FONT*, const FONTCHAR*, float, float);
    static void StartDraw(FONT*);
    static void EndDraw(FONT*);
    static void CreateFont(FONT*);
    static void DestroyFont(FONT*);

    void (*m_draw)(FONT*, const FONTCHAR*, float, float);
    void (*m_startDraw)(FONT*);
    void (*m_endDraw)(FONT*);
    void (*m_createFont)(FONT*);
    void (*m_destroyFont)(FONT*);
};

#endif
