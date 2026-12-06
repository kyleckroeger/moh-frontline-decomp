// A fragment of player.cpp (0x8009d810): CPlayerObject::StartDeathSequence.
// Runs once (while the death timer at +952 is still zero): the player is
// marked dying and its state set to 25; the current weapon's flag is
// cleared, the weapon is fired once with shoot type 1 and its attachment's
// value at +648 reset; the death timer starts at 180, a flag at +918 is
// cleared and, when the flag tested at +919 is set, two flags at +917 are
// raised and the value at +676 is set to minus 0.02666667 in multiplayer or
// minus 0.07333334 otherwise; outside multiplayer the screen fades out
// through a function-static CFadeOut (from transparent to half-opaque black
// over 180) and the game pauses with state 7; finally the pair at +668 is
// copied to +4796. The fade's guard is a one-byte .sbss object at an odd
// address. CFadeOut's weak table is a duplicate: the original kept Moh2.cpp's
// copy. The file name is this project's; the original record is player.cpp. The classes, functions and globals are named by the symbols;
// the members, the flag positions (from the masks), the shoot-type and pause
// values and the CFadeOut constructor are inferred, and the constants are
// entries of the file's .sdata2 pool.
#include "game/CColor.h"


class CFaderControl {
public:
    CFaderControl(CColor, CColor, float);
    virtual void Update(float);

    CColor m_from;
    CColor m_to;
    float m_duration;
    float m_time;
};

class CFadeOut : public CFaderControl {
public:
    CFadeOut() : CFaderControl(CColor(0, 0, 0, 0), CColor(0, 0, 0, 128), 180.0f) {}
};

class CFader {
public:
    static void SetControl(CFaderControl*);
};

enum PauseState {};

class Pause {
public:
    void SetState(PauseState);

    unsigned char unknown00[152];
};

extern Pause g_Pause;
extern bool g_bInMultiplayerMode;

#include "game/CPlayerWeaponObject.h"

/* Inferred: the weapon attachment's value at +648. */
struct WeaponAttachmentView {
    unsigned char unknown000[648];
    float value288;
};



#include "game/CPlayerObject.h"


void CPlayerObject::StartDeathSequence() {
    if (m_deathTime != 0.0f)
        return;
    m_dead = true;
    m_collisionId = (EClsnId)25;
    if (m_currentWeapon >= 0) {
        m_weapons[m_currentWeapon]->m_drawEnabled = false;
        m_weapons[m_currentWeapon]->Shoot((EWeaponShootType)1, 0);
        WeaponAttachmentView* attachment = (WeaponAttachmentView*)(m_weapons[m_currentWeapon]->m_weapon);
        if (attachment)
            attachment->value288 = 0.0f;
    }
    m_deathTime = 180.0f;
    m_flag396_01 = false;
    if (m_canCrouch) {
        m_crouched = true;
        m_crouchStarted = true;
        m_heightSpeed = -(g_bInMultiplayerMode ? 0.02666667f : 0.07333334f);
    }
    if (!g_bInMultiplayerMode) {
        static CFadeOut fadeOut;
        CFader::SetControl(&fadeOut);
        g_Pause.SetState((PauseState)7);
    }
    m_startYaw = m_yaw;
    m_startPitch = m_pitch;
}
