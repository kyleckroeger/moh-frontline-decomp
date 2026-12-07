// mB 2026-12-06: onto CColor.h, CSprite.h, CScreen.h (GetHeight/GetWidth/GetWidthScale), CPlayerObject.h (m_controller, m_viewport, m_playerIndex), CScene.h, UserInterface.h; CFont stays the unit's own view: 25 unchanged.
// A fragment of UserInterface.cpp (0x800be108): UserInterface::DrawViewportEdge
// outlines the player's viewport in split screen: LetterBoxVerts copied into
// TempVerts in the player's team colour, then a grey quad along each edge that
// borders another viewport (top/bottom only with two players).
// UserInterface::DrawScore draws
// the multiplayer score in the viewport's top-right corner: the player's score
// (with the score limit, "%d / %d", when the game uses one) in the player's
// team colour at unit scale, right-aligned 54 viewport-width units from the
// viewport's right edge, a star (StarSpriteVerts scaled by 0.75 into
// TempVerts) beside it when the player leads, and, while the time-left fade
// is positive, the remaining time as minutes and seconds centred below it
// (fading in over the first two units); then it restores the font's scale.
// The text is formatted into a function-static buffer. The classes,
// functions and globals are named by the mangled symbols; the screen's
// virtual slots (+36, +40, +48) are unnamed placeholders, and the members,
// the colour view (as in UserInterface_weaponname.cpp), the viewport, stats,
// shell and player views and the star loop are inferred from offsets. The
// rest of the file is in other units.
#include "game/CColor.h"

extern "C" void* memcpy(void*, const void*, unsigned long);
extern "C" int sprintf(char*, const char*, ...);
extern "C" double floor(double);
extern "C" void FONT_getrecta(int, const char*, float*, float*, float*, float*);

class CFont {
public:
    void SetColor(CColor);
    void GetScale(float&, float&);
    void SetScale(float, float);
    void DrawText(float, float, const char*);
    void DrawTextCentered(float, const char*);

    unsigned char unknown00[32];
    int m_font;
};

struct _spritepolyvert {
    unsigned char unknown00[8];
    float x;
    float y;
    unsigned char unknown10[4];
    CColor color;
};

#include "game/CSprite.h"

#include "game/CScreen.h"

struct ViewportView {
    float left;
    float top;
    float right;
    float bottom;
    float width;
    float height;
};

struct ShellSlotView {
    int headshot;
    unsigned char unknown04[24];
};

struct MPStatsView {
    unsigned char unknown000[240];
    int score;
    unsigned char unknown0f4[8];
    unsigned char leader;
    unsigned char unknown0fd[3];
};

class CShellMenu {
public:
    MPStatsView* GetMPPlayerStats(int);
    int Get_MPPlayerScore(int);

    unsigned char unknown0000[5160];
    int m_scoreLimit;
    unsigned char unknown142c[4];
    int m_useScoreLimit;
    unsigned char unknown1434[28];
    ShellSlotView m_slots[50];
    unsigned char unknown19c8[20];
};

#include "game/CPlayerObject.h"

#include "game/CScene.h"

#include "game/UserInterface.h"

extern int g_NumPlayers;
extern CScene g_scene;
extern CShellMenu g_Shell;
extern ViewportView g_viewport;
extern CColor teamColors[4];
extern _spritepolyvert TempVerts[24];

extern unsigned char g_bInMultiplayerMode;

struct VertData {
    float u;
    float v;
    float x;
    float y;
    float z;
    unsigned int color;
};

CSprite* UserInterface::headshotImages[20] = {0};
VertData LetterBoxVerts[8] = {0};
VertData CompassVerts[24] = {0};
VertData StarSpriteVerts[4] = {0};
VertData headshotImageVerts[4] = {0};
VertData DotSpriteVerts[4] = {0};
VertData AmmoSpriteVerts[4] = {0};
VertData HitSpriteVerts[12] = {0};
void UserInterface::DrawScore() {
    static char buffer[80] = ""; // in .data in the original (explicitly initialised)
    CScreen* screen = CScreen::GetCurrent();
    int width = screen->GetWidth();
    int height = screen->GetHeight();
    float viewWidth = g_viewport.width;
    int right = (int)(width * viewWidth);
    int top = (int)(height * g_viewport.top);
    int left = (int)(width * g_viewport.left);
    MPStatsView* stats = g_Shell.GetMPPlayerStats(m_player);
    if (g_Shell.m_useScoreLimit)
        sprintf(buffer, "%d / %d", stats->score, g_Shell.m_scoreLimit);
    else
        sprintf(buffer, "%d", stats->score);
    float scaleX;
    float scaleY;
    smallMPFont->GetScale(scaleX, scaleY);
    CPlayerObject* player = g_scene.GetPlayer(m_player);
    smallMPFont->SetScale(1.0f, 1.0f);
    float x;
    float y;
    float w;
    float h;
    FONT_getrecta(smallMPFont->m_font, buffer, &x, &y, &w, &h);
    w *= screen->GetWidthScale();
    float margin = 54.0f * viewWidth;
    int textX = (int)((float)(left + right) - margin - (float)(int)w);
    int textY = top + 16;
    smallMPFont->SetColor(teamColors[player->m_team]);
    smallMPFont->DrawText(textX, textY, buffer);
    if (stats->leader) {
        memcpy(TempVerts, StarSpriteVerts, sizeof(StarSpriteVerts));
        for (int i = 0; i < 4; i++) {
            TempVerts[i].x = (float)right + (0.75f * TempVerts[i].x + (float)left) - margin - 12.0f;
            TempVerts[i].y = 12.0f + (12.0f + (h + (0.75f * TempVerts[i].y + (float)textY)));
        }
        starSprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
    }
    if (m_timeFade > 0.0f) {
        float minutes = floor(m_timeLeft);
        float seconds = m_timeLeft - minutes;
        if (m_timeFade < 2.0f)
            smallMPFont->SetColor(CColor(255, 255, 255, (unsigned char)(0.5f * (128.0f * m_timeFade))));
        else
            smallMPFont->SetColor(CColor(255, 255, 255, 128));
        sprintf(buffer, "%d:%02d remaining", (int)minutes, (int)(60.0f * seconds));
        smallMPFont->DrawTextCentered(top + 72, buffer);
    }
    smallMPFont->SetScale(scaleX, scaleY);
}
static inline CColor TeamColor(int team) {
    unsigned char b;
    unsigned char g;
    unsigned char r;
    r = 0;
    g = 0;
    b = 0;
    switch (team) {
    case 0:
        r = teamColors[0].r;
        g = teamColors[0].g;
        b = teamColors[0].b;
        break;
    case 1:
        r = teamColors[1].r;
        g = teamColors[1].g;
        b = teamColors[1].b;
        break;
    case 2:
        r = teamColors[2].r;
        g = teamColors[2].g;
        b = teamColors[2].b;
        break;
    case 3:
        r = teamColors[3].r;
        g = teamColors[3].g;
        b = teamColors[3].b;
        break;
    }
    return CColor(r, g, b, 255);
}

/* inferred: which edges of a player's viewport border another viewport */
static inline bool IsTop(int index) {
    return g_NumPlayers == 2 ? index == 1 ? 1 : 0 : (bool)(index == 2 || index == 3) != 0;
}

static inline bool IsBottom(int index) {
    return g_NumPlayers == 2 ? index == 0 ? 1 : 0 : (bool)(index == 0 || index == 1) != 0;
}

static inline bool IsLeft(int index) {
    return g_NumPlayers == 2 ? false ? 1 : 0 : (bool)(index == 1 || index == 3) != 0;
}

static inline bool IsRight(int index) {
    return g_NumPlayers == 2 ? false ? 1 : 0 : (bool)(index == 2 || index == 0) != 0;
}

void UserInterface::DrawViewportEdge() {
    static char buffer[255] = "";
    memcpy(TempVerts, LetterBoxVerts, sizeof(_spritepolyvert) * 4);
    CPlayerObject* player = g_scene.GetPlayer(m_player);
    CColor color = TeamColor(player->m_team);
    for (int i = 0; i < 4; i++)
        TempVerts[i].color = color;
    CScreen* screen = CScreen::GetCurrent();
    int width = screen->GetWidth();
    int height = screen->GetHeight();
    bool top = IsTop(player->m_viewport);
    bool bottom = IsBottom(player->m_viewport);
    bool left = IsLeft(player->m_viewport);
    bool right = IsRight(player->m_viewport);
    float x0 = width * g_viewport.left;
    float x1 = width * g_viewport.right - 1.0f;
    float y0 = height * g_viewport.top;
    float y1 = height * g_viewport.bottom - 1.0f;
    if (top) {
        TempVerts[3].x = x0;
        TempVerts[0].x = x0;
        TempVerts[2].x = x1;
        TempVerts[1].x = x1;
        TempVerts[1].y = y0;
        TempVerts[0].y = y0;
        TempVerts[3].y = y0 + 2.0f;
        TempVerts[2].y = y0 + 2.0f;
        greySprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
    }
    if (bottom) {
        TempVerts[3].x = x0;
        TempVerts[0].x = x0;
        TempVerts[2].x = x1;
        TempVerts[1].x = x1;
        TempVerts[1].y = y1 - 2.0f;
        TempVerts[0].y = y1 - 2.0f;
        TempVerts[3].y = y1;
        TempVerts[2].y = y1;
        greySprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
    }
    if (left) {
        TempVerts[1].y = y0;
        TempVerts[0].y = y0;
        TempVerts[3].x = x0 + 1.0f;
        TempVerts[0].x = x0 + 1.0f;
        TempVerts[2].x = x0 + 5.0f;
        TempVerts[1].x = x0 + 5.0f;
        TempVerts[3].y = y1;
        TempVerts[2].y = y1;
        greySprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
    }
    if (right) {
        TempVerts[2].x = x1;
        TempVerts[1].x = x1;
        TempVerts[3].x = x1 - 4.0f;
        TempVerts[0].x = x1 - 4.0f;
        TempVerts[1].y = y0;
        TempVerts[0].y = y0;
        TempVerts[3].y = y1;
        TempVerts[2].y = y1;
        greySprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
    }
}

static inline float Scale(float f, int n) {
    return f * n;
}

void UserInterface::DrawFragCount(bool background) {
    static char msg[80] = "";
    static char score[10] = "";
    if (g_bInMultiplayerMode) {
        CScreen* screen = CScreen::GetCurrent();
        if (background) {
            float vt;
            float B;
            float vb;
            float T;
            float vr;
            float R;
            float vl;
            float L;
            vl = g_viewport.left;
            L = vl * screen->GetWidth();
            vt = g_viewport.top;
            T = vt * screen->GetHeight();
            vr = g_viewport.right;
            R = vr * screen->GetWidth();
            vb = g_viewport.bottom;
            B = vb * screen->GetHeight();
            VertData verts[4] = {
                {0.0f, 0.0f, L, T, 0.0f, 0x808080ff},
                {1.0f, 0.0f, R, T, 0.0f, 0x808080ff},
                {1.0f, 1.0f, R, B, 0.0f, 0x808080ff},
                {0.0f, 1.0f, L, B, 0.0f, 0x808080ff},
            };
            blackSprite->DrawPoly((_spritepolyvert*)verts, 4, (CSprite::EPolyPrimType)5);
        }
        ViewportView* vp = &g_viewport;
        screen->GetWidth();
        screen->GetWidth();
        screen->GetHeight();
        int total = g_NumPlayers * 32 + (g_NumPlayers - 1) * 16;
        float vtop;
        float vh;
        vh = g_viewport.height;
        vtop = g_viewport.top;
        float half = (vh * screen->GetHeight() - total) / 2.0f;
        int y = (int)(vtop * screen->GetHeight() + half);
        float scaleX;
        float scaleY;
        smallMPFont->GetScale(scaleX, scaleY);
        if (g_NumPlayers <= 2)
            smallMPFont->SetScale(1.0f, 1.0f);
        else
            smallMPFont->SetScale(1.0f, 1.0f);
        float a;
        float b;
        float w;
        float h;
        int nameWidth = 0;
        int scoreWidth = 0;
        for (int k1 = 0; k1 < g_NumPlayers; k1++) {
            CPlayerObject* player = g_scene.GetPlayer(k1);
            sprintf(msg, "%sXX", player->GetPlayerName());
            FONT_getrecta(smallMPFont->m_font, msg, &a, &b, &w, &h);
            nameWidth = (int)((float)nameWidth < w ? w : (float)nameWidth);
            sprintf(score, "%d", g_Shell.Get_MPPlayerScore(player->m_playerIndex));
            FONT_getrecta(smallMPFont->m_font, score, &a, &b, &w, &h);
            scoreWidth = (int)((float)scoreWidth < w ? w : (float)scoreWidth);
        }
        nameWidth = (int)((float)nameWidth * screen->GetWidthScale());
        scoreWidth = (int)((float)scoreWidth * screen->GetWidthScale());
        float vleft;
        float vw;
        vw = vp->width;
        vleft = g_viewport.left;
        float halfW = (vw * screen->GetWidth() - (scoreWidth + nameWidth + 48)) / 2.0f;
        int x = (int)(vleft * screen->GetWidth() + halfW);
        for (int i = 0; i < g_NumPlayers; i++) {
            CPlayerObject* player = g_scene.GetPlayer(i);
            int image = g_Shell.m_slots[player->m_controller].headshot;
            memcpy(TempVerts, headshotImageVerts, sizeof(headshotImageVerts));
            for (int j = 0; j < 4; j++) {
                TempVerts[j].x += x;
                TempVerts[j].y += y;
            }
            headshotImages[image]->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
            smallMPFont->SetColor(teamColors[player->m_team]);
            sprintf(msg, "%s", player->GetPlayerName());
            smallMPFont->DrawText(x + 48, (y + 16) - h / 2.0f, msg);
            sprintf(score, "%d", g_Shell.Get_MPPlayerScore(player->m_playerIndex));
            FONT_getrecta(smallMPFont->m_font, score, &a, &b, &w, &h);
            w *= screen->GetWidthScale();
            smallMPFont->DrawText((x + 48 + nameWidth + scoreWidth) - w, (y + 16) - h / 2.0f, score);
            if (g_Shell.GetMPPlayerStats(i)->leader) {
                for (int k = 0; k < 4; k++)
                    TempVerts[k].x -= 40.0f;
                starSprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
            }
            y += 48;
        }
        smallMPFont->SetScale(scaleX, scaleY);
    }
}
