// The EA system module's critical section (system.cpp, gcSystem.cpp): a mutex, its owner thread and a count.
//
// From the original: the size (_SysCS is 36 bytes) and the functions. Inferred: the records.
#ifndef GAME_SYSCRITICALSECTION_H
#define GAME_SYSCRITICALSECTION_H

struct OSThread;

struct MUTEXView {
    unsigned char unknown00[28];
};

struct SysCriticalSectionView {
    MUTEXView mutex;
    OSThread* owner;
    int count;
};

#endif
