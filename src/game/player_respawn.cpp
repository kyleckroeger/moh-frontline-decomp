// A fragment of player.cpp (0x800a68cc): CPlayerObject::Respawn and Init.
// Respawn: unless the multiplayer level is ending, the player's script data
// takes its handicap (multiplayer: from the shell's table; else the script
// core's flags, or 255), and the player's state is reset: the height (1.1),
// the local capsule's line from the origin to that height, the bounding box
// (unit basis, 0.75 x 1.5 x 0.6, centred at (0.25, 0.7, -0.1)), the fire
// delay (RESPAWN_FIRE_DELAY), the state flags of +916..+920 and a number of
// timers, counters and vectors; the controller's rumble byte is cleared, the
// multiplayer data is reinitialised from the shell's player entry and the
// player restarts at its restart point.
// Init: initialises the interface, the same height, capsule line and box
// (after a Reset), and outside multiplayer creates a player weapon object
// for each weapon resource of the level (type from GetWeaponInfoByCRC,
// hidden, sharing the player's local and world boxes), topping up their
// ammunition from the previous level's when the shell says so; it creates
// three infinite-ammunition weapons, reads three values and the script
// explosion scales from the level resource, initialises the hearing volume
// (PlayBulletWhizBys), caches the screen size, resets the state as Respawn
// does (with a few differences), starts crouched when the player resource
// says so, creates the shared mounted-gun crosshair sprite in its static
// memory and the muzzle-flash sprite, and clears the controller and restart
// point. The class, functions and globals are named by the mangled symbols;
// the members, flags, resource layouts and views are inferred (Float3::Set
// is an inferred inline: its arguments are evaluated before the stores).
// CVector3 has a user copy constructor copying the two doublewords one by
// one: it builds by-value temporaries in place yet leaves the dead
// parameter copies of the inlined CLine3 constructor (an implicit copy
// gives the latter but not the former). The constants are entries of the
// file's .sdata2 pool and the sprite name a .rodata pool entry. The rest of
// the file is in other units.
#include "game/LevelFileContents.h"


#include "game/CVector3.h"


#include "game/CLine3.h"



#include "game/CVolBox.h"


#include "game/BPDRecords.h"

struct TriggerObject_struct {
    unsigned char unknown00[4];
    MOH_core_Struct* core;
};

#include "game/BSGO_Basic.h"


struct BSObject {
    unsigned char unknown00[8];
    TriggerObject_struct* trigger;
    BSGO_Basic* user;
};

struct MPPlayerData;

#include "game/CWeapon.h"

class CShellMenu {
public:
    int Get_currentMission();
    int Get_currentStage();
    bool ShouldIUsePlayersFinishedLevelData(int, int);
    int GetPlayersFinishedLevelAmmo(int, int, EWeaponTypes);

    unsigned char unknown0000[5148];
    int m_mission;
    int m_stage;
    unsigned char unknown1424[24];
    unsigned int m_handicaps[4];
    unsigned char m_players[4][28];
};

struct InputManagerView {
    unsigned char unknown0000[9286];
    unsigned char m_rumble[4];
};

extern int g_bMPEndLevel;
extern bool g_bInMultiplayerMode;
extern CShellMenu g_Shell;
extern InputManagerView g_inputMgr;
extern int RESPAWN_FIRE_DELAY;
void RestartPlayer(int);

#include "game/ISceneNode.h"


/* inferred: three floats set together */
struct Float3 {
    void Set(float ax, float ay, float az) {
        x = ax;
        y = ay;
        z = az;
    }

    float x;
    float y;
    float z;
};

class IMovingSceneNode;
class CBullet;
enum EObjectClass {};

#include "game/CSprite.h"
#include "game/CScreen.h"
#include "game/CPlayerWeaponObject.h"

class CAnimObjectFactory {
public:
    CAnimObject* AllocateObject(unsigned long, EObjectClass);

    unsigned char unknown00[16];
};

extern CAnimObjectFactory g_AnimObjFactory;



class CWeaponFactory {
public:
    CWeapon* CreateWeapon(EWeaponTypes, ISceneNode*, int);

    unsigned char unknown00[16];
};

extern CWeaponFactory g_WeaponFactory;


#include "game/CPlayerObject.h"


void PlayBulletWhizBys(IMovingSceneNode*, CBullet*);

extern CScreen* g_pScreen;
extern int g_cScreenWidth;
extern int g_cScreenHeight;
extern CSprite* g_pMGCrossHair;
extern unsigned char g_pMGCrossHairMem[100];
// player.cpp's first .sbss globals: the level's explosion scales for the player.
float g_fScriptExplosionVelocityScaleOnPlayer;
float g_fScriptExplosionHeightScaleOnPlayer;



void CPlayerObject::Respawn() {
    if (!g_bMPEndLevel) {
        BSObject* script = (BSObject*)(GetScriptObject());
        if (script) {
            MOH_mechanic_Struct* core = (MOH_mechanic_Struct*)script->trigger->core; // the player's record
            unsigned int* data = (unsigned int*)script->user->GetScriptData();
            if (g_bInMultiplayerMode)
                *data = g_Shell.m_handicaps[m_controller];
            else if (core)
                *data = core->health;
            else
                *data = 255;
        }
        m_mgIndex = -1;
        m_collisionId = (EClsnId)1;
        m_localVolume3 = 0;
        m_worldVolume3 = 0;
        m_localCapsule.m_radius = 0.4f;
        m_crouchHeight = 1.1f;
        m_localCapsule.m_line = CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, m_crouchHeight));
        m_boxA.SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
        m_boxA.SetWidth(0.75f);
        m_boxA.SetHeight(1.5f);
        m_boxA.SetDepth(0.6f);
        m_boxA.SetCenter(CVector3(0.25f, 0.7f, -0.1f));
        m_lastMG = 0;
        m_currentWeapon = -1;
        m_fireDelay = -1.0f;
        m_grenadeHoldTime = -1.0f;
        m_respawnFireDelay = RESPAWN_FIRE_DELAY;
        m_flag394_04 = 0;
        m_flag397_02 = 0;
        m_crouched = 0;
        m_crouchStarted = 0;
        m_canCrouch = 1;
        m_motionShaking = 0;
        m_cameraShaking = 0;
        m_onPath = 0;
        m_climbing = 0;
        m_flag395_01 = 0;
        m_fallStartZ = 0.0f;
        m_usingMountedWeapon = 0;
        m_mountingMG = 0;
        m_collided = 1;
        m_flag396_01 = 1;
        m_noExplosionPush = 0;
        m_weaponHidden = 0;
        m_wielding = 0;
        m_fallingDamage = 1;
        m_flag397_10 = 1;
        m_delta = 1.0f;
        m_footstepTimer = 0.0f;
        m_mountedWeapon = 0;
        m_triggerChecks = 1;
        m_superAim = 0;
        m_speedState = 0;
        m_recoil = 0.0f;
        m_lastPitch = 0.0f;
        m_recoilStep = 0.0f;
        m_value7c0 = 0.0f;
        m_value7c4 = 0;
        m_fov = 35.0f;
        m_zoomFov = 35.0f;
        m_noShells = 0;
        m_fovSpeed = 0.0f;
        m_lastGroundPosition = CVector3(0.0f, 0.0f, 0.0f);
        m_peek = 0.0f;
        m_duck = 0.0f;
        m_value078 = 0.0f;
        m_value07c = 0.0f;
        m_recoilYaw = 0.0f;
        m_recoilPitch = 0.0f;
        m_soundHandle = 1;
        m_landTimer = 0;
        m_peeking = 0;
        m_forceApplied = 0;
        m_fireValue = 0.0f;
        m_dead = 0;
        m_value760 = -1;
        m_pitch = 0.0f;
        g_inputMgr.m_rumble[m_viewport] = 0;
        InitMultiplayer((MPPlayerData*)g_Shell.m_players[m_controller], true);
        RestartPlayer(m_playerIndex);
    }
}

void CPlayerObject::Init() {
    m_ui.Init();
    m_mgIndex = -1;
    m_collisionId = (EClsnId)1;
    m_localVolume3 = 0;
    m_worldVolume3 = 0;
    m_soldier = 0;
    m_localCapsule.m_radius = 0.4f;
    m_crouchHeight = 1.1f;
    m_localCapsule.m_line = CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, m_crouchHeight));
    Reset();
    m_boxA.SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    m_boxA.SetWidth(0.75f);
    m_boxA.SetHeight(1.5f);
    m_boxA.SetDepth(0.6f);
    m_boxA.SetCenter(CVector3(0.25f, 0.7f, -0.1f));
    if (!g_bInMultiplayerMode) {
        LevelFileContentsStruct_* resource;
        for (resource = TLT_FindNextResourceByType((TLTResourceID)19, 0); resource;
             resource = TLT_FindNextResourceByType((TLTResourceID)19, resource)) {
            unsigned long crc = TLT_RESOURCE_DATA(TLTPlayerWeaponResource, resource)->id.value;
            EWeaponTypes type = (EWeaponTypes)GetWeaponInfoByCRC(crc, 0, 0);
            if (!m_weapons[type]) {
                m_weapons[type] = (CPlayerWeaponObject*)g_AnimObjFactory.AllocateObject(crc, (EObjectClass)3);
                m_weapons[type]->Init(type, 0, this);
                m_weapons[type]->m_selectable = 0;
                m_weapons[type]->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, &m_boxA);
                m_weapons[type]->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, &m_boxB);
            }
        }
        int mission;
        int stage;
        if (g_bInMultiplayerMode) {
            mission = g_Shell.m_mission;
            stage = g_Shell.m_stage;
        } else {
            mission = g_Shell.Get_currentMission();
            stage = g_Shell.Get_currentStage();
        }
        if (g_Shell.ShouldIUsePlayersFinishedLevelData(mission, stage)) {
            for (int i = 0; i < 45; i++) {
                if (m_weapons[i]) {
                    int ammo = g_Shell.GetPlayersFinishedLevelAmmo(mission, stage - 1, (EWeaponTypes)i);
                    m_weapons[i]->AddAmo(ammo);
                }
            }
        }
    }
    m_mgWeaponA = g_WeaponFactory.CreateWeapon((EWeaponTypes)27, (ISceneNode*)this, 999);
    m_mgWeaponA->SetInfiniteAmo(true);
    m_mgWeaponB = g_WeaponFactory.CreateWeapon((EWeaponTypes)43, (ISceneNode*)this, 999);
    m_mgWeaponB->SetInfiniteAmo(true);
    m_lastWeapon = g_WeaponFactory.CreateWeapon((EWeaponTypes)39, (ISceneNode*)this, 999);
    m_lastWeapon->SetInfiniteAmo(true);
    LevelFileContentsStruct_* level = TLT_FindNextResourceByType((TLTResourceID)11, 0);
    m_flashScale.Set(TLT_RESOURCE_DATA(TLTSettingsResource, level)->playerValues[0].value, TLT_RESOURCE_DATA(TLTSettingsResource, level)->playerValues[1].value, TLT_RESOURCE_DATA(TLTSettingsResource, level)->playerValues[2].value);
    g_fScriptExplosionVelocityScaleOnPlayer = TLT_RESOURCE_DATA(TLTSettingsResource, level)->explosionVelocityScale.value;
    g_fScriptExplosionHeightScaleOnPlayer = TLT_RESOURCE_DATA(TLTSettingsResource, level)->explosionHeightScale.value;
    m_lastMG = 0;
    m_currentWeapon = -1;
    m_fireDelay = -1.0f;
    m_grenadeHoldTime = -1.0f;
    m_flag394_04 = 0;
    m_flag397_02 = 0;
    m_hearing.Init((IMovingSceneNode*)this, (EClsnId)8, 3.0f, 0.5f, PlayBulletWhizBys);
    g_cScreenWidth = g_pScreen->GetWidth();
    g_cScreenHeight = g_pScreen->GetHeight();
    m_script = 0;
    m_crouched = 0;
    m_jumping = 0;
    m_canCrouch = 1;
    m_motionShaking = 0;
    m_cameraShaking = 0;
    m_onPath = 0;
    m_climbing = 0;
    m_flag395_01 = 0;
    m_fallStartZ = 0.0f;
    m_usingMountedWeapon = 0;
    m_mountingMG = 0;
    m_collided = 1;
    m_flag396_01 = 1;
    m_noExplosionPush = 0;
    m_weaponHidden = 0;
    m_wielding = 0;
    m_fallingDamage = 1;
    m_flag397_10 = 1;
    m_delta = 1.0f;
    m_footstepTimer = 0.0f;
    m_mountedWeapon = 0;
    m_triggerChecks = 1;
    m_superAim = 0;
    m_respawnFireDelay = 0;
    m_speedState = 0;
    m_recoil = 0.0f;
    m_lastPitch = 0.0f;
    m_recoilStep = 0.0f;
    m_value7c0 = 0.0f;
    m_value7c4 = 0;
    m_fov = 35.0f;
    m_zoomFov = 35.0f;
    m_noShells = 0;
    m_fovSpeed = 0.0f;
    m_lastGroundPosition = CVector3(0.0f, 0.0f, 0.0f);
    m_peek = 0.0f;
    m_duck = 0.0f;
    m_value078 = 0.0f;
    m_value07c = 0.0f;
    m_recoilYaw = 0.0f;
    m_recoilPitch = 0.0f;
    m_soundHandle = 1;
    m_landTimer = 0;
    m_peeking = 0;
    LevelFileContentsStruct_* player = TLT_FindNextResourceByType((TLTResourceID)13, 0);
    if (TLT_RESOURCE_DATA(TLTLevelResource, player)->startCrouched.value)
        StartPlayerCrouched();
    if (TLT_RESOURCE_DATA(TLTLevelResource, player)->weaponSpeedScale.value > 0.0f && m_lastWeapon)
        m_lastWeapon->m_weaponSpeedScale = TLT_RESOURCE_DATA(TLTLevelResource, player)->weaponSpeedScale.value;
    m_forceApplied = 0;
    m_fireValue = 0.0f;
    m_dead = 0;
    if (!g_pMGCrossHair) {
        LevelFileContentsStruct_* hud = TLT_FindNextResourceByType((TLTResourceID)11, 0);
        g_pMGCrossHair = new (g_pMGCrossHairMem) CSprite(TLT_RESOURCE_DATA(TLTSettingsResource, hud)->crossHair.value, (CSprite::ESpriteLoadType)1, (ERenderPriority)10);
    }
    m_crossHair = g_pMGCrossHair;
    if (!m_muzzleFlash)
        m_muzzleFlash = new CSprite("data\\bitmaps\\MuzzleFlash.gsh", (CSprite::ESpriteLoadType)1, (ERenderPriority)7);
    m_value760 = -1;
    m_playerIndex = 0;
    m_viewport = 0;
    m_value1298 = 0;
}
