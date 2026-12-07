// A fragment of ShellMenu.cpp (0x800e5a14): CShellMenu::GetCumulativeStats,
// CShellMenu::GetLevelStats and CShellMenu::CalculateLevelStats.
// GetCumulativeStats finishes the running totals for the studio: the total
// accuracy, the favourite weapon (most kills over the 45 weapons), a new
// evaluation (the most-hit body location times five plus a random 0-4) when
// shots were fired since the last call, then fills 16 values (shots, hits,
// accuracy, favourite weapon, hits taken, kills, hits per body location,
// evaluation) clamped to 9999999 into the same table GetLevelStats fills.
// GetLevelStats finishes a level's statistics for the results screen. It walks the
// objective list (counting finished objectives into a value it never uses),
// rates the level outside mission 7 (three stars for 95% of the enemies
// killed with the level's finishing health at least 75, two for 95%, else
// one) and records the rating, then fills the 21 values the studio shows
// (level number, rating, kills, shots, hits, accuracy, favourite weapon, hits
// per body location, evaluation, minutes rounded to the nearest, whether a
// medal or movie was unlocked) clamped to 9999999, and adds the level's
// counts into the running totals.
// CalculateLevelStats computes the level's accuracy, logs and picks the
// favourite weapon, the evaluation (most-hit location times five plus a
// random 0-4) and the level time in minutes rounded to the nearest.
// Both most-hit searches reuse the weapon search's 'most' and 'weapon'
// variables (the reused variables give the original's shared zero register).
// The classes, functions and globals are named by the mangled symbols; the
// members, the objective list view and the unused
// objective count are inferred.
extern "C" int rand();
void iDebugMsg(const char*, ...);

struct ObjectiveView {
    int state;
    unsigned char unknown04[12];
};

struct ObjectiveListView {
    unsigned int m_count;
    ObjectiveView m_objectives[16];
};

extern ObjectiveListView theObjectiveList;

#include "game/CShellMenu.h"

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
