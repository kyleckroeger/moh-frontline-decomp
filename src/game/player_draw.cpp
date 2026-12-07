// A fragment of player.cpp (0x800a5180): CPlayerObject::Draw, the player's
// screen overlay for the viewport that draws it (context player == index).
// It runs the pop-up message loop and the multiplayer frag count, then the
// crosshair (unless the weapon is zoomed with a scope sprite) at the centre
// of the viewport, then by the weapon's scope type: the plain scope masks
// (left/right bars in split screen), the four-quadrant scopes 15/16/30 with
// their cross hairs and insets, and the muzzle flash of the first-person
// weapon. CPlayerObject, CPlayerWeaponObject, CWeapon and ISceneNode are the
// shared headers' (the scope-zoom flag is CPlayerObject's +0x396 bit m_noShells,
// the scope type CWeapon's m_type; GetZoomType is declared inline in
// CPlayerWeaponObject.h and defined here, decision (z3); IsDisabled is
// CPlayerObject.h's inline over m_dead); the screen, pause, pop-up and shell
// menu layouts are views inferred from the offsets used.
// Matching notes: the viewport corners are converted in the order left,
// right, top, bottom; midX and span (= right - left) are named function-level
// locals (the span's /4 reuses it in the insets); the declaration order sets
// the callee-saved registers.
#include "game/DwiHashMap.h"

struct _spritepolyvert {
    float u;
    float v;
    float x;
    float y;
    float z;
    unsigned long color;
};

#include "game/CScreen.h"

#include "game/CSprite.h"


#include "game/CVector3.h"
#include "game/CDrawContext.h"


extern CScreen* g_pScreen;

/* inferred: the current viewport's corners (fractions of the screen) and scale */
struct ViewportView {
    float m_left;
    float m_top;
    float m_right;
    float m_bottom;
    float m_scaleX;
    float m_scaleY;
    unsigned char unknown18[88];
};

extern ViewportView g_viewport;

class Pause {
public:
    bool bIsGamePaused();

    unsigned char unknown00[152];
};

extern Pause g_Pause;

class PopUpMessageHandler {
public:
    void PopUpMessageHandler_Loop();
};

extern PopUpMessageHandler* g_pPopUpMessageHandler[];

#include "game/UserInterface.h"


class CShellMenu {
public:
    unsigned char GetCrosshairStatus();

    unsigned char unknown0000[5216];
    struct {
        unsigned char m_crosshair;
        unsigned char unknown01[27];
    } m_controllers[4];
    unsigned char unknown1530[1196];
};

extern CShellMenu g_Shell;

#include "game/Cheats.h"

extern bool g_bInMultiplayerMode;
extern int g_bMPEndLevel;
extern int g_NumPlayers;

#include "game/CWeapon.h"


#include "game/CPlayerWeaponObject.h"


inline int CPlayerWeaponObject::GetZoomType() const { return g_cheats.m_zoomCheat ? 3 : m_zoomType; }

#include "game/ISceneNode.h"


extern ISceneNode* g_pStaticObjectMuzzleFlashPlayer;

#include "game/CPlayerObject.h"


void CPlayerObject::Draw(CDrawContext& context) {
    CWeapon* weapon;
    CPlayerWeaponObject* playerWeapon;
    int midX;
    int span;
    bool showCrosshair;
    bool scope;
    int width;
    CSprite* crosshair;
    int height;
    int left;
    int right;
    int top;
    int bottom;
    if (context.m_viewport != m_viewport)
        return;
    if (!g_Pause.bIsGamePaused() && !g_bMPEndLevel)
        g_pPopUpMessageHandler[m_viewport]->PopUpMessageHandler_Loop();
    if (g_bInMultiplayerMode && m_dead) {
        if (!g_bMPEndLevel && !g_Pause.bIsGamePaused())
            m_ui.DrawFragCount(false);
    }
    weapon = CurrentWeapon();
    playerWeapon = CurrentPlayerWeapon();
    scope = false;
    m_noShells = 0;
    if (m_aiming && weapon && playerWeapon && (!weapon->reloading || (unsigned int)weapon->m_reserve == 0)) {
        m_noShells = playerWeapon->GetZoomType() == 3;
        scope = playerWeapon->m_scopeSprite != 0;
    }
    if (!m_noShells || !scope) {
        crosshair = 0;
        if (playerWeapon)
            crosshair = playerWeapon->m_crosshair;
        else if (m_usingMountedWeapon)
            crosshair = 0;
        if (g_bInMultiplayerMode)
            showCrosshair = g_Shell.m_controllers[m_controller].m_crosshair != 0;
        else
            showCrosshair = g_Shell.GetCrosshairStatus() != 0;
        if (crosshair && !IsDisabled() && !weapon->reloading && !m_weaponHidden && (m_aiming || showCrosshair)) {
            width = g_pScreen->GetWidth();
            height = g_pScreen->GetHeight();
            int x = (int)((float)width * ((g_viewport.m_left + g_viewport.m_right) / 2.0f));
            int y = (int)((float)height * ((g_viewport.m_top + g_viewport.m_bottom) / 2.0f));
            crosshair->Draw((float)(x - 16), (float)(y - 8), CColor(128, 128, 128, 128));
        }
    }
    if (scope) {
        width = g_pScreen->GetWidth();
        height = g_pScreen->GetHeight();
        left = (int)((float)width * g_viewport.m_left);
        right = (int)((float)width * g_viewport.m_right);
        top = (int)((float)height * g_viewport.m_top);
        bottom = (int)((float)height * g_viewport.m_bottom);
        switch (weapon->m_type) {
        default:
            if (g_NumPlayers == 2) {
                int quarter = (right - left) / 4;
                _spritepolyvert verts[4] = {
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                };
                verts[0].x = left;
                verts[0].y = top;
                verts[1].x = left + quarter;
                verts[1].y = top;
                verts[2].x = left + quarter;
                verts[2].y = bottom;
                verts[3].x = left;
                verts[3].y = bottom;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
                verts[0].x = right - quarter;
                verts[1].x = right;
                verts[2].x = right;
                verts[3].x = right - quarter;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
                verts[0].x = left + quarter;
                verts[1].x = right - quarter;
                verts[2].x = right - quarter;
                verts[3].x = left + quarter;
                verts[1].u = 1.0f;
                verts[2].u = 1.0f;
                verts[2].v = 1.0f;
                verts[3].v = 1.0f;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            } else {
                _spritepolyvert verts[4] = {
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                };
                verts[0].x = left;
                verts[0].y = top;
                verts[1].x = right;
                verts[1].y = top;
                verts[2].x = right;
                verts[2].y = bottom;
                verts[3].x = left;
                verts[3].y = bottom;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            }
            break;
        case 15:
        case 16:
        case 30: {
            int edge;
            if (g_NumPlayers == 2)
                edge = (int)(33.0f * g_viewport.m_scaleX + (float)((right - left) / 4));
            else
                edge = (int)(66.0f * g_viewport.m_scaleX);
            _spritepolyvert verts[4] = {
                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
            };
            verts[0].x = left;
            verts[0].y = top;
            verts[1].x = left + edge;
            verts[1].y = top;
            verts[2].x = left + edge;
            verts[2].y = bottom;
            verts[3].x = left;
            verts[3].y = bottom;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            verts[0].x = right - edge;
            verts[1].x = right;
            verts[2].x = right;
            verts[3].x = right - edge;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            span = right - left;
            midX = left + (span >> 1);
            int midY = top + ((bottom - top) >> 1);
            verts[0].x = left + edge;
            verts[1].x = midX;
            verts[2].x = midX;
            verts[2].y = midY;
            verts[3].x = left + edge;
            verts[3].y = midY;
            verts[1].u = 1.0f;
            verts[2].u = 1.0f;
            verts[2].v = 1.0f;
            verts[3].v = 1.0f;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            verts[0].y = midY;
            verts[1].y = midY;
            verts[2].y = bottom;
            verts[3].y = bottom;
            verts[0].u = 1.0f;
            verts[1].u = 1.0f;
            verts[1].v = 1.0f;
            verts[2].u = 0.0f;
            verts[3].v = 0.0f;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            verts[0].x = midX;
            verts[1].x = right - edge;
            verts[2].x = right - edge;
            verts[3].x = midX;
            verts[0].v = 1.0f;
            verts[1].v = 0.0f;
            verts[2].v = 0.0f;
            verts[3].v = 1.0f;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            verts[0].y = top;
            verts[1].y = top;
            verts[2].y = midY;
            verts[3].y = midY;
            verts[1].u = 0.0f;
            verts[0].v = 0.0f;
            verts[1].u = 0.0f;
            verts[2].v = 1.0f;
            verts[3].u = 1.0f;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            if (weapon->m_type == 15) {
                verts[1].x = midX + 1;
                verts[2].x = midX + 1;
                verts[2].y = bottom;
                verts[3].y = bottom;
                verts[0].u = 0.0f;
                verts[0].v = 0.0f;
                verts[2].v = 0.0f;
                verts[3].u = 0.0f;
                verts[3].v = 0.0f;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
                verts[0].x = left;
                verts[0].y = midY;
                verts[1].x = right;
                verts[1].y = midY;
                verts[2].x = right;
                verts[2].y = midY + 1;
                verts[3].x = left;
                verts[3].y = midY + 1;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            } else if (weapon->m_type == 30) {
                int insetLeft;
                int insetRight;
                if (g_NumPlayers == 2) {
                    insetLeft = (int)(54.0f * g_viewport.m_scaleX + (float)(span / 4));
                    insetRight = (int)(54.0f * g_viewport.m_scaleX + (float)(span / 4));
                } else {
                    insetLeft = (int)(108.0f * g_viewport.m_scaleX);
                    insetRight = (int)(108.0f * g_viewport.m_scaleX);
                }
                int insetTop = (int)(82.0f * g_viewport.m_scaleY);
                _spritepolyvert reticle[4] = {
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                };
                int insetBottom = (int)(68.0f * g_viewport.m_scaleY);
                reticle[0].x = left + insetLeft;
                reticle[0].y = top + insetTop;
                reticle[1].x = right - insetRight;
                reticle[1].y = top + insetTop;
                reticle[2].x = right - insetRight;
                reticle[2].y = bottom - insetBottom;
                reticle[3].x = left + insetLeft;
                reticle[3].y = bottom - insetBottom;
                playerWeapon->m_scopeSprite2->DrawPoly(reticle, 4, (CSprite::EPolyPrimType)5);
            } else {
                verts[0].y = bottom;
                verts[1].x = midX - 1;
                verts[1].y = bottom;
                verts[2].x = midX - 1;
                verts[0].u = 0.0f;
                verts[0].v = 0.0f;
                verts[2].v = 0.0f;
                verts[3].u = 0.0f;
                verts[3].v = 0.0f;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
                verts[1].x = midX + 1;
                verts[2].x = midX + 1;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            }
            break;
        }
        }
    }
    if (m_usingMountedWeapon) {
        if (m_mountedWeapon != m_lastWeapon && m_mountedWeapon->GetMuzzleFlashStatus() && !g_cheats.m_noMuzzleFlash && g_pStaticObjectMuzzleFlashPlayer)
            g_pStaticObjectMuzzleFlashPlayer->Draw(context);
    }
}
