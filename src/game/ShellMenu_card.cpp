// A fragment of ShellMenu.cpp (0x800e5268): CShellMenu's memory-card
// wrappers. Each selects the card port first (already current, or opened)
// and then deletes a save game, gets the next save game, rewinds the
// save-game list, checks for preferences, formats or
// checks the format; MemoryCardQueryPort only opens the slot. The file name is
// this project's; the original record is ShellMenu.cpp and
// GetWeaponMessageForTotalStats after these is not reconstructed. The classes
// and functions are named by the mangled symbols; the port selection is CShellMenu.h's
// inferred IsSlotOpen; the result types are inferred (GetNextSaveGame and IsFormated pass CMemoryCard's int through).
#include "game/CShellMenu.h"

bool CShellMenu::MemoryCardDeleteSaveGame(int port, unsigned int save) {
    if (!IsSlotOpen(port))
        return false;
    return m_card->DeleteSaveGame(save);
}

int CShellMenu::MemoryCardGetNextSaveGame(int port, unsigned int* a, unsigned int* b, char* name) {
    if (!IsSlotOpen(port))
        return 0;
    return m_card->GetNextSaveGame(a, b, name);
}

void CShellMenu::MemoryCardRewindSaveGameList(int port) {
    if (IsSlotOpen(port))
        m_card->RewindSaveGameList();
}

bool CShellMenu::MemoryCardArePrefsPresent(int port) {
    if (!IsSlotOpen(port))
        return false;
    return m_card->ArePrefsPresent();
}

bool CShellMenu::MemoryCardFormat(int port) {
    if (!IsSlotOpen(port))
        return false;
    return m_card->Format();
}

int CShellMenu::MemoryCardIsFormated(int port) {
    if (!IsSlotOpen(port))
        return 0;
    return m_card->IsFormated();
}

bool CShellMenu::MemoryCardQueryPort(int port) {
    return m_card->OpenSlot(port);
}
