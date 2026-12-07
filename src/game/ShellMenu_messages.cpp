// A fragment of ShellMenu.cpp (0x800e558c): CShellMenu's stats messages. The
// weapon messages pick the weapon with the most kills (the first of equal
// counts; strings from 407 in the shell's string table), the evaluation
// messages one of five strings (from 372) for the largest evaluation count,
// chosen at random for the level; the totals' evaluation message is stored
// earlier and is empty when every count is zero, and both are empty without
// the record's first count. Two stats records of the same layout, for the
// totals at +44 and the level at +288, keep the chosen message indices. The
// file name is this project's; the original record is ShellMenu.cpp.
// CShellMenu and the functions are named by the mangled symbols; the members,
// the records (ShellStatsView), the string table (CUserMessageTable) and its
// inline lookup are inferred (the shared CShellMenu.h; names not original).
extern char* emptyString;


extern "C" int rand();

#include "game/CShellMenu.h"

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
