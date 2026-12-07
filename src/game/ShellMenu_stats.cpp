// A fragment of ShellMenu.cpp (0x800e6950): CShellMenu's statistics counters,
// each capped at 9999999. The multiplayer records (from +5324, 256 bytes per
// player) count hits per shot location and shots fired (not once the level
// has ended) and remember who last shot a player; resetting clears four
// records and sets each last shooter to -1. The current level's counters count
// shots fired, hits, hits taken, enemies killed (and kills per weapon type of
// the first player's current weapon) and hits per shot location; resetting
// the level clears them with the level timer and flags, the secrets' status is
// read and set through ten 2-bit fields and the medals' status read from ten
// bit-fields (the seventh two bits wide). The classes,
// enums and functions are named by the mangled symbols; CShellMenu, the
// records, the weapon view and the counter names are inferred (the scene view
// only needs a size outside small data), and the unused
// bool parameters are left unnamed. The rest of the file is not part of this
// unit.

extern "C" void* memset(void*, int, unsigned long);

#include "game/CWeapon.h"


#include "game/CPlayerObject.h"


#include "game/CScene.h"


extern CScene g_scene;
extern int g_bMPEndLevel;

#include "game/CShellMenu.h"

void CShellMenu::Add_MPShotLocation(int shooter, int target, int count, EShotLocations location) {
    if (g_bMPEndLevel)
        return;
    m_mpStats[shooter].hitLocations[location] += count;
    if (m_mpStats[shooter].hitLocations[location] >= 9999999)
        m_mpStats[shooter].hitLocations[location] = 9999999;
    m_mpStats[target].lastShooter = shooter;
}

void CShellMenu::Add_MPShotFired(int player, int count) {
    if (g_bMPEndLevel)
        return;
    m_mpStats[player].shotsFired += count;
    if (m_mpStats[player].shotsFired >= 9999999)
        m_mpStats[player].shotsFired = 9999999;
}

void CShellMenu::ResetMPPlayersStats() {
    memset(m_mpStats, 0, sizeof(m_mpStats));
    m_mpStats[0].lastShooter = -1;
    m_mpStats[1].lastShooter = -1;
    m_mpStats[2].lastShooter = -1;
    m_mpStats[3].lastShooter = -1;
}

void CShellMenu::Set_shotLocation(unsigned int count, EShotLocations location, bool) {
    if (m_levelStats.m_shotLocations[location] < 9999999)
        m_levelStats.m_shotLocations[location] += count;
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

void CShellMenu::Set_hitsTaken(unsigned int count, bool) {
    if (m_levelStats.m_hitsTaken < 9999999)
        m_levelStats.m_hitsTaken += count;
}

void CShellMenu::Set_hits(unsigned int count, bool) {
    if (m_levelStats.m_hits < 9999999)
        m_levelStats.m_hits += count;
}

void CShellMenu::Set_shotsFired(unsigned int count, bool) {
    if (m_levelStats.m_shotsFired < 9999999)
        m_levelStats.m_shotsFired += count;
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

void CShellMenu::GetSecretsStatus(int* status) {
    int i;
    int value = 0;

    for (i = 0; i < 10; i++) {
        switch (i + 1) {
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
        }
        status[i] = value;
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

void CShellMenu::GetMedalStatus(int* status) {
    int value = 0;
    int i;

    for (i = 0; i < 9; i++) {
        switch (i + 1) {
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
        }
        status[i] = value;
    }
}
