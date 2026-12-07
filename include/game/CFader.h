// CFader: the screen fader (a full-screen colour drawn by its render bin, driven by a CFaderControl), static only;
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). CFaderControl is not here: its colour members need
// CColor, which has no shared header yet (its views differ; see shared-headers.md).
#ifndef GAME_CFADER_H
#define GAME_CFADER_H

class CRenderList;
class CFaderControl;
class CColor;

class CFader {
public:
    static void Init(CRenderList*);
    static void Update(float);
    static void SetControl(CFaderControl*);
    static void SetColor(CColor);
};

#endif
