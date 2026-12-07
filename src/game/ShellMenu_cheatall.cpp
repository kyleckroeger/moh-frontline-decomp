// A fragment of ShellMenu.cpp (0x800dfca8): CShellMenu::ActivateCheatNamed_All
// unlocks everything: every level of the six missions gets three stars and
// is unlocked, the ten medals and ten secrets are awarded (each through a
// switch over its number), all seventeen movies are unlocked, the unused
// level entries are cleared again and the all-unlocked flag is set. The
// class and functions are named by the mangled symbols; the members (bit
// fields at their offsets) and the level bit-set views are inferred.
#include "game/CShellMenu.h"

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
