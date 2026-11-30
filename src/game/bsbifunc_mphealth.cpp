// A fragment of bsbifunc.cpp (0x8001ebf8): BIFunc_MPAddPlayerHealth, the
// multiplayer health pick-up. It gives the object's player (the first
// argument's game object, as a player) the second argument's amount through
// AddHealth with the running script object's class CRC; if that took, the CRC
// picks a user message (266 for two pick-up kinds, 267 or 268), which is
// appended to the prompt and shown on that player's viewport. Then it pops its
// arguments and leaves the result on the script stack (through a memory
// copy, as the original's stack slot shows). appendMessageToPrompt and
// displayPromptBuffer are compiled here only so they are inlined as in the
// original; their placed copies come from the bsbifunc_appendprompt and
// bsbifunc_promptbuffer units. The file name is this project's; the original
// record is bsbifunc.cpp. The prompt buffer, the handlers and the pop-up
// message belong to the file's .bss block, reached from its base register, so
// the block is defined here in original order with size views and pooled; the
// bsbifunc.cpp unit places it. The built-in table entry, the message table,
// the screen and script object views are inferred. Multiplayer code: kept for
// completeness, the PC port has no multiplayer.
extern "C" {
unsigned long strlen(const char*);
char* strchr(const char*, int);
char* strncpy(char*, const char*, unsigned long);
char* strcpy(char*, const char*);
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

void BIFunc_MPAddPlayerHealth(int** sp, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].m_numArgs;
    BSObject* object = (BSObject*)*(*sp - (count - 1));
    int amount = *(*sp - (count - 2));
    CPlayerObject* player = object->user->GetSceneNode()->AsPlayerObject();
    int added = player->AddHealth(g_pBSObject->m_data->m_class->m_crc, amount, 0);
    if (added) {
        int message = -1;
        switch (g_pBSObject->m_data->m_class->m_crc) {
        case 0x598e4105:
        case 0x72441aa1:
            message = 266;
            break;
        case 0x10efeba2:
            message = 267;
            break;
        case -0x8452247:
            message = 268;
            break;
        }
        if (message >= 0) {
            appendMessageToPrompt(umTable.GetText(message), -1);
            displayPromptBuffer(player->m_viewport);
        }
    }
    *sp -= g_pBuiltInFunctions[g_iCurrentBIFIndex].m_pop;
    **sp = *(int*)&added;
}
