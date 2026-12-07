// PopUpMessageHandler: the on-screen pop-up messages (prompts and subtitles: five rows of four, their fonts and
// backgrounds; one per player, g_pPopUpMessageHandler); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: the members and their names (pumhandler.cpp,
// which defines the functions).
#ifndef GAME_POPUPMESSAGEHANDLER_H
#define GAME_POPUPMESSAGEHANDLER_H

#include "game/PopUpMessage.h"

class CFont;
class CSprite;

class PopUpMessageHandler {
public:
    PopUpMessageHandler(char*, char*);
    ~PopUpMessageHandler();
    void AddPopUpMessage(char*, unsigned char, unsigned short, unsigned short, unsigned char, unsigned char,
                         unsigned char, unsigned char, unsigned char, unsigned char, unsigned char);
    void PopUpMessageHandler_Loop();

    PopUpMessage m_messages[5][4];
    unsigned char unknown5f0[4];
    CFont* m_font;
    CFont* m_subtitleFont;
    CSprite* m_background;
    CSprite* m_background2;
    float m_speed;                          // +0x604
    unsigned char m_showBackground;
};

extern PopUpMessageHandler* g_pPopUpMessageHandler[4];         // one per player

#endif
