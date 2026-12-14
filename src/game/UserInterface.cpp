// UserInterface.cpp: the player's heads-up display, and the mission's landmark and time stamps ("X-Files text").
// UserInterface is embedded in every player object. Draw updates it and draws its parts: bullet counts, compass with the
// health meter, hit directions, weapon name, and in multiplayer the score table, viewport edge, radar and score. The
// sprites and fonts are the class's static members, loaded once by Init.
// The functions are in reverse order of their addresses (the file was compiled with deferred inlining).
// Inferred: the member names, the inventory views, the inline helpers and everything marked so; the classes, functions
// and globals are named by symbols.
extern "C" {
#include <math.h>
#include <stdio.h>
#include <string.h>
double acos(double);
void FONT_getrecta(struct FONT*, const char*, float*, float*, float*, float*);
}

#include "game/DwiHashMap.h"
#include "game/CVector3.h"
#include "game/CColor.h"
#include "game/CFont.h"
#include "game/CInputManager.h"
#include "game/CPlayerObject.h"
#include "game/CPlayerWeaponObject.h"
#include "game/CScene.h"
#include "game/CScreen.h"
#include "game/CShellMenu.h"
#include "game/CSprite.h"
#include "game/CViewport.h"
#include "game/CWeapon.h"
#include "game/LevelFileContents.h"
#include "game/Pause.h"
#include "game/UserInterface.h"
#include "game/_spritepolyvert.h"

template <class T> T MathFunClamp(T, T, T);
float MathFunAtan2F(float, float);
float MathFunRandomReal(float, float);
void MathFunRotateAboutY(float*, float*, float);
int AEMS_SendEvent(void*);
void SoundGetVolumes(float&, float&);
const char* TLT_LoadFileFromLevelBigFile(const char*, int*);

/* inferred: the player's script object, whose item's first word is the health */
class CInventoryItem {
public:
    unsigned char unknown00[12];
    virtual void vf08();
    virtual int* GetId();
};

class CInventory {
public:
    unsigned char unknown00[12];
    CInventoryItem* m_item;
};

/* inferred: the handler of a viewport's pop-up messages, whose font the weapon name shares */
struct PopUpMessageHandlerView {
    unsigned char unknown000[1528];
    CFont* font;
};

extern bool g_bInMultiplayerMode;
extern int g_bMPEndLevel;
extern int g_NumPlayers;
extern int g_PauseScreenLockedController;
extern CInputManager g_inputMgr;
extern PopUpMessageHandlerView* g_pPopUpMessageHandler[];
extern CScene g_scene;
extern CScreenFieldMode g_screen;
extern CViewport g_viewport;

void DisplayLandmarkStamp(float);
void DisplayTimeStamp(float);
void FadeXFilesText(float);
static void StartHealthWarning(UserInterface&);
static void StopHealthWarning(UserInterface&);

CSprite* UserInterface::healthSprite;
CSprite* UserInterface::compassSprite;
CSprite* UserInterface::ammoSprite;
CSprite* UserInterface::compassEdgeSprite;
CSprite* UserInterface::hitMeterSprite;
CSprite* UserInterface::blackSprite;
CSprite* UserInterface::dotSprite;
CSprite* UserInterface::greySprite;
CSprite* UserInterface::starSprite;
CSprite* UserInterface::circleSprite;
CSprite* UserInterface::headshotImages[20] = {0};
CFont* UserInterface::bulletText;
CFont* UserInterface::smallMPFont;

// The vertex tables: texture coordinates, position on a 640 x 448 screen (or relative to the centre), colour.
_spritepolyvert LetterBoxVerts[8] = {
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080},
    {1.0f, 0.0f, 640.0f, 0.0f, 0.0f, 0x80808080},
    {1.0f, 1.0f, 640.0f, 85.0f, 0.0f, 0x80808080},
    {0.0f, 1.0f, 0.0f, 85.0f, 0.0f, 0x80808080},
    {0.0f, 0.0f, 0.0f, 362.0f, 0.0f, 0x80808080},
    {1.0f, 0.0f, 640.0f, 362.0f, 0.0f, 0x80808080},
    {1.0f, 1.0f, 640.0f, 448.0f, 0.0f, 0x80808080},
    {0.0f, 1.0f, 0.0f, 448.0f, 0.0f, 0x80808080},
};
_spritepolyvert CompassVerts[24] = {
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808080},
    {0.5f, 0.0f, 92.0f, 320.0f, 0.0f, 0x80808080},
    {1.0f, 0.0f, 156.0f, 320.0f, 0.0f, 0x80808080},
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808080},
    {1.0f, 0.0f, 156.0f, 320.0f, 0.0f, 0x80808080},
    {1.0f, 0.5f, 156.0f, 384.0f, 0.0f, 0x80808080},
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808080},
    {1.0f, 0.5f, 156.0f, 384.0f, 0.0f, 0x80808080},
    {1.0f, 1.0f, 156.0f, 448.0f, 0.0f, 0x80808080},
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808080},
    {1.0f, 1.0f, 156.0f, 448.0f, 0.0f, 0x80808080},
    {0.5f, 1.0f, 92.0f, 448.0f, 0.0f, 0x80808080},
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808080},
    {0.5f, 1.0f, 92.0f, 448.0f, 0.0f, 0x80808080},
    {0.0f, 1.0f, 28.0f, 448.0f, 0.0f, 0x80808080},
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808080},
    {0.0f, 1.0f, 28.0f, 448.0f, 0.0f, 0x80808080},
    {0.0f, 0.5f, 28.0f, 384.0f, 0.0f, 0x80808080},
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808080},
    {0.0f, 0.5f, 28.0f, 384.0f, 0.0f, 0x80808080},
    {0.0f, 0.0f, 28.0f, 320.0f, 0.0f, 0x80808080},
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808080},
    {0.0f, 0.0f, 28.0f, 320.0f, 0.0f, 0x80808080},
    {0.5f, 0.0f, 92.0f, 320.0f, 0.0f, 0x80808080},
};
_spritepolyvert StarSpriteVerts[4] = {
    {0.0f, 0.0f, -16.0f, -16.0f, 0.0f, 0x808080ff},
    {1.0f, 0.0f, 16.0f, -16.0f, 0.0f, 0x808080ff},
    {1.0f, 1.0f, 16.0f, 16.0f, 0.0f, 0x808080ff},
    {0.0f, 1.0f, -16.0f, 16.0f, 0.0f, 0x808080ff},
};
_spritepolyvert headshotImageVerts[4] = {
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x808080ff},
    {1.0f, 0.0f, 32.0f, 0.0f, 0.0f, 0x808080ff},
    {1.0f, 1.0f, 32.0f, 32.0f, 0.0f, 0x808080ff},
    {0.0f, 1.0f, 0.0f, 32.0f, 0.0f, 0x808080ff},
};
_spritepolyvert DotSpriteVerts[4] = {
    {0.3f, 0.25f, -3.0f, -3.0f, 0.0f, 0x80808080},
    {0.75f, 0.25f, 3.0f, -3.0f, 0.0f, 0x80808080},
    {0.75f, 0.75f, 3.0f, 3.0f, 0.0f, 0x80808080},
    {0.3f, 0.75f, -3.0f, 3.0f, 0.0f, 0x80808080},
};
_spritepolyvert AmmoSpriteVerts[4] = {
    {0.0f, 0.0f, 506.0f, 380.0f, 0.0f, 0x80808080},
    {1.0f, 0.0f, 554.0f, 380.0f, 0.0f, 0x80808080},
    {1.0f, 1.0f, 554.0f, 428.0f, 0.0f, 0x80808080},
    {0.0f, 1.0f, 506.0f, 428.0f, 0.0f, 0x80808080},
};
_spritepolyvert HitSpriteVerts[12] = {
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808060},
    {0.0f, 0.0f, 28.0f, 320.0f, 0.0f, 0x80808060},
    {1.0f, 0.0f, 156.0f, 320.0f, 0.0f, 0x80808060},
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808060},
    {1.0f, 0.0f, 156.0f, 320.0f, 0.0f, 0x80808060},
    {1.0f, 1.0f, 156.0f, 448.0f, 0.0f, 0x80808060},
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808060},
    {1.0f, 1.0f, 156.0f, 448.0f, 0.0f, 0x80808060},
    {0.0f, 1.0f, 28.0f, 448.0f, 0.0f, 0x80808060},
    {0.5f, 0.5f, 92.0f, 384.0f, 0.0f, 0x80808060},
    {0.0f, 1.0f, 28.0f, 448.0f, 0.0f, 0x80808060},
    {0.0f, 0.0f, 28.0f, 320.0f, 0.0f, 0x80808060},
};

CColor teamColors[4] = {
    CColor(96, 32, 32, 128),
    CColor(96, 96, 0, 128),
    CColor(0, 96, 0, 128),
    CColor(32, 32, 128, 128),
};

_spritepolyvert TempVerts[24]; // the vertices being drawn

// The stamps' state.
char landmark[48];
char timestamp[48];
char landmarkDisplayText[48];
char timestampDisplayText[48];
float alpha = 128.0f;


UserInterface::UserInterface() {
    m_health = 100;
    m_referenceX = 0.0f;
    m_referenceY = 1.0f;
    m_referenceZ = 0.0f;
    flag7a4_4 = 0;
    flag7a4_7 = 0;
    flag7a4_5 = 0;
    flag7a4_6 = 0;
    m_alpha = 1.0f;
    m_fadeIn = 0.0f;
    m_healthFade = 1.0f;
    m_ammoFade = 1.0f;
    m_healthMode = 0;
    m_ammoMode = 0;
    m_healthTime = 4.5f;
    m_ammoTime = 4.5f;
    m_weaponTime = 4.5f;
    m_rumbleTime = 0.0f;
    m_value7ec = 4.5f;
    m_alwaysShow = true;
    m_reserve = 0;
    m_clip = 0;
    m_weapon = 0;
    m_itemId = 0;
    m_compassFlipped = false;
}

UserInterface::~UserInterface() {
    if (!g_bInMultiplayerMode) {
        delete healthSprite;
        delete compassSprite;
        delete hitMeterSprite;
        delete compassEdgeSprite;
        delete blackSprite;
        delete bulletText;
    }
}

/* Loads the players' head shots. The loop counter is the caller's. */
static inline void LoadHeadshots(int& i) {
    char path[20] = "";
    for (i = 0; i < 20; i++) {
        if (!UserInterface::headshotImages[i]) {
            sprintf(path, "bitmaps\\Model%02d.gsh", i + 1);
            UserInterface::headshotImages[i] = new CSprite(path, (CSprite::ESpriteLoadType)1, (ERenderPriority)0x6f);
        }
    }
}

static inline void LoadSprite(CSprite*& sprite, const char* name, int priority) {
    if (!sprite)
        sprite = new CSprite(name, (CSprite::ESpriteLoadType)1, (ERenderPriority)priority);
}

void UserInterface::Init() {
    if (g_bInMultiplayerMode)
        LoadSprite(circleSprite, "data\\blackCircle.gsh", 0x6f);
    LoadSprite(compassSprite, "data\\compassDial.gsh", 0x6f);
    LoadSprite(compassEdgeSprite, "data\\compassEdge.gsh", 0x6f);
    LoadSprite(healthSprite, "data\\healthMeter.gsh", 0x6f);
    LoadSprite(hitMeterSprite, "data\\hitMeter.gsh", 0x6f);
    if (g_bInMultiplayerMode) {
        LoadSprite(dotSprite, "data\\dot.gsh", 0x6f);
        LoadSprite(greySprite, "data\\grey.gsh", 0x6f);
        LoadSprite(starSprite, "data\\star.gsh", 0x6f);
        int i;
        LoadHeadshots(i);
    }
    LoadSprite(blackSprite, "data\\blackSprite.gsh", 10);
    ammoSprite = 0;

    LevelFileContentsStruct_* fonts = TLT_FindNextResourceByType((TLTResourceID)11, 0);
    const char* fontData = TLT_LoadFileFromLevelBigFile(TLT_RESOURCE_DATA(TLTSettingsResource, fonts)->hudFont.value, 0);
    if (!bulletText)
        bulletText = new CFont(fontData, (ERenderPriority)0x6f);
    bulletText->SetColor(CColor(64, 64, 64, 64));
    bulletText->SetScale(1.0f, 1.0f);
    CScreen* screen = CScreen::GetCurrent();
    if (screen)
        bulletText->SetDepth(screen->GetDepthBufferMax());
    if (g_bInMultiplayerMode && !smallMPFont) {
        fontData = TLT_LoadFileFromLevelBigFile(TLT_RESOURCE_DATA(TLTSettingsResource, fonts)->multiplayerFont.value, 0);
        smallMPFont = new CFont(fontData, (ERenderPriority)0x6f);
        smallMPFont->SetColor(CColor(128, 128, 128, 128));
    }

    StopHealthWarning(*this);
    m_ammoTime = 4.5f;
    m_ammoMode = 0;
    m_hits[0] = 0.0f;
    m_hits[1] = 0.0f;
    m_hits[2] = 0.0f;
    m_hits[3] = 0.0f;
    m_compassAngle = 0.0f;
    m_compassVelocity = 0.0f;
    m_letterBox = false;
    if (g_bInMultiplayerMode)
        m_timeFade = 0.0f;
    LevelFileContentsStruct_* level = TLT_FindNextResourceByType((TLTResourceID)13, 0);
    if (level && TLT_RESOURCE_DATA(TLTLevelResource, level)->compassFlipped.value)
        m_compassFlipped = true;
}

void UserInterface::Draw(float time) {
    CPlayerObject* player = g_scene.GetPlayer(m_player);
    static bool firstframe = true;
    Update(time);
    if (!firstframe) {
        if (!m_letterBox) {
            int state = g_Pause.m_state;
            if (!player->m_weaponHidden && (state < 3 || state >= 6)) {
                if (g_bInMultiplayerMode) {
                    CPlayerObject* local = g_scene.GetPlayer(m_player);
                    if (!g_bMPEndLevel) {
                        if (g_Pause.bIsGamePaused()) {
                            if (g_PauseScreenLockedController != local->m_controller)
                                DrawFragCount(false);
                        } else if (local->m_dead || g_inputMgr.GetValue(local->m_controller, 23)) {
                            DrawFragCount(false);
                            DrawViewportEdge();
                        } else {
                            DrawBulletStats();
                            DrawCompass();
                            DrawHitStatus();
                            CPlayerWeaponObject* weapon = player->GetCurrentPlayerWeapon();
                            if (weapon)
                                DrawWeaponName(weapon->m_weaponName);
                            DrawViewportEdge();
                            DrawRadar();
                            DrawScore();
                        }
                    }
                } else {
                    DrawBulletStats();
                    DrawCompass();
                    DrawHitStatus();
                    CPlayerWeaponObject* weapon = player->GetCurrentPlayerWeapon();
                    if (weapon)
                        DrawWeaponName(weapon->m_weaponName);
                }
            }
        } else {
            memcpy(TempVerts, LetterBoxVerts, sizeof(LetterBoxVerts));
            for (int i = 0; i < 24; i++) {
                TempVerts[i].x *= g_screen.m_widthScale;
                TempVerts[i].y *= g_screen.m_heightScale;
            }
            blackSprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
            blackSprite->DrawPoly(TempVerts + 4, 4, (CSprite::EPolyPrimType)5);
        }
    }
    firstframe = false;
}

/* inferred: two functions that the linker removed printed these strings (the missing controller message); only the strings are known */
#pragma exceptions off
void UserInterfaceBlockItem(const void*);
void UserInterfaceBlockStrings2() {
    UserInterfaceBlockItem("Please reconnect the Controller\n");
    UserInterfaceBlockItem(" to Socket %d\n");
}
#pragma exceptions reset

void UserInterface::DrawScore() {
    static char buffer[80] = ""; // in .data in the original (explicitly initialised)
    CScreen* screen = CScreen::GetCurrent();
    int width = screen->GetWidth();
    int height = screen->GetHeight();
    float viewWidth = g_viewport.m_width;
    int right = (int)(width * viewWidth);
    int top = (int)(height * g_viewport.m_top);
    int left = (int)(width * g_viewport.m_left);
    MPPlayerStatsView* stats = g_Shell.GetMPPlayerStats(m_player);
    if (g_Shell.m_mp.useScoreLimit)
        sprintf(buffer, "%d / %d", stats->teamScore, g_Shell.m_mp.scoreLimit);
    else
        sprintf(buffer, "%d", stats->teamScore);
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
    if (stats->winner) {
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

/* inferred: two functions that the linker removed printed these strings (the multiplayer statistics); only the strings are known */
#pragma exceptions off
void UserInterfaceBlockStrings() {
    UserInterfaceBlockItem("Team Score: %d");
    UserInterfaceBlockItem("Kills: %d");
    UserInterfaceBlockItem("Deaths: %d");
    UserInterfaceBlockItem("Preferred Target: %s");
    UserInterfaceBlockItem("Last Shot By: %s");
    UserInterfaceBlockItem("Accuracy: %d%%");
}
#pragma exceptions reset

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
    static char buffer[255] = ""; // unused; in .data in the original
    memcpy(TempVerts, LetterBoxVerts, sizeof(_spritepolyvert) * 4);
    CPlayerObject* player = g_scene.GetPlayer(m_player);
    CColor color = TeamColor(player->m_team);
    for (int i = 0; i < 4; i++)
        *(CColor*)&TempVerts[i].color = color;
    CScreen* screen = CScreen::GetCurrent();
    int width = screen->GetWidth();
    int height = screen->GetHeight();
    bool top = IsTop(player->m_viewport);
    bool bottom = IsBottom(player->m_viewport);
    bool left = IsLeft(player->m_viewport);
    bool right = IsRight(player->m_viewport);
    float x0 = width * g_viewport.m_left;
    float x1 = width * g_viewport.m_right - 1.0f;
    float y0 = height * g_viewport.m_top;
    float y1 = height * g_viewport.m_bottom - 1.0f;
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

void UserInterface::DrawFragCount(bool background) {
    static char msg[80] = "";
    static char score[10] = "";
    if (g_bInMultiplayerMode) {
        CScreen* screen = CScreen::GetCurrent();
        float viewLeft;
        float viewTop;
        float viewRight;
        float viewBottom;
        float viewHeight;
        float originY;
        float viewWidth;
        float originX;
        float left;
        float top;
        float right;
        float bottom;
        if (background) {
            viewLeft = g_viewport.m_left;
            left = viewLeft * screen->GetWidth();
            viewTop = g_viewport.m_top;
            top = viewTop * screen->GetHeight();
            viewRight = g_viewport.m_right;
            right = viewRight * screen->GetWidth();
            viewBottom = g_viewport.m_bottom;
            bottom = viewBottom * screen->GetHeight();
            _spritepolyvert verts[4] = {
                {0.0f, 0.0f, left, top, 0.0f, 0x808080ff},
                {1.0f, 0.0f, right, top, 0.0f, 0x808080ff},
                {1.0f, 1.0f, right, bottom, 0.0f, 0x808080ff},
                {0.0f, 1.0f, left, bottom, 0.0f, 0x808080ff},
            };
            blackSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
        }
        CViewport* viewport = &g_viewport;
        // the original makes these three calls and drops the results
        screen->GetWidth();
        screen->GetWidth();
        screen->GetHeight();
        int total = g_NumPlayers * 32 + (g_NumPlayers - 1) * 16;
        viewHeight = g_viewport.m_height;
        originY = g_viewport.m_top;
        int y = (int)(originY * screen->GetHeight() + (viewHeight * screen->GetHeight() - total) / 2.0f);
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
        for (int i = 0; i < g_NumPlayers; i++) {
            CPlayerObject* player = g_scene.GetPlayer(i);
            sprintf(msg, "%sXX", player->GetPlayerName());
            FONT_getrecta(smallMPFont->m_font, msg, &a, &b, &w, &h);
            nameWidth = nameWidth < w ? w : nameWidth;
            sprintf(score, "%d", g_Shell.Get_MPPlayerScore(player->m_playerIndex));
            FONT_getrecta(smallMPFont->m_font, score, &a, &b, &w, &h);
            scoreWidth = scoreWidth < w ? w : scoreWidth;
        }
        nameWidth *= screen->GetWidthScale();
        scoreWidth *= screen->GetWidthScale();
        viewWidth = viewport->m_width;
        originX = g_viewport.m_left;
        int x = (int)(originX * screen->GetWidth() + (viewWidth * screen->GetWidth() - (nameWidth + scoreWidth + 48)) / 2.0f);
        for (int i = 0; i < g_NumPlayers; i++) {
            CPlayerObject* player = g_scene.GetPlayer(i);
            int image = g_Shell.m_mp.players[player->m_controller].character;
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
            if (g_Shell.GetMPPlayerStats(i)->winner) {
                for (int k = 0; k < 4; k++)
                    TempVerts[k].x -= 40.0f;
                starSprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
            }
            y += 48;
        }
        smallMPFont->SetScale(scaleX, scaleY);
    }
}

void UserInterface::DrawWeaponName(const char* name) {
    if (*name) {
        CPlayerObject* player = g_scene.GetPlayer(m_player);
        CFont* font = g_pPopUpMessageHandler[player->m_viewport]->font;
        CColor saved;
        saved = font->GetColor();
        unsigned char alpha = 96.0f * m_nameFade * m_alpha;
        font->SetColor(CColor(128, 128, 128, alpha));
        CScreen* screen = CScreen::GetCurrent();
        int width = screen->GetWidth();
        int height = screen->GetHeight();
        float viewWidth = g_viewport.m_width;
        float viewHeight = g_viewport.m_height;
        float scaleX;
        float scaleY;
        font->GetScale(scaleX, scaleY);
        if (!g_bInMultiplayerMode)
            font->SetScale(1.0f, 1.0f);
        else
            font->SetScale(1.0f, 1.0f);
        float x;
        float y;
        float w;
        float h;
        FONT_getrecta(font->m_font, name, &x, &y, &w, &h);
        w *= screen->GetWidthScale();
        if (!g_bInMultiplayerMode) {
            float sx = g_screen.m_widthScale;
            x = g_screen.GetWidth() - w - 56.0f * sx;
            font->DrawText(x, 356.0f * g_screen.m_heightScale, name);
        } else {
            float sx = g_screen.m_widthScale;
            float sy = g_screen.m_heightScale;
            x = width * g_viewport.m_right - w - viewWidth * (56.0f * sx);
            y = viewHeight * (356.0f * sy) + height * g_viewport.m_top - 15.0f;
            font->DrawText(x, y, name);
        }
        font->SetScale(scaleX, scaleY);
        font->SetColor(saved);
    }
}

static inline float AddScaled(float b, float e, float s) { return b + e * s; }

void UserInterface::DrawBulletStats() {
    int type;
    CPlayerObject* player = g_scene.GetPlayer(m_player);
    if (!player->GetCurrentWeapon() || player->m_usingMountedWeapon)
        return;
    type = player->GetCurrentWeapon()->m_type;
    bool showCount = true;
    if (type == 37)
        showCount = false;
    CScreen* screen = CScreen::GetCurrent();
    int width = screen->GetWidth();
    int height = screen->GetHeight();
    float viewWidth = g_viewport.m_width;
    float viewHeight = g_viewport.m_height;
    float scale = 1.0f;
    if (g_bInMultiplayerMode && g_NumPlayers > 2)
        scale = 0.75f;
    if (showCount) {
        unsigned short clip = player->GetCurrentWeaponClipAmoCount();
        unsigned short reserve = player->GetCurrentWeaponReserveAmoCount();
        bulletText->SetColor(CColor(128, 128, 128, 128.0f * m_ammoFade * m_alpha));
        float scaleX;
        float scaleY;
        bulletText->GetScale(scaleX, scaleY);
        bulletText->SetScale(scale, scale);
        char text[80];
        if (type != 33 && type != 34) {
            sprintf(text, "%d", clip);
            float x0;
            float y0;
            float x1;
            float y1;
            FONT_getrecta(bulletText->m_font, text, &x0, &y0, &x1, &y1);
            x1 *= screen->GetWidthScale();
            int x = 506.0f * g_screen.m_widthScale - x1;
            if (g_bInMultiplayerMode) {
                int ax = x;
                ax *= viewWidth;
                int bx = width * g_viewport.m_left;
                ax += bx;
                int ay = viewHeight * (400.0f * g_screen.m_heightScale);
                int by = height * g_viewport.m_top;
                ay += by;
                bulletText->DrawText(ax, ay - 10, text);
            } else
                bulletText->DrawText(x, (int)(400.0f * g_screen.m_heightScale), text);
        }
        if (type == 33 || type == 34)
            sprintf(text, "%d", reserve + clip);
        else
            sprintf(text, "%d", reserve);
        int x = 554.0f * g_screen.m_widthScale;
        if (g_bInMultiplayerMode) {
            x = x * viewWidth + width * g_viewport.m_left;
            int ay = viewHeight * (400.0f * g_screen.m_heightScale);
            int by = height * g_viewport.m_top;
            ay += by;
            bulletText->DrawText(x, ay - 10, text);
        } else
            bulletText->DrawText(x, (int)(400.0f * g_screen.m_heightScale), text);
        bulletText->SetScale(scaleX, scaleY);
    }
    ammoSprite = player->GetCurrentBulletSprite();
    if (!ammoSprite)
        return;
    memcpy(TempVerts, AmmoSpriteVerts, sizeof(AmmoSpriteVerts));
    _spritepolyvert* vert = TempVerts;
    float sx = g_screen.m_widthScale;
    float sy = g_screen.m_heightScale;
    for (int i = 0; i < 4; i++, vert++) {
        ((CColor*)&vert->color)->a = m_alpha * (((CColor*)&TempVerts->color)->a * m_ammoFade);
        vert->x *= sx;
        vert->y *= sy;
    }
    if (g_bInMultiplayerMode) {
        float sum = TempVerts[0].y;
        sum = 0.5f * (sum + TempVerts[3].y);
        float centerY = height * g_viewport.m_top;
        centerY = AddScaled(centerY, viewHeight, sum);
        int w = scale * (TempVerts[1].x - TempVerts[0].x);
        int h = scale * (TempVerts[3].y - TempVerts[0].y);
        float centerX = viewWidth * (0.5f * (TempVerts[0].x + TempVerts[1].x)) + width * g_viewport.m_left;
        float left = centerX - 0.5f * w;
        float right = left;
        right += w;
        TempVerts[0].x = TempVerts[3].x = left;
        TempVerts[0].y = TempVerts[1].y = centerY - 0.5f * h - 5.0f;
        TempVerts[1].x = TempVerts[2].x = right;
        TempVerts[2].y = TempVerts[3].y = TempVerts[1].y + h - 5.0f;
    }
    ammoSprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
}

void UserInterface::UpdateCompassRotation(CPlayerObject* player, float time) {
    for (int i = 0; i < time; i++)
        m_compassVelocity *= 0.95f;
    CVector3 forward;
    player->GetForward(forward);
    float length = sqrtf(forward.d.v[0] * forward.d.v[0] + forward.d.v[1] * forward.d.v[1] + forward.d.v[2] * forward.d.v[2]);
    if (length != 0.0f) {
        float scale = 1.0f / length;
        forward.d.v[0] *= scale;
        forward.d.v[1] *= scale;
        forward.d.v[2] *= scale;
    }
    float cosine = acos(m_referenceX * forward.d.v[0] + m_referenceY * forward.d.v[1] + m_referenceZ * forward.d.v[2]);
    float angle = cosine;
    if (m_compassFlipped)
        angle += 3.1415927f;
    if (forward.d.v[1] * m_referenceZ - forward.d.v[2] * m_referenceY > forward.d.v[0])
        angle *= -1.0f;
    float difference = 0.0f;
    if (angle > m_compassAngle) {
        difference = angle - m_compassAngle;
        if (difference > 3.1415927f)
            difference -= 6.2831855f;
    } else if (angle < m_compassAngle) {
        difference = angle - m_compassAngle;
        if (difference < -3.1415927f)
            difference = 6.2831855f + difference;
    }
    if (difference < 0.0f) {
        m_compassVelocity += difference;
        m_compassAngle += 0.016683352f * (m_compassVelocity * time);
    } else if (difference > 0.0f) {
        m_compassVelocity += difference;
        m_compassAngle += 0.016683352f * (m_compassVelocity * time);
    }
    float shown = m_compassAngle;
    if (shown > 3.1415927f)
        shown = -6.2831855f + shown;
    else if (shown < -3.1415927f)
        shown = 6.2831855f + shown;
    m_compassAngle = shown;
}

void UserInterface::DrawCompass() {
    CPlayerObject* player = g_scene.GetPlayer(m_player);
    if (m_healthFade * m_alpha <= 0.0f)
        return;
    CScreen* screen = CScreen::GetCurrent();
    int width = screen->GetWidth();
    int height = screen->GetHeight();
    float viewWidth = g_viewport.m_width;
    float viewHeight = g_viewport.m_height;
    float scale = 1.0f;
    if (g_bInMultiplayerMode && g_NumPlayers > 2)
        scale = 0.75f;
    if (!g_bInMultiplayerMode) {
        memcpy(TempVerts, CompassVerts, sizeof(TempVerts));
        for (int i = 0; i < 24; i++) {
            TempVerts[i].x -= 92.0f;
            TempVerts[i].y -= 384.0f;
            MathFunRotateAboutY(&TempVerts[i].x, &TempVerts[i].y, m_compassAngle);
            TempVerts[i].x += 92.0f;
            TempVerts[i].y += 384.0f;
            TempVerts[i].x *= g_screen.m_widthScale;
            TempVerts[i].y *= g_screen.m_heightScale;
            TempVerts[i].rgba.a = 128.0f * m_healthFade * m_alpha;
        }
        compassSprite->DrawPoly(TempVerts, 24, (CSprite::EPolyPrimType)3);
    } else {
        memcpy(TempVerts, CompassVerts, sizeof(TempVerts));
        for (int i = 0; i < 24; i++) {
            float x = TempVerts[i].x - 92.0f;
            TempVerts[i].x = 92.0f * viewWidth + (0.95f * (scale * x) + width * g_viewport.m_left);
            float y = TempVerts[i].y - 384.0f;
            TempVerts[i].y = 384.0f * viewHeight + (0.95f * (scale * y) + height * g_viewport.m_top) - 16.0f;
            TempVerts[i].rgba.a = 64;
        }
        circleSprite->DrawPoly(TempVerts, 24, (CSprite::EPolyPrimType)3);
    }
    unsigned int health = 0;
    CInventory* inventory = (CInventory*)(player->GetScriptObject());
    if (inventory) {
        int* item = inventory->m_item->GetId();
        if (item)
            health = *item;
        if (m_health != health) {
            if (health < 25) {
                StartHealthWarning(*this);
            } else {
                StopHealthWarning(*this);
            }
        }
    }
    m_health = health;
    if (!g_bInMultiplayerMode) {
        memcpy(TempVerts, CompassVerts, sizeof(TempVerts));
        for (int i = 0; i < 24; i++) {
            TempVerts[i].x *= g_screen.m_widthScale;
            TempVerts[i].y *= g_screen.m_heightScale;
            TempVerts[i].rgba.a = 128.0f * m_healthFade * m_alpha;
        }
        compassEdgeSprite->DrawPoly(TempVerts, 24, (CSprite::EPolyPrimType)3);
    } else if (!player->m_dead) {
        memcpy(TempVerts, CompassVerts, sizeof(TempVerts));
        for (int i = 0; i < 24; i++) {
            TempVerts[i].x = 92.0f * viewWidth + (scale * (TempVerts[i].x - 92.0f) + width * g_viewport.m_left);
            TempVerts[i].y = 384.0f * viewHeight + (scale * (TempVerts[i].y - 384.0f) + height * g_viewport.m_top) - 16.0f;
            TempVerts[i].rgba.a = 128.0f * m_healthFade * m_alpha;
        }
        healthSprite->DrawPoly(TempVerts, 24, (CSprite::EPolyPrimType)3);
    }
    memcpy(TempVerts, CompassVerts, sizeof(TempVerts));
    unsigned char r;
    unsigned char g;
    unsigned char b;
    if (health <= 33) {
        r = 128;
        g = 0;
        b = 0;
    } else if (health <= 67) {
        r = 128;
        g = 128;
        b = 0;
    } else {
        r = 0;
        g = 128;
        b = 0;
    }
    for (int i = 0; i < 24; i++) {
        if (!g_bInMultiplayerMode) {
            TempVerts[i].x *= g_screen.m_widthScale;
            TempVerts[i].y *= g_screen.m_heightScale;
        } else {
            TempVerts[i].x = 92.0f * viewWidth + (scale * (TempVerts[i].x - 92.0f) + width * g_viewport.m_left);
            TempVerts[i].y = 384.0f * viewHeight + (scale * (TempVerts[i].y - 384.0f) + height * g_viewport.m_top) - 16.0f;
        }
        TempVerts[i].rgba.r = r;
        TempVerts[i].rgba.g = g;
        TempVerts[i].rgba.b = b;
        TempVerts[i].rgba.a = 128.0f * m_healthFade * m_alpha;
    }
    if (health < 100 && health != 0) {
        float segments = health / 12.5f;
        int full = (float)floor(segments);
        float part = segments - full;
        int empty = 8 - full;
        if (empty > 0) {
            for (int s = 1; s < empty; s++) {
                TempVerts[(s - 1) * 3].rgba.a = 0;
                TempVerts[(s - 1) * 3 + 1].rgba.a = 0;
                TempVerts[(s - 1) * 3 + 2].rgba.a = 0;
            }
            float rest = 1.0f - part;
            int last = empty - 1;
            switch (last) {
            case 0:
            case 7:
                TempVerts[last * 3 + 1].x += 64.0f * scale * rest;
                TempVerts[last * 3 + 1].u += 0.5f * rest;
                break;
            case 1:
            case 2:
                TempVerts[last * 3 + 1].y += 64.0f * scale * rest;
                TempVerts[last * 3 + 1].v += 0.5f * rest;
                break;
            case 3:
            case 4:
                TempVerts[last * 3 + 1].x -= 64.0f * scale * rest;
                TempVerts[last * 3 + 1].u -= 0.5f * rest;
                break;
            case 5:
            case 6:
                TempVerts[last * 3 + 1].y -= 64.0f * scale * rest;
                TempVerts[last * 3 + 1].v -= 0.5f * rest;
                break;
            }
        }
    }
    if (health != 0)
        healthSprite->DrawPoly(TempVerts, 24, (CSprite::EPolyPrimType)3);
}

void UserInterface::DrawHitStatus() {
    CScreen* screen = CScreen::GetCurrent();
    int width = screen->GetWidth();
    int height = screen->GetHeight();
    float viewWidth = g_viewport.m_width;
    float viewHeight = g_viewport.m_height;
    float scale = 1.0f;
    if (g_bInMultiplayerMode) {
        if (g_NumPlayers <= 2)
            scale = 1.0f;
        else
            scale = 0.75f;
    }
    for (int i = 0; i < 4; i++) {
        if (m_hits[i] > 0.0f) {
            memcpy(TempVerts, &HitSpriteVerts[i * 3], sizeof(_spritepolyvert) * 3);
            unsigned char alpha = 96.0f * (m_healthFade * m_alpha * (m_hits[i] > 1.0f ? 1.0f : m_hits[i]));
            for (int j = 0; j < 3; j++) {
                TempVerts[j].rgba.a = alpha;
                if (!g_bInMultiplayerMode) {
                    TempVerts[j].x *= g_screen.m_widthScale;
                    TempVerts[j].y *= g_screen.m_heightScale;
                } else {
                    TempVerts[j].x = 92.0f * viewWidth + (scale * (TempVerts[j].x - 92.0f) + width * g_viewport.m_left);
                    TempVerts[j].y = 384.0f * viewHeight + (scale * (TempVerts[j].y - 384.0f) + height * g_viewport.m_top) - 16.0f;
                }
            }
            hitMeterSprite->DrawPoly(TempVerts, 3, (CSprite::EPolyPrimType)3);
        }
    }
}

void UserInterface::Update(float time) {
    CPlayerObject* player = g_scene.GetPlayer(m_player);
    m_phase += 0.016683351f * (6.2831855f * time);
    if (m_phase > 6.2831855f)
        m_phase -= 6.2831855f;
    if (m_fadeIn > 0.0f)
        m_fadeIn -= 0.016683351f * time;
    if (m_fadeIn >= 1.0f)
        m_alpha = 0.0f;
    else if (m_fadeIn > 0.0f)
        m_alpha = 1.0f - m_fadeIn;
    else
        m_alpha = 1.0f;
    if (m_alwaysShow) {
        m_healthTime = 1.0f;
        m_ammoTime = 1.0f;
    }
    CInventory* inventory = (CInventory*)(player->GetScriptObject());
    int* item = 0;
    if (inventory)
        item = inventory->m_item->GetId();
    int itemId;
    if (item)
        itemId = *item;
    else
        itemId = 0;
    int reserve = player->GetCurrentWeaponReserveAmoCount();
    int clip = player->GetCurrentWeaponClipAmoCount();
    if (player->GetCurrentWeapon() != m_weapon) {
        m_ammoTime = 4.5f;
        m_weaponTime = 4.5f;
    }
    if (reserve != m_reserve || clip != m_clip)
        m_ammoTime = 4.5f;
    if (itemId != m_itemId)
        m_healthTime = 4.5f;
    if (!g_Pause.bIsGamePaused()) {
        float step = 0.016683351f * time;
        if (m_healthMode == 0) {
            if (!m_alwaysShow) {
                m_healthTime = MathFunClamp<float>(m_healthTime - step, 0.0f, 4.5f);
                m_healthFade = m_healthTime > 1.0f ? 1.0f : m_healthTime;
                m_healthFade *= m_alpha;
            } else {
                m_healthFade = m_alpha;
            }
        } else if (m_healthMode == 1) {
            m_healthTime -= step;
            if (m_healthTime <= 0.0f) {
                m_healthTime = 0.0f;
                m_healthFade = m_alpha;
            } else {
                float c = cos(m_phase);
                m_healthFade = m_alpha * (0.5f * c + 0.5f);
            }
            m_rumbleTime -= step;
            if (m_rumbleTime <= 0.0f) {
                g_inputMgr.SetFeedback(g_scene.GetPlayer(m_player)->m_controller, 9, 0, 0.0125f, 0.25f);
                m_rumbleTime = 1.0f;
            }
        }
    }
    UpdateCompassRotation(player, time);
    float step = 0.016683351f * time;
    if (m_ammoMode == 0) {
        if (!m_alwaysShow) {
            m_ammoTime = MathFunClamp<float>(m_ammoTime - step, 0.0f, 4.5f);
            m_ammoFade = m_ammoTime > 1.0f ? 1.0f : m_ammoTime;
            m_ammoFade *= m_alpha;
        } else {
            m_ammoFade = m_alpha;
        }
    } else if (m_ammoMode == 1) {
        m_ammoTime = 1.0f;
        float c = cos(m_phase);
        m_ammoFade = m_alpha * (0.5f * c + 0.5f);
    }
    for (int i = 0; i < 4; i++) {
        if (m_hits[i] > 0.0f) {
            m_hits[i] -= step;
            if (m_hits[i] < 0.0f)
                m_hits[i] = 0.0f;
        }
    }
    m_weaponTime = MathFunClamp<float>(m_weaponTime - step, 0.0f, 4.5f);
    m_nameFade = m_weaponTime > 1.0f ? 1.0f : m_weaponTime;
    m_nameFade *= m_alpha;
    if (g_bInMultiplayerMode && m_timeFade > 0.0f)
        m_timeFade -= step;
    m_itemId = itemId;
    m_reserve = player->GetCurrentWeaponReserveAmoCount();
    m_clip = player->GetCurrentWeaponClipAmoCount();
    m_weapon = player->GetCurrentWeapon();
}

/* inferred names: the health panel flashes for five seconds, or shows steadily for four and a half */
static void StartHealthWarning(UserInterface& ui) {
    ui.m_healthTime = 5.0f;
    ui.m_healthMode = 1;
}

static void StopHealthWarning(UserInterface& ui) {
    ui.m_healthTime = 4.5f;
    ui.m_healthMode = 0;
}

void UserInterface::DrawRadar() {
    CPlayerObject* other;
    CPlayerObject* player = g_scene.GetPlayer(m_player);
    int i;
    if (g_bInMultiplayerMode && !g_Shell.m_mp.players[player->m_controller].radar)
        return;
    CScreen* screen = CScreen::GetCurrent();
    int width = screen->GetWidth();
    int height = screen->GetHeight();
    float viewWidth = g_viewport.m_width;
    float viewHeight = g_viewport.m_height;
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
        float x = width * g_viewport.m_left + centerX;
        float y = height * g_viewport.m_top + centerY - 16.0f;
        int team = other->m_team;
        memcpy(TempVerts, DotSpriteVerts, sizeof(DotSpriteVerts));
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

float onscreenTime;
CFont* timestampFont;
int charMarkerForLandmarkString;
int charMarkerForTimeStampString;
bool bDisplayLandmarkStamp;
bool bDisplayTimeStamp;
bool bDoneParsingLandmark;
bool bDoneParsingTimeStamp;
bool bDoneFading;
bool bDoneShowingXFilesText;

void InitTimeStampStuff() {
    charMarkerForLandmarkString = 0;
    memset(landmark, 0, 48);
    memset(timestamp, 0, 48);
    memset(landmarkDisplayText, 0, 48);
    memset(timestampDisplayText, 0, 48);
    LevelFileContentsStruct_* level = TLT_FindNextResourceByType((TLTResourceID)11, 0);
    const char* file = TLT_LoadFileFromLevelBigFile(TLT_RESOURCE_DATA(TLTSettingsResource, level)->subtitleFont.value, 0);
    timestampFont = new CFont(file, (ERenderPriority)111);
    timestampFont->SetColor(CColor(128, 128, 128, 128));
    timestampFont->SetScale(1.0f, 1.0f);
    CScreen* screen = CScreen::GetCurrent();
    if (screen)
        timestampFont->SetDepth(screen->GetDepthBufferMax());
}

void ResetTimeStampStuff() {
    if (timestampFont)
        delete timestampFont;
    onscreenTime = 0.0f;
    memset(landmark, 0, 48);
    memset(timestamp, 0, 48);
    memset(landmarkDisplayText, 0, 48);
    memset(timestampDisplayText, 0, 48);
    charMarkerForLandmarkString = 0;
    charMarkerForTimeStampString = 0;
    bDisplayLandmarkStamp = false;
    bDisplayTimeStamp = false;
    bDoneParsingLandmark = false;
    bDoneParsingTimeStamp = false;
    bDoneFading = false;
    bDoneShowingXFilesText = false;
}

void SetLandmarkStampString(char* text) {
    if (text) {
        strcpy(landmark, text);
        bDisplayLandmarkStamp = true;
        const char* blank = " ";
        if (!strcmp(text, blank)) {
            landmark[0] = 0;
            bDoneParsingLandmark = true;
        }
    } else {
        landmark[0] = 0;
        bDoneParsingLandmark = true;
    }
}

void SetTimeStampString(char* text) {
    if (text) {
        strcpy(timestamp, text);
        const char* blank = " ";
        if (!strcmp(text, blank)) {
            timestamp[0] = 0;
            bDoneParsingTimeStamp = true;
            bDoneFading = true;
            bDoneShowingXFilesText = true;
        }
    } else {
        timestamp[0] = 0;
        bDoneParsingTimeStamp = true;
        bDoneFading = true;
        bDoneShowingXFilesText = true;
    }
}

void SetXFilesTextOnscreenTime(float time) {
    onscreenTime = time;
}

void UpdateXFilesText(float dt) {
    if (!bDoneShowingXFilesText) {
        if (bDisplayLandmarkStamp)
            DisplayLandmarkStamp(dt);
        if (bDisplayTimeStamp)
            DisplayTimeStamp(dt);
        if (bDoneParsingTimeStamp && !bDoneFading) {
            FadeXFilesText(dt);
        }
    }
}

void DisplayLandmarkStamp(float dt) {
    static float frame = 0.0f;
    static float xxxLandmarkX = 40.0f;
    static float xxxLandmarkY = 296.0f * g_screen.m_heightScale;
    if (!landmark[0]) {
        bDisplayTimeStamp = true;
        bDoneParsingLandmark = true;
    } else {
        timestampFont->SetColor(CColor(128, 128, 128, (int)alpha));
        timestampFont->DrawText(xxxLandmarkX, xxxLandmarkY, landmarkDisplayText);
        if (!bDoneParsingLandmark) {
            if (frame > 0.028) {
                int length = strlen(landmark);
                if (charMarkerForLandmarkString > length) {
                    charMarkerForLandmarkString = length;
                    bDisplayTimeStamp = true;
                    bDoneParsingLandmark = true;
                }
                memcpy(landmarkDisplayText, landmark, charMarkerForLandmarkString);
                frame = 0.0f;
                charMarkerForLandmarkString++;
                if (charMarkerForTimeStampString % 2 == 0) {
                    int sound = MathFunRandomReal(0.0f, 2.9999001f);
                    float sfx;
                    float music;
                    SoundGetVolumes(sfx, music);
                    sfx = (float)((unsigned char)g_Shell.m_audio.m_settings[0] - 1) / 6.0f;
                    sfx *= 0.25f;
                    int event[10] = {7, 3, 0, 0x1000, 0, 0, 0x9c4, 0, 0, 0};
                    event[2] = sound;
                    event[9] = 32767.0f * sfx;
                    AEMS_SendEvent(event);
                }
            }
            else {
                frame += 0.016683351f * dt;
            }
        }
    }
}

void DisplayTimeStamp(float dt) {
    static float frame = 0.0f;
    static float xxxTimeStampX = 40.0f;
    static float xxxTimeStampY = 316.0f * g_screen.m_heightScale;
    if (!timestamp[0]) {
        bDoneParsingTimeStamp = true;
    } else {
        timestampFont->SetColor(CColor(128, 128, 128, (int)alpha));
        timestampFont->DrawText(xxxTimeStampX, xxxTimeStampY, timestampDisplayText);
        if (!bDoneParsingTimeStamp) {
            if (frame > 0.028) {
                int length = strlen(timestamp);
                if (charMarkerForTimeStampString > length) {
                    charMarkerForTimeStampString = length;
                    bDoneParsingTimeStamp = true;
                }
                memcpy(timestampDisplayText, timestamp, charMarkerForTimeStampString);
                frame = 0.0f;
                charMarkerForTimeStampString++;
                if (charMarkerForTimeStampString % 2 == 0) {
                    int sound = MathFunRandomReal(0.0f, 2.9999001f);
                    float sfx;
                    float music;
                    SoundGetVolumes(sfx, music);
                    sfx = (float)((unsigned char)g_Shell.m_audio.m_settings[0] - 1) / 6.0f;
                    sfx *= 0.25f;
                    int event[10] = {7, 3, 0, 0x1000, 0, 0, 0x9c4, 0, 0, 0};
                    event[2] = sound;
                    event[9] = 32767.0f * sfx;
                    AEMS_SendEvent(event);
                }
            }
            else {
                frame += 0.016683351f * dt;
            }
        }
    }
}

/* inferred name: fades the stamps' alpha out */
void FadeXFilesText(float dt) {
    static float xxxFadeValue = 21.0f;
    alpha -= 0.016683351f * (xxxFadeValue * dt);
    if (alpha < 0.0f) {
        bDoneFading = true;
        bDoneShowingXFilesText = true;
    }
    if (alpha == 0.0f) {
        bDoneFading = false;
        bDoneShowingXFilesText = false;
        alpha = 63.0f;
    }
}

void UserInterface::AddHitDirection(unsigned int direction) {
    if (direction >= 1 && direction <= 4)
        m_hits[direction - 1] = 3.0f;
}
