// settings: config/GMFE69/GameMessage.json
// replaces: Get_currentMission__10CShellMenuFv
// replaces: Get_currentStage__10CShellMenuFv
//
// Test harness, not game code. Starts a two-player multiplayer game in level 7_8
// instead of a new single-player game: both getters (originals: `return m_mission;` at +4,
// `return m_stage;` at +8) first fill the shell's multiplayer set-up (MPShellView at
// +0x1410, src/game/mainloop.cpp) as the multiplayer screens would: active, two players on
// controllers 0 and 1; the rest keeps the shell constructor's defaults (weapon set 1,
// no time limit, ResetPlayers' players). GetLevel (Moh2.cpp) and
// Gameloop_Init then take the level from it and set g_bInMultiplayerMode.
struct MPPlayerData {
    int m_value;
    int m_character;
    char m_name[20];
};

struct MPShellView {
    int active;
    int numPlayers;
    int weaponSetID;
    int mission;
    int stage;
    int timeLimit;
    unsigned char unknown18[4];
    int timeLimitOn;
    unsigned char unknown20[28];
    MPPlayerData players[4];
    int controllers[4];
};

class CShellMenu {
public:
    unsigned int Get_currentMission();
    unsigned int Get_currentStage();
    int unknown00;
    unsigned int m_mission;
    unsigned int m_stage;
};

static void SetupMP(CShellMenu* shell) {
    MPShellView* mp = (MPShellView*)((char*)shell + 0x1410);
    mp->active = 1;
    mp->numPlayers = 2;
    mp->mission = 7;
    mp->stage = 8;
    for (int i = 0; i < 4; i++)
        mp->controllers[i] = i < 2 ? i : -1;
    shell->m_mission = 7;
    shell->m_stage = 8;
}

unsigned int CShellMenu::Get_currentMission() {
    SetupMP(this);
    return m_mission;
}

unsigned int CShellMenu::Get_currentStage() {
    SetupMP(this);
    return m_stage;
}
