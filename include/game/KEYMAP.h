// KEYMAP: a player's controller mapping (64 button-to-action pairs; g_config_keymap, one per player, set with
// CInputManager::SetKeymap); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name (SetKeymap__13CInputManagerFUlP6KEYMAP) and the size (260 bytes, g_config_keymap / 4).
// Inferred: the members and their names (keymap.cpp, which defines the tables).
#ifndef GAME_KEYMAP_H
#define GAME_KEYMAP_H

// One mapping: the device button (or key) and the input action it drives.
struct KeyMapEntry {
    unsigned short button;
    unsigned short action;
};

struct KEYMAP {
    int unknown00;
    KeyMapEntry entries[64];
};

extern KEYMAP g_config_keymap[4];

#endif
