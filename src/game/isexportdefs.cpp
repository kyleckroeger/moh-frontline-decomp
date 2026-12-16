// Clears the current screen and library tables. Their types are unknown.
// The file's globals in the original's section order.
#include "game/ScreenExport.h"

ScreenInfoView* ScreenInfo;
LibraryInfoView* LibraryInfo;

void NullifyScreenAndLibrary() {
    ScreenInfo = 0;
    LibraryInfo = 0;
}
