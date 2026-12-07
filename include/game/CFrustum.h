// CFrustum: the view frustum's ten planes, set from a camera, screen and viewport and transformed by a matrix; shared
// by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: the members and the empty inline
// destructor (camera.cpp's view).
#ifndef GAME_CFRUSTUM_H
#define GAME_CFRUSTUM_H

#include "game/CPlane.h"

class CMatrix;
class CCamera;
class CScreen;
class CViewport;

class CFrustum {
public:
    ~CFrustum() {}
    void Transform(const CMatrix&);
    void Set(const CCamera&, CScreen&, CViewport&);

    CPlane m_planes[10];
};

#endif
