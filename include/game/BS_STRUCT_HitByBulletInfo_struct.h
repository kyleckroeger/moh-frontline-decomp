// BS_STRUCT_HitByBulletInfo_struct: the script event block for a hit by a bullet or an explosion (24 bytes,
// BSEventGetEventMemoryBlock(24)); shared by every file that raises or reads it (PortReadiness step 3.3).
//
// From the original: the name (SetMPShotLocation__13CPlayerObjectFP32BS_STRUCT_HitByBulletInfo_struct). Inferred: the
// members and their names (the raisers' views agree on the layout).
#ifndef GAME_BS_STRUCT_HITBYBULLETINFO_STRUCT_H
#define GAME_BS_STRUCT_HITBYBULLETINFO_STRUCT_H

struct BSObject;

struct BS_STRUCT_HitByBulletInfo_struct {
    BSObject* m_shooter;                    // +0x00: the firer's script object, or 0
    int m_damage;
    int m_side;                             // +0x08: the side (direction) the hit came from
    int m_type;                             // +0x0c: the script bullet (damage) type
    int m_part;                             // +0x10: the part (location) hit
    int m_hitCount;                         // +0x14: hits in the current burst
};

#endif
