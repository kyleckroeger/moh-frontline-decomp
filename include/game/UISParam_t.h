// UISParam_t: one parameter word of the UI system: a slot of the script stacks, and the input and output parameter arrays a
// plug-in's process function gets (TibTextProcessFnc, TibPolyProcessFnc, GameMessage); shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: the name (DummyPluginProcessFnc__FPvUlUlP10UISParam_tP10UISParam_t and the others). Inferred: the members, from
// the plug-ins (a long) and the script interpreter (UISStack.c: the other readings of a slot). The pointers are 32 bits
// in the slot (GAME_PTR32).
#ifndef GAME_UISPARAM_T_H
#define GAME_UISPARAM_T_H

#include "game/GamePtr32.h"

struct UISString_t;

union UISParam_t {
    long value;
    unsigned long u;
    float f;
    GAME_PTR32(void) p;
    GAME_PTR32(UISParam_t) params;
    GAME_PTR32(long) words;
    GAME_PTR32(char) chars;
    GAME_PTR32(UISString_t) string;
};

#endif
