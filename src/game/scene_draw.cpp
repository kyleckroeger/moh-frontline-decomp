// A fragment of scene.cpp (0x800da67c): CScene::Draw builds the frame's draw context from
// the camera, sets the camera frustum and the two fog planes, culls the lights into the
// visible-light list, draws every enabled visible node, then the world's shadows, and runs
// the deferred commands. The class and function are named by the symbols; the scene,
// camera, context and fog views are inferred (field names as game/CScene.h).
// Register allocation: the &m_tm192 argument is a promoted struct field (a compiler temp)
// so it is hoisted ahead of the calls; the camera reloads are the locals of the SetupView /
// SetupFog inlines and the draw loop's node is declared first, which gives the original's
// colouring order (coalescing sweep 2026-11-29). The rest of the file is in other units.
#include "game/CMatrix.h"

class CDrawContext;
class CCollision;
class IVolume;

#include "game/ISceneNode.h"

/* inferred: a light's link in the scene's visible-light list (+0x28, after a 0x24-byte base; light.cpp
   has data28 there) */
class CLight : public ISceneNode {
public:
    int data24;
    CLight* m_nextVisible;
};


class CScreen {
public:
    virtual void s08();
    virtual void s0c();
    virtual void s10();
    virtual void s14();
    virtual void s18();
    virtual void s1c();
    virtual void s20();
    virtual void s24();
    virtual void s28();
    virtual void s2c();
    virtual void s30();
    virtual void s34();
    virtual void s38();
    virtual void s3c();
    virtual void s40();
    virtual void s44();
    virtual const CMatrix& GetTMViewToScreen();
};

class CViewport {
public:
    const CMatrix& GetTMClipToView() const;

    unsigned char unknown00[24];
    int m_mode;
};

class CRenderList;

class CPlane {
public:
    void Transform(const CMatrix&);

    float m_normal[4];
    float m_d;
    unsigned char unknown14[12];
};

class CFog {
public:
    CPlane m_near;
    CPlane m_far;
    unsigned char unknown40[4];
    float m_nearDistance;
    float m_farDistance;
};

class CCamera;

class CFrustum {
public:
    void Set(const CCamera&, CScreen&, CViewport&);
    void Transform(const CMatrix&);
};

class CCamera : public ISceneNode {
public:
    unsigned char unknown30[16];
    CMatrix m_tm;
    CMatrix m_tm128;
    CMatrix m_tm192;
    unsigned char unknown100[80];
    CFrustum m_frustum;

    const CMatrix& GetTM128() const { return m_tm128; }
    const CMatrix& GetTM192() const { return m_tm192; }
};

#include "game/DwiContainers.h"

class CDrawContext {
public:
    CDrawContext(const CMatrix&, const CMatrix&, const CMatrix&, const CMatrix&, int);

    unsigned char unknown00[212];
    CCamera* m_camera;
    CFog* m_fog;
    unsigned char unknownd8[20];
    dwi::fast_vec<ISceneNode*>* m_lights;
    dwi::fast_vec<ISceneNode*>* m_shadows;
    unsigned char unknownf8[40];
} __attribute__((aligned(16)));

class CWorldObject {
public:
    void DrawShadows(CDrawContext&);
};

class CScene {
public:
    struct SModCommand {
        void (CScene::*m_fn)(ISceneNode*);
        ISceneNode* m_node;
    };

    void Draw(CViewport&, CScreen&, CRenderList&, CFog&);

    void SetupView(CDrawContext& context, CScreen& screen, CViewport& viewport, CFog& fog) {
        CCamera* camera = m_camera;
        context.m_camera = camera;
        context.m_fog = &fog;
        context.m_lights = &m_lights;
        context.m_shadows = &m_shadows;
        camera->m_frustum.Set(*camera, screen, viewport);
        camera->m_frustum.Transform(camera->m_tm);
    }
    void SetupFog(CFog& fog) {
        CCamera* camera = m_camera;
        CMatrix tm;
        camera->GetTMLocalToWorld(tm);
        fog.m_near.m_normal[0] = 0.0f;
        fog.m_near.m_normal[1] = 1.0f;
        fog.m_near.m_normal[2] = 0.0f;
        fog.m_near.m_d = fog.m_nearDistance;
        fog.m_near.Transform(tm);
        fog.m_far.m_normal[0] = 0.0f;
        fog.m_far.m_normal[1] = -1.0f;
        fog.m_far.m_normal[2] = 0.0f;
        fog.m_far.m_d = fog.m_farDistance;
        fog.m_far.Transform(tm);
    }
    void ProcessCommands() {
        m_updating = false;
        for (SModCommand* cmd = m_commands.begin(); cmd != m_commands.end(); cmd++) {
            SModCommand c = *cmd;
            (this->*c.m_fn)(c.m_node);
        }
        m_commands.clear();
    }

    ISceneNode* m_head;
    unsigned char unknown004[20];
    CWorldObject* m_world;
    CCamera* m_camera;
    unsigned char unknown020[16];
    CLight* m_lightHead;
    unsigned char unknown034[20];
    bool m_updating;
    unsigned char unknown049[7];
    dwi::fast_vec<ISceneNode*> m_lights;
    dwi::fast_vec<ISceneNode*> m_shadows;
    unsigned char unknown080[176];
    dwi::fast_vec<SModCommand> m_commands;
};

void CScene::Draw(CViewport& viewport, CScreen& screen, CRenderList& list, CFog& fog) {
    ISceneNode* node2;
    CCamera* camera;
    struct VRef { const CMatrix* p; } vr;
    vr.p = &(camera = m_camera)->m_tm192;
    CDrawContext context(camera->m_tm128, *vr.p, viewport.GetTMClipToView(), screen.GetTMViewToScreen(), viewport.m_mode);
    SetupView(context, screen, viewport, fog);
    SetupFog(fog);
    m_lights.clear();
    m_shadows.clear();
    for (CLight* node = m_lightHead; node; node = node->m_nextVisible) {
        if (node->IsVisible(context))
            m_lights.push_back(node);
    }
    m_updating = true;
    for (node2 = m_head; node2; node2 = node2->m_sceneNext) {
        if (node2->IsDrawEnabled() && node2->IsVisible(context))
            node2->Draw(context);
    }
    m_world->DrawShadows(context);
    ProcessCommands();
}
