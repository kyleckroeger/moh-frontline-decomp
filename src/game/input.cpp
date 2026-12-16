// CInputManager: per-player key value tables, rumble feedback and keymaps. Init initialises the device
// manager and updates the input (for up to 10000 tries) until any device is ready. Update refreshes
// every player's key table from the pad state through the keymap (analog bytes with dead zone and range,
// single buttons, button pairs, edge and cubic response flags). The global input manager is built
// through its device manager's constructor.
//
// CInputManager, CDeviceManager, KEYMAP, g_inputMgr and MathFunClamp are named by the symbols. The
// device record, the key and pad views and the Hi/Lo/Both helpers are inferred, not original names. A
// keymap entry maps a pad input (button bit, analog byte or button pair) to a key; 0xffff ends the list
// or leaves the key unmapped.
//
// This is the whole of input.cpp, from the last function to the first: the original was compiled with
// deferred inlining, which emits functions in reverse source order.
#include "game/CInputManager.h"
#include "game/CShellMenu.h"
#include "game/KEYMAP.h"

/* inferred: the pad state's button word and analog bytes */
struct InputPadView {
    unsigned short buttons;
    unsigned char analog[10];
};

struct InputKeyView {
    unsigned short flags;
    unsigned char deadZone;
    unsigned char field03;
    int previousValue;
    int value;
};

struct InputKeyTableView {
    InputKeyView keys[189];
};

struct InputDeviceView {
    unsigned char field0000[48];
    InputKeyTableView table;
};

extern bool g_bInMultiplayerMode;
extern bool g_unplugged;

template <class T> T MathFunClamp(T value, T low, T high) {
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

extern "C" void PADControlMotor(int, unsigned long);

/* inferred: the device's key table (CGCDevice's event table, +0x30) */
static inline InputKeyTableView* GetKeyTable(CDeviceManager* m, int player) { return (InputKeyTableView*)m->m_devices[player].m_events; }

/* inferred: inputs 3 and 2 only drive keys 142 and 143 for limited players */
static inline bool Blocked(int input, unsigned long index) {
    return (input == 3 && index != 142) || (input == 2 && index != 143);
}

/* inferred: a button pair's high and low button numbers */
static inline unsigned int Hi(unsigned int v) { return v >> 8; }
static inline unsigned int Lo(unsigned int v) { return v & 0xff; }
static inline int Both(unsigned short b, unsigned int x, unsigned int y) { return ((b & (1 << x)) != 0) & ((b & (1 << y)) != 0); }

CInputManager g_inputMgr;

void CInputManager::Init() {
    m_deviceMgr.Init();
    m_keymap = 0;
    m_anyInput = 0;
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

void CInputManager::Update(float dt) {
    unsigned int analog;
    unsigned short flags;
    m_anyInput = 0;
    m_deviceMgr.Update();
    for (int player = 0; player < 4; player++) {
        InputKeyTableView* table = GetKeyTable(&m_deviceMgr, player);
        InputPadView* pad = (InputPadView*)m_deviceMgr.GetDeviceState(player);
        unsigned long j;
        if (table && !pad) {
            for (j = 0; j < 189; j++) {
                table->keys[j].previousValue = 0;
                table->keys[j].value = 0;
            }
            continue;
        }
        for (j = 0; j < 189; j++)
            table->keys[j].value = 0;
        if (g_unplugged) {
            for (j = 0; j < 189; j++) {
                table->keys[j].previousValue = 0;
                table->keys[j].value = 0;
            }
            continue;
        }
        if (g_bInMultiplayerMode)
            m_keymap = m_playerKeymaps[player];
        if (!m_keymap)
            continue;
        for (int i = 0;; i++) {
            unsigned long index = m_keymap->entries[i].button;
            if (index == 0xffff)
                break;
            unsigned short input = m_keymap->entries[i].action;
            if (input == 0xffff) {
                table->keys[index].value = 0;
                continue;
            }
            flags = table->keys[index].flags;
            InputKeyView* key = &table->keys[index];
            analog = flags & 1;
            unsigned char raw;
            if (analog) {
                raw = pad->analog[input];
            } else if (flags & 0x10) {
                raw = Both(pad->buttons, Lo(input), Hi(input));
            } else {
                if (m_zooming[player] && (((int)input == 3 && index != 142) || ((int)input == 2 && index != 143))) {
                    key->value = 0;
                    continue;
                }
                raw = (pad->buttons & (1 << input)) != 0;
            }
            int value = raw;
            unsigned int sign = flags & 4;
            if (sign)
                value -= 128;
            if (analog) {
                int deadZone = key->deadZone;
                int range = sign ? 128 : 255;
                if (input >= 8)
                    value <<= 1;
                if (value > 0) {
                    value = range * (value - deadZone) / (range - deadZone);
                    if (value < 0)
                        value = 0;
                } else {
                    value = range * (value + deadZone) / (range - deadZone);
                    if (value > 0)
                        value = 0;
                }
                if (sign)
                    value = MathFunClamp<long>(value, -128, 127);
                else
                    value = MathFunClamp<long>(value, 0, 255);
            }
            if (flags & 8) {
                int direction = 1;
                if (value < 0) {
                    direction = -1;
                    value *= -1;
                }
                if (analog)
                    value = value * (value * (direction * value)) / 16129;
                else
                    value = value * (value * (direction * value)) / 65025;
            }
            if (flags & 2) {
                int previous = key->previousValue;
                key->previousValue = value;
                bool edge = value != 0 && value != previous;
                value = edge != 0;
            }
            if (value != 0)
                m_anyInput = 1;
            key->value = value;
        }
    }
    m_deviceMgr.UpdateActuators(dt);
}

void CInputManager::Shutdown() {
    m_deviceMgr.Shutdown();
}

void CInputManager::SetKeymap(unsigned long player, KEYMAP* keymap) {
    if (g_bInMultiplayerMode)
        m_playerKeymaps[player] = keymap;
    else
        m_keymap = keymap;
}

int CInputManager::GetValue(unsigned long player, unsigned long key) {
    InputKeyTableView* table = GetKeyTable(&m_deviceMgr, player);
    return table ? table->keys[key].value : 0;
}

bool CInputManager::GetValueAnyPlayer(unsigned long key) {
    bool down = GetValue(0, key) != 0;
    if (!down) down = GetValue(1, key) != 0;
    if (!down) down = GetValue(2, key) != 0;
    if (!down) down = GetValue(3, key) != 0;
    return down;
}

void CInputManager::ResetActuatorState(long state) {
    for (int i = 0; i < 4; i++) {
        m_deviceMgr.SetActuatorState(i, state, 0, 0.0f, 1.0f);
        if (state == 0)
            PADControlMotor(i, 2);
    }
}

void CInputManager::SetFeedback(unsigned long player, long a, long b, float c, float d) {
    bool enabled = false;

    if (g_bInMultiplayerMode) {
        if (g_Shell.m_mp.players[player].rumble)
            enabled = true;
    } else {
        enabled = m_feedback;
    }
    if (enabled && !m_feedbackOff[player])
        m_deviceMgr.SetActuatorState(player, a, b, c, d);
}

bool CInputManager::IsReady() {
    for (int i = 0; i < 4; i++) {
        if (m_deviceMgr.IsReady(i))
            return true;
    }
    return false;
}

bool CInputManager::VerifyAnalog() {
    return 1;
}

void CInputManager::Reset() {
    InputDeviceView* device = (InputDeviceView*)m_deviceMgr.m_devices;
    InputKeyTableView* table;
    int i;

    for (i = 0; i < 4; i++, device++) {
        table = &device->table;
        if (table) {
            for (int j = 0; j < 189; j++) {
                table->keys[j].value = 0;
                table->keys[j].previousValue = 0;
            }
        }
    }
}
