// CObstacleAvoidance: an AI object's steering around obstacles (ObstacleAvoidance.cpp): 13 test lines, each with its
// clear distance and end point at three height levels, in two grids (the finished one and the one being filled).
//
// From the original: the names, the out-of-line functions and the grids' 13 entries (the constructor's calls). Inferred:
// the members and the inline helpers (no symbols).
#ifndef GAME_COBSTACLEAVOIDANCE_H
#define GAME_COBSTACLEAVOIDANCE_H

#include "game/CAIFilterRealPosition.h"

class CAIObject;

class CObstacleGridEntry {
public:
    CObstacleGridEntry();
    ~CObstacleGridEntry();
    /* Inferred: the blocked flags as a mask (bit 0 = height level 2). */
    bool IsBlocked() const { if (m_blocked[2]) return true; return false; }
    int GetBlockedMask() const {
        int mask = 0;
        if (IsBlocked())
            mask = 1;
        if (m_blocked[1])
            mask += 2;
        if (m_blocked[0])
            mask += 4;
        return mask;
    }
    /* Inferred: each direction's distance, blocked when below the range. */
    void Set(int i, float distance, float range) {
        m_distance[i] = distance;
        if (distance < range)
            m_blocked[i] = true;
        else
            m_blocked[i] = false;
    }
    /* Inferred: every direction at the same distance, at one position. */
    void Reset(float distance, float range, const CAIFilterRealPosition& position) {
        for (int i = 0; i < 3; i++) {
            m_distance[i] = distance;
            if (distance < range)
                m_blocked[i] = true;
            else
                m_blocked[i] = false;
        }
        float y;
        float z = position.z;
        y = position.y;
        float x = position.x;
        m_position.x = x;
        m_position.y = y;
        m_position.z = z;
    }

    float m_distance[3];
    bool m_blocked[3];
    unsigned char unknown0f[1];
    CAIFilterRealPosition m_position;
} __attribute__((aligned(8)));

class CObstacleAvoidance {
public:
    void DetermineNewObjectivePosition(CAIFilterRealPosition&);
    void RunEnvironmentCollisionChecks();
    void PrepareForAvoidance(CAIFilterRealPosition&);
    ~CObstacleAvoidance();
    CObstacleAvoidance();
    /* Inferred helpers of DetermineNewObjectivePosition. */
    bool HasClearance() const {
        if (0.0f == m_clearanceSquared)
            return false;
        return true;
    }
    bool IsClear(float distance, int line) const {
        if (distance < m_grid[line].m_distance[1] && distance < m_grid[line].m_distance[1] && distance < m_grid[line].m_distance[2])
            return true;
        return false;
    }
    bool ShouldAvoid(int line, int mask) const {
        bool has = HasClearance();
        if (!has)
            return false;
        if (line != 5)
            return false;
        switch (mask) {
        case 0:
        case 1:
        case 5:
        case 7:
            return false;
        case 2:
        case 3:
        case 6:
            return false;
        }
        if (m_grid[line].m_distance[0] < 0.25f + m_clearanceSquared)
            return false;
        return true;
    }

    unsigned short m_line;
    short m_counters[3];
    short m_balance;
    unsigned char unknown00a[2];
    float m_range;
    float m_scale;
    unsigned char unknown014[4];
    CObstacleGridEntry m_grid[13];
    CObstacleGridEntry m_previousGrid[13];
    float m_ceilingDistance;
    float m_floorDistance;
    float m_height;
    int m_heightLevel;
    CAIFilterRealPosition m_position;
    CAIFilterRealPosition m_avoidPosition;
    CAIObject* m_owner;
    float m_unknown38c[2];
    float m_clearanceSquared;               // +0x394: 0 when no clearance was asked for
    int m_state;
    int m_side;
};

#endif
