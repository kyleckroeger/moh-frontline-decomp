// SNDCTRL_getprogvol: a voice's program volume (-8 when the handle has no voice).
#include "game/SNDSystem.h"

int SNDVOICEI_get(int);

extern "C" int SNDCTRL_getprogvol(int handle) {
    int voice = SNDVOICEI_get(handle);

    if (voice < 0)
        return -8;
    return sndgs.voices[voice].volume >> 16;
}
