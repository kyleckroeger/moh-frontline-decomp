// ShellMenu.cpp: CShellMenu::MemoryCardAutoLoad. Class layouts are inferred views of what this function
// uses. ShellMenu_block.h recreates the constant block its offsets depend on.
#include "ShellMenu_block.h"

void* TLT_LoadFileNormal(const char*, int*, int);
#include "game/CFont.h"
#include "game/CScreen.h"



#include "game/CInputManager.h"

#include "game/CUserMessageTable.h"
void WaitRenderList();
void WaitScreen();
void SendRenderList();
void MohDVDErrorTask(int, int);
extern CScreenFieldMode g_screen;
extern CInputManager g_inputMgr;
extern "C" {
int sprintf(char*, const char*, ...);
int strncmp(const char*, const char*, unsigned long);
}
void DebugMsg(const char*, ...);
void TLT_CloseFile(void*);

#include "game/CMemoryCard.h"

#include "game/CShellMenu.h"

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
