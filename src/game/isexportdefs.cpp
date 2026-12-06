// Clears the current screen and library tables. Their types are unknown.
// The file's globals in the original's section order.
void* ScreenInfo;
void* LibraryInfo;
extern void* ScreenInfo;
extern void* LibraryInfo;

void NullifyScreenAndLibrary() {
    ScreenInfo = 0;
    LibraryInfo = 0;
}
