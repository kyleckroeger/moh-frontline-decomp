// UserInterface's destructor: outside multiplayer it deletes the HUD sprites
// and the bullet-count font. UserInterface, CSprite, CFont and CRenderBin are
// named by the mangled symbols; the sprite and font pointers are the class's
// static members, defined here with the file's other zero-initialised globals.
// CRenderBin is an inferred view: 28 bytes of members, then its virtual table
// pointer, with the virtual destructor in the first slot. The constructor
// after it sets the HUD defaults (a counter of 100, unit scales, flags
// cleared, 4.5 timers; members inferred from offsets, constants from the
// file's .sdata2 pool), and the static initialiser builds the four team
// colours.
#include "game/CRenderBin.h"


#include "game/CSprite.h"


#include "game/CFont.h"


extern bool g_bInMultiplayerMode;

// Inferred: a colour of four bytes built by an inline constructor.
#include "game/CColor.h"


#include "game/UserInterface.h"


// The HUD's class statics (.sbss, the file's first items, in the original's order).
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
CFont* UserInterface::bulletText;
CFont* UserInterface::smallMPFont;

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

CColor teamColors[4] = {
    CColor(96, 32, 32, 128),
    CColor(96, 96, 0, 128),
    CColor(0, 96, 0, 128),
    CColor(32, 32, 128, 128),
};

// The rest of the file's .bss, after the team colours: the sprite vertex scratch
// (24 vertices, UserInterface_bulletstats.cpp's view with the colour as four
// bytes: a CColor member's constructor would make the array constructed) and
// the X-Files style landmark/time stamp texts (UserInterface_xfilestime.cpp).
struct _spritepolyvert {
    unsigned char unknown00[8];
    float x;
    float y;
    unsigned char unknown10[4];
    unsigned char color[4];
};

_spritepolyvert TempVerts[24];
char landmark[48];
char timestamp[48];
char landmarkDisplayText[48];
char timestampDisplayText[48];
