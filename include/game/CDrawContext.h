// CDrawContext: the per-frame drawing state (the camera's matrices and their products, the current object's
// transform, fog, the visible lights and shadows, the clip result and screen extent of the last test), built on
// the stack by the scene's draw and passed by reference to every Draw/IsVisible; shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: no virtuals, no table. Out of line: the constructor (draw_context.cpp,
// __ct__12CDrawContextFRC7CMatrixRC7CMatrixRC7CMatrixRC7CMatrixi). 0x120 bytes, 16-aligned (a stack object;
// scene.cpp's view).
//
// Inferred, not in any mangled name: every member name and type. The constructor keeps the four source matrices
// and builds m_worldToClip = worldToCamera * cameraToClip, m_clipToScreen = clipToNDC * NDCToScreen and their
// product m_worldToScreen, loads the projection (cameraToClip) and view (worldToCamera) matrices into GX, and sets
// the state it clears (draw_context). The source matrices' names are staticmesh's and compartment.cpp's; the
// others are the majority of the 27 views (decision (c)/(l)): m_localToWorld (animated, anim_obj, static_obj_*),
// m_camera (scene.cpp, box.cpp: CCamera*), m_fog (scene.cpp: CFog*), m_scale (animated,
// player_weapon_object; the constructor sets it to 1), m_lights/m_shadows (scene.cpp; CScene's
// dwi::fast_vec<CLight*> and <CCharacterShadow*>), m_lightVolume (animated, Soldier_object), m_light
// (animated), m_clipFlags (sphere, box.cpp), m_screenMin/m_screenMax (sphere; X/Y), m_viewport
// (projectilebullet, player_weapon_object).
#ifndef GAME_CDRAWCONTEXT_H
#define GAME_CDRAWCONTEXT_H

#include "game/CMatrix.h"

namespace dwi {
template <class T>
class fast_vec;  // game/DwiContainers.h; only pointers here, so includers that walk the lists include it
}

class CCamera;
class CFog;
class CLight;
class CCharacterShadow;
struct BPDLightVolume;

class CDrawContext {
public:
    CDrawContext(const CMatrix& worldToCamera, const CMatrix& cameraToClip, const CMatrix& clipToNDC,
                 const CMatrix& NDCToScreen, int viewport);
    int GetViewport() const { return m_viewport; }  // inferred from projectilebullet.cpp

    CMatrix m_worldToClip;                          // +0x00
    CMatrix m_clipToScreen;                         // +0x40
    CMatrix m_worldToScreen;                        // +0x80
    const CMatrix* m_localToWorld;                  // +0xc0
    const CMatrix* m_worldToCamera;                 // +0xc4
    const CMatrix* m_cameraToClip;
    const CMatrix* m_clipToNDC;
    const CMatrix* m_NDCToScreen;                   // +0xd0
    CCamera* m_camera;
    CFog* m_fog;                                    // +0xd8
    // +0xdc: padding (m_scale is 8-aligned); the copies in Soldier_object skip it
    CVector3 m_scale;                               // +0xe0
    dwi::fast_vec<CLight*>* m_lights;               // +0xf0
    dwi::fast_vec<CCharacterShadow*>* m_shadows;
    BPDLightVolume* m_lightVolume;                  // +0xf8
    CLight* m_light;
    unsigned long m_clipFlags;                      // +0x100
    float m_screenMinX;                             // four floats, not arrays: Soldier_object's copy moves
    float m_screenMinY;                             // them with lfs/stfs (an array is copied as words)
    float m_screenMaxX;
    float m_screenMaxY;
    int m_viewport;                                 // +0x114
} __attribute__((aligned(16)));

#endif
