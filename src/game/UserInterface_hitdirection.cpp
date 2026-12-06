// A fragment of UserInterface.cpp (0x800ba8c0): UserInterface::AddHitDirection shows a hit indicator: for directions 1 to 4
// its timer (+0x7a8, by direction - 1) is set to 3 (the view is inferred). The classes
// and functions are named by the symbols. The rest of the file is in other
// units.
#include "game/UserInterface.h"


void UserInterface::AddHitDirection(unsigned int direction) {
    if (direction >= 1 && direction <= 4)
        m_hits[direction - 1] = 3.0f;
}
