// SProfileBin: one bin of the debug profiler (g_ProfileBins[31]): its parent bin, name, accumulated ticks and call
// count; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the weak constructor (mangled names; it sets the parent to -1 and clears the rest),
// the size (24 bytes, g_ProfileBins is 31 of them). Inferred: the members and their names (debug_prof.cpp's Set for the
// parent and name; the cdbobject_* timers for m_time and m_count).
#ifndef GAME_SPROFILEBIN_H
#define GAME_SPROFILEBIN_H

struct SProfileBin {
    SProfileBin();
    // Inferred inline (no symbol), defined by debug_prof.cpp (z3).
    inline void Set(const char* name, int parent);

    int m_parent;                           // +0x00: -1 for a root bin
    const char* m_name;
    unsigned int m_time;                    // +0x08: ticks accumulated (OSGetTick differences)
    unsigned int m_field0c;
    unsigned int m_field10;
    unsigned int m_count;                   // +0x14: calls counted
};

extern SProfileBin g_ProfileBins[31];

#endif
