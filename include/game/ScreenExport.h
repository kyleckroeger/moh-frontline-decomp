// ScreenExport: the tables the screen tool exported for the shell and the pause screen (isShellGroup.cpp, ispausegroup.cpp,
// isShellLibrary.cpp, ispauselibrary.cpp) and the two pointers that select one (isexportdefs.cpp).
//
// From the original: the global names. Inferred: the two record names and their members, from the tables' contents
// (a count, then the parallel arrays) and their readers (IStudioFuncs.cpp, TibText.cpp, TibPolygon_process.cpp, ShellMenu.cpp).
#ifndef GAME_SCREENEXPORT_H
#define GAME_SCREENEXPORT_H

// A group's screens: their number and their .SCR file names.
struct ScreenInfoView {
    int count;
    const char** names;
};

// A library: its number of files, their names and a slot per file for the loaded CSprite or CFont (zero until loaded).
struct LibraryInfoView {
    int count;
    const char** names;
    long* objects;
};

extern ScreenInfoView* ScreenInfo;      // the selected group
extern LibraryInfoView* LibraryInfo;    // the selected group's libraries

#endif
