// The mounted machine guns of a level: each links the waypoint a gunner stands at to the gun's trigger object (propdat.cpp fills the
// table, player.cpp reads it).
//
// From the original: the symbol g_pMGTriggerObject and its size (32 entries of 12 bytes). Inferred: the record.
#ifndef GAME_MGTRIGGEROBJECT_H
#define GAME_MGTRIGGEROBJECT_H

#include "game/TriggerObject_struct.h"

struct MGTriggerObjectView {
    TriggerObject_struct* waypoint;
    TriggerObject_struct* mechanic;
    int unknown08;    // only ever cleared (InitProperties)
};

extern MGTriggerObjectView g_pMGTriggerObject[32];

#endif
