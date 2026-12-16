// Pause: the in-game pause screen (its state, the objectives drawn with their sprites, the music volume fade; g_Pause);
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names; PauseState from SetState__5PauseF10PauseState).
// Inferred: the members and their names (Pause.cpp, which defines the functions; 152 bytes).
#ifndef GAME_PAUSE_H
#define GAME_PAUSE_H

#include "game/_spritepolyvert.h"
#include "game/IStudio.h"

class CFont;
class CSprite;

#ifndef GAME_PAUSESTATE
#define GAME_PAUSESTATE
enum PauseState {};
#endif

class Pause {
public:
    Pause();
    ~Pause();
    void SetState(PauseState);
    void PauseShutdown();
    void UnpauseGame();
    bool bIsGamePaused();
    void PauseDraw(unsigned long);
    void PauseUpdate(unsigned long);
    void Reset();
    void PauseInit();
    // Inferred inline (no symbol), defined by Pause.cpp (z3).
    inline void DrawObjectives();

    CFont* m_font;
    CSprite* m_completedSprite;
    CSprite* m_pendingSprite;
    _spritepolyvert m_vertices[4];
    bool m_paused;                          // +0x6c
    unsigned char unknown6d[3];
    IStudio m_studio;
    PauseState m_state;                     // +0x88
    float m_volume;
    float m_volumeFade;
    bool m_hideObjectives;                  // +0x94
    bool m_quitGame;
    char m_controller;
};

extern Pause g_Pause;

#endif
