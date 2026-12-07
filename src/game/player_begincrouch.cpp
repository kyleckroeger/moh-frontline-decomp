// A fragment of player.cpp (0x8009d0f8): CPlayerObject::BeginCrouch, while
// the flag at bit 0x08 of +919 is set, sets the two crouch flags (bits 0x80
// and 0x40 of +917) and a downward height speed (+676), slower in
// multiplayer. CPlayerObject::BeginStand restores the standing capsule axis
// from a function-static CLine3 when the space above is clear. The class is
// named by the mangled symbol; the class, the capsule and the shell come from
// the shared headers. CPlayerObject::SetFinishedLevelData, once
// the shell's level-finished flag (+15) is set, records the level as won with
// the player's health (the script object's state, as static_obj_setlight
// reads it) and, per weapon slot with
// dump info, its ammo (+644 plus +646) - only slot 8 (also saved as slot 7) in
// mission 2 stage 2 outside multiplayer; multiplayer takes the mission and
// stage from the shell (+5148, +5152). SaveWeaponEntry is an inferred
// single-use inline for the loop body (its parameters give the original's
// register order). The rest of the file is not part of this unit; its earlier
// .bss is stood in for by the manifest's leading_filler.
extern bool g_bInMultiplayerMode;

#include "game/CVector3.h"

#include "game/CLine3.h"

#include "game/CMatrix.h"

#include "game/CCollision.h"

class CVolCapsule;

#include "game/IVolume.h"

#include "game/CVolCapsule.h"

#include "game/ISceneNode.h"

#include "game/CScene.h"

extern CScene g_scene;

#include "game/CCDBObject.h"

#include "game/CWeapon.h"

#include "game/CShellMenu.h"

#include "game/BSObject.h"
#include "game/BSGO_Basic.h"

#include "game/CPlayerWeaponObject.h"
#include "game/CPlayerObject.h"

void CPlayerObject::BeginCrouch() {
    if (!m_canCrouch)
        return;
    m_crouched = true;
    m_crouchStarted = true;
    m_heightSpeed = -(g_bInMultiplayerMode ? 0.02666667f : 0.07333334f);
}

void CPlayerObject::BeginStand() {
    CLine3 crouchAxis = m_localCapsule.GetAxis();
    float radius = m_localCapsule.GetRadius();
    float speed = g_bInMultiplayerMode ? 0.02666667f : 0.07333334f;
    static CLine3 standingAxis(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, 1.1f));
    m_localCapsule.SetAxis(standingAxis);
    m_localCapsule.m_radius = radius;
    m_worldCapsule.TransformedCopy(m_localCapsule, m_tm);
    IVolume* world = g_scene.m_world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
    CCollision collision;
    CCDBObject::DisablePassThru(true);
    int result = world->TestCollision(m_worldCapsule, collision, false);
    CCDBObject::DisablePassThru(false);
    m_localCapsule.SetAxis(crouchAxis);
    m_localCapsule.m_radius = radius;
    m_worldCapsule.TransformedCopy(m_localCapsule, m_tm);
    if (result != 3) {
        m_crouched = false;
        m_crouchStarted = true;
        m_heightSpeed = speed;
    }
}

inline void SaveWeaponEntry(CPlayerWeaponObject* weapon, int i, int mission, int stage) {
    short offset; short base;
    if (weapon && weapon->m_weapon) {
        base = weapon->m_weapon->m_reserve;
        offset = weapon->m_weapon->m_loaded;
        if (g_Shell.Get_currentMission() != 2 || g_Shell.Get_currentStage() != 2 || g_bInMultiplayerMode || i == 8) {
            g_Shell.SetPlayersFinishedLevelAmmo(mission, stage, (EWeaponTypes)i, base + offset);
            if (i == 8)
                g_Shell.SetPlayersFinishedLevelAmmo(mission, stage, (EWeaponTypes)7, base + offset);
        }
    }
}

void CPlayerObject::SetFinishedLevelData() {
    if (!g_Shell.m_complete)
        return;
    int mission;
    int stage;
    if (g_bInMultiplayerMode) {
        mission = g_Shell.m_mp.mission;
        stage = g_Shell.m_mp.stage;
    } else {
        mission = g_Shell.Get_currentMission();
        stage = g_Shell.Get_currentStage();
    }
    g_Shell.SetPlayersFinishedLevelSuccessfully(mission, stage);
    g_Shell.SetPlayersFinishedLevelHealth(mission, stage, *(int*)m_script->basic->GetScriptData());
    for (int i = 0; i < 45; i++)
        SaveWeaponEntry(m_weapons[i], i, mission, stage);
}
