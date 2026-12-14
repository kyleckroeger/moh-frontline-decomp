// A fragment of ShellMenu.cpp (0x800e7dd8): the CShellMenu constructor. After
// the studio and user-message-table members are constructed it sets the
// shell's defaults: the audio settings (7, 7 and the sound mode from the
// console's setting), the controller options, single-player game type, the
// default controller configuration and custom buttons, the cheat, movie and
// level fields, the four multiplayer player setups ("PLAYER n") and match
// settings, and clears the multiplayer records. Much of it repeats
// ResetShell, whose inline helpers it shares. The strings and the 0.0f are
// entries of the file's .sdata2 and .rodata pools.
// CShellMenu, IStudio, CUserMessageTable, CDualConfig and the functions are
// named by the mangled symbols and the globals by their symbols; the members,
// the records and the inline helpers (game type, player, button and audio
// setters) are inferred (members at their offsets, names not original). The
// rest of the file is in other units.
extern "C" {
void* memset(void*, int, unsigned long);
int sprintf(char*, const char*, ...);
}

class CMemoryCard;

class CSoundStream;
extern CSoundStream* pSoundStream;

extern "C" unsigned long OSGetSoundMode(void);

#include "game/CDualConfig.h"



#include "game/CShellMenu.h"

// The inline helpers CShellMenu.h declares (inferred, no symbols; ResetShell repeats them).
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

inline void CShellMenu::InitButtons() {
    for (int i = 0; i < 4; i++)
        g_ControllerConfig.GetDefaultCustomControllerValues(m_buttons[i]);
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

CShellMenu::CShellMenu() {
    m_shellOn = 0;
    m_newGameSign = 0;
    m_currentControllerSetting = 1;
    m_currentDifficulty = 1;
    m_value002 = 1;
    m_value003 = 1;
    m_objectivesCompleted = 0;
    memset(&m_secrets, 0, sizeof(m_secrets));
    memset(&m_medals, 0, sizeof(m_medals));
    memset(&m_stars, 0, sizeof(m_stars));
    memset(&m_unlocked, 0, sizeof(m_unlocked));
    m_audio.Set(0, 7);
    m_audio.Set(1, 7);
    if (OSGetSoundMode() == 0)
        m_audio.Set(2, 2);
    else
        m_audio.Set(2, 0);
    memset(&m_levelStats, 0, sizeof(m_levelStats));
    memset(&m_totalStats, 0, sizeof(m_totalStats));
    m_options.m_settings[0] = 0;
    m_options.m_settings[1] = 0;
    m_options.m_settings[2] = 1;
    m_options.m_settings[3] = 0;
    m_subtitles = 0;
    m_flag218_40 = 0;
    m_flag218_20 = 0;
    m_difficultyLocked = 0;
    SetLanguage(1);
    m_languageSuffix = "";
    g_ControllerConfig.SetUpDefaultConfig(1);
    m_dataLoaded = 0;
    pSoundStream = 0;
    m_moviePlaytime = 0.0f;
    m_value1998 = 0;
    m_value1999 = 0;
    m_moviePlaying = 0;
    m_paused = 0;
    m_value19a2 = -1;
    m_value19a3 = -1;
    m_logLoaded = 0;
    m_value19a5 = 0;
    m_promptsOn = 1;
    m_complete = 0;
    m_enemyCount = 0;
    m_journalSpriteCounts[0] = 3;
    m_journalSpriteCounts[1] = 4;
    m_journalSpriteCounts[2] = 3;
    m_journalSpriteCounts[3] = 2;
    m_journalSpriteCounts[4] = 4;
    m_journalSpriteCounts[5] = 4;
    m_journalSpriteCounts[6] = 3;
    m_journalSpriteCounts[7] = 0;
    m_journalSpriteCounts[8] = 3;
    m_journalSpriteCounts[9] = 3;
    m_journalSpriteCounts[10] = 3;
    m_journalSpriteCounts[11] = 0;
    m_journalSpriteCounts[12] = 3;
    m_journalSpriteCounts[13] = 3;
    m_journalSpriteCounts[14] = 3;
    m_journalSpriteCounts[15] = 0;
    m_journalSpriteCounts[16] = 3;
    m_journalSpriteCounts[17] = 3;
    m_journalSpriteCounts[18] = 3;
    m_journalSpriteCounts[19] = 3;
    m_journalSpriteCounts[20] = 0;
    m_journalSpriteCounts[21] = 0;
    m_journalSpriteCounts[22] = 0;
    m_journalSpriteCounts[23] = 0;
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
    m_flag6568 = 0;
    m_flag6569 = 0;
    m_flag218_08 = 0;
    m_finalMission = 0;
    memset(m_moviesUnlocked, 0, sizeof(m_moviesUnlocked));
    memset(m_extrasUnlocked, 0, sizeof(m_extrasUnlocked));
    InitButtons();
    m_mpStats[0].lastShooter = -1;
    m_mpStats[1].lastShooter = -1;
    m_mpStats[2].lastShooter = -1;
    m_mpStats[3].lastShooter = -1;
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
