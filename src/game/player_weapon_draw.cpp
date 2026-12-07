// A fragment of player_weapon_object.cpp (0x800a80b4):
// CPlayerWeaponObject::Draw (first-person weapon view: muzzle-flash sprite
// projected through the camera, a weapon-specific perspective matrix, then the
// skinned weapon model drawn with the weapon scale). Class names come from the
// mangled symbols; members and the context/camera/screen views are inferred.
// The rest of the file is not part of this unit.
extern "C" double tan(double);



#include "game/CVector3.h"


#include "game/CVector4.h"

#include "game/CMatrix.h"


/* inferred: the camera's near and far distances */
struct CameraView {
    unsigned char unknown00[36];
    float m_near;
    float m_far;
};

/* inferred: the draw context starts with its combined matrix */
class CDrawContext : public CMatrix {
public:
    unsigned char unknown040[128];
    CMatrix* m_localToWorld;
    CMatrix* m_worldToView;
    CMatrix* m_viewToScreen;
    unsigned char unknown0cc[8];
    CameraView* m_camera;
    unsigned char unknown0d8[8];
    CVector3 m_scale;
    unsigned char unknown0f0[36];
    int m_viewport;
};

struct _spritepolyvert {
    float u;
    float v;
    float x;
    float y;
    float z;
    unsigned long color;
};

#include "game/CSprite.h"


#include "game/CPlayerObject.h"


#include "game/CWeapon.h"


#include "game/CScreen.h"


struct ViewportView {
    float scaleX;
    float scaleY;
    float offsetX;
    unsigned char unknown0c[4];
    float width;
    float height;
};

struct ConfigView {
    unsigned char unknown00[3];
    bool m_noWeapon;
    unsigned char unknown04;
    bool m_noWeapon2;
    unsigned char unknown06[14];
};

struct CheatsView {
    unsigned char unknown00[2];
    bool m_cheat2;
    unsigned char unknown03[8];
    bool m_noFlash;
    unsigned char unknown0c[8];
};

#include "game/CScene.h"


void MathFunRotateAboutY(float*, float*, float);

extern bool g_bInMultiplayerMode;
extern int g_NumPlayers;
extern ConfigView g_config;
extern CheatsView g_cheats;
extern CScreenFieldMode g_screen;
extern ViewportView g_viewport;
extern CScene g_scene;
extern const float DEFAULT_FOV;
/* file statics of player_weapon_object.cpp (other units) */
extern CMatrix g_Cam2clip;
extern float g_fNearMultiplier;

#include "game/CCamera.h"


#include "game/CPlayerWeaponObject.h"

void CPlayerWeaponObject::Draw(CDrawContext& context) {
    if (context.m_viewport != m_player->m_viewport)
        return;
    if (m_state > 0) {
        m_state--;
        return;
    }
    if (g_bInMultiplayerMode && m_sleeveTexture)
        m_skinned.BindSleeveTexture(m_sleeveTexture);
    if (g_config.m_noWeapon || g_config.m_noWeapon2)
        return;
    float far; float near; float aspect;
    CMatrix saved;
    CMatrix proj;
    CMatrix* viewToScreen = context.m_viewToScreen;
    saved = context;
    g_Cam2clip = *context.m_viewToScreen;
    float fov;
    if (m_player->m_fov > 0.0f)
        fov = m_zoom * (0.017453292f * m_player->m_fov);
    else
        fov = m_zoom * (0.017453292f * DEFAULT_FOV);
    if (m_weapon->GetMuzzleFlashStatus() && !m_player->m_noShells && !g_cheats.m_noFlash) {
        float width = g_screen.GetWidth();
        float height = g_screen.GetHeight();
        float x = width * g_viewport.scaleX;
        float y = height * g_viewport.scaleY;
        CVector4 clip;
        g_Cam2clip.Transform(clip, m_flashPosition);
        clip.x /= m_flashPosition.z;
        clip.y /= m_flashPosition.z;
        clip.x *= -320.0f;
        clip.y *= 224.0f;
        clip.y = g_NumPlayers == 2 ? 0.5f * clip.y : clip.y;
        x += (4.0f + (320.0f + clip.x)) * g_viewport.width;
        float top = (224.0f + clip.y) * g_viewport.height + y;
        float size = m_flashScale;
        if (g_bInMultiplayerMode)
            size *= 0.5f;
        size = -96.0f * size;
        float neg = -size;
        _spritepolyvert verts[4] = {
            { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0x80808055 },
            { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0x80808055 },
            { 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808055 },
            { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808055 },
        };
        verts[0].x = size;
        verts[0].y = size;
        verts[1].x = neg;
        verts[1].y = size;
        verts[2].x = neg;
        verts[2].y = neg;
        verts[3].x = size;
        verts[3].y = neg;
        _spritepolyvert* v = verts;
        for (int i = 0; i < 4; i++) {
            MathFunRotateAboutY(&v->x, &v->y, m_flashAngle);
            v->x *= g_screen.m_widthScale;
            v->x += x;
            v->y *= g_screen.m_heightScale;
            v->y += top;
            v++;
        }
        m_player->m_muzzleFlash->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
    }
    if (g_NumPlayers != 2) {
        far = context.m_camera->m_far;
        near = context.m_camera->m_near;
        aspect = tan(fov * CCamera::ASPECT_4x3);
        proj.Perspective(tan(fov), aspect, g_fNearMultiplier * near, far);
    } else {
        float far = context.m_camera->m_far;
        float near = context.m_camera->m_near;
        float aspect = tan(CCamera::ASPECT_4x3 * (0.75f * fov));
        proj.Perspective(tan(1.3333334f * fov), aspect, g_fNearMultiplier * near, far);
    }
    context.m_viewToScreen = &proj;
    context.Multiply(*context.m_worldToView, *context.m_viewToScreen);
    context.m_localToWorld = &m_tm;
    m_skinned.UpdateSkeletonMatrices(m_matrices, 0, 0);
    CVector3 scale = context.m_scale;
    bool draw = true;
    context.m_scale.Set(m_scale.x, m_scale.y, m_scale.z);
    if (m_player->m_aiming) {
        int mode;
        if (g_cheats.m_cheat2)
            mode = 3;
        else
            mode = m_zoomType;
        if (mode == 3) {
            if (!m_weapon->reloading || (unsigned int)m_weapon->m_reserve == 0)
                draw = false;
        } else if (m_scopeSprite) {
            if (!m_weapon->reloading || (unsigned int)m_weapon->m_reserve == 0)
                draw = false;
        }
    }
    if (!g_scene.GetPlayer(0)->m_ui.m_letterBox && draw)
        m_skinned.Draw(context);
    context.m_viewToScreen = viewToScreen;
    (CMatrix&)context = saved;
    context.m_scale = scale;
}
