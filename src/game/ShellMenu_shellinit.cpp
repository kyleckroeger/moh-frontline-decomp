// A fragment of ShellMenu.cpp (0x800e752c): CShellMenu::ShellInit. It shows the start screen
// (start, victory, return or the per-mission victory sprite, by LoadElf's state) as a full-screen
// quad for two frames, then creates the memory card, reads the shell menu section of the config
// file (stream file name, prompts), loads the shell big file and starts the studio, picks the
// first studio screen (14/15 after a mission, 35 for a campaign's last stage, 42 when its stats are
// ready), loads the sound modules, initialises the card and runs the boot-up check and auto
// load when not returning, then loads the 'unplugged' sprite, the object font, the unlocked
// levels and the controller configuration, and resets volumes and the multiplayer stats.
// Class layouts are inferred views of what this function uses. ShellMenu_block.h recreates the
// constant block its offsets depend on; the quad is the block's table after the briefing quad
// (white vertices). Register shape: the start file comes through two returning inlines
// (StartFile -> StartScreen) and the two-frame loop is an inline (BootPolys) so that its counter
// is numbered above the start file's temporaries; the last-stage screen is a ternary temp
// (research/notes/matching-rules.md, coalescing sweep 2026-11-29).
#include "ShellMenu_block.h"
extern "C" {
int sprintf(char*, const char*, ...);
char* strcpy(char*, const char*);
void* memset(void*, int, unsigned long);
}
void* TLT_LoadFileNormal(const char*, int*, int);
void* DWI_alloc(const char*, int, int);
void UpdateREAL();
void WaitRenderList();
void WaitScreen();
void SendRenderList();
void LoadShellBigFile();
void LoadShellSoundModules();
#include "game/CFont.h"
#include "game/CScreen.h"

class LoadElf {
public:
    static LoadElf* Get();
    unsigned char unknown0000[12288];
    int m_state;
    int m_currentMission;
    int m_currentStage;
};

#include "game/CSprite.h"

#include "game/CInputManager.h"

#include "game/CMemoryCard.h"
class CConfigFile {
public:
    CConfigFile(const char*);
    ~CConfigFile();
    bool SetSection(const char*);
    bool GetBool(const char*, bool);
    bool GetString(const char*, char*, int);
    unsigned char unknown[788];
};
#include "game/CUserMessageTable.h"
#include "game/IStudio.h"
class CDualConfig {
public:
    void Init();
    unsigned char unknown[60];
    CUserMessageTable* m_messages;
};
extern CInputManager g_inputMgr;
extern CScreenFieldMode g_screen;
extern char g_soundStreamFilename[];
// ShellMenu.cpp's first .sdata global (its section symbol opens at g_NumPlayers); the
// fragment that defines it is inferred (research/notes/unowned-data.md, "owner inferred").
int g_NumPlayers = 1;
extern const char* g_ConfigFilename;
extern CDualConfig g_ControllerConfig;

#include "game/CShellMenu.h"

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
        int stage = LoadElf::Get()->m_currentStage;
        sprintf(name, "data/vict%d_%d.gsh", LoadElf::Get()->m_currentMission, stage);
        return name;
    }
    }
}

static inline const char* StartFile(char* name) { return StartScreen(name); }
static inline bool IsZero(int d) { return d == 0; }

static inline void BootPolys(CSprite* sprite, _spritepolyvert* verts) {
    for (int i = 0; i < 2; i++) {
        sprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
        UpdateREAL();
        WaitRenderList();
        WaitScreen();
        SendRenderList();
        g_inputMgr.Update(1.0f);
    }
}
void CShellMenu::ShellInit(unsigned long time) {
    char name[28];
    const char* file;
    CSprite* sprite;
    file = StartFile(name);
    sprite = new CSprite(file, (CSprite::ESpriteLoadType)1, (ERenderPriority)52);
    SMBQuad quad = s_unusedQuad;
    BootPolys(sprite, quad.v);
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
    int unlocked[24];
    memset(unlocked, 0, sizeof(unlocked));
    GetLevelUnlockedStatus(unlocked);
    if (m_dataLoaded && m_complete)
        GetNextLevel();
    g_ControllerConfig.m_messages = &m_messages;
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
