// UserInterface.cpp: loads the HUD's sprites and fonts, as partial source. The
// multiplayer branches stay in, since the same function serves both modes.
// CSprite has an inline class operator new taking its size from DWI_alloc
// (gives the original's double result copy), colours are passed as
// CColor(r, g, b, a) temporaries, and the two cleared HUD members at
// +0x7d4/+0x7d8 are ints (stw of a shared zero). Init reaches the file's
// ...rodata.0 block through a base register (the "" path template at +108, the
// names at +476), past orphan strings of stripped functions; UserInterface_block.h
// recreates that head and defines the headshot loop's inline, whose template is
// the +108 item. CScreen::GetDepthBufferMax is a member (its body reads the
// depth format) called on GetCurrent's result, which stays in r3.
#include "game/LevelFileContents.h"
extern "C" int sprintf(char*, const char*, ...);
#include "game/PlacementNew.h"

void* DWI_alloc(const char*, int, int);
#include "game/CFont.h"
#include "game/CSprite.h"

#include "game/CColor.h"


#include "game/CScreen.h"
const char* TLT_LoadFileFromLevelBigFile(const char*, int*);
extern bool g_bInMultiplayerMode;

#include "game/UserInterface.h"


#include "UserInterface_block.h"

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

    m_healthTime = 4.5f;
    m_healthMode = 0;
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
