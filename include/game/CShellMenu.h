// CShellMenu: the front end (shell) and the game state it keeps (the save data, multiplayer settings and stats),
// the global g_Shell; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the 133 member functions' mangled names (all out of line, no virtual functions), g_Shell's size
// (6620 bytes), StarLevelsInBits and UnlockedLevelsInBits (SetStarRatingStatus/SetUnlockedLevelStatus).
// Inferred, not in any mangled name: the result types (each from the fragment that defines the function), the members
// and their types, and every name below that no mangled name gives. Member names: the defining fragments' where they
// name the field's use, else the majority of the views (decision (c)); the accessors' names decide m_currentMission,
// m_currentStage, m_currentDifficulty, m_currentControllerSetting, m_languageSuffix and m_languageSubtitleIndex.
// Everything before m_crc is the save data (ShellMenu_load/_savegame copy and check it as the bytes up to m_crc).
#ifndef GAME_CSHELLMENU_H
#define GAME_CSHELLMENU_H

#include "game/IStudio.h"
#include "game/CUserMessageTable.h"
#include "game/CMemoryCard.h"

class CMemoryCard;
class CPlayerObject;
class CSprite;
class CFont;

#ifndef GAME_EWEAPONTYPES
#define GAME_EWEAPONTYPES
enum EWeaponTypes {};
#endif
#ifndef GAME_ESHOTLOCATIONS
#define GAME_ESHOTLOCATIONS
enum EShotLocations {};
#endif

// Two bits per level (6 missions x 4 stages): the star rating (ShellMenu_stars.cpp).
struct StarLevelsInBits {
    unsigned int level11 : 2;
    unsigned int level12 : 2;
    unsigned int level13 : 2;
    unsigned int level14 : 2;
    unsigned int level21 : 2;
    unsigned int level22 : 2;
    unsigned int level23 : 2;
    unsigned int level24 : 2;
    unsigned int level31 : 2;
    unsigned int level32 : 2;
    unsigned int level33 : 2;
    unsigned int level34 : 2;
    unsigned int level41 : 2;
    unsigned int level42 : 2;
    unsigned int level43 : 2;
    unsigned int level44 : 2;
    unsigned int level51 : 2;
    unsigned int level52 : 2;
    unsigned int level53 : 2;
    unsigned int level54 : 2;
    unsigned int level61 : 2;
    unsigned int level62 : 2;
    unsigned int level63 : 2;
    unsigned int level64 : 2;
};

// One bit per level: unlocked (ShellMenu_unlock.cpp).
struct UnlockedLevelsInBits {
    unsigned int level11 : 1;
    unsigned int level12 : 1;
    unsigned int level13 : 1;
    unsigned int level14 : 1;
    unsigned int level21 : 1;
    unsigned int level22 : 1;
    unsigned int level23 : 1;
    unsigned int level24 : 1;
    unsigned int level31 : 1;
    unsigned int level32 : 1;
    unsigned int level33 : 1;
    unsigned int level34 : 1;
    unsigned int level41 : 1;
    unsigned int level42 : 1;
    unsigned int level43 : 1;
    unsigned int level44 : 1;
    unsigned int level51 : 1;
    unsigned int level52 : 1;
    unsigned int level53 : 1;
    unsigned int level54 : 1;
    unsigned int level61 : 1;
    unsigned int level62 : 1;
    unsigned int level63 : 1;
    unsigned int level64 : 1;
};

// Defined by ShellMenu_stars and ShellMenu_unlock; called by the ctor, buttons, cheatall, shellinit and levelstats.
void SetStarRatingStatus(StarLevelsInBits*, unsigned int, unsigned int);
void SetUnlockedLevelStatus(UnlockedLevelsInBits*, unsigned int, unsigned int);

// The ten secrets, two bits each (ShellMenu_stats, _cheatall).
struct ShellSecretsInBits {
    unsigned char m_secret1 : 2;
    unsigned char m_secret2 : 2;
    unsigned char m_secret3 : 2;
    unsigned char m_secret4 : 2;
    unsigned char m_secret5 : 2;
    unsigned char m_secret6 : 2;
    unsigned char m_secret7 : 2;
    unsigned char m_secret8 : 2;
    unsigned char m_secret9 : 2;
    unsigned char m_secret10 : 2;
    unsigned char unknown016 : 4;
    unsigned char unknown017;
};

// The medals, one bit each but the seventh (ShellMenu_stats, _cheatall, _specialmedals).
struct ShellMedalsInBits {
    unsigned char m_medal1 : 1;
    unsigned char m_medal2 : 1;
    unsigned char m_medal3 : 1;
    unsigned char m_medal4 : 1;
    unsigned char m_medal5 : 1;
    unsigned char m_medal6 : 1;
    unsigned char m_medal7 : 2;
    unsigned char m_medal8 : 1;
    unsigned char m_medal9 : 1;
    unsigned char m_medal10 : 1;
    unsigned char unknown019 : 5;
    unsigned char unknown01a[2];
};

// The sound effects volume [0], the music volume [1] (SetSoundFXValue/SetMusicValue) and the sound mode [2]
// (ShellMenu_audio, _audioset, _ctor). The volumes are 1-7; readers that scale them read the byte unsigned.
struct AudioOptionsView {
    signed char m_settings[3];

    signed char Get(int index) { return this == 0 ? -1 : m_settings[index]; }
    void Set(int index, unsigned char value) {
        if (this)
            m_settings[index] = value;
    }
    // Inferred (ShellMenu_audioset): Set with the value by reference.
    void Store(int index, const unsigned char& value) {
        if (this)
            m_settings[index] = value;
    }
};

// The controller options (ShellMenu_options).
struct ControllerOptionsView {
    signed char m_settings[4];

    signed char Get(int index) { return this == 0 ? -1 : m_settings[index]; }
    void Set(int index, unsigned char value) {
        if (this)
            m_settings[index] = value;
    }
};

// Shot and kill counters, for the current level and the running totals (ShellMenu_levelstats, _stats, _messages).
struct ShellStatsView {
    unsigned int m_shotsFired;              // +0x00
    unsigned int m_hits;
    unsigned int m_hitsTaken;
    unsigned int m_stat0c;
    unsigned int m_enemiesKilled;           // +0x10
    unsigned int m_shotLocations[7];
    unsigned int m_levelTimer;              // +0x30
    unsigned int m_stat34;
    float m_accuracy;
    unsigned int m_weaponKills[45];         // +0x3c
    unsigned char m_weapon;                 // +0xf0
    unsigned char m_evaluation;
    unsigned char m_rating;
    unsigned char unknownf3;
};

// A level's state as the player finished it: health, ammo per weapon (ShellMenu_levels).
struct FinishedLevelView {
    float health;
    unsigned int ammo[45];
    bool successful;
    unsigned char unknownb9[3];
};

// A multiplayer player's settings (ShellMenu_ctor, _mp, _sku); the name is from CPlayerObject::InitMultiplayer's
// mangled name (InitMultiplayer__13CPlayerObjectFP12MPPlayerDatab).
struct MPPlayerData {
    int id;
    int character;
    char name[11];
    // The "advanced" settings (ShellMenu_mp passes and sets them as one block of five), named by their readers:
    unsigned char invertLook;               // +0x13 (player_beginupdate)
    unsigned char crosshair;                // (player_draw)
    unsigned char cookGrenades;             // (bsbifunc_random)
    unsigned char rumble;                   // (input_manager)
    unsigned char radar;                    // (UserInterface_radar)
    unsigned char controller;               // +0x18
};

// The multiplayer game's settings, one 188-byte record: Moh2 and mainloop_game take its address and read it through
// the pointer (players[i] is what CPlayerObject::InitMultiplayer gets). Field names from the ShellMenu fragments that
// set them (ShellMenu_mp, _ctor); activePlayers[i] is player i's controller or -1 (SetActivePlayers).
struct MPSettingsView {
    int multiplayer;                        // +0x00
    int activeWindowCount;
    int weaponSetID;
    int mission;
    int stage;                              // +0x10
    int timeLimit;
    int scoreLimit;
    int timeLimitOn;
    int useScoreLimit;                      // +0x20
    int friendlyFire;
    int musicTrack;
    int handicaps[4];                       // +0x2c
    MPPlayerData players[4];                // +0x3c
    int activePlayers[4];                   // +0xac
};

// A multiplayer player's stats (ShellMenu_levels, _mp, _sku, _stats).
struct MPPlayerStatsView {
    int shotsFired;
    int hitLocations[7];
    int weaponKills[45];                    // +0x20
    int victims[4];
    int kills;
    int teamKills;
    int score;
    int teamScore;
    int deaths;
    int lastShooter;                        // +0xf8
    bool winner;
    unsigned char unknown0fd[3];
};

class CShellMenu {
public:
    void MoveStatsIntoProperAreaForIstudio();
    bool GetSKUMode();
    void SetupAllPlayersButtonsForMultiplayerGame();
    void PassMP_PrefHitLocationToIStudio(int, char*);
    int PassMP_PrefTargetToIStudio(int, char*);
    void PassMP_PrefWeaponNameToIStudio(int, char*);
    void PassMP_StatsToIStudio(int, int*);
    int Get_NumPlayers();
    void Pass_ActiveWindowsToIStudio(int*);
    void Save_ActiveWindowsFromIStudio(int*);
    void SetActivePlayers(int*);
    void PassMultiPlayerLevelSettingsToIStudio(int*);
    void SetupMultiPlayerLevelSettings(int*);
    int PassPlayersMultiPlayerControllerValue(int);
    void SetupPlayersMultiPlayerControllerValue(int, int);
    int PassPlayersModelAndTeamColorSettingForMultiplayer(int, int*);
    void SetupPlayersModelAndTeamColorSettingForMultiplayer(int, int*);
    void PassPlayersMultiPlayerName(int, char*);
    void SetupPlayersMultiPlayerName(int, char*);
    int PassPlayersAdvancedMultiPlayerSettingToIStudio(int, int*);
    void SetupPlayersAdvancedMultiPlayerSettings(int, int*);
    int GetSoundModeValue();
    void SetGlobalCheatStructure();
    unsigned char GetGalleryMoviesUnlocked(int*, int*);     // returns 12 (gallery); GameMessage zero-extends it
    void PlayShellSound(int);
    void CompletedAnotherObjective();
    void ChangeNewGameSignStatus();
    unsigned char GetCrosshairStatus();
    void InitControllerFromOptions();
    int PassControllerOptionsSettingToIStudio(int*);
    void SetupControllerOptionsSettings(int*);
    void NullOutJournalSpritesFromLibrary();
    int PassAudioSettingToIStudio(int*);
    void ResetAudio();
    void SetMusicValue(int);
    void SetSoundFXValue(int);
    void SetupAudioSettings(int*);
    int PassSecretsToIStudio(int*);
    int PassMedalStatusToIStudio(int*);
    int PassLevelsRatingsToIStudio(int*);
    int PassLevelsCompletedToIStudio(int*);
    void ActivateCheatNamed_All();
    bool CheckIfValidPassword(char*);
    void PlayBriefingMovie(int);
    void PlayCreditsSlideShow();
    int Get_LanguageSubtitleIndex();
    const char* Get_LanguageSuffix();
    void RetrieveShellControllerButtons(char*, int);
    void CopyControllerButtons(char*, int);
    void GetNextLevelCheat();
    void GetNextLevel();
    bool CheckIfMovieAndMedalNeedsToBeUnlocked();
    bool CheckIfSpecialMedalsNeedToBeUnlocked();
    unsigned char CheckIfThisIsTheLastLevelForTheMission();
    void PlayRewardMovie(int);
    void PlayGalleryMovie(int, int, int, int);
    int FadeTheVolume(int);
    bool CheckDataCRC(unsigned char*, int, unsigned long) const;
    // Inferred (no symbol): the CRC-32 of the save data that CheckDataCRC inlines; declared inline here and defined,
    // with the same body, by each fragment that uses it (ShellMenu_load, _fade, _savegame), as decision (z3).
    inline unsigned long DataCRC(unsigned char*, unsigned long) const;
    // Inferred (no symbol): ShellMenu_portcheck's "Formatting" and format-failed message boxes, declared inline here and defined there.
    inline void ShowFormatting(CFont&, int);
    inline void ShowFormatFailed(CFont&, char);
    // Inferred (no symbol): the preferences file's load and save (they call strncmp/strncpy, which the fragments
    // declare differently): declared inline here, defined by ShellMenu_autoload and ShellMenu_savegame.
    inline bool LoadPrefsNow();
    inline bool SavePrefsFile(int);
    void LoadData();
    void SaveData();
    bool MemoryCardBootUpPortCheck(int);
    void MemoryCardBootUpCheck();
    void CorruptFileDialog(char*, char, char*, int, bool, int, const char*, const char*);
    int MemoryCardFreeSpace(int);
    int MemoryCardSavePrefsSize();
    int MemoryCardSaveGameSize();
    bool MemoryCardAutoLoad(int);              // bool: ShellMenu_shellinit tests the low byte
    int MemoryCardLoadGame(int, unsigned int);
    void MemoryCardGetCorruptFileName(char*, int);
    int MemoryCardNumFilesFree(int);
    bool MemoryCardIsAnyObjectInSlot(int);
    int MemoryCardGetMaxBlocks(int);
    bool MemoryCardIsEncodingCorrect(int);
    bool MemoryCardIs8KSectorSize(int);
    int MemoryCardSaveGame(int, int, char*);
    bool MemoryCardDeleteSaveGame(int, unsigned int);
    int MemoryCardGetNextSaveGame(int, unsigned int*, unsigned int*, char*);
    void MemoryCardRewindSaveGameList(int);
    bool MemoryCardArePrefsPresent(int);
    bool MemoryCardFormat(int);
    int MemoryCardIsFormated(int);
    bool MemoryCardQueryPort(int);
    char* GetWeaponMessageForTotalStats();
    char* GetEvalMessageForTotalStats();
    char* GetWeaponMessage();
    char* GetEvalMessage();
    unsigned int* GetCumulativeStats();
    unsigned int* GetLevelStats();
    void CalculateLevelStats();
    void UpdateLevelTimer(CPlayerObject*, unsigned int);
    void ResetLevelTimer();
    bool ShouldIUsePlayersFinishedLevelData(int, int);
    unsigned int GetPlayersFinishedLevelAmmo(int, int, EWeaponTypes);
    float GetPlayersFinishedLevelHealth(int, int);
    void SetPlayersFinishedLevelAmmo(int, int, EWeaponTypes, unsigned int);
    void SetPlayersFinishedLevelHealth(int, int, float);
    void SetPlayersFinishedLevelSuccessfully(int, int);
    MPPlayerStatsView* GetMPPlayerStats(int);
    int Get_MPPlayerScore(int);
    void Add_MPPlayerKilled(int, int);
    void Add_MPShotLocation(int, int, int, EShotLocations);
    void Add_MPShotFired(int, int);
    void ResetMPPlayersStats();
    void Set_shotLocation(unsigned int, EShotLocations, bool);
    void Set_enemiesKilled(unsigned int, bool);
    void Set_hitsTaken(unsigned int, bool);
    void Set_hits(unsigned int, bool);
    void Set_shotsFired(unsigned int, bool);
    void ResetCurrentLevelStats();
    void GetSecretsStatus(int*);
    void SetIndividualSecretsStatus(int, int);
    void GetMedalStatus(int*);
    unsigned int Get_currentStage();
    unsigned int Get_currentMission();
    unsigned char Get_currentDifficulty();
    unsigned char Get_currentControllerSetting();
    void Set_currentStage(unsigned int);
    void Set_currentMission(unsigned int);
    void Set_currentDifficulty(unsigned char);
    void Set_currentControllerSetting(unsigned char);
    void ShutdownShell();
    void TurnShellOn();
    void TurnShellOff();
    bool bIsShellOn();
    void ShellDraw(unsigned long);
    void ShellUpdate(unsigned long);
    void SetMoviePlaytime();
    void ShellInit(unsigned long);
    ~CShellMenu();
    void ResetShell();
    CShellMenu();
    void GetLevelUnlockedStatus(int*);
    void GetAllLevelsStarStatus(int*);

    // Inferred (ruling 11; ShellMenu_ctor's view named it SetGameType, but it sets the language and its subtitle
    // and movie-name suffix): no symbol. Declared inline here, defined by ShellMenu_ctor (decision (z3)); ResetShell
    // repeats it.
    inline void SetLanguage(int);
    // Inferred (no symbols): the default custom buttons of the four controllers and the four multiplayer players'
    // default setups ("PLAYER n"); declared inline here, defined by ShellMenu_ctor (decision (z3)).
    inline void InitButtons();
    inline void ResetPlayers();
    inline void ResetPlayer(int);

    // Inferred (ruling 11; name inferred from ShellMenu_buttons): no symbol. Steps m_nextMission/m_nextLevel to the
    // level after the current one (GetNextLevel, GetNextLevelCheat). Declared inline here, defined by ShellMenu_buttons
    // (decision (z3)).
    inline void AdvanceLevel();

    // Inferred (ruling 11; name inferred from ShellMenu_autoload): no symbol. Opens the memory card slot unless it is
    // the open one. The card helpers below (inferred names) are the in-class inlines the card screens share.
    bool IsSlotOpen(int slot) {
        if (slot != m_card->GetPort() && !m_card->OpenSlot(slot))
            return false;
        return true;
    }

    // Inferred (ruling 11; name inferred from ShellMenu_autoload): no symbol.
    int IsFormated(int slot) {
        if (IsSlotOpen(slot))
            return m_card->IsFormated();
        return 0;
    }

    // Inferred (ruling 11; name inferred from ShellMenu_autoload): no symbol.
    bool ArePrefsPresent(int slot) {
        if (IsSlotOpen(slot))
            return m_card->ArePrefsPresent();
        return false;
    }

    // Inferred (ruling 11; name inferred from ShellMenu_autoload): no symbol.
    bool LoadPrefs(int slot) {
        if (!IsSlotOpen(slot))
            return false;
        return LoadPrefsNow();
    }

    // Inferred (ruling 11; name inferred from ShellMenu_savegame): no symbol.
    int FreeMemory(int slot) {
        if (IsSlotOpen(slot))
            return m_card->GetAvailableMemory();
        return 0;
    }

    // Inferred (ruling 11; name inferred from ShellMenu_portcheck): no symbol.
    bool FormatCard(int slot) {
        if (IsSlotOpen(slot))
            return m_card->Format();
        return false;
    }

    // Inferred (ruling 11; name inferred from ShellMenu_corrupt): no symbol.
    bool DeleteGame(int slot, int file) {
        if (IsSlotOpen(slot))
            return m_card->DeleteSaveGame(file);
        return false;
    }

    unsigned char m_currentControllerSetting;   // +0x0000
    unsigned char m_currentDifficulty;
    unsigned char m_value002;
    unsigned char m_value003;
    unsigned int m_currentMission;              // +0x0004
    unsigned int m_currentStage;
    unsigned char m_nextMission;                // +0x000c
    unsigned char m_nextLevel;
    signed char m_objectivesCompleted;          // signed: ShellMenu_levelstats sign-extends it
    unsigned char m_complete;
    unsigned char m_enemyCount;                 // +0x0010
    unsigned char unknown0011[3];
    ShellSecretsInBits m_secrets;               // +0x0014
    ShellMedalsInBits m_medals;                 // +0x0018
    StarLevelsInBits m_stars;                   // +0x001c
    UnlockedLevelsInBits m_unlocked;            // +0x0024
    AudioOptionsView m_audio;                   // +0x0028
    unsigned char unknown002b;
    ShellStatsView m_totalStats;                // +0x002c
    ShellStatsView m_levelStats;                // +0x0120
    ControllerOptionsView m_options;            // +0x0214
    unsigned char m_subtitles : 1;              // +0x0218
    unsigned char m_flag218_40 : 1;
    unsigned char m_flag218_20 : 1;
    unsigned char m_difficultyLocked : 1;
    unsigned char m_flag218_08 : 1;
    unsigned char m_finalMission : 1;
    unsigned char m_flag218_03 : 2;
    unsigned char unknown0219[3];
    int m_language;                             // +0x021c
    char m_buttons[4][13];                      // +0x0220
    unsigned char m_newGameSign;                // +0x0254
    unsigned char unknown0255[3];
    FinishedLevelView m_finished[6][4];         // +0x0258
    unsigned int m_lastShotsFired;              // +0x13f8
    bool m_moviesUnlocked[12];                  // +0x13fc
    bool m_extrasUnlocked[5];                   // +0x1408
    unsigned char unknown140d[3];
    MPSettingsView m_mp;                        // +0x1410
    MPPlayerStatsView m_mpStats[4];             // +0x14cc
    int m_activeWindows[4];                     // +0x18cc
    unsigned long m_crc;                        // +0x18dc: the CRC of the save data before it
    unsigned char m_afterSaved[4];              // +0x18e0
    const char* m_languageSuffix;               // +0x18e4
    int m_languageSubtitleIndex;
    unsigned char m_dataLoaded;                 // +0x18ec
    unsigned char unknown18ed[3];
    IStudio m_studio;                           // +0x18f0
    bool m_shellOn;                             // +0x1908
    unsigned char unknown1909[3];
    CMemoryCard* m_card;                        // +0x190c
    unsigned char m_prefsFile;                  // +0x1910
    unsigned char unknown1911[3];
    unsigned int m_stats[21];                   // +0x1914
    unsigned char unknown1968[44];
    float m_moviePlaytime;                      // +0x1994
    unsigned char m_value1998;
    unsigned char m_value1999;
    unsigned char m_moviePlaying;
    unsigned char m_paused;
    unsigned char unknown199c[6];
    signed char m_value19a2;                    // +0x19a2
    signed char m_value19a3;
    unsigned char m_logLoaded;
    unsigned char m_value19a5;
    unsigned char m_promptsOn;
    unsigned char m_noController;
    unsigned char m_flag6568;                   // +0x19a8
    unsigned char m_flag6569;
    signed char m_journalPage;
    signed char m_journalEntry;
    signed char m_journalSpriteCounts[24];      // +0x19ac
    CUserMessageTable m_messages;               // +0x19c4
    CSprite* m_sprite;                          // +0x19d4
    CFont* m_font;
};

extern CShellMenu g_Shell;

#endif
