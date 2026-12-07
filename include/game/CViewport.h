// CViewport: a screen rectangle in normalised coordinates and its cached clip-to-view transform; shared by every file
// that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: the members and their names (viewport.cpp,
// which defines the functions) and the inline constructor (no symbol; Moh2's view).
#ifndef GAME_CVIEWPORT_H
#define GAME_CVIEWPORT_H

#include "game/CMatrix.h"

class CScreen;

class CViewport {
public:
    CViewport(float l = 0.0f, float t = 0.0f, float r = 1.0f, float b = 1.0f, int id = 0)
        : m_left(l), m_top(t), m_right(r), m_bottom(b), m_width(r - l), m_height(b - t), m_mode(id) {
        m_TMClipToViewValid = false;
    }
    const CMatrix& GetTMClipToView() const;
    void SetViewport(CScreen&) const;
    void SetRect(float, float, float, float);

    float m_left;
    float m_top;
    float m_right;
    float m_bottom;
    float m_width;                          // +0x10
    float m_height;
    int m_mode;                             // +0x18: the constructor's id (the scene draws by it)
                                            // +0x1c: padding (no member: Moh2's array initialiser copies don't copy it)
    mutable CMatrix m_TMClipToView;         // +0x20
    mutable bool m_TMClipToViewValid;
};

#endif
