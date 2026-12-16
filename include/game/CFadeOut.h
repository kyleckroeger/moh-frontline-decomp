// CFadeOut: the fade to half-transparent black at the end of a level or a life (CFaderControl.h), over 180 frames.
//
// From the original: the name and the base (the RTTI record and the table, __vt__8CFadeOut). The constructor is inline
// there (no symbol): its body is Moh2.cpp's and player.cpp's common one.
#ifndef GAME_CFADEOUT_H
#define GAME_CFADEOUT_H

#include "game/CFaderControl.h"

class CFadeOut : public CFaderControl {
public:
    CFadeOut() : CFaderControl(CColor(0, 0, 0, 0), CColor(0, 0, 0, 128), 180.0f) {}
};

#endif
