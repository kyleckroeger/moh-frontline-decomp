// CViewport: a rectangle in normalised screen coordinates. It converts to a
// GX viewport and scissor for a screen, and caches the clip-to-view matrix.
// CViewport, CScreen, CMatrix and CVector3 are named by the mangled symbols;
// members, CScreen's virtual functions and its render-mode view are inferred
// from offsets and are not original.
extern "C" {
void GXSetViewport(float left, float top, float wd, float ht, float nearz, float farz);
void GXSetViewportJitter(float left, float top, float wd, float ht, float nearz, float farz, unsigned long field);
void GXSetScissor(unsigned long left, unsigned long top, unsigned long wd, unsigned long ht);
unsigned long VIGetNextField(void);
}

// The by-value copies are made with lfd/stfd pairs, so this view is 8-byte
// aligned (16 bytes with padding); the original declaration is not known.
#include "game/CVector3.h"

#include "game/CMatrix.h"

#include "game/CScreen.h"

#include "game/CViewport.h"

const CMatrix& CViewport::GetTMClipToView() const {
    if (!m_TMClipToViewValid) {
        CVector3 scale(m_right - m_left, m_bottom - m_top, 1.0f);
        CVector3 pos(m_right + m_left - 1.0f, -(m_bottom + m_top - 1.0f), 0.0f);

        m_TMClipToView.BuildScale(scale);
        m_TMClipToView.SetPos(pos);
        m_TMClipToViewValid = true;
    }
    return m_TMClipToView;
}

void CViewport::SetViewport(CScreen& screen) const {
    int width = screen.GetWidth();
    int height = screen.GetHeight();
    float left = width * m_left;
    float top = height * m_top;
    float wd = width * m_width;
    float ht = height * m_height;

    if (screen.m_mode->field_rendering)
        GXSetViewportJitter(left, top, wd, ht, 0.0f, 1.0f, VIGetNextField());
    else
        GXSetViewport(left, top, wd, ht, 0.0f, 1.0f);
    GXSetScissor(left, top, wd, ht);
}

void CViewport::SetRect(float left, float top, float right, float bottom) {
    m_left = left;
    m_top = top;
    m_bottom = bottom;
    m_right = right;
    m_width = right - left;
    m_height = bottom - top;
    m_TMClipToViewValid = false;
}
