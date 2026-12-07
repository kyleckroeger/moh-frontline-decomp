// CDrawContext's constructor: keep the four source matrices, clear the
// state, and build the combined matrices (local-to-view, view-to-screen and
// their product), then load the projection and view matrices into GX.
// CMatrix and CDrawContext are named by the mangled symbols; CDrawContext is the
// shared game/CDrawContext.h (its members are inferred, not original).
extern "C" {
void GXSetProjection(const float mtx[4][4], int type);
void GXLoadPosMtxImm(const float mtx[3][4], unsigned long id);
}

#include "game/CDrawContext.h"

CDrawContext::CDrawContext(const CMatrix& worldToCamera, const CMatrix& cameraToClip, const CMatrix& clipToNDC,
                           const CMatrix& NDCToScreen, int viewport)
    : m_localToWorld(0), m_worldToCamera(&worldToCamera), m_cameraToClip(&cameraToClip), m_clipToNDC(&clipToNDC),
      m_NDCToScreen(&NDCToScreen), m_camera(0), m_fog(0), m_scale(1.0f, 1.0f, 1.0f), m_lights(0),
      m_lightVolume(0), m_light(0), m_viewport(viewport) {
    float mtx[3][4];

    m_worldToClip.Multiply(*m_worldToCamera, *m_cameraToClip);
    m_clipToScreen.Multiply(*m_clipToNDC, *m_NDCToScreen);
    m_worldToScreen.Multiply(m_worldToClip, m_clipToScreen);
    GXSetProjection(((float(*)[4])&m_cameraToClip->right), 0);
    m_worldToCamera->GetGAMECUBEMatrix34(mtx);
    GXLoadPosMtxImm(mtx, 0);
}
