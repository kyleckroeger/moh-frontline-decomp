// A fragment of input.cpp (0x80085144); the file name is this project's.
// CInputManager::Init initialises the device manager, clears the keymap, the
// byte at +0x2444, m_inverted and m_zooming, enables feedback, then updates the
// input (for up to 10000 tries) until any device is ready (IsReady, defined
// earlier in the file and inlined: defined here again, so its copy is a file
// duplicate of input_manager's, stripped with its extab entries) and clears
// the per-player keymaps. CInputManager is the shared header's (the device
// manager is its member at +0). The file is compiled with -inline
// deferred,auto. The rest of the file is in other units.
#include "game/CInputManager.h"

bool CInputManager::IsReady() {
    for (int i = 0; i < 4; i++) {
        if (m_deviceMgr.IsReady(i))
            return true;
    }
    return false;
}

void CInputManager::Init() {
    m_deviceMgr.Init();
    m_keymap = 0;
    field2444 = 0;
    m_feedback = true;
    m_inverted = false;
    m_zooming[0] = 0;
    m_zooming[1] = 0;
    m_zooming[2] = 0;
    m_zooming[3] = 0;
    for (int i = 0; i < 10000; i++) {
        Update(0.0f);
        if (IsReady())
            break;
    }
    m_playerKeymaps[0] = 0;
    m_playerKeymaps[1] = 0;
    m_playerKeymaps[2] = 0;
    m_playerKeymaps[3] = 0;
}
