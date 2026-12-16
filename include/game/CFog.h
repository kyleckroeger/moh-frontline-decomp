// CFog: the level's distance fog (g_fog, Moh2.cpp; 0x50 bytes), applied by the scene, the meshes and the particles.
//
// From the original: the name (Draw__6CSceneFR9CViewportR7CScreenR11CRenderListR4CFog, __dt__4CFogFv) and the values the
// constructor stores. Inferred: the members. CScene::SetupFog places the two planes at the two distances in front of
// the camera; the render bins pass the colour, the distances and the type to GXSetFog. The constructor is inline in
// the original (no symbol); SetColor is Moh2.cpp's inferred inline.
#ifndef GAME_CFOG_H
#define GAME_CFOG_H

#include "game/CColor.h"
#include "game/CPlane.h"

class CFog {
public:
    CFog() {
        CColor c(128, 128, 128, 128);
        SetColor(c);
        m_near = 80.0f;
        m_far = 100.0f;
        m_type = 1;
    }
    ~CFog() {}
    void SetColor(CColor c) { m_color = c; }

    CPlane m_nearPlane;
    CPlane m_farPlane;                      // +0x20
    CColor m_color;                         // +0x40
    float m_near;                           // +0x44
    float m_far;
    int m_type;                             // +0x4c: 0 none, 1 linear, 2 and 3 exponential (the bins' GXFogType table)
} __attribute__((aligned(16)));

#endif
