// ShellMenu.cpp: CShellMenu, the shell (front-end) menu between levels: the settings, cheats, level and medal state it
// passes to and from the menu screens (the IStudio calls), the saved game and the memory card dialogs, the briefing,
// credits and gallery movies, the level statistics, and starting, updating, drawing and shutting down the shell.
// The functions are in reverse order of their addresses (the file was compiled with deferred inlining).
// CShellMenu and the functions are named by symbols; members, views and the inline helpers are inferred.
#include "game/DwiHashMap.h"
#include "game/_spritepolyvert.h"
#include "game/CDualConfig.h"
#include "game/CShellMenu.h"
#include "game/CDeviceManager.h"
#include "game/Cheats.h"
#include "game/CRenderBin.h"
#include "game/CSprite.h"
#include "game/CSoundSysLock.h"
#include "game/CSoundStream.h"
#include "game/CInputManager.h"
#include "game/LoadElf.h"
#include "game/CFont.h"
#include "game/CColor.h"
#include "game/CUserMessageTable.h"
#include "game/CMemoryCard.h"
#include "game/CScreen.h"
#include "game/CWeapon.h"
#include "game/CPlayerObject.h"
#include "game/CScene.h"
#include "game/IStudio.h"
#include "game/CTexture.h"
#include "game/CConfigFile.h"

extern "C" {
void* memcpy(void*, const void*, unsigned long);
void* memset(void*, int, unsigned long);
char* strcpy(char*, const char*);
char* strncpy(char*, const char*, unsigned long);
char* strstr(const char*, const char*);
int strncmp(const char*, const char*, unsigned long);
int sprintf(char*, const char*, ...);
int rand();
void GXDrawDone();
void VISetBlack(int);
void VIFlush();
void VIWaitForRetrace();
void OSResetSystem(int, unsigned long, int);
void OSSetSoundMode(unsigned long);
unsigned long OSGetSoundMode(void);
}

enum ESoundMode {};
void SoundSetVolumes(float, float);
void SoundSetMode(ESoundMode);
void AEMS_SendEvent(void*);
void DebugMsg(const char*, ...);
void iDebugMsg(const char*, ...);
void* DWI_alloc(const char*, int, int);
void* TLT_LoadFileNormal(const char*, int*, int);
void TLT_CloseFile(void*);
void MohDVDErrorTask(int, int);
float GetGameTime();
void UpdateREAL();
void WaitRenderList();
void WaitScreen();
void SendRenderList();
void LoadShellBigFile();
void LoadShellSoundModules();
void UnloadShellSoundModules();
void UnloadShellBigFile();

/* inferred view: the event PlayShellSound sends */
struct ShellSoundEvent {
    int event;
    int sound;
};

/* inferred view: the current library's sprite table at +140 */
struct LibraryInfoView {
    unsigned char unknown00[140];
    int* sprites;
};

/* inferred views: the objectives' states */
struct ObjectiveView {
    int state;
    unsigned char unknown04[12];
};
struct ObjectiveListView {
    unsigned int m_count;
    ObjectiveView m_objectives[16];
};

extern LibraryInfoView* LibraryInfo;
extern ObjectiveListView theObjectiveList;
extern CInputManager g_inputMgr;
extern CScreenFieldMode g_screen;
extern CScene g_scene;
extern int g_bMPEndLevel;
extern int g_soundStreamRequest;
extern char g_soundStreamFilename[];

CSoundStream* pSoundStream;
bool g_bIsRubberGrenadeCheatEnabled;
bool g_bInMultiplayerMode;
int g_NumPlayers = 1;
static const char* g_ConfigFilename = "debug_REMOVE_FROM_FINAL.INI";
char* emptyString = " ";

/* The CRC-32 of the saved data (the usual table-less CRC model: width, mask, polynomial, initial value, reflection,
   final xor, register). Inferred: only inlined code survives, without symbols. The password check's copy differs in its
   types. */
class CRCModelView {
public:
    CRCModelView() {
        m_width = 32;
        m_poly = 0x04C11DB7;
        m_init = 0xFFFFFFFF;
        m_xorOut = 0xFFFFFFFF;
        m_reflect = 1;
        m_mask = 0xFFFFFFFF;
        m_reg = m_init;
    }
    static unsigned long Reflect(unsigned long v, unsigned long bits) {
        unsigned long t = v;
        for (int i = 0; i < bits; i++) {
            if (t & 1)
                v |= 1 << ((bits - 1) - i);
            else
                v &= ~(1 << ((bits - 1) - i));
            t >>= 1;
        }
        return v;
    }
    void Next(int ch) {
        unsigned long uch = (unsigned long)ch;
        unsigned long topbit = 1 << (m_width - 1);
        if (m_reflect)
            uch = Reflect(uch, 8);
        m_reg ^= uch << (m_width - 8);
        for (int i = 0; i < 8; i++) {
            if (m_reg & topbit)
                m_reg = (m_reg << 1) ^ m_poly;
            else
                m_reg <<= 1;
            m_reg &= m_mask;
        }
    }
    unsigned long Crc() {
        if (m_reflect)
            return m_xorOut ^ Reflect(m_reg, m_width);
        return m_xorOut ^ m_reg;
    }

    unsigned long m_width;
    unsigned long m_mask;
    unsigned long m_poly;
    unsigned long m_init;
    unsigned long m_reflect;
    unsigned long m_xorOut;
    unsigned long m_reg;
};

class CCrcModel {
public:
    CCrcModel(int width, unsigned long poly, unsigned long init, bool reflect, unsigned long xorOut) {
        m_width = width;
        m_poly = poly;
        m_init = init;
        m_xorOut = xorOut;
        m_reflect = reflect;
        m_mask = ((1UL << (width - 1)) - 1) << 1 | 1;
        Reset();
    }
    void Reset() { m_register = m_init; }
    static unsigned long Reflect(unsigned int value, unsigned int bits) {
        unsigned long t = value;
        for (unsigned int i = 0; i < bits; i++) {
            if (t & 1)
                value |= 1UL << ((bits - 1) - i);
            else
                value &= ~(1UL << ((bits - 1) - i));
            t >>= 1;
        }
        return value;
    }
    void Next(unsigned char ch) {
        unsigned long uch = ch;
        unsigned long topBit = 1UL << (m_width - 1);
        if (m_reflect)
            uch = Reflect(uch, 8);
        m_register ^= uch << (m_width - 8);
        for (int i = 0; i < 8; i++) {
            if (m_register & topBit)
                m_register = (m_register << 1) ^ m_poly;
            else
                m_register <<= 1;
            m_register &= m_mask;
        }
    }
    unsigned long Value() {
        if (m_reflect)
            return m_xorOut ^ Reflect(m_register, m_width);
        return m_xorOut ^ m_register;
    }

    int m_width;
    unsigned long m_mask;
    unsigned long m_poly;
    unsigned long m_init;
    unsigned long m_reflect;
    unsigned long m_xorOut;
    unsigned long m_register;
};

bool MemoryCardSlotOkForStartup(CMemoryCard*, int, int, int, int*, bool*, int*, bool*, bool*, bool*, bool*, int*, bool*, bool*);

void SetStarRatingStatus(StarLevelsInBits* stars, unsigned int level, unsigned int rating) {
    switch (level) {
    case 11:
        if (stars->level11 < rating)
            stars->level11 = rating;
        break;
    case 12:
        if (stars->level12 < rating)
            stars->level12 = rating;
        break;
    case 13:
        if (stars->level13 < rating)
            stars->level13 = rating;
        break;
    case 14:
        if (stars->level14 < rating)
            stars->level14 = rating;
        break;
    case 21:
        if (stars->level21 < rating)
            stars->level21 = rating;
        break;
    case 22:
        if (stars->level22 < rating)
            stars->level22 = rating;
        break;
    case 23:
        if (stars->level23 < rating)
            stars->level23 = rating;
        break;
    case 24:
        stars->level24 = 0;
        break;
    case 31:
        if (stars->level31 < rating)
            stars->level31 = rating;
        break;
    case 32:
        if (stars->level32 < rating)
            stars->level32 = rating;
        break;
    case 33:
        if (stars->level33 < rating)
            stars->level33 = rating;
        break;
    case 34:
        stars->level34 = 0;
        break;
    case 41:
        if (stars->level41 < rating)
            stars->level41 = rating;
        break;
    case 42:
        if (stars->level42 < rating)
            stars->level42 = rating;
        break;
    case 43:
        if (stars->level43 < rating)
            stars->level43 = rating;
        break;
    case 44:
        stars->level44 = 0;
        break;
    case 51:
        if (stars->level51 < rating)
            stars->level51 = rating;
        break;
    case 52:
        if (stars->level52 < rating)
            stars->level52 = rating;
        break;
    case 53:
        if (stars->level53 < rating)
            stars->level53 = rating;
        break;
    case 54:
        if (stars->level54 < rating)
            stars->level54 = rating;
        break;
    case 61:
        if (stars->level61 < rating)
            stars->level61 = rating;
        break;
    case 62:
        if (stars->level62 < rating)
            stars->level62 = rating;
        break;
    case 63:
        stars->level63 = 0;
        break;
    case 64:
        stars->level64 = 0;
        break;
    }
}

void CShellMenu::GetAllLevelsStarStatus(int* status) {
    int rating = 0;
    for (int mission = 0; mission < 6; mission++) {
        for (int level = 0; level < 4; level++) {
            switch ((mission + 1) * 10 + (level + 1)) {
            case 11:
                rating = m_stars.level11;
                break;
            case 12:
                rating = m_stars.level12;
                break;
            case 13:
                rating = m_stars.level13;
                break;
            case 14:
                rating = m_stars.level14;
                break;
            case 21:
                rating = m_stars.level21;
                break;
            case 22:
                rating = m_stars.level22;
                break;
            case 23:
                rating = m_stars.level23;
                break;
            case 24:
                rating = 0;
                break;
            case 31:
                rating = m_stars.level31;
                break;
            case 32:
                rating = m_stars.level32;
                break;
            case 33:
                rating = m_stars.level33;
                break;
            case 34:
                rating = 0;
                break;
            case 41:
                rating = m_stars.level41;
                break;
            case 42:
                rating = m_stars.level42;
                break;
            case 43:
                rating = m_stars.level43;
                break;
            case 44:
                rating = 0;
                break;
            case 51:
                rating = m_stars.level51;
                break;
            case 52:
                rating = m_stars.level52;
                break;
            case 53:
                rating = m_stars.level53;
                break;
            case 54:
                rating = m_stars.level54;
                break;
            case 61:
                rating = m_stars.level61;
                break;
            case 62:
                rating = m_stars.level62;
                break;
            case 63:
                rating = 0;
                break;
            case 64:
                rating = 0;
                break;
            }
            status[mission * 4 + level] = rating;
        }
    }
}

void CShellMenu::GetLevelUnlockedStatus(int* status) {
    int unlocked = 0;
    for (int mission = 0; mission < 6; mission++) {
        for (int level = 0; level < 4; level++) {
            switch ((mission + 1) * 10 + (level + 1)) {
            case 11:
                unlocked = m_unlocked.level11;
                break;
            case 12:
                unlocked = m_unlocked.level12;
                break;
            case 13:
                unlocked = m_unlocked.level13;
                break;
            case 14:
                unlocked = m_unlocked.level14;
                break;
            case 21:
                unlocked = m_unlocked.level21;
                break;
            case 22:
                unlocked = m_unlocked.level22;
                break;
            case 23:
                unlocked = m_unlocked.level23;
                break;
            case 24:
                unlocked = 0;
                break;
            case 31:
                unlocked = m_unlocked.level31;
                break;
            case 32:
                unlocked = m_unlocked.level32;
                break;
            case 33:
                unlocked = m_unlocked.level33;
                break;
            case 34:
                unlocked = 0;
                break;
            case 41:
                unlocked = m_unlocked.level41;
                break;
            case 42:
                unlocked = m_unlocked.level42;
                break;
            case 43:
                unlocked = m_unlocked.level43;
                break;
            case 44:
                unlocked = 0;
                break;
            case 51:
                unlocked = m_unlocked.level51;
                break;
            case 52:
                unlocked = m_unlocked.level52;
                break;
            case 53:
                unlocked = m_unlocked.level53;
                break;
            case 54:
                unlocked = m_unlocked.level54;
                break;
            case 61:
                unlocked = m_unlocked.level61;
                break;
            case 62:
                unlocked = m_unlocked.level62;
                break;
            case 63:
                unlocked = 0;
                break;
            case 64:
                unlocked = 0;
                break;
            }
            status[mission * 4 + level] = unlocked;
        }
    }
}

// Declared inline in CShellMenu.h.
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

inline void CShellMenu::InitButtons() {
    for (int i = 0; i < 4; i++)
        g_ControllerConfig.GetDefaultCustomControllerValues(m_buttons[i]);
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

CShellMenu::~CShellMenu() {
    if (m_card) {
        delete m_card;
        m_card = 0;
    }
}

static inline const char* StartScreen(char* name) {
    switch (LoadElf::Get()->m_state) {
    case 0:
    default:
        return "data/start.gsh";
    case 2:
        return "data/victory.gsh";
    case 1:
    case 3:
        return "data/return.gsh";
    case 4: {
        int stage = LoadElf::Get()->m_stage;
        sprintf(name, "data/vict%d_%d.gsh", LoadElf::Get()->m_mission, stage);
        return name;
    }
    }
}

static inline const char* StartFile(char* name) { return StartScreen(name); }

static inline bool IsZero(int d) { return d == 0; }

static inline void BootPolys(CSprite* sprite);
/* inferred inline helper (its array lies below the start screen's in the frame); the result is not used */
static inline void ReadUnlockedLevels(CShellMenu* menu) {
    int unlocked[24];
    memset(unlocked, 0, sizeof(unlocked));
    menu->GetLevelUnlockedStatus(unlocked);
}


void CShellMenu::ShellInit(unsigned long time) {
    char name[28];
    const char* file;
    CSprite* sprite;
    file = StartFile(name);
    sprite = new CSprite(file, (CSprite::ESpriteLoadType)1, (ERenderPriority)52);
    BootPolys(sprite);
    delete sprite;
    m_value19a2 = -1;
    m_value19a3 = -1;
    m_logLoaded = 0;
    m_card = new CMemoryCard;
    g_soundStreamFilename[0] = 0;
    CConfigFile config(g_ConfigFilename);
    if (config.SetSection("shell menu")) {
        config.GetString("filename", g_soundStreamFilename, 256);
        m_promptsOn = config.GetBool("bPromptsOn", true);
    } else {
        strcpy(g_soundStreamFilename, "data\\shell\\Shell1.asf");
    }
    LoadShellBigFile();
    m_studio.ISirenStartup(50, 8, 30, 200, 16);
    unsigned long screen = 0;
    if (m_dataLoaded) {
        m_messages.Load("data\\chars.bum", "data\\binum.bum");
        if (!m_mp.multiplayer) {
            screen = m_complete ? 14 : 15;
            if (m_complete) {
                unsigned char last[7];
                last[0] = 0;
                last[1] = 4;
                last[2] = 3;
                last[3] = 3;
                last[4] = 3;
                last[5] = 4;
                last[6] = 2;
                screen = IsZero(last[m_currentMission] - m_currentStage) ? 35 : 14;
                if (m_currentMission == 6 && m_currentStage == 1) {
                    screen = 15;
                    SetStarRatingStatus(&m_stars, m_currentMission * 10 + m_currentStage, 3);
                }
            }
        } else {
            screen = 42;
            MoveStatsIntoProperAreaForIstudio();
        }
    }
    LoadShellSoundModules();
    m_card->Initialize();
    if (!m_dataLoaded) {
        m_messages.Load("data\\chars.bum", "data\\binum.bum");
        MemoryCardBootUpCheck();
        if (!MemoryCardAutoLoad(0))
            MemoryCardAutoLoad(1);
    }
    m_studio.iSirenLoadScreen(0, screen);
    m_studio.iSirenUpdate(time);
    m_studio.iSirenActivateScreen(0, screen);
    sprite = new CSprite("unplugged.gsh", (CSprite::ESpriteLoadType)2, (ERenderPriority)102);
    m_sprite = sprite;
    const char* fontData = (const char*)TLT_LoadFileNormal("data/objFont.gfn", 0, 0);
    m_font = new CFont(fontData, (ERenderPriority)111);
    m_font->SetColor(CColor(63, 63, 63, 128));
    m_font->SetScale(1.0f, 1.0f);
    m_font->SetDepth(g_screen.GetDepthBufferMax());
    ReadUnlockedLevels(this);
    if (m_dataLoaded && m_complete)
        GetNextLevel();
    g_ControllerConfig.m_texts = &m_messages;
    g_ControllerConfig.Init();
    m_mp.multiplayer = 0;
    if (!m_dataLoaded) {
        m_mp.handicaps[0] = 100;
        m_mp.handicaps[1] = 100;
        m_mp.handicaps[2] = 100;
        m_mp.handicaps[3] = 100;
    }
    memset(m_mpStats, 0, sizeof(m_mpStats));
    m_mpStats[0].lastShooter = -1;
    m_mpStats[1].lastShooter = -1;
    m_mpStats[2].lastShooter = -1;
    m_mpStats[3].lastShooter = -1;
}

void CShellMenu::SetMoviePlaytime() {
    m_moviePlaytime = 30.0f + GetGameTime();
}

// The string of a function the linker removed (see ShellMenuBlockStrings at the end of the file).
void ShellMenuBlockItem(const void*);
#pragma exceptions off
void ShellMenuBlockStrings2() {
    ShellMenuBlockItem("It's been 30 seconds, play the movie.\012");
}
#pragma exceptions reset

void CShellMenu::ShellUpdate(unsigned long time) {
    m_noController = false;
    if (m_shellOn) {
        m_studio.iSirenUpdate(time);
        if (g_ControllerConfig.m_active)
            g_ControllerConfig.RunNewConfigRendererer();
    }
    if (g_soundStreamRequest != -1) {
        SSndStreamStatus status;
        SSndStrmRequestStatus request;
        {
            CSoundSysLock lock;
            pSoundStream->GetStatus(status);
            pSoundStream->GetRequestStatus(g_soundStreamRequest, request);
        }
        if (request.m_state == 3)
            g_soundStreamRequest = pSoundStream->QueueFile(g_soundStreamFilename, 50, 0);
    }
    if (m_noController && !m_paused) {
        CScreen* screen = CScreen::GetCurrent();
        screen->GetWidth(); /* the original makes this call and drops the result */
        m_font->DrawTextCentered((float)screen->GetHeight() / 2.0f, "No Controller Inserted\n");
        float bottom;
        float right;
        float halfHeight;
        float halfWidth;
        float top;
        float left;
        float x = screen->GetWidth() / 2;
        float y = screen->GetHeight() / 2;
        halfHeight = 0.5f * m_sprite->m_texture.m_height;
        halfWidth = 0.5f * m_sprite->m_texture.m_width;
        left = x - halfWidth;
        top = y - halfHeight;
        right = x + halfWidth;
        bottom = y + halfHeight;
        static _spritepolyvert verts[4] = {
            { 0.0f, 0.0f, left, top, 0.0f, 0x80808080 },
            { 1.0f, 0.0f, right, top, 0.0f, 0x80808080 },
            { 1.0f, 1.0f, right, bottom, 0.0f, 0x80808080 },
            { 0.0f, 1.0f, left, bottom, 0.0f, 0x80808080 },
        };
        m_sprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
    }
}

void CShellMenu::ShellDraw(unsigned long time) {
    if (m_shellOn)
        m_studio.iSirenDrawProcessFnc(time);
}

bool CShellMenu::bIsShellOn() {
    return m_shellOn;
}

void CShellMenu::TurnShellOff() {
    FadeTheVolume(0);
    m_flag6569 = true;
    if (pSoundStream) {
        pSoundStream->PurgeQueue();
        g_soundStreamRequest = -1;
        delete pSoundStream;
        pSoundStream = 0;
    }
    m_shellOn = false;
}

void CShellMenu::TurnShellOn() {
    m_shellOn = true;
    pSoundStream = new CSoundStream(1, 50);
    if (g_soundStreamFilename[0]) {
        g_soundStreamRequest = pSoundStream->QueueFile(g_soundStreamFilename, 50, 0);
        CSoundSysLock lock;
        pSoundStream->SetVolume(127.0f * (m_audio.Get(1) - 1) / 6.0f);
    }
    float first = (m_audio.Get(0) - 1) / 6.0f;
    float second = (m_audio.Get(1) - 1) / 6.0f;
    SoundSetVolumes(first, second);
}

void CShellMenu::ShutdownShell() {
    delete m_font;
    delete m_sprite;
    UnloadShellSoundModules();
    m_studio.iSirenShutDown();
    delete m_card;
    m_card = 0;
    m_messages.Unload();
    UnloadShellBigFile();
}

void CShellMenu::Set_currentControllerSetting(unsigned char setting) {
    m_currentControllerSetting = setting;
}

void CShellMenu::Set_currentDifficulty(unsigned char difficulty) {
    m_currentDifficulty = difficulty;
    if (m_difficultyLocked)
        return;
    if (m_currentDifficulty == 1)
        m_options.Set(1, true);
    else
        m_options.Set(1, false);
    if (m_flag6568)
        m_difficultyLocked = 1;
}

void CShellMenu::Set_currentMission(unsigned int mission) {
    m_currentMission = mission;
}

void CShellMenu::Set_currentStage(unsigned int stage) {
    m_currentStage = stage;
}

unsigned char CShellMenu::Get_currentControllerSetting() {
    return m_currentControllerSetting;
}

unsigned char CShellMenu::Get_currentDifficulty() {
    return m_currentDifficulty;
}

unsigned int CShellMenu::Get_currentMission() {
    return m_currentMission;
}

unsigned int CShellMenu::Get_currentStage() {
    return m_currentStage;
}

void CShellMenu::GetMedalStatus(int* status) {
    int value = 0;
    int i;

    for (i = 0; i < 9; i++) {
        int number = i + 1;
        switch (number) {
        case 1:
            value = m_medals.m_medal1;
            break;
        case 2:
            value = m_medals.m_medal2;
            break;
        case 3:
            value = m_medals.m_medal3;
            break;
        case 4:
            value = m_medals.m_medal4;
            break;
        case 5:
            value = m_medals.m_medal5;
            break;
        case 6:
            value = m_medals.m_medal6;
            break;
        case 7:
            value = m_medals.m_medal7;
            break;
        case 8:
            value = m_medals.m_medal8;
            break;
        case 9:
            value = m_medals.m_medal9;
            break;
        case 10:
            value = m_medals.m_medal10;
            break;
        default:
            break;
        }
        int* out = &status[i];
        *out = value;
    }
}

void CShellMenu::SetIndividualSecretsStatus(int secret, int status) {
    switch (secret) {
        case 1:
            m_secrets.m_secret1 = status;
            break;
        case 2:
            m_secrets.m_secret2 = status;
            break;
        case 3:
            m_secrets.m_secret3 = status;
            break;
        case 4:
            m_secrets.m_secret4 = status;
            break;
        case 5:
            m_secrets.m_secret5 = status;
            break;
        case 6:
            m_secrets.m_secret6 = status;
            break;
        case 7:
            m_secrets.m_secret7 = status;
            break;
        case 8:
            m_secrets.m_secret8 = status;
            break;
        case 9:
            m_secrets.m_secret9 = status;
            break;
        case 10:
            m_secrets.m_secret10 = status;
            break;
    }
}

void CShellMenu::GetSecretsStatus(int* status) {
    int i;
    int value = 0;

    for (i = 0; i < 10; i++) {
        int number = i + 1;
        switch (number) {
        case 1:
            value = m_secrets.m_secret1;
            break;
        case 2:
            value = m_secrets.m_secret2;
            break;
        case 3:
            value = m_secrets.m_secret3;
            break;
        case 4:
            value = m_secrets.m_secret4;
            break;
        case 5:
            value = m_secrets.m_secret5;
            break;
        case 6:
            value = m_secrets.m_secret6;
            break;
        case 7:
            value = m_secrets.m_secret7;
            break;
        case 8:
            value = m_secrets.m_secret8;
            break;
        case 9:
            value = m_secrets.m_secret9;
            break;
        case 10:
            value = m_secrets.m_secret10;
            break;
        default:
            break;
        }
        int* out = &status[i];
        *out = value;
    }
}

void CShellMenu::ResetCurrentLevelStats() {
    unsigned int i;

    m_levelStats.m_accuracy = 0.0f;
    m_levelStats.m_enemiesKilled = 0;
    m_levelStats.m_evaluation = 0;
    m_levelStats.m_hits = 0;
    m_levelStats.m_hitsTaken = 0;
    m_levelStats.m_stat0c = 0;
    m_levelStats.m_rating = 0;
    m_levelStats.m_weapon = 0;
    m_levelStats.m_shotLocations[0] = 0;
    m_levelStats.m_shotLocations[3] = 0;
    m_levelStats.m_shotLocations[6] = 0;
    m_levelStats.m_shotLocations[4] = 0;
    m_levelStats.m_shotLocations[1] = 0;
    m_levelStats.m_shotLocations[5] = 0;
    m_levelStats.m_shotLocations[2] = 0;
    for (i = 0; i < 45; i++)
        m_levelStats.m_weaponKills[i] = 0;
    m_levelStats.m_shotsFired = 0;
    m_levelStats.m_levelTimer = 0;
    m_levelStats.m_stat34 = 0;
    m_objectivesCompleted = 0;
}

void CShellMenu::Set_shotsFired(unsigned int count, bool) {
    if (m_levelStats.m_shotsFired < 9999999)
        m_levelStats.m_shotsFired += count;
}

void CShellMenu::Set_hits(unsigned int count, bool) {
    if (m_levelStats.m_hits < 9999999)
        m_levelStats.m_hits += count;
}

void CShellMenu::Set_hitsTaken(unsigned int count, bool) {
    if (m_levelStats.m_hitsTaken < 9999999)
        m_levelStats.m_hitsTaken += count;
}

void CShellMenu::Set_enemiesKilled(unsigned int count, bool) {
    CPlayerObject* player;

    if (m_levelStats.m_enemiesKilled < 9999999)
        m_levelStats.m_enemiesKilled += count;
    player = g_scene.GetPlayer(0);
    if (player->GetCurrentWeapon()) {
        int type = player->GetCurrentWeapon()->m_type;
        if (m_levelStats.m_weaponKills[type] < 9999999)
            m_levelStats.m_weaponKills[type] += count;
    }
}

void CShellMenu::Set_shotLocation(unsigned int count, EShotLocations location, bool) {
    if (m_levelStats.m_shotLocations[location] < 9999999)
        m_levelStats.m_shotLocations[location] += count;
}

void CShellMenu::ResetMPPlayersStats() {
    memset(m_mpStats, 0, sizeof(m_mpStats));
    m_mpStats[0].lastShooter = -1;
    m_mpStats[1].lastShooter = -1;
    m_mpStats[2].lastShooter = -1;
    m_mpStats[3].lastShooter = -1;
}

void CShellMenu::Add_MPShotFired(int player, int count) {
    if (g_bMPEndLevel)
        return;
    m_mpStats[player].shotsFired += count;
    if (m_mpStats[player].shotsFired >= 9999999)
        m_mpStats[player].shotsFired = 9999999;
}

void CShellMenu::Add_MPShotLocation(int shooter, int target, int count, EShotLocations location) {
    if (g_bMPEndLevel)
        return;
    m_mpStats[shooter].hitLocations[location] += count;
    if (m_mpStats[shooter].hitLocations[location] >= 9999999)
        m_mpStats[shooter].hitLocations[location] = 9999999;
    m_mpStats[target].lastShooter = shooter;
}

static inline void AddStat(int& value) {
    value++;
    if (value >= 9999999)
        value = 9999999;
}

inline void iDebugMsg(const char*, ...) {
}

void CShellMenu::Add_MPPlayerKilled(int killer, int victim) {
    int total;
    int team;
    int controller;
    int type;
    if (g_bMPEndLevel)
        return;
    type = g_scene.GetPlayer(killer)->GetCurrentWeapon()->m_type;
    if (m_mpStats[killer].weaponKills[type] < 9999999)
        m_mpStats[killer].weaponKills[type]++;
    controller = g_scene.GetPlayer(victim)->m_controller;
    m_mpStats[killer].victims[controller]++;
    if (m_mpStats[killer].victims[controller] >= 9999999)
        m_mpStats[killer].victims[controller] = 9999999;
    AddStat(m_mpStats[victim].deaths);
    team = g_scene.GetPlayer(killer)->GetTeam();
    if (team == g_scene.GetPlayer(victim)->GetTeam()) {
        AddStat(m_mpStats[killer].teamKills);
    } else {
        AddStat(m_mpStats[killer].kills);
    }
    m_mpStats[killer].score = m_mpStats[killer].kills - m_mpStats[killer].teamKills;
    total = 0;
    for (int i = 0; i < m_mp.activeWindowCount; i++) {
        if (team == g_scene.GetPlayer(i)->GetTeam())
            total += m_mpStats[i].score;
    }
    for (int i = 0; i < m_mp.activeWindowCount; i++) {
        if (team == g_scene.GetPlayer(i)->GetTeam())
            m_mpStats[i].teamScore = total;
    }
    if (m_mp.useScoreLimit && m_mp.scoreLimit <= total)
        g_bMPEndLevel = 1;
    int best = -32767;
    for (int i = 0; i < m_mp.activeWindowCount; i++) {
        if (m_mpStats[i].teamScore > best)
            best = m_mpStats[i].teamScore;
    }
    for (int i = 0; i < m_mp.activeWindowCount; i++) {
        if (m_mpStats[i].teamScore == best)
            m_mpStats[i].winner = true;
        else
            m_mpStats[i].winner = false;
    }
}

int CShellMenu::Get_MPPlayerScore(int player) {
    return m_mpStats[player].score;
}

MPPlayerStatsView* CShellMenu::GetMPPlayerStats(int player) {
    return &m_mpStats[player];
}

void CShellMenu::SetPlayersFinishedLevelSuccessfully(int mission, int level) {
    mission--;
    level--;
    m_finished[mission][level].successful = true;
}

void CShellMenu::SetPlayersFinishedLevelHealth(int mission, int level, float health) {
    mission--;
    level--;
    m_finished[mission][level].health = health;
}

void CShellMenu::SetPlayersFinishedLevelAmmo(int mission, int level, EWeaponTypes weapon, unsigned int ammo) {
    mission--;
    level--;
    m_finished[mission][level].ammo[weapon] = ammo;
}

float CShellMenu::GetPlayersFinishedLevelHealth(int mission, int level) {
    mission--;
    level--;
    return m_finished[mission][level].health;
}

unsigned int CShellMenu::GetPlayersFinishedLevelAmmo(int mission, int level, EWeaponTypes weapon) {
    mission--;
    level--;
    return m_finished[mission][level].ammo[weapon];
}

bool CShellMenu::ShouldIUsePlayersFinishedLevelData(int mission, int level) {
    if (level > 1 && mission < 7) {
        mission--;
        level -= 2;
        return m_finished[mission][level].successful;
    }
    return false;
}

void CShellMenu::ResetLevelTimer() {
    m_levelStats.m_levelTimer = 0;
}

void CShellMenu::UpdateLevelTimer(CPlayerObject* player, unsigned int elapsed) {
    if (!player->m_weaponHidden)
        m_levelStats.m_levelTimer += elapsed;
}

void CShellMenu::CalculateLevelStats() {
    if (m_levelStats.m_shotsFired != 0)
        m_levelStats.m_accuracy = 100.0f * ((float)m_levelStats.m_hits / (float)m_levelStats.m_shotsFired);
    else
        m_levelStats.m_accuracy = 0.0f;
    unsigned int i = 0;
    unsigned int most = 0;
    int weapon = 0;
    for (; i < 45; i++) {
        iDebugMsg("Current hit stats for Weapon[ %d ] = %d \n", i, m_levelStats.m_weaponKills[i]);
        if (m_levelStats.m_weaponKills[i] > most) {
            most = m_levelStats.m_weaponKills[i];
            weapon = i;
        }
    }
    m_levelStats.m_weapon = weapon;
    most = 0;
    weapon = 0;
    for (int j = 0; j < 7; j++) {
        if (m_levelStats.m_shotLocations[j] > most) {
            most = m_levelStats.m_shotLocations[j];
            weapon = j;
        }
    }
    m_levelStats.m_evaluation = weapon * 5 + rand() % 5;
    unsigned int halfMinutes = m_levelStats.m_levelTimer / 30;
    m_levelStats.m_stat34 = halfMinutes / 2 + halfMinutes % 2;
}

unsigned int* CShellMenu::GetLevelStats() {
    int completed = 0;
    for (unsigned int objective = 0; objective < theObjectiveList.m_count; objective++) {
        if (theObjectiveList.m_objectives[objective].state == 1)
            completed++;
    }
    if (m_currentMission != 7) {
        int enemies = m_enemyCount ? m_enemyCount : 1;
        float percent = (float)m_levelStats.m_enemiesKilled / enemies;
        percent *= 100.0f;
        if (percent < 0.0f)
            percent = 0.0f;
        if (100.0f < percent)
            percent = 100.0f;
        int mission = m_currentMission - 1;
        int stage = m_currentStage - 1;
        float health = m_finished[mission][stage].health;
        if (percent >= 95.0f && health >= 75.0f)
            m_levelStats.m_rating = 3;
        else if (percent >= 95.0f)
            m_levelStats.m_rating = 2;
        else
            m_levelStats.m_rating = 1;
        SetStarRatingStatus(&m_stars, m_currentStage + m_currentMission * 10, m_levelStats.m_rating);
    }
    m_stats[0] = m_currentStage + m_currentMission * 10;
    m_stats[1] = m_levelStats.m_rating;
    m_stats[2] = m_objectivesCompleted;
    m_stats[3] = m_levelStats.m_shotsFired;
    m_stats[4] = m_levelStats.m_hits;
    m_stats[5] = m_levelStats.m_accuracy;
    m_stats[6] = m_levelStats.m_weapon;
    m_stats[7] = m_levelStats.m_hitsTaken;
    m_stats[8] = m_levelStats.m_stat0c;
    m_stats[9] = m_levelStats.m_enemiesKilled;
    m_stats[10] = 0;
    m_stats[11] = m_levelStats.m_shotLocations[0];
    m_stats[12] = m_levelStats.m_shotLocations[3];
    m_stats[13] = m_levelStats.m_shotLocations[6];
    m_stats[14] = m_levelStats.m_shotLocations[4];
    m_stats[15] = m_levelStats.m_shotLocations[1];
    m_stats[16] = m_levelStats.m_shotLocations[5];
    m_stats[17] = m_levelStats.m_shotLocations[2];
    m_stats[18] = m_levelStats.m_evaluation;
    unsigned int halfMinutes = m_levelStats.m_levelTimer / 30;
    m_stats[19] = halfMinutes / 2 + halfMinutes % 2;
    bool unlocked = false;
    bool movie = CheckIfMovieAndMedalNeedsToBeUnlocked();
    bool special = CheckIfSpecialMedalsNeedToBeUnlocked();
    if (movie || special)
        unlocked = true;
    m_stats[20] = unlocked;
    for (unsigned int i = 0; i < 21; i++) {
        if (i != 2 && i != 10 && i != 20 && m_stats[i] > 9999999)
            m_stats[i] = 9999999;
    }
    if (m_totalStats.m_shotsFired < 9999999)
        m_totalStats.m_shotsFired += m_levelStats.m_shotsFired;
    if (m_totalStats.m_hits < 9999999)
        m_totalStats.m_hits += m_levelStats.m_hits;
    if (m_totalStats.m_hitsTaken < 9999999)
        m_totalStats.m_hitsTaken += m_levelStats.m_hitsTaken;
    if (m_totalStats.m_stat0c < 9999999)
        m_totalStats.m_stat0c += m_levelStats.m_stat0c;
    if (m_totalStats.m_enemiesKilled < 9999999)
        m_totalStats.m_enemiesKilled += m_levelStats.m_enemiesKilled;
    if (m_totalStats.m_shotLocations[0] < 9999999)
        m_totalStats.m_shotLocations[0] += m_levelStats.m_shotLocations[0];
    if (m_totalStats.m_shotLocations[3] < 9999999)
        m_totalStats.m_shotLocations[3] += m_levelStats.m_shotLocations[3];
    if (m_totalStats.m_shotLocations[6] < 9999999)
        m_totalStats.m_shotLocations[6] += m_levelStats.m_shotLocations[6];
    if (m_totalStats.m_shotLocations[4] < 9999999)
        m_totalStats.m_shotLocations[4] += m_levelStats.m_shotLocations[4];
    if (m_totalStats.m_shotLocations[1] < 9999999)
        m_totalStats.m_shotLocations[1] += m_levelStats.m_shotLocations[1];
    if (m_totalStats.m_shotLocations[5] < 9999999)
        m_totalStats.m_shotLocations[5] += m_levelStats.m_shotLocations[5];
    if (m_totalStats.m_shotLocations[2] < 9999999)
        m_totalStats.m_shotLocations[2] += m_levelStats.m_shotLocations[2];
    for (unsigned int i = 0; i < 45; i++)
        m_totalStats.m_weaponKills[i] += m_levelStats.m_weaponKills[i];
    return m_stats;
}

unsigned int* CShellMenu::GetCumulativeStats() {
    if (m_totalStats.m_shotsFired != 0)
        m_totalStats.m_accuracy = 100.0f * ((float)m_totalStats.m_hits / (float)m_totalStats.m_shotsFired);
    else
        m_totalStats.m_accuracy = 0.0f;
    m_totalStats.m_rating = m_totalStats.m_rating / 17.0f;
    unsigned int i = 0;
    unsigned int most = 0;
    int weapon = 0;
    for (; i < 45; i++) {
        if (m_totalStats.m_weaponKills[i] > most) {
            most = m_totalStats.m_weaponKills[i];
            weapon = i;
        }
    }
    m_totalStats.m_weapon = weapon;
    if (m_lastShotsFired < m_totalStats.m_shotsFired) {
        most = 0;
        weapon = 0;
        for (int j = 0; j < 7; j++) {
            if (m_totalStats.m_shotLocations[j] > most) {
                most = m_totalStats.m_shotLocations[j];
                weapon = j;
            }
        }
        m_totalStats.m_evaluation = weapon * 5 + rand() % 5;
    }
    m_lastShotsFired = m_totalStats.m_shotsFired;
    m_stats[0] = m_totalStats.m_shotsFired;
    m_stats[1] = m_totalStats.m_hits;
    m_stats[2] = m_totalStats.m_accuracy;
    m_stats[3] = m_totalStats.m_weapon;
    m_stats[4] = m_totalStats.m_hitsTaken;
    m_stats[5] = m_totalStats.m_stat0c;
    m_stats[6] = m_totalStats.m_enemiesKilled;
    m_stats[8] = m_totalStats.m_shotLocations[0];
    m_stats[9] = m_totalStats.m_shotLocations[3];
    m_stats[10] = m_totalStats.m_shotLocations[6];
    m_stats[11] = m_totalStats.m_shotLocations[4];
    m_stats[12] = m_totalStats.m_shotLocations[1];
    m_stats[13] = m_totalStats.m_shotLocations[5];
    m_stats[14] = m_totalStats.m_shotLocations[2];
    m_stats[15] = m_totalStats.m_evaluation;
    for (int k = 0; k < 16; k++) {
        if (m_stats[k] > 9999999)
            m_stats[k] = 9999999;
    }
    return m_stats;
}

char* CShellMenu::GetEvalMessage() {
    unsigned int most = 0;
    int eval = 0;
    for (int i = 0; i < 7; i++) {
        if (m_levelStats.m_shotLocations[i] > most) {
            most = m_levelStats.m_shotLocations[i];
            eval = i;
        }
    }
    m_levelStats.m_evaluation = eval * 5 + rand() % 5;
    if (!m_levelStats.m_shotsFired)
        return emptyString;
    return m_messages.GetMessage(m_levelStats.m_evaluation + 372);
}

char* CShellMenu::GetWeaponMessage() {
    int i = 0;
    unsigned int most = 0;
    unsigned int weapon = -1;
    for (; i < 45; i++) {
        if (m_levelStats.m_weaponKills[i] > most) {
            most = m_levelStats.m_weaponKills[i];
            weapon = i;
        }
    }
    if (!m_levelStats.m_shotsFired || weapon == -1)
        return emptyString;
    m_levelStats.m_weapon = weapon;
    return m_messages.GetMessage(m_levelStats.m_weapon + 407);
}

char* CShellMenu::GetEvalMessageForTotalStats() {
    bool empty;
    if (m_totalStats.m_shotLocations[0])
        empty = false;
    else if (m_totalStats.m_shotLocations[3])
        empty = false;
    else if (m_totalStats.m_shotLocations[6])
        empty = false;
    else if (m_totalStats.m_shotLocations[4])
        empty = false;
    else if (m_totalStats.m_shotLocations[1])
        empty = false;
    else if (m_totalStats.m_shotLocations[5])
        empty = false;
    else if (m_totalStats.m_shotLocations[2])
        empty = false;
    else
        empty = true;
    if (empty)
        return emptyString;
    return m_messages.GetMessage(m_totalStats.m_evaluation + 372);
}

char* CShellMenu::GetWeaponMessageForTotalStats() {
    int i = 0;
    unsigned int most = 0;
    unsigned int weapon = -1;
    for (; i < 45; i++) {
        if (m_totalStats.m_weaponKills[i] > most) {
            most = m_totalStats.m_weaponKills[i];
            weapon = i;
        }
    }
    if (!m_totalStats.m_shotsFired || weapon == -1)
        return emptyString;
    m_totalStats.m_weapon = weapon;
    return m_messages.GetMessage(m_totalStats.m_weapon + 407);
}

bool CShellMenu::MemoryCardQueryPort(int port) {
    return m_card->OpenSlot(port);
}

int CShellMenu::MemoryCardIsFormated(int port) {
    if (!IsSlotOpen(port))
        return 0;
    return m_card->IsFormated();
}

bool CShellMenu::MemoryCardFormat(int port) {
    if (!IsSlotOpen(port))
        return false;
    return m_card->Format();
}

bool CShellMenu::MemoryCardArePrefsPresent(int port) {
    if (!IsSlotOpen(port))
        return false;
    return m_card->ArePrefsPresent();
}

void CShellMenu::MemoryCardRewindSaveGameList(int port) {
    if (IsSlotOpen(port))
        m_card->RewindSaveGameList();
}

int CShellMenu::MemoryCardGetNextSaveGame(int port, unsigned int* a, unsigned int* b, char* name) {
    if (!IsSlotOpen(port))
        return 0;
    return m_card->GetNextSaveGame(a, b, name);
}

bool CShellMenu::MemoryCardDeleteSaveGame(int port, unsigned int save) {
    if (!IsSlotOpen(port))
        return false;
    return m_card->DeleteSaveGame(save);
}

unsigned long CShellMenu::DataCRC(unsigned char* data, unsigned long size) const {
    CRCModelView* crc = new CRCModelView;
    if (!data) {
        data = (unsigned char*)this;
        size = (unsigned char*)&m_crc - (unsigned char*)this;
    }
    for (; size; size--) {
        crc->Next(*data);
        data++;
    }
    unsigned long value = crc->Crc();
    delete crc;
    return value;
}

// Inferred (no symbol): declared inline in CShellMenu.h; its library calls are declared here.
inline bool CShellMenu::SavePrefsFile(int slot) {
    struct {
        unsigned char file;
        char tag[11];
    } prefs;
    if (!IsSlotOpen(slot))
        return false;
    if (!m_card->ArePrefsPresent())
        m_card->CreatePrefs();
    prefs.file = m_prefsFile;
    strncpy(prefs.tag, "Frontline", 9);
    return m_card->SavePrefs((unsigned char*)&prefs, 12);
}

int CShellMenu::MemoryCardSaveGame(int slot, int file, char* name) {
    if (!IsSlotOpen(slot))
        return 0;
    if (m_card->IsSaveGamePresent(file) && !m_card->DeleteSaveGame(file)) {
        if (m_card->IsFormated() == 3) {
            DebugMsg("Detected Erase Error!\n");
            return -1;
        }
        return 0;
    }
    m_crc = DataCRC(0, 0);
    unsigned int created;
    if (!m_card->CreateNewSaveGame(&created, name)) {
        if (m_card->IsFormated() == 3) {
            DebugMsg("Detected Program Error!\n");
            return -1;
        }
        return 0;
    }
    if (!m_card->Open(created, true))
        return 0;
    if (!m_card->Write((unsigned char*)this, (unsigned char*)&m_afterSaved - (unsigned char*)this)) {
        m_card->Close();
        return 0;
    }
    if (!m_card->Close())
        return 0;
    m_prefsFile = created;
    if (!m_card->ArePrefsPresent()) {
        int size = m_card->GetSaveGameOverheadSize(false);
        if (FreeMemory(slot) < size)
            return 1;
        return SavePrefsFile(slot);
    }
    return SavePrefsFile(slot);
}

bool CShellMenu::MemoryCardIs8KSectorSize(int port) {
    return m_card->Is8KCard(port);
}

bool CShellMenu::MemoryCardIsEncodingCorrect(int port) {
    return m_card->IsEncodingCorrect(port);
}

int CShellMenu::MemoryCardGetMaxBlocks(int port) {
    return m_card->GetMaxBlocksOnCard(port);
}

bool CShellMenu::MemoryCardIsAnyObjectInSlot(int port) {
    return m_card->IsAnyDeviceInPort(port);
}

int CShellMenu::MemoryCardNumFilesFree(int port) {
    return m_card->GetFilesFree(port);
}

void CShellMenu::MemoryCardGetCorruptFileName(char* name, int) {
    strcpy(name, m_card->m_name);
}

int CShellMenu::MemoryCardLoadGame(int slot, unsigned int file) {
    CShellMenu* const self = this;
    if (!IsSlotOpen(slot))
        return 0;
    if (!m_card->Open(file, false))
        return 0;
    int size = (char*)m_afterSaved - (char*)self;
    int crcOffset = (char*)&m_crc - (char*)self;
    unsigned char* data = new unsigned char[size];
    if (!m_card->Read(data, size)) {
        m_card->Close();
        delete[] data;
        return 0;
    }
    if (!m_card->Close()) {
        delete[] data;
        return 0;
    }
    SetLanguage(1);
    m_languageSuffix = "";
    unsigned long crc = 0;
    memcpy(&crc, data + crcOffset, sizeof(crc));
    if (CheckDataCRC(data, size - 4, crc)) {
        unsigned char soundMode = ((unsigned char*)m_audio.m_settings)[2];
        memcpy(self, data, size);
        if (((unsigned char*)m_audio.m_settings)[2] == 2 || soundMode == 2)
            ((unsigned char*)m_audio.m_settings)[2] = soundMode;
        delete[] data;
        ResetAudio();
        return 1;
    }
    DebugMsg("CRC check on load game failed: %x\n", crc);
    delete[] data;
    return -1;
}

// Inferred (no symbol): declared inline in CShellMenu.h; its library calls are declared here.
inline bool CShellMenu::LoadPrefsNow() {
    struct {
        unsigned char file;
        char tag[11];
    } prefs;
    if (!m_card->LoadPrefs((unsigned char*)&prefs, 12)) {
        DebugMsg("m_MemoryCard->LoadPrefs() return false\n");
        return false;
    }
    if (strncmp(prefs.tag, "Frontline", 9) != 0) {
        DebugMsg("Prefs file is corrupted since I can't find the frontline signature\n");
        return false;
    }
    m_prefsFile = prefs.file;
    return true;
}

bool CShellMenu::MemoryCardAutoLoad(int slot) {
    if (!IsSlotOpen(slot))
        return false;
    if (!IsFormated(slot))
        return false;
    if (ArePrefsPresent(slot)) {
        if (!LoadPrefs(slot)) {
            char message[128];
            char name[128];
            char letter = 'A';
            sprintf(name, "%sprefs", "MOHFL");
            if (slot == 1)
                letter = 'B';
            sprintf(message, m_messages.GetMessage(829), letter);
            CorruptFileDialog(message, letter, name, slot, false, 0, 0, 0);
            return false;
        }
    } else {
        return false;
    }
    DebugMsg("Memory Card Prefs point to slot %d for auto-load\n", m_prefsFile);
    if (!m_card->IsSaveGamePresent(m_prefsFile)) {
        DebugMsg("Memory Card Prefs auto-load game is not present!\n");
        return false;
    }
    if (MemoryCardLoadGame(slot, m_prefsFile) < 1) {
        char text[128];
        char name[128];
        char letter = 'A';
        if (slot == 1)
            letter = 'B';
        sprintf(text, m_messages.GetMessage(831), (int)letter);
        sprintf(name, "%sx%02d", "MOHFL", m_prefsFile);
        const char* corrupt = m_card->m_name;
        CorruptFileDialog((char*)m_messages.GetMessage(830), letter, name, slot, true, m_prefsFile, corrupt, text);
        return false;
    }
    const char* data = (const char*)TLT_LoadFileNormal("data\\objFont.gfn", 0, 0);
    CFont font(data, (ERenderPriority)111);
    font.SetColor(CColor(63, 63, 63, 128));
    for (int i = 0; i < 60; i++) {
        font.GetHeight();
        MohDVDErrorTask(0, 0);
        const char* first = m_messages.GetMessage(770);
        const char* second = m_messages.GetMessage(771);
        font.DrawTextCentered(60.0f, first);
        font.DrawTextCenteredF(90.0f, "%s%s", second, slot == 0 ? "A" : "B");
        WaitRenderList();
        WaitScreen();
        SendRenderList();
    }
    TLT_CloseFile((void*)data);
    return true;
}

int CShellMenu::MemoryCardSaveGameSize() {
    return m_card->GetSaveGameOverheadSize(false);
}

int CShellMenu::MemoryCardSavePrefsSize() {
    return m_card->GetSaveGameOverheadSize(false);
}

int CShellMenu::MemoryCardFreeSpace(int port) {
    if (!IsSlotOpen(port))
        return 0;
    return m_card->GetAvailableMemory();
}

bool MemoryCardSlotOkForStartup(CMemoryCard* card, int slot, int prefsSize, int saveSize, int* bytesNeeded,
                                bool* unformatted, int* filesNeeded, bool* encodingOk, bool* is8K, bool* present,
                                bool* skip, int* formatStatus, bool* opened, bool* hasSaves) {
    int extraFiles = 0;
    *filesNeeded = 0;
    *bytesNeeded = 0;
    *encodingOk = true;
    *is8K = true;
    *present = true;
    *formatStatus = 0;
    *opened = true;
    *hasSaves = true;
    *unformatted = false;
    if (!card->QuerySlot(slot)) {
        *present = false;
        *skip = false;
        return true;
    }
    if (*skip)
        return true;
    if (!card->OpenSlot(slot)) {
        *opened = false;
        return false;
    }
    if (!card->IsEncodingCorrect(slot)) {
        *encodingOk = false;
        return false;
    }
    int format = card->IsFormated();
    if (format == 2 || format == 3) {
        *formatStatus = format;
        return false;
    }
    if (format != 0) {
        int needed = 0;
        card->GetCheckCardStatus();
        if (!card->Is8KCard(slot)) {
            *is8K = false;
            return false;
        }
        bool saves = card->GetNumSaveGames() != 0;
        if (saves)
            *hasSaves = true;
        else
            *hasSaves = false;
        if (!card->ArePrefsPresent()) {
            needed = prefsSize;
            extraFiles = 1;
            if ((unsigned long)card->GetAvailableMemory() < 2 || card->GetFilesFree(slot) < 1)
                *hasSaves = false;
        }
        needed += saveSize;
        if (card->GetAvailableMemory() < needed) {
            *bytesNeeded = needed;
            return false;
        }
        if (card->GetFilesFree(slot) < extraFiles + 1) {
            *filesNeeded = extraFiles + 1;
            return false;
        }
    } else {
        *unformatted = true;
        return false;
    }
    return true;
}

void CShellMenu::CorruptFileDialog(char* message, char, char*, int slot, bool game, int file, const char* line1,
                                   const char* line2) {
    float scale = g_screen.m_heightScale;
    const char* data = (const char*)TLT_LoadFileNormal("data\\objFont.gfn", 0, 0);
    CFont font(data, (ERenderPriority)111);
    float top = 50.0f * scale;
    float next;
    while (true) {
        float y = top;
        font.DrawTextCentered(y, message);
        y += 22.0f;
        if (line1) {
            font.DrawTextCentered(y, line1);
            y += 22.0f;
        }
        if (line2) {
            font.DrawTextCentered(y, line2);
            y += 22.0f;
        }
        font.DrawTextCentered(y, m_messages.GetMessage(838));
        y += 22.0f;
        font.DrawTextCentered(y, m_messages.GetMessage(839));
        WaitRenderList();
        WaitScreen();
        SendRenderList();
        g_inputMgr.Update(1.0f);
        if (g_inputMgr.GetValueAnyPlayer(128))
            return;
        if (g_inputMgr.GetValueAnyPlayer(127))
            break;
    }
    int deleted;
    if (game)
        deleted = DeleteGame(slot, file);
    else
        deleted = m_card->DeletePrefFile(slot);
    if (!deleted) {
        next = top;
        next += 22.0f;
        do {
            font.DrawTextCentered(top, m_messages.GetMessage(840));
            font.DrawTextCentered(next, m_messages.GetMessage(841));
            WaitRenderList();
            WaitScreen();
            SendRenderList();
            g_inputMgr.Update(1.0f);
        } while (!g_inputMgr.GetValueAnyPlayer(128));
        return;
    }
}

void CShellMenu::MemoryCardBootUpCheck() {
    bool done0;
    bool done1;
    bool ok0;
    bool ok1;
    int i;
    const char* data = (const char*)TLT_LoadFileNormal("data\\objFont.gfn", 0, 0);
    CFont font(data, (ERenderPriority)111);
    font.SetColor(CColor(95, 95, 95, 128));
    float scale = g_screen.m_heightScale;
    g_inputMgr.Update(1.0f);
    const char* text = m_messages.GetText(769);
    float y = 50.0f * scale;
    for (i = 0; i < 60; i++) {
        MohDVDErrorTask(0, 0);
        font.DrawTextCentered(y, text);
        WaitRenderList();
        WaitScreen();
        SendRenderList();
    }
    done0 = false;
    done1 = false;
    do {
        ok0 = true;
        if (!done0 && !m_card->QuerySlot(0))
            ok0 = false;
        ok1 = true;
        if (!done1 && !m_card->QuerySlot(1))
            ok1 = false;
        if (!ok0 && !ok1) {
            float line = y;
            font.DrawTextCentered(line, "No Memory Card detected.");
            line += 22.0f;
            font.DrawTextCentered(line, "Please insert a Memory Card or press the");
            line += 22.0f;
            font.DrawTextCentered(line, "A Button to continue without saving.");
            g_inputMgr.Update(1.0f);
            if (g_inputMgr.GetValueAnyPlayer(128)) {
                done0 = true;
                done1 = true;
            }
        } else if (ok0 && !done0) {
            done0 = MemoryCardBootUpPortCheck(0);
        } else if (ok1 && !done1) {
            done1 = MemoryCardBootUpPortCheck(1);
        } else {
            done0 = true;
            done1 = true;
        }
        MohDVDErrorTask(0, 0);
        WaitRenderList();
        WaitScreen();
        SendRenderList();
    } while (!done0 || !done1);
}

inline void CShellMenu::ShowFormatting(CFont& font, int slot) {
    float s = g_screen.m_heightScale;
    char working[128];
    int i = 0;
    char letter = slot == 0 ? 'A' : 'B';
    float line = 50.0f * s;
    do {
        i++;
        sprintf(working, m_messages.GetMessage(842), (int)letter);
        float y = line;
        font.DrawTextCentered(y, working);
        y += 22.0f;
        font.DrawTextCentered(y, m_messages.GetMessage(843));
        y += 22.0f;
        font.DrawTextCentered(y, m_messages.GetMessage(844));
        MohDVDErrorTask(0, 0);
        WaitRenderList();
        WaitScreen();
        SendRenderList();
        g_inputMgr.Update(1.0f);
    } while (i != 60);
}

inline void CShellMenu::ShowFormatFailed(CFont& font, char letter) {
    char failed[80];
    float s = g_screen.m_heightScale;
    do {
        float failY = 50.0f * s;
        font.DrawTextCentered(failY, m_messages.GetMessage(835));
        float next = failY;
        next += 22.0f;
        sprintf(failed, m_messages.GetMessage(836), (int)letter);
        font.DrawTextCentered(next, failed);
        next += 44.0f;
        font.DrawTextCentered(next, m_messages.GetMessage(832));
        next += 22.0f;
        font.DrawTextCentered(next, m_messages.GetMessage(833));
        WaitRenderList();
        WaitScreen();
        SendRenderList();
        g_inputMgr.Update(1.0f);
    } while (!g_inputMgr.GetValueAnyPlayer(128));
}

static inline int Overhead(CMemoryCard* c) { return c->GetSaveGameOverheadSize(false); }

bool CShellMenu::MemoryCardBootUpPortCheck(int slot) {
    bool done;
    const char* data;
    int mode;
    int line;
    const char* erase;
    const char* fmt;
    bool result;
    int a0;
    int blocks;
    int status;
    bool f1, f2, f3, f4;
    bool formatted;
    bool f5, f6;
    formatted = false;
    char letter = slot != 0 ? 'B' : 'A';
    struct Scale { float y; } scale;
    scale.y = g_screen.m_heightScale;
    result = true;
    data = (const char*)TLT_LoadFileNormal("data\\objFont.gfn", 0, 0);
    CFont font(data, (ERenderPriority)111);
    font.SetColor(CColor(95, 95, 95, 128));
    g_inputMgr.Update(1.0f);
    float spacing = 22.0f;
    do {
        float top = 50.0f * scale.y;
        char text[260];
        char fileText[256];
        char blockText[256];
        char format3[80];
        char format1[80];
        char format2[80];
        bool ok = MemoryCardSlotOkForStartup(m_card, slot, m_card->GetSaveGameOverheadSize(false), Overhead(m_card), &a0, &f1, &blocks, &f2, &f3, &f4, &formatted, &status, &f5, &f6);
        if (formatted)
            break;
        if (!ok || !f4) {
            float y = top;
            done = false;
            CScreen::GetCurrent()->GetWidth();
            MohDVDErrorTask(0, 0);
            mode = 0;
            if (!f5) {
                sprintf(text, m_messages.GetMessage(798), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(799));
                y += 22.0f;
                sprintf(text, m_messages.GetMessage(800), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(801));
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(802));
            } else if (status != 0) {
                if (status == 3) {
                    sprintf(text, m_messages.GetMessage(845), (int)letter);
                    font.DrawTextCentered(y, text);
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(846));
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(847));
                } else {
                    sprintf(text, m_messages.GetMessage(803), (int)letter);
                    font.DrawTextCentered(y, text);
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(804));
                    y += 44.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(805));
                    y += 22.0f;
                    sprintf(text, m_messages.GetMessage(806), (int)letter);
                    font.DrawTextCentered(y, text);
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(807));
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(808));
                    y += 22.0f;
                    sprintf(text, m_messages.GetMessage(809), (int)letter);
                    font.DrawTextCentered(y, text);
                    y += 22.0f;
                    fmt = "Formatting the Memory Card in Slot %c";
                    erase = "will erase all previously saved data.";
                    y += 22.0f;
                    sprintf(format3, fmt, (int)letter);
                    font.DrawTextCentered(y, format3);
                    y += 22.0f;
                    font.DrawTextCentered(y, erase);
                    mode = 2;
                }
            } else if (!f3) {
                sprintf(text, m_messages.GetMessage(812), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(813));
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(814));
                y += 22.0f;
                sprintf(text, m_messages.GetMessage(815), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(816));
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(817));
            } else if (!f2) {
                sprintf(text, m_messages.GetMessage(820), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(821));
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(822));
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(823));
                y += 22.0f;
                sprintf(text, m_messages.GetMessage(824), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                sprintf(text, m_messages.GetMessage(825), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                sprintf(text, m_messages.GetMessage(826), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                fmt = "Formatting the Memory Card in Slot %c";
                erase = "will erase all previously saved data.";
                y += 22.0f;
                sprintf(format1, fmt, (int)letter);
                font.DrawTextCentered(y, format1);
                y += 22.0f;
                font.DrawTextCentered(y, erase);
                mode = 2;
            } else if (f1) {
                sprintf(text, m_messages.GetMessage(791), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(792));
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(793));
                y += 22.0f;
                sprintf(text, m_messages.GetMessage(794), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                font.DrawTextCentered(y, m_messages.GetMessage(795));
                y += 22.0f;
                sprintf(text, m_messages.GetMessage(796), (int)letter);
                font.DrawTextCentered(y, text);
                y += 22.0f;
                fmt = "Formatting the Memory Card in Slot %c";
                struct Er { const char* p; } er; er.p = "will erase all previously saved data.";
                y += 22.0f;
                // The original passes the slot check's result here, not the slot letter
                // (extsb of the kept MemoryCardSlotOkForStartup result): an original bug.
                sprintf(format2, fmt, (char)ok);
                font.DrawTextCentered(y, format2);
                y += 22.0f;
                font.DrawTextCentered(y, er.p);
                mode = 2;
            } else {
                if (!f4) {
                    result = false;
                    break;
                }
                bool generic = false;
                if (blocks > 0) {
                    if (f6) {
                        line = (int)top;
                        font.DrawTextCentered((float)line, "Insufficient free files to save a new file on the");
                        line += (int)spacing;
                        sprintf(fileText, "Memory Card in Slot %c. ", (int)letter);
                        font.DrawTextCentered((float)line, fileText);
                        line += (int)spacing;
                        font.DrawTextCentered((float)line, "This game requires at least 2 files and 4 blocks to");
                        line += (int)spacing;
                        font.DrawTextCentered((float)line, "save, 1 file and 2 blocks are needed for the Preference");
                        line += (int)spacing;
                        font.DrawTextCentered((float)line, "file and 1 file and 2 blocks for each Save Game file.");
                        line += (int)spacing;
                        font.DrawTextCentered((float)line, "Existing files may be loaded and overwritten.");
                        line += (int)spacing;
                        font.DrawTextCentered((float)line, "Press the B Button to manage the Memory Card");
                        line += (int)spacing;
                        font.DrawTextCentered((float)line, "or press the A Button to continue.");
                        line += (int)spacing;
                        y = (float)line;
                    } else {
                        sprintf(text, m_messages.GetMessage(788), (int)letter);
                        font.DrawTextCentered(y, text);
                        generic = true;
                    }
                } else if (f6) {
                    line = (int)top;
                    font.DrawTextCentered((float)line, "Insufficient free blocks to save a new file on the");
                    line += (int)spacing;
                    sprintf(blockText, "Memory Card in Slot %c. ", (int)letter);
                    font.DrawTextCentered((float)line, blockText);
                    line += (int)spacing;
                    font.DrawTextCentered((float)line, "This game requires at least 2 files and 4 blocks to");
                    line += (int)spacing;
                    font.DrawTextCentered((float)line, "save, 1 file and 2 blocks are needed for the Preference");
                    line += (int)spacing;
                    font.DrawTextCentered((float)line, "file and 1 file and 2 blocks for each Save Game file.");
                    line += (int)spacing;
                    font.DrawTextCentered((float)line, "Existing files may be loaded and overwritten.");
                    line += (int)spacing;
                    font.DrawTextCentered((float)line, "Press the B Button to manage the Memory Card");
                    line += (int)spacing;
                    font.DrawTextCentered((float)line, "or press the A Button to continue.");
                    line += (int)spacing;
                    y = (float)line;
                } else {
                    sprintf(text, m_messages.GetMessage(789), (int)letter);
                    font.DrawTextCentered(y, text);
                    generic = true;
                }
                if (generic) {
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(778));
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(779));
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(780));
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(781));
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(782));
                    y += 44.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(784));
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(785));
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(786));
                    y += 22.0f;
                    font.DrawTextCentered(y, m_messages.GetMessage(787));
                }
                mode = 1;
            }
            WaitRenderList();
            WaitScreen();
            SendRenderList();
            g_inputMgr.Update(1.0f);
            if (g_inputMgr.GetValueAnyPlayer(128))
                done = true;
            if (mode == 1) {
                if (g_inputMgr.GetValueAnyPlayer(127)) {
                    GXDrawDone();
                    VISetBlack(1);
                    VIFlush();
                    VIWaitForRetrace();
                    OSResetSystem(1, 1, 1);
                }
            } else if (mode == 2 && g_inputMgr.GetValueAnyPlayer(127)) {
                ShowFormatting(font, slot);
                if (!FormatCard(slot)) {
                    sprintf(text, m_messages.GetMessage(836), (int)letter);
                    ShowFormatFailed(font, letter);
                    done = true;
                }
            }
        } else {
            done = true;
        }
    } while (!done);
    WaitRenderList();
    WaitScreen();
    SendRenderList();
    TLT_CloseFile((void*)data);
    return result;
}

void CShellMenu::SaveData() {
    m_crc = DataCRC(0, 0);
    memcpy(LoadElf::Get(), this, (unsigned char*)&m_afterSaved - (unsigned char*)this);
    LoadElf* elf = LoadElf::Get();
    elf->m_hasData = true;
    elf->m_marker = 0xDEADBEEF;
}

void CShellMenu::LoadData() {
    LoadElf* elf = LoadElf::Get();
    bool loaded = false;
    int size;

    if (elf->m_hasData && elf->m_marker == 0xDEADBEEF)
        loaded = true;
    m_dataLoaded = loaded;
    if (m_dataLoaded) {
        size = (unsigned char*)&m_afterSaved - (unsigned char*)this;
        memcpy(this, LoadElf::Get(), size);
        if (!CheckDataCRC(0, 0, 0))
            memset(this, 0, size);
    }
}

bool CShellMenu::CheckDataCRC(unsigned char* data, int size, unsigned long expected) const {
    if (!data) {
        data = (unsigned char*)this;
        unsigned char* end = (unsigned char*)&m_crc;
        int length = end - data;
        size = length;
        expected = m_crc;
    }
    // DataCRC's steps again, on their own copies of the parameters
    unsigned char* p = data;
    unsigned long left = size;
    CRCModelView* crc = new CRCModelView;
    if (!p) {
        unsigned char* begin = (unsigned char*)this;
        unsigned char* end = (unsigned char*)&m_crc;
        p = begin;
        left = end - begin;
    }
    while (left) {
        unsigned char byte = *p;
        crc->Next(byte);
        p++;
        left--;
    }
    unsigned long value;
    if (crc->m_reflect)
        value = crc->m_xorOut ^ CRCModelView::Reflect(crc->m_reg, crc->m_width);
    else
        value = crc->m_xorOut ^ crc->m_reg;
    delete crc;
    bool matches = value == expected;
    return matches;
}

int CShellMenu::FadeTheVolume(int volume) {
    int previous = 0;

    if (pSoundStream) {
        CSoundSysLock lock;
        previous = pSoundStream->GetVolume();
        pSoundStream->FadeVolume(1500, volume);
    }
    if (pSoundStream) {
        int current;
        do {
            UpdateREAL();
            CSoundSysLock lock;
            current = pSoundStream->GetVolume();
        } while (current != volume);
    }
    return previous;
}

void CShellMenu::PlayGalleryMovie(int index, int type, int credits, int extras) {
    char name[64];
    if (credits) {
        PlayCreditsSlideShow();
    } else if (extras) {
        sprintf(name, "data\\Movies\\extras%d.mpc", extras);
    } else {
        switch (type) {
        case 0:
            sprintf(name, "data\\Movies\\history%d.mpc", index);
            break;
        case 1:
            sprintf(name, "data\\Movies\\making%d.mpc", index);
            break;
        }
    }
}

void CShellMenu::PlayRewardMovie(int) {
}

unsigned char CShellMenu::CheckIfThisIsTheLastLevelForTheMission() {
    unsigned char lastLevel[7];

    lastLevel[0] = 0;
    lastLevel[1] = 4;
    lastLevel[2] = 3;
    lastLevel[3] = 3;
    lastLevel[4] = 3;
    lastLevel[5] = 4;
    lastLevel[6] = 2;
    return m_currentStage == lastLevel[m_currentMission];
}

bool CShellMenu::CheckIfSpecialMedalsNeedToBeUnlocked() {
    unsigned char stages[7];
    stages[0] = 0;
    stages[1] = 4;
    stages[2] = 3;
    stages[3] = 3;
    stages[4] = 3;
    stages[5] = 4;
    stages[6] = 2;
    bool lastStage = m_currentStage == stages[m_currentMission];
    if (!m_finalMission) {
        if (!lastStage)
            return false;
        if (m_currentMission != 5)
            return false;
        m_finalMission = 1;
    }
    int medals[9];
    GetMedalStatus(medals);
    int count = 0;
    int i = 5;
    for (int n = 0; n < 6; n++) {
        if (medals[i] == 1)
            count++;
        if (i == 5)
            i = -1;
        i++;
    }
    bool unlocked = false;
    switch (count) {
    case 6:
        if (medals[7] != 1) {
            m_medals.m_medal8 = 1;
            unlocked = true;
        }
    case 5:
        if (medals[8] != 1) {
            m_medals.m_medal9 = 1;
            unlocked = true;
        }
    case 4:
        if (medals[6] != 2) {
            m_medals.m_medal7 = 2;
            unlocked = true;
        }
        break;
    case 1:
    case 2:
    case 3:
        if (medals[6] != 1) {
            m_medals.m_medal7 = 1;
            unlocked = true;
        }
        break;
    }
    return unlocked;
}

bool CShellMenu::CheckIfMovieAndMedalNeedsToBeUnlocked() {
    int* row;
    int stars[24];
    memset(stars, 0, sizeof(stars));
    GetAllLevelsStarStatus(stars);
    unsigned char stages[7];
    stages[0] = 0;
    stages[1] = 4;
    stages[2] = 3;
    stages[3] = 3;
    stages[4] = 3;
    stages[5] = 4;
    stages[6] = 2;
    int count = stages[(unsigned char)m_currentMission];
    int missionStars[4];
    row = missionStars;
    for (int k = 0; k < 4; k++)
        row[k] = stars[(m_currentMission - 1) * 4 + k];
    bool complete[4];
    for (int j = 0; j < 4; j++)
        complete[3 - j] = false;
    int* p = row;
    for (int i = 0; i < count; i++) {
        if (*p == 3)
            complete[i] = true;
        p++;
    }
    bool unlock = false;
    switch (count) {
    case 2:
        if (complete[0] && complete[1])
            unlock = true;
        break;
    case 3:
        if (complete[0] && complete[1] && complete[2])
            unlock = true;
        break;
    case 4:
        if (complete[0] && complete[1] && complete[2] && complete[3])
            unlock = true;
        break;
    default:
        unlock = false;
        break;
    }
    int medals[9];
    GetMedalStatus(medals);
    if (unlock) {
        if (medals[m_currentMission - 1] != 1) {
            switch (m_currentMission) {
            case 1:
                m_medals.m_medal1 = 1;
                break;
            case 2:
                m_medals.m_medal2 = 1;
                break;
            case 3:
                m_medals.m_medal3 = 1;
                break;
            case 4:
                m_medals.m_medal4 = 1;
                break;
            case 5:
                m_medals.m_medal5 = 1;
                break;
            case 6:
                m_medals.m_medal6 = 1;
                break;
            case 7:
                m_medals.m_medal7 = 1;
                break;
            case 8:
                m_medals.m_medal8 = 1;
                break;
            case 9:
                m_medals.m_medal9 = 1;
                break;
            case 10:
                m_medals.m_medal10 = 1;
                break;
            }
        } else {
            unlock = false;
        }
        int index = m_currentMission - 1;
        m_moviesUnlocked[index * 2] = true;
        m_moviesUnlocked[index * 2 + 1] = true;
    }
    return unlock;
}


void CShellMenu::GetNextLevel() {
    m_nextMission = m_currentMission;
    m_nextLevel = m_currentStage;
    m_nextLevel++;
    switch (m_nextMission) {
    case 1:
        if (m_nextLevel > 4) {
            m_nextMission++;
            m_nextLevel = 1;
        }
        break;
    case 2:
        if (m_nextLevel > 3) {
            m_nextMission++;
            m_nextLevel = 1;
        }
        break;
    case 3:
        if (m_nextLevel > 3) {
            m_nextMission++;
            m_nextLevel = 1;
        }
        break;
    case 4:
        if (m_nextLevel > 3) {
            m_nextMission++;
            m_nextLevel = 1;
        }
        break;
    case 5:
        if (m_nextLevel > 4) {
            m_nextMission++;
            m_nextLevel = 1;
        }
        break;
    case 6:
        if (m_nextLevel > 2) {
            m_nextMission = 1;
            m_nextLevel = 1;
        }
        break;
    }
    unsigned int level = m_nextLevel + m_nextMission * 10;
    SetUnlockedLevelStatus(&m_unlocked, level, 1);
}

void CShellMenu::GetNextLevelCheat() {
    m_nextMission = m_currentMission;
    m_nextLevel = m_currentStage;
    m_nextLevel++;
    switch (m_nextMission) {
    case 1:
        if (m_nextLevel > 4) {
            m_nextMission++;
            m_nextLevel = 1;
        }
        break;
    case 2:
        if (m_nextLevel > 3) {
            m_nextMission++;
            m_nextLevel = 1;
        }
        break;
    case 3:
        if (m_nextLevel > 3) {
            m_nextMission++;
            m_nextLevel = 1;
        }
        break;
    case 4:
        if (m_nextLevel > 3) {
            m_nextMission++;
            m_nextLevel = 1;
        }
        break;
    case 5:
        if (m_nextLevel > 4) {
            m_nextMission++;
            m_nextLevel = 1;
        }
        break;
    case 6:
        if (m_nextLevel > 2) {
            m_nextMission = 1;
            m_nextLevel = 1;
        }
        break;
    }
    SetStarRatingStatus(&m_stars, m_currentStage + m_currentMission * 10, 3);
    CheckIfMovieAndMedalNeedsToBeUnlocked();
    CheckIfSpecialMedalsNeedToBeUnlocked();
    m_currentMission = m_nextMission;
    m_currentStage = m_nextLevel;
    SetUnlockedLevelStatus(&m_unlocked, m_nextLevel + m_nextMission * 10, 1);
}

void CShellMenu::CopyControllerButtons(char* buttons, int player) {
    int i;

    for (i = 0; i < 13; i++)
        m_buttons[player][i] = buttons[i];
}

void CShellMenu::RetrieveShellControllerButtons(char* buttons, int player) {
    int i;

    for (i = 0; i < 13; i++)
        buttons[i] = m_buttons[player][i];
}

const char* CShellMenu::Get_LanguageSuffix() {
    return m_languageSuffix;
}

int CShellMenu::Get_LanguageSubtitleIndex() {
    return m_languageSubtitleIndex;
}

void CShellMenu::PlayCreditsSlideShow() {
    CSprite** next;
    int* time;
    CSprite** current;
    CSprite** first;
    int oldVolume = FadeTheVolume(0);
    int frame = 0;
    int slide = 0;
    int fade = 128;
    if (pSoundStream) {
        CSoundSysLock lock;
        pSoundStream->Pause();
    }
    UpdateREAL();
    CSoundStream* stream = new CSoundStream(1, 50);
    char soundName[128];
    sprintf(soundName, "data\\shell\\credits.asf");
    int times[20] = {250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250};
    CSprite* sprites[20];
    char name[128];
    first = sprites;
    next = first;
    int i = 0;
    do {
        sprintf(name, "credits%d.gsh", i + 1);
        CSprite* sprite = new CSprite(name, (CSprite::ESpriteLoadType)4, (ERenderPriority)52);
        i++;
        *next = sprite;
        next++;
    } while (i < 20);
    g_soundStreamRequest = stream->QueueFile(soundName, 50, 0);
    {
        CSoundSysLock lock;
        stream->SetVolume(127.0f * (float)(m_audio.Get(1) - 1) / 6.0f);
    }
    time = times;
    current = first;
    while (true) {
        _spritepolyvert quad[4] = {
            {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080},
            {1.0f, 0.0f, 640.0f, 0.0f, 0.0f, 0x80808080},
            {1.0f, 1.0f, 640.0f, 448.0f, 0.0f, 0x80808080},
            {0.0f, 1.0f, 0.0f, 448.0f, 0.0f, 0x80808080}
        };
        if (frame < 75) {
            fade = (frame << 7) / 75;
        } else {
            int left = *time - frame;
            if (left < 55)
                fade = (left * 128) / 55;
        }
        quad[0].rgba.a = fade;
        quad[1].rgba.a = fade;
        quad[2].rgba.a = fade;
        quad[3].rgba.a = fade;
        (*current)->DrawPoly(quad, 4, (CSprite::EPolyPrimType)5);
        UpdateREAL();
        WaitRenderList();
        WaitScreen();
        SendRenderList();
        (*current)->DrawPoly(quad, 4, (CSprite::EPolyPrimType)5);
        WaitRenderList();
        WaitScreen();
        SendRenderList();
        g_inputMgr.Update(1.0f);
        if (g_inputMgr.GetValueAnyPlayer(128)) {
            FadeTheVolume(0);
            stream->PurgeQueue();
            delete stream;
            break;
        }
        SSndStreamStatus status;
        SSndStrmRequestStatus request;
        {
            CSoundSysLock lock;
            stream->GetStatus(status);
            stream->GetRequestStatus(g_soundStreamRequest, request);
        }
        if (request.m_state == 3) {
            stream->PurgeQueue();
            g_soundStreamRequest = stream->QueueFile(soundName, 50, 0);
            CSoundSysLock lock;
            stream->SetVolume(127.0f * (float)(m_audio.Get(1) - 1) / 6.0f);
        }
        frame++;
        if (frame % *time == 0) {
            slide++;
            frame = 0;
            time++;
            current++;
            if (slide >= 20) {
                FadeTheVolume(0);
                stream->PurgeQueue();
                delete stream;
                break;
            }
        }
    }
    i = 0;
    do {
        delete *first;
        i++;
        first++;
    } while (i < 20);
    int effects = m_audio.Get(0) - 1;
    int music = m_audio.Get(1) - 1;
    SoundSetVolumes((float)effects / 6.0f, (float)music / 6.0f);
    if (pSoundStream) {
        CSoundSysLock lock;
        pSoundStream->Unpause();
    }
    UpdateREAL();
    FadeTheVolume(oldVolume);
}

void CShellMenu::PlayBriefingMovie(int briefing) {
    CSprite** first;
    int oldVolume = FadeTheVolume(0);
    int frame = 0;
    int fade = 128;
    if (pSoundStream) {
        CSoundSysLock lock;
        pSoundStream->Pause();
    }
    UpdateREAL();
    CSoundStream* stream = new CSoundStream(1, 50);
    char soundName[128];
    sprintf(soundName, "data\\shell\\brief%d1.asf", briefing);
    int slide = 0;
    int counts[6] = {11, 9, 10, 8, 6, 11};
    int times[6][11] = {
        {250, 410, 600, 520, 880, 820, 720, 380, 420, 540, 5000},
        {400, 600, 1500, 840, 1260, 860, 340, 480, 5000, 1, 1},
        {360, 840, 880, 920, 300, 800, 600, 900, 800, 5000, 1},
        {400, 500, 500, 300, 600, 700, 600, 5000, 1, 1, 1},
        {320, 800, 740, 940, 640, 5000, 1, 1, 1, 1, 1},
        {850, 850, 850, 800, 800, 800, 800, 800, 5000, 1, 1}
    };
    int i;
    for (i = 0; i < 6; i++) {
        for (int j = 0; j < 11; j++)
            times[i][j] /= 2;
    }
    CSprite* sprites[11];
    first = sprites;
    CSprite** next = first;
    char name[128];
    for (i = 0; i < counts[briefing - 1]; i++) {
        sprintf(name, "slide%d%d.gsh", briefing, i + 1);
        *next = new CSprite(name, (CSprite::ESpriteLoadType)4, (ERenderPriority)52);
        next++;
    }
    g_soundStreamRequest = stream->QueueFile(soundName, 50, 0);
    {
        CSoundSysLock lock;
        stream->SetVolume(127.0f * (float)(m_audio.Get(1) - 1) / 6.0f);
    }
    while (true) {
        _spritepolyvert quad[4] = {
            {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080},
            {1.0f, 0.0f, 640.0f, 0.0f, 0.0f, 0x80808080},
            {1.0f, 1.0f, 640.0f, 448.0f, 0.0f, 0x80808080},
            {0.0f, 1.0f, 0.0f, 448.0f, 0.0f, 0x80808080}
        };
        if (frame < 75) {
            fade = (frame << 7) / 75;
        } else {
            int left = times[briefing - 1][slide] - frame;
            if (left < 55)
                fade = (left * 128) / 55;
        }
        quad[0].rgba.a = fade;
        quad[1].rgba.a = fade;
        quad[2].rgba.a = fade;
        quad[3].rgba.a = fade;
        sprites[slide]->DrawPoly(quad, 4, (CSprite::EPolyPrimType)5);
        UpdateREAL();
        WaitRenderList();
        WaitScreen();
        SendRenderList();
        sprites[slide]->DrawPoly(quad, 4, (CSprite::EPolyPrimType)5);
        WaitRenderList();
        WaitScreen();
        SendRenderList();
        g_inputMgr.Update(1.0f);
        if (g_inputMgr.GetValueAnyPlayer(128)) {
            FadeTheVolume(0);
            stream->PurgeQueue();
            delete stream;
            break;
        }
        SSndStreamStatus status;
        SSndStrmRequestStatus request;
        {
            CSoundSysLock lock;
            stream->GetStatus(status);
            stream->GetRequestStatus(g_soundStreamRequest, request);
        }
        if (request.m_state == 3) {
            stream->PurgeQueue();
            delete stream;
            break;
        }
        frame++;
        if (frame % times[briefing - 1][slide] == 0) {
            frame = 0;
            slide = (slide + 1) % counts[briefing - 1];
        }
    }
    for (i = 0; i < counts[briefing - 1]; i++) {
        delete *first;
        first++;
    }
    int effects = m_audio.Get(0) - 1;
    int music = m_audio.Get(1) - 1;
    SoundSetVolumes((float)effects / 6.0f, (float)music / 6.0f);
    if (pSoundStream) {
        CSoundSysLock lock;
        pSoundStream->Unpause();
    }
    UpdateREAL();
    FadeTheVolume(oldVolume);
}

static inline void BootPolys(CSprite* sprite) {
    _spritepolyvert quad[4] = {
        {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0xFFFFFFFF},
        {1.0f, 0.0f, 640.0f, 0.0f, 0.0f, 0xFFFFFFFF},
        {1.0f, 1.0f, 640.0f, 448.0f, 0.0f, 0xFFFFFFFF},
        {0.0f, 1.0f, 0.0f, 448.0f, 0.0f, 0xFFFFFFFF}
    };
    for (int i = 0; i < 2; i++) {
        sprite->DrawPoly(quad, 4, (CSprite::EPolyPrimType)5);
        UpdateREAL();
        WaitRenderList();
        WaitScreen();
        SendRenderList();
        g_inputMgr.Update(1.0f);
    }
}

void SetUnlockedLevelStatus(UnlockedLevelsInBits* bits, unsigned int level, unsigned int status) {
    switch (level) {
    case 11:
        bits->level11 = status;
        break;
    case 12:
        bits->level12 = status;
        break;
    case 13:
        bits->level13 = status;
        break;
    case 14:
        bits->level14 = status;
        break;
    case 21:
        bits->level21 = status;
        break;
    case 22:
        bits->level22 = status;
        break;
    case 23:
        bits->level23 = status;
        break;
    case 24:
        bits->level24 = 0;
        break;
    case 31:
        bits->level31 = status;
        break;
    case 32:
        bits->level32 = status;
        break;
    case 33:
        bits->level33 = status;
        break;
    case 34:
        bits->level34 = 0;
        break;
    case 41:
        bits->level41 = status;
        break;
    case 42:
        bits->level42 = status;
        break;
    case 43:
        bits->level43 = status;
        break;
    case 44:
        bits->level44 = 0;
        break;
    case 51:
        bits->level51 = status;
        break;
    case 52:
        bits->level52 = status;
        break;
    case 53:
        bits->level53 = status;
        break;
    case 54:
        bits->level54 = status;
        break;
    case 61:
        bits->level61 = status;
        break;
    case 62:
        bits->level62 = status;
        break;
    case 63:
        bits->level63 = 0;
        break;
    case 64:
        bits->level64 = 0;
        break;
    default:
        DebugMsg("Level ID: %d\n", level);
        break;
    }
}

bool CShellMenu::CheckIfValidPassword(char* password) {
    bool found = false;
    CCrcModel* crc = new CCrcModel(32, 0x04c11db7, 0xffffffff, true, 0xffffffff);
    for (char* p = password; *p; p++)
        crc->Next(*p);
    unsigned long value = crc->Value();
    if (value == 0x2f29ccb7) {
        ActivateCheatNamed_All();
        return true;
    }
    if (value == 0x0412fe17) {
        m_secrets.m_secret3 = 1;
        found = true;
    }
    if (value == 0x72c433df) {
        m_secrets.m_secret7 = 1;
        found = true;
    }
    if (value == 0x3d8e0f1e) {
        m_secrets.m_secret8 = 1;
        found = true;
    }
    if (value == 0x8a7e1481) {
        m_secrets.m_secret1 = 1;
        found = true;
    }
    if (value == 0x5c3f5629) {
        m_secrets.m_secret2 = 1;
        found = true;
    }
    if (value == 0x832b676b) {
        m_secrets.m_secret4 = 1;
        found = true;
    }
    if (value == 0x06a5a920) {
        m_secrets.m_secret6 = 1;
        found = true;
    }
    if (value == 0x7e6a8cd5) {
        m_secrets.m_secret5 = 1;
        found = true;
    }
    if (value == 0x3255c06f) {
        m_secrets.m_secret10 = 1;
        found = true;
    }
    if (value == 0x5a36312f) {
        m_currentMission = 1;
        m_currentStage = 1;
        m_nextMission = 1;
        m_nextLevel = 1;
        SetUnlockedLevelStatus(&m_unlocked, m_currentMission * 10 + m_currentStage, 1);
        return true;
    }
    if (value == 0x1a481bb2) {
        m_currentMission = 2;
        m_currentStage = 1;
        m_nextMission = 2;
        m_nextLevel = 1;
        SetUnlockedLevelStatus(&m_unlocked, m_currentMission * 10 + m_currentStage, 1);
        return true;
    }
    if (value == 0xcd04237d) {
        m_currentMission = 3;
        m_currentStage = 1;
        m_nextMission = 3;
        m_nextLevel = 1;
        SetUnlockedLevelStatus(&m_unlocked, m_currentMission * 10 + m_currentStage, 1);
        return true;
    }
    if (value == 0xa4a39546) {
        m_currentMission = 4;
        m_currentStage = 1;
        m_nextMission = 4;
        m_nextLevel = 1;
        SetUnlockedLevelStatus(&m_unlocked, m_currentMission * 10 + m_currentStage, 1);
        return true;
    }
    if (value == 0x0a77fa00) {
        m_currentMission = 5;
        m_currentStage = 1;
        m_nextMission = 5;
        m_nextLevel = 1;
        SetUnlockedLevelStatus(&m_unlocked, m_currentMission * 10 + m_currentStage, 1);
        return true;
    }
    if (value == 0xfa45471f) {
        GetNextLevelCheat();
        return true;
    }
    return found;
}

void CShellMenu::ActivateCheatNamed_All() {
    for (int mission = 0; mission < 6; mission++) {
        for (int level = 0; level < 4; level++) {
            SetStarRatingStatus(&m_stars, (mission + 1) * 10 + (level + 1), 3);
            SetUnlockedLevelStatus(&m_unlocked, (mission + 1) * 10 + (level + 1), 1);
        }
    }
    for (int i = 0; i < 10; i++) {
        switch (i + 1) {
        case 1:
            m_medals.m_medal1 = 1;
            break;
        case 2:
            m_medals.m_medal2 = 1;
            break;
        case 3:
            m_medals.m_medal3 = 1;
            break;
        case 4:
            m_medals.m_medal4 = 1;
            break;
        case 5:
            m_medals.m_medal5 = 1;
            break;
        case 6:
            m_medals.m_medal6 = 1;
            break;
        case 7:
            m_medals.m_medal7 = 1;
            break;
        case 8:
            m_medals.m_medal8 = 1;
            break;
        case 9:
            m_medals.m_medal9 = 1;
            break;
        case 10:
            m_medals.m_medal10 = 1;
            break;
        }
    }
    for (int i = 0; i < 10; i++) {
        switch (i + 1) {
        case 1:
            m_secrets.m_secret1 = 1;
            break;
        case 2:
            m_secrets.m_secret2 = 1;
            break;
        case 3:
            m_secrets.m_secret3 = 1;
            break;
        case 4:
            m_secrets.m_secret4 = 1;
            break;
        case 5:
            m_secrets.m_secret5 = 1;
            break;
        case 6:
            m_secrets.m_secret6 = 1;
            break;
        case 7:
            m_secrets.m_secret7 = 1;
            break;
        case 8:
            m_secrets.m_secret8 = 1;
            break;
        case 9:
            m_secrets.m_secret9 = 1;
            break;
        case 10:
            m_secrets.m_secret10 = 1;
            break;
        }
    }
    m_moviesUnlocked[0] = true;
    m_moviesUnlocked[1] = true;
    m_moviesUnlocked[2] = true;
    m_moviesUnlocked[3] = true;
    m_moviesUnlocked[4] = true;
    m_moviesUnlocked[5] = true;
    m_moviesUnlocked[6] = true;
    m_moviesUnlocked[7] = true;
    m_moviesUnlocked[8] = true;
    m_moviesUnlocked[9] = true;
    m_moviesUnlocked[10] = true;
    m_moviesUnlocked[11] = true;
    m_extrasUnlocked[0] = true;
    m_extrasUnlocked[1] = true;
    m_extrasUnlocked[2] = true;
    m_extrasUnlocked[3] = true;
    m_extrasUnlocked[4] = true;
    m_stars.level24 = 0;
    m_stars.level34 = 0;
    m_stars.level44 = 0;
    m_stars.level63 = 0;
    m_stars.level64 = 0;
    m_unlocked.level24 = 0;
    m_unlocked.level34 = 0;
    m_unlocked.level44 = 0;
    m_unlocked.level63 = 0;
    m_unlocked.level64 = 0;
    m_value19a5 = 1;
}

int CShellMenu::PassLevelsCompletedToIStudio(int* out) {
    int status[24];
    int i;

    GetLevelUnlockedStatus(status);
    for (i = 0; i < 24; i++) {
        if (status[i] > 0)
            status[i] = 1;
    }
    memcpy(out, status, sizeof(status));
    return 24;
}

int CShellMenu::PassLevelsRatingsToIStudio(int* out) {
    int ratings[24];

    GetAllLevelsStarStatus(ratings);
    memcpy(out, ratings, sizeof(ratings));
    return 24;
}

int CShellMenu::PassMedalStatusToIStudio(int* out) {
    int status[9];

    GetMedalStatus(status);
    memcpy(out, status, sizeof(status));
    return 9;
}

int CShellMenu::PassSecretsToIStudio(int* out) {
    int status[10];
    int values[20];
    int i;

    GetSecretsStatus(status);
    for (i = 0; i < 10; i++) {
        if (status[i] > 0) {
            values[i * 2] = 1;
            values[i * 2 + 1] = status[i] - 1;
        } else {
            values[i * 2] = 0;
            values[i * 2 + 1] = 0;
        }
    }
    memcpy(out, values, sizeof(values));
    return 10;
}

void CShellMenu::SetupAudioSettings(int* settings) {
    m_audio.Store(0, settings[0]);
    m_audio.Store(1, settings[1]);
    m_audio.Store(2, settings[2]);
    float effects = (m_audio.Get(0) - 1) / 6.0f;
    float music = (m_audio.Get(1) - 1) / 6.0f;
    SoundSetVolumes(effects, music);
    {
        CSoundSysLock lock;
        if (pSoundStream)
            pSoundStream->SetVolume(127.0f * (m_audio.Get(1) - 1) / 6.0f);
    }
    switch (m_audio.Get(2)) {
    case 0:
        SoundSetMode((ESoundMode)1);
        OSSetSoundMode(1);
        break;
    case 1:
        SoundSetMode((ESoundMode)2);
        OSSetSoundMode(1);
        break;
    case 2:
        SoundSetMode((ESoundMode)0);
        OSSetSoundMode(0);
        break;
    }
}

void CShellMenu::SetSoundFXValue(int value) {
    m_audio.Set(0, value);
}

void CShellMenu::SetMusicValue(int value) {
    m_audio.Set(1, value);
}

void CShellMenu::ResetAudio() {
    int settings[3];
    PassAudioSettingToIStudio(settings);
    SetupAudioSettings(settings);
}

int CShellMenu::PassAudioSettingToIStudio(int* out) {
    int settings[3];

    settings[0] = m_audio.Get(0);
    settings[1] = m_audio.Get(1);
    settings[2] = m_audio.Get(2);
    memcpy(out, settings, sizeof(settings));
    return 3;
}

void CShellMenu::NullOutJournalSpritesFromLibrary() {
    signed char count;
    int i;
    int entry;
    signed char first;

    if (m_journalPage == 6)
        return;
    entry = m_journalEntry - 1 + (m_journalPage - 1) * 4;
    first = 0;
    for (i = 0; i < entry; i++)
        first += m_journalSpriteCounts[i];
    count = m_journalSpriteCounts[entry];
    for (i = 0; i < count; i++) {
        if (LibraryInfo->sprites[first + i]) {
            delete (CSprite*)LibraryInfo->sprites[first + i];
            LibraryInfo->sprites[first + i] = 0;
        }
    }
    m_journalPage = -1;
    m_journalEntry = -1;
}

void CShellMenu::SetupControllerOptionsSettings(int* settings) {
    m_options.Set(0, settings[0]);
    m_options.Set(1, settings[1]);
    m_options.Set(2, settings[2]);
    m_options.Set(3, settings[3]);
    m_difficultyLocked = 1;
}

int CShellMenu::PassControllerOptionsSettingToIStudio(int* out) {
    int settings[4];

    settings[0] = m_options.Get(0);
    settings[1] = m_options.Get(1);
    settings[2] = m_options.Get(2);
    settings[3] = m_options.Get(3);
    memcpy(out, settings, sizeof(settings));
    return 4;
}

void CShellMenu::InitControllerFromOptions() {
    bool first = false;

    if (m_options.Get(0) == 1)
        first = true;
    g_inputMgr.m_inverted = first;
    bool second = false;
    if (m_options.Get(2) == 1)
        second = true;
    g_inputMgr.m_feedback = second;
}

unsigned char CShellMenu::GetCrosshairStatus() {
    return m_options.m_settings[1];
}

void CShellMenu::ChangeNewGameSignStatus() {
    if (!m_newGameSign)
        m_newGameSign = true;
}

void CShellMenu::CompletedAnotherObjective() {
    m_objectivesCompleted++;
}

void CShellMenu::PlayShellSound(int sound) {
    if (m_shellOn) {
        ShellSoundEvent event = {11, 0};
        event.sound = sound;
        AEMS_SendEvent(&event);
    }
}

unsigned char CShellMenu::GetGalleryMoviesUnlocked(int* movies, int* extras) {
    int movieFlags[12];
    int extraFlags[5];

    movieFlags[0] = m_moviesUnlocked[0];
    movieFlags[1] = m_moviesUnlocked[1];
    movieFlags[2] = m_moviesUnlocked[2];
    movieFlags[3] = m_moviesUnlocked[3];
    movieFlags[4] = m_moviesUnlocked[4];
    movieFlags[5] = m_moviesUnlocked[5];
    movieFlags[6] = m_moviesUnlocked[6];
    movieFlags[7] = m_moviesUnlocked[7];
    movieFlags[8] = m_moviesUnlocked[8];
    movieFlags[9] = m_moviesUnlocked[9];
    movieFlags[10] = m_moviesUnlocked[10];
    movieFlags[11] = m_moviesUnlocked[11];
    memcpy(movies, movieFlags, sizeof(movieFlags));
    extraFlags[0] = m_extrasUnlocked[0];
    extraFlags[1] = m_extrasUnlocked[1];
    extraFlags[2] = m_extrasUnlocked[2];
    extraFlags[3] = m_extrasUnlocked[3];
    extraFlags[4] = m_extrasUnlocked[4];
    memcpy(extras, extraFlags, sizeof(extraFlags));
    return 12;
}

void CShellMenu::SetGlobalCheatStructure() {
    int status[10];

    GetSecretsStatus(status);
    g_cheats.m_invincible = false;
    g_cheats.m_infiniteAmmo = false;
    for (int i = 1; i <= 10; i++) {
        int state = status[i - 1];
        switch (i) {
        case 10:
            if (state == 2)
                g_cheats.m_zoomCheat = true;
            else
                g_cheats.m_zoomCheat = false;
            break;
        case 9:
            if (state == 2) {
                g_cheats.m_slowmoOnJump = true;
                g_cheats.m_slowmo = 0.0f;
            } else {
                g_cheats.m_slowmoOnJump = false;
                g_cheats.m_slowmo = 0.0f;
            }
            break;
        case 3:
            if (state == 2)
                g_cheats.m_bulletShield = true;
            else
                g_cheats.m_bulletShield = false;
            break;
        case 8:
            if (state == 2)
                g_cheats.m_randomStaticMeshes = true;
            else
                g_cheats.m_randomStaticMeshes = false;
            break;
        case 7:
            if (state == 2)
                g_cheats.m_keepGrenadeSpeed = true;
            else
                g_cheats.m_keepGrenadeSpeed = false;
            break;
        case 1:
            if (state == 2)
                g_cheats.m_noMuzzleFlash = true;
            else
                g_cheats.m_noMuzzleFlash = false;
            break;
        case 2:
            if (state == 2)
                g_cheats.m_bigDamage = true;
            else
                g_cheats.m_bigDamage = false;
            break;
        case 6:
            if (state == 2)
                g_cheats.m_headShotsOnly = true;
            else
                g_cheats.m_headShotsOnly = false;
            break;
        case 4:
            if (state == 2)
                g_cheats.m_oneHitKills = true;
            else
                g_cheats.m_oneHitKills = false;
            break;
        case 5:
            if (state == 2)
                g_cheats.m_invisibleSoldiers = true;
            else
                g_cheats.m_invisibleSoldiers = false;
            break;
        }
    }
}

int CShellMenu::GetSoundModeValue() {
    signed char mode = m_audio.Get(2);
    switch (mode) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 0;
    default:
        return 0;
    }
}

void CShellMenu::SetupPlayersAdvancedMultiPlayerSettings(int player, int* in) {
    m_mp.players[player].invertLook = in[0];
    m_mp.players[player].crosshair = in[1];
    m_mp.players[player].cookGrenades = in[2];
    m_mp.players[player].rumble = in[3];
    m_mp.players[player].radar = in[4];
    m_mp.handicaps[player] = in[5];
}

int CShellMenu::PassPlayersAdvancedMultiPlayerSettingToIStudio(int player, int* out) {
    int values[6];
    values[0] = m_mp.players[player].invertLook;
    values[1] = m_mp.players[player].crosshair;
    values[2] = m_mp.players[player].cookGrenades;
    values[3] = m_mp.players[player].rumble;
    values[4] = m_mp.players[player].radar;
    values[5] = m_mp.handicaps[player];
    memcpy(out, values, sizeof(values));
    return 6;
}

void CShellMenu::SetupPlayersMultiPlayerName(int player, char* name) {
    name[10] = 0;
    strcpy(m_mp.players[player].name, name);
}

void CShellMenu::PassPlayersMultiPlayerName(int player, char* out) {
    strcpy(out, m_mp.players[player].name);
}

void CShellMenu::SetupPlayersModelAndTeamColorSettingForMultiplayer(int player, int* in) {
    m_mp.players[player].character = in[0];
    m_mp.players[player].id = in[1];
}

int CShellMenu::PassPlayersModelAndTeamColorSettingForMultiplayer(int player, int* out) {
    int values[2];
    values[0] = m_mp.players[player].character;
    values[1] = m_mp.players[player].id;
    memcpy(out, values, sizeof(values));
    return 2;
}

void CShellMenu::SetupPlayersMultiPlayerControllerValue(int player, int value) {
    m_mp.players[player].controller = value;
}

int CShellMenu::PassPlayersMultiPlayerControllerValue(int player) {
    return m_mp.players[player].controller;
}

void CShellMenu::SetupMultiPlayerLevelSettings(int* in) {
    m_mp.weaponSetID = in[0];
    m_mp.stage = in[1];
    m_mp.timeLimit = in[2];
    m_mp.scoreLimit = in[3];
    m_mp.friendlyFire = in[4];
    m_mp.musicTrack = in[5];
    if (m_mp.timeLimit > 0)
        m_mp.timeLimitOn = 1;
    else
        m_mp.timeLimitOn = 0;
    if (m_mp.scoreLimit > 0)
        m_mp.useScoreLimit = 1;
    else
        m_mp.useScoreLimit = 0;
}

void CShellMenu::PassMultiPlayerLevelSettingsToIStudio(int* out) {
    int values[6];
    values[0] = m_mp.weaponSetID;
    values[1] = m_mp.stage;
    values[2] = m_mp.timeLimit;
    values[3] = m_mp.scoreLimit;
    values[4] = m_mp.friendlyFire;
    values[5] = m_mp.musicTrack;
    memcpy(out, values, sizeof(values));
}

void CShellMenu::SetActivePlayers(int* windows) {
    for (int i = 0; i < 4; i++) {
        if (g_inputMgr.m_deviceMgr.IsReady(i) && windows[i] != 0)
            m_mp.activePlayers[i] = i;
        else
            m_mp.activePlayers[i] = -1;
    }
}

void CShellMenu::Save_ActiveWindowsFromIStudio(int* windows) {
    int count = 0;
    m_activeWindows[0] = windows[0];
    m_activeWindows[1] = windows[1];
    m_activeWindows[2] = windows[2];
    m_activeWindows[3] = windows[3];
    if (m_activeWindows[0] != 0)
        count++;
    if (m_activeWindows[1] != 0)
        count++;
    if (m_activeWindows[2] != 0)
        count++;
    if (m_activeWindows[3] != 0)
        count++;
    m_mp.activeWindowCount = count;
}

void CShellMenu::Pass_ActiveWindowsToIStudio(int* out) {
    int windows[4];

    memset(windows, 0, sizeof(windows));
    if (m_activeWindows[0] > 0)
        windows[0] = m_activeWindows[0];
    if (m_activeWindows[1] > 0)
        windows[1] = m_activeWindows[1];
    if (m_activeWindows[2] > 0)
        windows[2] = m_activeWindows[2];
    if (m_activeWindows[3] > 0)
        windows[3] = m_activeWindows[3];
    memcpy(out, windows, sizeof(windows));
}

int CShellMenu::Get_NumPlayers() {
    int count = 0;
    if (m_activeWindows[0] != 0)
        count++;
    if (m_activeWindows[1] != 0)
        count++;
    if (m_activeWindows[2] != 0)
        count++;
    if (m_activeWindows[3] != 0)
        count++;
    m_mp.activeWindowCount = count;
    return count;
}

void CShellMenu::PassMP_StatsToIStudio(int player, int* values) {
    int stats[6];
    stats[0] = m_mpStats[player].kills;
    stats[1] = m_mpStats[player].teamKills;
    stats[2] = m_mpStats[player].score;
    stats[3] = m_mpStats[player].teamScore;
    stats[4] = m_mpStats[player].deaths;
    float accuracy = 0.0f;
    if (m_mpStats[player].shotsFired > 0) {
        float hits = 0.0f;
        for (int i = 0; i < 7; i++)
            hits += m_mpStats[player].hitLocations[i];
        accuracy = hits / m_mpStats[player].shotsFired;
        if (accuracy > 1.0f)
            accuracy = 1.0f;
    }
    stats[5] = 100.0f * accuracy;
    memcpy(values, stats, 24);
}

void CShellMenu::PassMP_PrefWeaponNameToIStudio(int player, char* name) {
    int preferred = -1;
    int most = 0;
    for (int i = 0; i < 45; i++) {
        if (m_mpStats[player].weaponKills[i] > most) {
            most = m_mpStats[player].weaponKills[i];
            preferred = i;
        }
    }
    if (preferred >= 0) {
        strcpy(name, preferred + 407 < m_messages.m_count ? m_messages.m_messages[preferred + 407].m_text : 0);
        if (strstr(name, "Walther"))
            strcpy(name, "P38");
        else if (strstr(name, "Stiel Gran"))
            strcpy(name, "S. Granate");
        else if (strstr(name, "Silenced"))
            strcpy(name, "S. Pistol");
        else if (strstr(name, "Panzerschr"))
            strcpy(name, "Panzer");
        else if (strstr(name, "Gewehr"))
            strcpy(name, "Gewehr 43");
        else if (strstr(name, "Springfiel"))
            strcpy(name, "Spring.");
    } else {
        strcpy(name, "None");
    }
}

int CShellMenu::PassMP_PrefTargetToIStudio(int player, char* name) {
    int most = 0;
    int target = -1;
    for (int i = 0; i < 4; i++) {
        int count = m_mpStats[player].victims[i];
        if (count > most) {
            most = count;
            target = i;
        }
    }
    if (target >= 0)
        strcpy(name, m_mp.players[target].name);
    else
        strcpy(name, "None");
    return target;
}

void CShellMenu::PassMP_PrefHitLocationToIStudio(int player, char* location) {
    int most = 0;
    int preferred = -1;
    for (int i = 0; i < 7; i++) {
        if (m_mpStats[player].hitLocations[i] > most) {
            most = m_mpStats[player].hitLocations[i];
            preferred = i;
        }
    }
    switch (preferred) {
    case 1:
        strcpy(location, "Arm");
        break;
    case 2:
        strcpy(location, "Arm");
        break;
    case 4:
        strcpy(location, "Leg");
        break;
    case 5:
        strcpy(location, "Leg");
        break;
    case 6:
        strcpy(location, "Groin");
        break;
    case 0:
        strcpy(location, "Head");
        break;
    case 3:
        strcpy(location, "Torso");
        break;
    default:
        strcpy(location, "None");
        break;
    }
}

void CShellMenu::SetupAllPlayersButtonsForMultiplayerGame() {
    int i;

    for (i = 0; i < 4; i++) {
        if (m_activeWindows[i] != 0) {
            g_ControllerConfig.m_config = m_mp.players[i].controller;
            g_ControllerConfig.m_player = i;
            g_ControllerConfig.SetupButtonsForMultiplayerGame();
        }
    }
}

bool CShellMenu::GetSKUMode() {
    return true;
}

void CShellMenu::MoveStatsIntoProperAreaForIstudio() {
    int count = Get_NumPlayers();
    if (count < 2 || count > 3)
        return;
    {
        MPPlayerStatsView stats[4];
        memset(stats, 0, sizeof(stats));
        MPPlayerStatsView* dest = stats;
        int window = 0;
        for (int i = 0; i < count; window++, dest++) {
            if (m_activeWindows[window]) {
                memcpy(dest, &m_mpStats[i], sizeof(MPPlayerStatsView));
                i++;
            }
        }
        memcpy(m_mpStats, stats, sizeof(stats));
    }
}

// The strings of functions the linker removed (the first ones compiled): they decide where the strings after them sit.
// Not recovered source: the function only names them, and it is removed too.
#pragma exceptions off
void ShellMenuBlockItem(const void*);
void ShellMenuBlockStrings() {
    ShellMenuBlockItem("Formatting the Memory Card in Slot %c");
    ShellMenuBlockItem("will erase all previously saved data.");
    ShellMenuBlockItem("data\134objFont.gfn");
    ShellMenuBlockItem("The display mode has switched");
    ShellMenuBlockItem("to Progressive Mode.");
    ShellMenuBlockItem("to Interlaced Mode.");
    ShellMenuBlockItem("Press the A Button to continue.");
    ShellMenuBlockItem("This game can be played in Progressive Mode.");
    ShellMenuBlockItem("Press the A Button for Progressive Mode.");
    ShellMenuBlockItem("Press the B Button for Interlaced Mode.");
    ShellMenuBlockItem("Checkin Controller to see if B is pressed for progressive mode.\012");
    ShellMenuBlockItem("B Button IS DOWN!\012");
    ShellMenuBlockItem("Insufficient free files to save a new file on the");
    ShellMenuBlockItem("Insufficient free blocks to save a new file on the");
    ShellMenuBlockItem("Memory Card in Slot %c. ");
    ShellMenuBlockItem("This game requires at least 2 files and 4 blocks to");
    ShellMenuBlockItem("save, 1 file and 2 blocks are needed for the Preference");
    ShellMenuBlockItem("file and 1 file and 2 blocks for each Save Game file.");
    ShellMenuBlockItem("Existing files may be loaded and overwritten.");
    ShellMenuBlockItem("Press the B Button to manage the Memory Card");
    ShellMenuBlockItem("or press the A Button to continue.");
    ShellMenuBlockItem("Stiel Gran");
    ShellMenuBlockItem("S. Granate");
    ShellMenuBlockItem("Silenced");
    ShellMenuBlockItem("S. Pistol");
    ShellMenuBlockItem("Panzerschr");
    ShellMenuBlockItem("Gewehr 43");
    ShellMenuBlockItem("Springfiel");
    ShellMenuBlockItem("Pistola co");
    ShellMenuBlockItem("Pistola S.");
    ShellMenuBlockItem("Pistolet s");
    ShellMenuBlockItem("Pistolet S.");
    ShellMenuBlockItem("Grenade pr");
    ShellMenuBlockItem("Grenade PP");
    ShellMenuBlockItem("Fusil \340 po");
    ShellMenuBlockItem("Fusil Spri");
    ShellMenuBlockItem("Silencieux");
    ShellMenuBlockItem("PLAYER %d");
    ShellMenuBlockItem("data/start.gsh");
    ShellMenuBlockItem("data/victory.gsh");
    ShellMenuBlockItem("data/return.gsh");
    ShellMenuBlockItem("data/vict%d_%d.gsh");
    ShellMenuBlockItem("Please connect a controller to socket %d\012");
    ShellMenuBlockItem("No Controller Inserted\012");
}
#pragma exceptions reset
