// FONT_create/FONT_destroy: forward to the current font driver's hooks.
#include "game/FONTDRIVER.h"

extern "C" {
void* FONT_create(void* font) {
    if (FONTcurrentdriver->create)
        FONTcurrentdriver->create(font);
    return font;
}

void FONT_destroy(void* font) {
    if (FONTcurrentdriver->destroy)
        FONTcurrentdriver->destroy(font);
}
}
