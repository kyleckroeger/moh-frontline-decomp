// A fragment of UserInterface.cpp (0x800bb1ac): UserInterface::DrawRadar
// draws the radar dots (unless the player's radar option is off in
// multiplayer): one dot per living player, coloured by team (alpha from the
// HUD alpha and health fade), the player's own at the radar centre (92, 384
// in viewport units, 16 up) and every other one at its direction relative to
// the player's forward and rightward vectors (atan2 of the dot products) and
// at a radius of 34 scaled by its distance up to 50 (two thirds with more than
// two players). The classes, functions and globals are named by the mangled
// symbols; the screen's virtual slots are unnamed placeholders, and the
// members and the vector, colour, vertex, viewport, shell and player views are
// inferred from offsets (CVector3's inline Dot, Length and Normalize are
// inferred). The constants are entries of the file's .sdata2 pool. The rest of
// the file is in other units.
extern "C" {
#include <math.h>
#include <string.h>
}

#include "game/CVector3.h"

#include "game/CScreen.h"


#include "game/_spritepolyvert.h"

#include "game/CSprite.h"




struct ViewportView {
    float scaleX;
    float scaleY;
    float offsetX;
    unsigned char unknown0c[4];
    float width;
    float height;
};

#include "game/CPlayerObject.h"


#include "game/CScene.h"


float MathFunAtan2F(float, float);

extern bool g_bInMultiplayerMode;
extern int g_NumPlayers;
extern CScene g_scene;
#include "game/CShellMenu.h"
extern ViewportView g_viewport;
extern CColor teamColors[4];
extern _spritepolyvert TempVerts[4];
extern _spritepolyvert DotSpriteVerts[4];

#include "game/UserInterface.h"


void UserInterface::DrawRadar() {
    CPlayerObject* other;
    CPlayerObject* player = g_scene.GetPlayer(m_player);
    int i;
    if (g_bInMultiplayerMode && !g_Shell.m_mp.players[player->m_controller].radar)
        return;
    CScreen* screen = CScreen::GetCurrent();
    int width = screen->GetWidth();
    int height = screen->GetHeight();
    float viewWidth = g_viewport.width;
    float viewHeight = g_viewport.height;
    CVector3 offset;
    CVector3 position;
    CVector3 forward;
    CVector3 right;
    player->GetForward(forward);
    player->GetPosition(position);
    player->GetRightward(right);
    float centerX = 92.0f * viewWidth;
    float centerY = 384.0f * viewHeight;
    for (i = 0; i < g_NumPlayers; i++) {
        other = g_scene.GetPlayer(i);
        if (other->m_dead)
            continue;
        float x = width * g_viewport.scaleX + centerX;
        float y = height * g_viewport.scaleY + centerY - 16.0f;
        int team = other->m_team;
        memcpy(TempVerts, DotSpriteVerts, sizeof(TempVerts));
        for (int j = 0; j < 4; j++) {
            if (other == player) {
                TempVerts[j].x += x;
                TempVerts[j].y += y;
            } else {
                other->GetPosition(offset);
                offset.d.v[0] -= position.d.v[0];
                offset.d.v[1] -= position.d.v[1];
                offset.d.v[2] -= position.d.v[2];
                float distance = offset.Length();
                offset.Normalize();
                float radius;
                if (distance >= 50.0f)
                    radius = 34.0f;
                else
                    radius = 34.0f * (distance / 50.0f);
                float fd = forward.Dot(offset);
                float rd = right.Dot(offset);
                float angle = MathFunAtan2F(fd, rd);
                if (g_NumPlayers > 2) {
                    float c = cos(angle);
                    offset.d.v[0] = 0.6666f * (radius * c);
                    float s = sin(angle);
                    offset.d.v[1] = 0.6666f * (radius * s);
                } else {
                    float c = cos(angle);
                    offset.d.v[0] = radius * c;
                    float s = sin(angle);
                    offset.d.v[1] = radius * s;
                }
                TempVerts[j].x += x + offset.d.v[0];
                TempVerts[j].y += y + offset.d.v[1];
            }
            ((CColor*)&TempVerts[j].color)->r = teamColors[team].r;
            ((CColor*)&TempVerts[j].color)->g = teamColors[team].g;
            ((CColor*)&TempVerts[j].color)->b = teamColors[team].b;
            ((CColor*)&TempVerts[j].color)->a = m_alpha * (m_healthFade * teamColors[team].a);
        }
        dotSprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
    }
}
