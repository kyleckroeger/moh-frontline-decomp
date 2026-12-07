// UISString_t: a UI system string parameter (its length and characters; UISStringFormat and the plug-ins' string
// parameters); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name (UISStringFormat__FP12UISScrData_tP11UISString_tP11UISString_tUlP10UISParam_t).
// Inferred: the members (TibText.cpp's and GameMessage.cpp's views).
#ifndef GAME_UISSTRING_T_H
#define GAME_UISSTRING_T_H

struct UISString_t {
    unsigned char unknown00[4];
    unsigned long length;                   // +0x04
    char* chars;                            // +0x08
};

#endif
