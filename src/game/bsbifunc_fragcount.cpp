// A fragment of bsbifunc.cpp (0x800220e8): BIFunc_UpdateFragCount, which
// records a multiplayer kill. The first argument is the attacker's script
// object (none means the running object, the victim), the second the bullet
// type. In multiplayer it counts the kill in the shell (attacker and victim
// player indices) and tells both players through the prompt: a suicide gets
// message 768 on the attacker's viewport; a team kill gets 764 and the
// victim's name for the attacker, and 766, the attacker's name and (when the
// bullet type has one) the weapon's message for the victim; any other kill
// the same with 763 and 765. Then it pops its arguments. The prompt helpers,
// the .bss block and the views are as in bsbifunc_mphealth.cpp (this
// project's file names; the original record is bsbifunc.cpp). The weapon
// message is fetched after the kill message (a named local), as the original
// does. Multiplayer code: kept for completeness, the PC port has no
// multiplayer.
extern "C" {
unsigned long strlen(const char*);
char* strchr(const char*, int);
char* strncpy(char*, const char*, unsigned long);
char* strcpy(char*, const char*);
int sprintf(char*, const char*, ...);
}

class PopUpMessage {
public:
    void Set_placement(unsigned char);
    void Set_screenLocs(unsigned short, unsigned short);
    void Set_property(unsigned char);
    void Set_onScreenTime(float);
    void Set_textSize(unsigned char);
    void Set_rgba(unsigned char, unsigned char, unsigned char, unsigned char);
    void SetString(const char*);
    unsigned char unknown[0x4c];
};
class PopUpMessageHandler;
void PromptUserMessage(char*, PopUpMessageHandler*, PopUpMessage*);

/* inferred: the screen's vertical scale */
struct ScreenView {
    unsigned char unknown00[44];
    float m_scaleY;
    unsigned char unknown30[0x100];
};
extern ScreenView g_screen;
extern bool g_bInMultiplayerMode;
extern char* g_promptCursor;
extern int g_promptstart;
extern int g_prompt;
extern int g_promptColumn;
extern int g_promptMaxSize;
extern int g_promptLineWidth;

/* inferred: a built-in table entry (argument count at +12, words popped at +10) */
struct BuiltInFunction {
    unsigned char unknown00[10];
    short m_pop;
    short m_numArgs;
    unsigned char unknown0e[2];
};
extern BuiltInFunction* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

/* inferred: the user message table (entries, count at +12) */
class CUserMessageTable {
public:
    char* GetText(int id) const { return id < m_count ? m_entries[id].text : 0; }
    struct Entry {
        char* text;
        int id;
    };
    Entry* m_entries;
    unsigned char unknown04[8];
    int m_count;
};
extern CUserMessageTable umTable;

/* inferred: the file's .bss block (0x80197470, 2,936 bytes), in original order
   with size views; each 12-byte entry is the destructor-chain record the
   compiler keeps for the static object after it. No constructors, so no
   initialiser is compiled. */
struct DtorChainView {
    unsigned char data[12];
};
struct BSScheduleView {
    unsigned char data[28];
};
struct ScreenFlashView {
    unsigned char data[0x14];
};
struct HintTextView {
    unsigned char data[12];
};
static DtorChainView s_chain1000;
BSScheduleView g_DistanceToTargetSchedule;
static DtorChainView s_chain1001;
BSScheduleView g_TargetSearchSchedule;
static DtorChainView s_chain1002;
BSScheduleView g_TargetCheckSchedule;
static DtorChainView s_chain1003;
BSScheduleView g_CorpseSearchSchedule;
static DtorChainView s_chain1004;
BSScheduleView g_BuddyPlayerCheckSchedule;
static DtorChainView s_chain1005;
BSScheduleView g_MMGPointCheckSchedule;
static DtorChainView s_chain1006;
PopUpMessageHandler* g_pPopUpMessageHandler[4];
static char g_szHintBuffer[8][80];
static char g_promptBuffer[20][80];
static DtorChainView s_chain1007;
static PopUpMessage g_popUpMessage;
unsigned long g_pGenericSoundMemory[20];
ScreenFlashView g_screenflash;
HintTextView g_HintTextArray[20];

static inline void SetUpMessage(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
    g_popUpMessage.Set_placement(4);
    g_popUpMessage.Set_screenLocs(320, (unsigned short)(12.0f * g_screen.m_scaleY));
    g_popUpMessage.Set_property(1);
    g_popUpMessage.Set_onScreenTime(5.0f);
    g_popUpMessage.Set_textSize(22);
    g_popUpMessage.Set_rgba(r, g, b, a);
}

static inline void NextPromptLine() {
    g_prompt = (g_prompt + 1) % 20;
    g_promptCursor = g_promptBuffer[g_prompt];
    g_promptColumn = 0;
}

void appendMessageToPrompt(const char* text, int) {
    int length = strlen(text);
    while (length > g_promptMaxSize - g_promptColumn) {
        const char* end = text;
        while (end - text <= g_promptLineWidth - g_promptColumn) {
            const char* space = strchr(end, ' ');
            if (!space || space + 1 - text > g_promptMaxSize - g_promptColumn)
                break;
            end = space + 1;
        }
        strncpy(g_promptCursor, text, end - text);
        g_promptCursor[end - text] = 0;
        text = end;
        g_promptColumn = 0;
        g_prompt = (g_prompt + 1) % 20;
        g_promptCursor = g_promptBuffer[g_prompt];
        length = strlen(end);
    }
    strcpy(g_promptCursor, text);
    g_promptCursor += length;
    g_promptColumn += length;
}

void displayPromptBuffer(int port) {
    char* text;
    int line = g_prompt;
    while (line != g_promptstart) {
        SetUpMessage(63, 63, 63, 63);
        text = g_promptBuffer[line];
        g_popUpMessage.SetString(text);
        if (!g_bInMultiplayerMode)
            port = 0;
        if (port == -1) {
            for (int i = 0; i < 4; i++)
                PromptUserMessage(g_promptBuffer[line], g_pPopUpMessageHandler[i], &g_popUpMessage);
        } else {
            PromptUserMessage(g_promptBuffer[line], g_pPopUpMessageHandler[port], &g_popUpMessage);
        }
        line = line != 0 ? line - 1 : 19;
    }
    g_promptstart = g_prompt;
    NextPromptLine();
}

class CCollision;
class CDrawContext;
class CMatrix;
class CVector3;
class CBullet;
class CLight;

#include "game/ISceneNode.h"
#include "game/BSGO_Basic.h"
#include "game/CPlayerObject.h"

/* inferred: the script object (its class at +4 of the data at +8, the class CRC
   at +0x48; the game object at +0xc) */
struct ScriptClassView {
    unsigned char unknown00[0x48];
    int m_crc;
};
struct ScriptDataView {
    unsigned char unknown00[4];
    ScriptClassView* m_class;
};
struct BSObject {
    unsigned char unknown00[8];
    ScriptDataView* m_data;
    BSGO_Basic* user;
};
extern BSObject* g_pBSObject;

enum EScriptBulletType {};
int GetMPWeaponPrompt(EScriptBulletType);
/* inferred: g_Shell's size (addressed absolutely, not through r13) */
class CShellMenu {
public:
    void Add_MPPlayerKilled(int, int);
    unsigned char unknown[0x19dc];
};
extern CShellMenu g_Shell;

void BIFunc_UpdateFragCount(int** sp, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].m_numArgs;
    BSObject* attackerObject = (BSObject*)*(*sp - (count - 1));
    EScriptBulletType bullet = (EScriptBulletType)*(*sp - (count - 2));
    if (g_bInMultiplayerMode) {
        if (!attackerObject)
            attackerObject = g_pBSObject;
        CPlayerObject* victim = g_pBSObject->user->GetSceneNode()->AsPlayerObject();
        CPlayerObject* attacker = attackerObject->user->GetSceneNode()->AsPlayerObject();
        g_Shell.Add_MPPlayerKilled(attacker->m_playerIndex, victim->m_playerIndex);
        int weapon = GetMPWeaponPrompt(bullet);
        if (attacker->m_team == victim->m_team) {
            if (attacker != victim) {
                char text[128];
                sprintf(text, "%s%s", umTable.GetText(764), victim->GetPlayerName());
                appendMessageToPrompt(text, -1);
                displayPromptBuffer(attacker->m_viewport);
                if (weapon >= 0)
                    {
                    char* msg = umTable.GetText(766);
                    sprintf(text, "%s%s's %s", msg, attacker->GetPlayerName(), umTable.GetText(weapon));
                }
                else
                    sprintf(text, "%s%s", umTable.GetText(766), attacker->GetPlayerName());
                appendMessageToPrompt(text, -1);
                displayPromptBuffer(victim->m_viewport);
            } else {
                appendMessageToPrompt(umTable.GetText(768), -1);
                displayPromptBuffer(attacker->m_viewport);
            }
        } else {
            char text[128];
            sprintf(text, "%s%s", umTable.GetText(763), victim->GetPlayerName());
            appendMessageToPrompt(text, -1);
            displayPromptBuffer(attacker->m_viewport);
            if (weapon >= 0)
                {
                char* msg = umTable.GetText(765);
                sprintf(text, "%s%s's %s", msg, attacker->GetPlayerName(), umTable.GetText(weapon));
            }
            else
                sprintf(text, "%s%s", umTable.GetText(765), attacker->GetPlayerName());
            appendMessageToPrompt(text, -1);
            displayPromptBuffer(victim->m_viewport);
        }
    }
    *sp -= g_pBuiltInFunctions[g_iCurrentBIFIndex].m_pop;
}
