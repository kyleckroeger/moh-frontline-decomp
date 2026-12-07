// A fragment of player.cpp (0x8009c6fc): CPlayerObject::DropMPDumpObject
// drops the current weapon's dump object (type and flag from the weapon's
// dump info) at the player's position with an identity rotation;
// SetMPShotLocation, when the hit counts and the player's stats counter is
// positive, maps the hit location (0-20) to a shot-location group and records
// it in the shell menu for the shooter and this player; GetPlayerName returns
// the name buffer. SetHideWeapon triggers script event 275 when a hidden
// weapon is shown and 274 when a shown one is hidden, then records the state
// (a bool bit field, bit 0x80 of +919). IsPlayerCrouching: the player is
// crouching when the flag at bit 0x80 of +918 is set or its height (+664) is
// below 0.66, or in multiplayer when the height less 0.7 is below 0.24000002
// (the constant's exact value; how the original wrote it is not known). The
// classes, functions and g_Shell (its size is its symbol's) are named by the
// symbols; members are inferred from offsets, the views (and their
// placeholder virtual slots: AsPlayerObject +156 and TriggerScriptEvent +100
// are named by the player's vtable) are not original, nor are the location
// group numbers, the event numbers or the quaternion layout (scalar first, as
// in quaternion.cpp). IsPlayerJumping returns the jump flag. PlaySounds
// sends the player's AEMS sound events: the start event, landing events
// (heavy above 4.0, light above 0.25, with a land timer that stops them),
// and footsteps paced by a timer that shortens with the speed (the speed
// scaled to 0..1); it also makes AI noise. DuckDown (only while the flag at
// bit 0x08 of +919 is set) and PeekUp set the height speed (+676) toward a
// target height blended by the fraction between the standing height 1.1 and
// the crouched height (0.7 in multiplayer, else 0). The event views, flag
// and field names are inferred, and the MSL-style inline sqrtf is as in
// bsbifunc_targetsearch.cpp. PeekLeftRight reads the peek axis (input 8,
// scaled by 1/128), sets the peeking flags (started when peeking begins),
// keeps the matrix's right vector, and turns the peek base moved along it,
// less the position and flattened, scaled to 0.0417 (over its length above
// 0.1), into the local x/y peek offsets through the matrix's fast inverse;
// the offset sums are updated in place with ox, oy, peek and len declared
// at the top (that sets the float registers). The rest of the file is not
// part of this unit.
extern bool g_bInMultiplayerMode;

void AEMS_SendEvent(void*);
void MakeNoise(class ISceneNode*, int, float, int);

struct PlayerSoundEvent {
    int type;
    int event;
    int handle;
    int unknown0c;
    int unknown10;
    int unknown14;
    int unknown18;
};


class CShellMenu;
enum EShotLocations {};

class CShellMenu {
public:
    void Add_MPShotLocation(int, int, int, EShotLocations);

    unsigned char unknown0000[0x19dc];
};

extern CShellMenu g_Shell;


class CPlayerObject;

#include "game/CVector3.h"



#include "game/CMatrix.h"


#include "game/CInputManager.h"


extern CInputManager g_inputMgr;
inline double fabs(double x) { return __fabs(x); }

#include "game/CQuaternion.h"


void CreateDumpObject(const CVector3&, const CQuaternion&, int, int);

#include "game/BSGO_Basic.h"
#include "game/CPlayerObject.h"
#include "game/CPlayerWeaponObject.h"
#include "game/CWeapon.h"
#include "game/WeaponProperties.h"

// The script object's game object at +0xc (bsbifunc_death's and bsbifunc_mpplayer's view); its GetSceneNode is the
// shooter's node, its GetScriptData the shot counter.
struct BSObject {
    unsigned char unknown00[12];
    BSGO_Basic* user;
};

struct BS_STRUCT_HitByBulletInfo_struct {
    BSObject* source;
    int hit;
    unsigned char unknown08[8];
    unsigned int location;
};

void CPlayerObject::DropMPDumpObject() {
    CPlayerWeaponObject* weapon = m_weapons[m_currentWeapon];
    if (weapon) {
        CWeapon* info = weapon->m_weapon;
        int type = info->m_properties->crc;
        int flag = info->m_reserve + info->m_loaded;
        CQuaternion rotation(0.0f, 0.0f, 0.0f, 1.0f);
        CVector3 position = m_tm.pos;
        CreateDumpObject(position, rotation, type, flag);
    }
}

void CPlayerObject::SetMPShotLocation(BS_STRUCT_HitByBulletInfo_struct* info) {
    CPlayerObject* shooter = info->source->user->GetSceneNode()->AsPlayerObject();
    if (info->hit && *(int*)m_script->user->GetScriptData() > 0) {
        int location;
        switch (info->location) {
        case 3:
        case 4:
        case 5:
            location = 1;
            break;
        case 6:
        case 7:
        case 8:
            location = 2;
            break;
        case 13:
        case 14:
        case 15:
            location = 4;
            break;
        case 16:
        case 17:
        case 18:
            location = 5;
            break;
        case 19:
        case 20:
            location = 6;
            break;
        case 0:
        case 1:
            location = 0;
            break;
        case 2:
        case 9:
        case 10:
        case 11:
        case 12:
            location = 3;
            break;
        default:
            location = 3;
            break;
        }
        g_Shell.Add_MPShotLocation(shooter->m_playerIndex, m_playerIndex, 1, (EShotLocations)location);
    }
}

char* CPlayerObject::GetPlayerName() {
    return m_name;
}

void CPlayerObject::SetHideWeapon(bool hide) {
    if (m_weaponHidden && !hide)
        TriggerScriptEvent(275, 0, false);
    else if (!m_weaponHidden && hide)
        TriggerScriptEvent(274, 0, false);
    m_weaponHidden = hide;
}

bool CPlayerObject::IsPlayerCrouching() const {
    if (g_bInMultiplayerMode) {
        bool crouching = false;
        if (m_usingMountedWeapon || m_crouchHeight - 0.7f < 0.24000002f)
            crouching = true;
        return crouching;
    }
    bool crouching = false;
    if (m_usingMountedWeapon || m_crouchHeight < 0.66f)
        crouching = true;
    return crouching;
}

unsigned char CPlayerObject::IsPlayerJumping() const {
    return m_jumping;
}

void CPlayerObject::PlaySounds(bool moving, bool start, float landSpeed, float dt) {
    if (m_soundHandle == 0)
        m_soundHandle = 1;
    if (start) {
        PlayerSoundEvent event;
        event.type = 4;
        event.event = 0;
        event.handle = m_soundHandle;
        event.unknown0c = 1;
        event.unknown10 = 0;
        event.unknown14 = 0;
        event.unknown18 = 0;
        AEMS_SendEvent(&event);
    }
    if (landSpeed > 0.25f) {
        if (landSpeed > 4.0f) {
            m_landTimer = 10;
            PlayerSoundEvent event;
            event.type = 4;
            event.handle = m_soundHandle;
            event.unknown0c = 1;
            event.unknown10 = 0;
            event.unknown14 = 0;
            event.unknown18 = 0;
            event.event = 18;
            AEMS_SendEvent(&event);
            AEMS_SendEvent(&event);
            event.event = 9;
            AEMS_SendEvent(&event);
            event.event = 20;
            AEMS_SendEvent(&event);
        } else {
            m_landTimer = 1;
        }
        MakeNoise(this, 51, 0.5f, 1);
    }
    if (m_landTimer) {
        m_landTimer -= (int)(0.5f + dt);
        if (m_landTimer <= 0) {
            PlayerSoundEvent event;
            event.type = 4;
            event.handle = m_soundHandle;
            event.unknown0c = 1;
            event.unknown10 = 0;
            event.unknown14 = 0;
            event.unknown18 = 0;
            event.event = 9;
            AEMS_SendEvent(&event);
            event.event = 20;
            AEMS_SendEvent(&event);
            m_landTimer = 0;
        }
    }
    float speed = m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y + m_velocity.z * m_velocity.z;
    if (m_onPath || speed < 1e-05f) {
        if (m_footstepTimer > 0.0f && (moving || m_climbing)) {
            PlayerSoundEvent event;
            event.type = 4;
            event.event = 4;
            event.handle = m_climbing ? 6 : m_soundHandle;
            event.unknown0c = 1;
            event.unknown10 = 0;
            event.unknown14 = 0;
            event.unknown18 = 0;
            AEMS_SendEvent(&event);
            MakeNoise(this, 51, 0.0f, 1);
        }
        m_flag397_10 = true;
        m_footstepTimer = 0.0f;
    } else {
        float scale = sqrtf(speed) / 0.08074742f;
        if (scale > 1.0f)
            scale = 1.0f;
        else if (scale < 0.0f)
            scale = 0.0f;
        if (m_footstepTimer > 0.0f)
            m_footstepTimer -= 0.016683351f * dt;
        if (m_footstepTimer <= 0.0f) {
            if (m_flag397_10 || m_climbing)
                m_footstepTimer = 0.37f;
            else
                m_footstepTimer = 1.32f - scale;
            if (moving || m_climbing) {
                PlayerSoundEvent event;
                event.type = 4;
                event.event = (int)(4.0f * scale + 4.5f);
                event.handle = m_climbing ? 6 : m_soundHandle;
                event.unknown0c = 1;
                event.unknown10 = 0;
                event.unknown14 = 0;
                event.unknown18 = 0;
                AEMS_SendEvent(&event);
                m_flag397_10 = false;
                MakeNoise(this, 51, 2.0f * speed / 0.00841961f, 1);
            }
        }
    }
}

void CPlayerObject::DuckDown(float t) {
    if (!m_canCrouch)
        return;
    float low = g_bInMultiplayerMode ? 0.7f : 0.0f;
    float high = 1.1f;
    float target = low * t + high * (1.0f - t);
    m_heightSpeed = 0.04170838f * (target - m_crouchHeight) / 0.1f;
}

void CPlayerObject::PeekUp(float t) {
    float low = g_bInMultiplayerMode ? 0.7f : 0.0f;
    float high = 1.1f;
    float target = high * t + low * (1.0f - t);
    m_heightSpeed = 0.04170838f * (target - m_crouchHeight) / 0.1f;
}

void CPlayerObject::PeekLeftRight() {
    CVector3 dir;
    CVector3 local;
    float ox;
    float oy;
    float peek;
    float len;
    peek = 0.0078125f * g_inputMgr.GetValue(m_controller, 8);
    m_peekStarted = false;
    if ((float)fabs(peek) > 0.01f) {
        if (!m_peeking)
            m_peekStarted = true;
        m_peeking = true;
    } else {
        m_peeking = false;
    }
    CVector3 right = m_tm.right;
    ((double*)&m_peekRight)[0] = ((double*)&right)[0];
    ((double*)&m_peekRight)[1] = ((double*)&right)[1];
    m_field448 = m_yaw;
    ox = peek * m_peekRight.x;
    oy = peek * m_peekRight.y;
    peek *= m_peekRight.z;
    ox += m_lastGroundPosition.x;
    oy += m_lastGroundPosition.y;
    peek += m_lastGroundPosition.z;
    CVector3 pos = m_tm.pos;
    dir.x = ox - pos.x;
    dir.y = oy - pos.y;
    dir.z = peek - pos.z;
    dir.z = 0.0f;
    len = dir.Length();
    if (len > 0.1f)
        dir *= 0.04170838f / len;
    else
        dir *= 0.04170838f;
    CMatrix inverse;
    inverse.FastInverse(m_tm);
    inverse.TransformVector(local, dir);
    m_localVelocity.x = local.x;
    m_localVelocity.y = local.y;
}
