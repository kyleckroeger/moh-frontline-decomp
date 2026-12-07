// BulletHitEvent: the script event block for a bullet hit (24 bytes, BSEventGetEventMemoryBlock(24)); shared by every
// file that raises it (PortReadiness step 3.3).
//
// Inferred: the name, the members and their names (no symbol; the raisers' views agree on the layout).
#ifndef GAME_BULLETHITEVENT_H
#define GAME_BULLETHITEVENT_H

struct BSObject;

struct BulletHitEvent {
    BSObject* m_shooter;                    // +0x00: the firer's script object, or 0
    int m_damage;
    int m_side;                             // +0x08: the side (direction) the hit came from
    int m_type;                             // +0x0c: the script bullet (damage) type
    int m_part;                             // +0x10: the part (location) hit
    int m_hitCount;                         // +0x14: hits in the current burst
};

#endif
