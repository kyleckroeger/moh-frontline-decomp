// FONT_installdriver: select the font driver.
#include "game/FONTDRIVER.h"

extern "C" {
/* The current driver starts as the null driver (fontnull.cpp). */
FONTDRIVER* FONTcurrentdriver = &FONTnulldriver;
FONTDRIVEREXT FONTcurrentdriverext = {0};

void FONT_installdriver(FONTDRIVER* driver) {
    FONTcurrentdriver = driver;
}
}
