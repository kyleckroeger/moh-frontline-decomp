// SProfHistBin: a profile bin's history (300 frames of SProfileBin; g_ProfileBinsHistory, one per bin); shared by every
// file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the constructor (__ct__12SProfHistBinFv), the size (7212 bytes). Inferred: the
// members (debug_prof_profilebin_ctor.cpp, which defines the constructor; the six leading shorts are not named).
#ifndef GAME_SPROFHISTBIN_H
#define GAME_SPROFHISTBIN_H

#include "game/SProfileBin.h"

struct SProfHistBin {
    SProfHistBin();

    short m_value0;
    short m_value2;
    short m_value4;
    short m_value6;
    short m_value8;
    short m_valueA;
    SProfileBin m_bins[300];                // +0x0c
};

#endif
