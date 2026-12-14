// A fragment of ShellMenu.cpp (0x800e79fc): CShellMenu's destructor deletes
// the memory card object (and clears the pointer); the user message table and
// the interface studio members are then destroyed. ResetShell (0x800e7a7c)
// follows: the state of a new game and the default multiplayer settings.
// CShellMenu, CMemoryCard,
// CUserMessageTable and IStudio are named by the mangled symbols; the member
// offsets are inferred (CShellMenu is a non-virtual view). The rest of the
// file is not part of this unit.
extern "C" {
void* memset(void*, int, unsigned long);
int sprintf(char*, const char*, ...);
}

#include "game/Cheats.h"

#include "game/CMemoryCard.h"

#include "game/IStudio.h"

#include "game/CUserMessageTable.h"

#include "game/CShellMenu.h"

// The inline helpers CShellMenu.h declares and ShellMenu_ctor also defines (inferred, no symbols).
// The value of `language++` is a compiler temporary, which gives ResetShell its register order; the increment itself is dead
// (inferred spelling, accepted 2026-12-14, docs/Remaining.md). Every unit with this inline has the same body.
inline void CShellMenu::SetLanguage(int language) {
    switch (m_language = language++) {
    case 1:
        m_languageSuffix = "";
        m_languageSubtitleIndex = 0;
        break;
    case 2:
        m_languageSuffix = "s";
        m_languageSubtitleIndex = 1;
        break;
    case 3:
        m_languageSuffix = "i";
        m_languageSubtitleIndex = 2;
        break;
    case 4:
        m_languageSuffix = "";
        m_languageSubtitleIndex = 0;
        break;
    case 5:
        m_languageSuffix = "";
        m_languageSubtitleIndex = 3;
        break;
    default:
        m_languageSuffix = "";
        m_languageSubtitleIndex = 0;
        break;
    }
}

inline void CShellMenu::ResetPlayers() {
    for (int i = 0; i < 4; i++)
        ResetPlayer(i);
}

inline void CShellMenu::ResetPlayer(int player) {
    unsigned short index = player;
    m_mp.players[index].invertLook = 0;
    m_mp.players[index].crosshair = 1;
    m_mp.players[index].cookGrenades = 0;
    m_mp.players[index].rumble = 1;
    m_mp.players[index].radar = 1;
    m_mp.players[index].id = index;
    m_mp.players[index].character = index;
    m_mp.players[index].controller = 1;
    m_mp.handicaps[index] = 100;
    m_mp.activePlayers[0] = -1;
    m_mp.activePlayers[1] = -1;
    m_mp.activePlayers[2] = -1;
    m_mp.activePlayers[3] = -1;
    sprintf(m_mp.players[index].name, "PLAYER %d", index + 1);
}

CShellMenu::~CShellMenu() {
    if (m_card) {
        delete m_card;
        m_card = 0;
    }
}

void CShellMenu::ResetShell() {
    m_newGameSign = 0;
    m_objectivesCompleted = 0;
    memset(&m_secrets, 0, sizeof(m_secrets));
    memset(&m_medals, 0, sizeof(m_medals));
    memset(&m_stars, 0, sizeof(m_stars));
    memset(&m_unlocked, 0, sizeof(m_unlocked));
    g_cheats.Reset();
    memset(&m_levelStats, 0, sizeof(m_levelStats));
    memset(&m_totalStats, 0, sizeof(m_totalStats));
    m_flag218_40 = 0;
    m_flag218_20 = 0;
    SetLanguage(1);
    m_languageSuffix = "";
    m_dataLoaded = 0;
    m_value19a5 = 0;
    m_promptsOn = 1;
    m_complete = 0;
    m_enemyCount = 0;
    m_journalPage = 1;
    m_journalEntry = 1;
    m_currentMission = 6;
    m_currentStage = 1;
    m_nextMission = 6;
    m_nextLevel = 1;
    m_stars.level61 = 0;
    m_unlocked.level61 = 1;
    m_medals.m_medal6 = 0;
    m_lastShotsFired = 0;
    m_flag218_08 = 0;
    m_finalMission = 0;
    m_flag6569 = 0;
    memset(m_moviesUnlocked, 0, sizeof(m_moviesUnlocked));
    memset(m_extrasUnlocked, 0, sizeof(m_extrasUnlocked));
    ResetPlayers();
    m_mp.weaponSetID = 1;
    m_mp.stage = 1;
    m_mp.timeLimit = 0;
    m_mp.scoreLimit = 10;
    m_mp.friendlyFire = 1;
    m_mp.musicTrack = 1;
    m_mp.multiplayer = 0;
    m_mp.activeWindowCount = 0;
    m_mp.mission = 7;
    if (m_mp.timeLimit > 0)
        m_mp.timeLimitOn = 1;
    else
        m_mp.timeLimitOn = 0;
    if (m_mp.scoreLimit > 0)
        m_mp.useScoreLimit = 1;
    else
        m_mp.useScoreLimit = 0;
    memset(m_mpStats, 0, sizeof(m_mpStats));
    m_mpStats[0].lastShooter = -1;
    m_mpStats[1].lastShooter = -1;
    m_mpStats[2].lastShooter = -1;
    m_mpStats[3].lastShooter = -1;
}
