// The null font driver: a draw entry that does nothing.
#include "game/FONTDRIVER.h"

static void NULL_draw(FONT*, const FONTCHAR*, float, float) {
}

FONTDRIVER FONTnulldriver = { NULL_draw };
