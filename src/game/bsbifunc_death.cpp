// A fragment of bsbifunc.cpp (0x800300cc): built-ins that report whether the
// first player is disguised (the script data's two disguise flags set and no
// weapon other than type 37 drawn; the arguments are popped twice), whether the
// player is aiming (a flag bit of the player), add a hit direction to the
// player's interface (directions 0 to 3 as interface directions 1, 3, 4 and 2),
// return the player's weapon refire rate (0 without a weapon), start the
// player's death sequence (in multiplayer also dropping the multiplayer dump
// object; in single player for the first player) stop the first player's path
// and start it (the first player moving on two spline paths found by id in the
// AI filter's spline path list, none for id 0, at a speed), and flash the
// player's screen from one colour to another over a duration. Each pops the
// built-in's arguments. The file name is this project's; the original record is
// bsbifunc.cpp and the built-ins around these are not reconstructed. The
// functions, classes and globals are named by the mangled symbols; ISceneNode
// is declared with its virtual functions in the order of __vt__10ISceneNode and
// BSGO_Basic in the order of __vt__10BSGO_Basic, CPlayerObject derives from
// ISceneNode, and the weapon, player, script-data, spline-path list, scene and
// built-in record views and the weapon-type and spline-path search helpers are
// inferred.
class CCollision;
class CDrawContext;
class CMatrix;
class CVector3;
class CBullet;
class CLight;
class CPlayerObject;
struct CAIDoodad;
class CAISplinePath;
struct BSObject;

#include "game/ISceneNode.h"


#include "game/WeaponProperties.h"

#include "game/CWeapon.h"


#include "game/UserInterface.h"


struct DisguiseView {
    unsigned char unknown00[16];
    int disguised;
    int active;
};

#include "game/BSGO_Basic.h"


#include "game/BSObject.h"


#include "game/CPlayerObject.h"


#include "game/CAISplinePath.h"
#include "game/CAISplinePathManager.h"

inline CAISplinePath* CAISplinePathManager::GetPath(unsigned long id) {
    unsigned int i;
    for (i = 0; i < m_count; i++) {
        if (id == m_paths[i].m_id)
            break;
    }
    return &m_paths[i];
}


#include "game/CAIFilterGlobal.h"

#include "game/CScene.h"

#include "game/CFader.h"
#include "game/CFaderControl.h"


extern CScene g_scene;
extern CFaderControl g_screenflash;
extern bool g_bInMultiplayerMode;

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

inline int GetWeaponType(CPlayerObject* player) {
    CWeapon* weapon = player->GetCurrentWeapon();
    int type = -1;
    if (weapon)
        type = weapon->m_type;
    return type;
}

inline bool HasArmedWeapon(CPlayerObject* player) {
    int type = GetWeaponType(player);
    if (type == 37 || type == -1)
        return false;
    return true;
}

void BIFunc_IsPlayerDisguised(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    // through ISceneNode*: the original emitted ISceneNode's weak copy here (decision (n))
    DisguiseView* disguise = (DisguiseView*)((ISceneNode*)g_scene.GetPlayer(0))->GetScriptObject()->basic->GetScriptData();
    bool disguised = false;
    if (disguise->disguised && disguise->active && !HasArmedWeapon(g_scene.GetPlayer(0)))
        disguised = true;
    **stack = disguised;
}

void BIFunc_IsPlayerAiming(int** stack, void* object) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = ((ISceneNode*)object)->AsPlayerObject()->m_aiming;
}

void BIFunc_PlayerAddHitDirection(int** stack, void* object) {
    int direction = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    if (direction == 0)
        player->m_ui.AddHitDirection(1);
    else if (direction == 1)
        player->m_ui.AddHitDirection(3);
    else if (direction == 2)
        player->m_ui.AddHitDirection(4);
    else if (direction == 3)
        player->m_ui.AddHitDirection(2);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerGetWeaponRefireRate(int** stack, void* object) {
    CWeapon* weapon = ((ISceneNode*)object)->AsPlayerObject()->GetCurrentWeapon();
    int rate = 0;
    if (weapon)
        rate = weapon->m_properties->fireDelay;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = rate;
}

void BIFunc_PlayerDeath(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    if (g_bInMultiplayerMode) {
        player->StartDeathSequence();
        player->DropMPDumpObject();
    } else {
        g_scene.GetPlayer(0)->StartDeathSequence();
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerStopPath(int** stack, void*) {
    g_scene.GetPlayer(0)->StopPath();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerStartPath(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int first = *(*stack - (count - 1));
    int second = *(*stack - (count - 2));
    float speed = *(float*)(*stack - (count - 3));
    CAISplinePath* firstPath;
    CAISplinePath* secondPath;
    if (first)
        firstPath = g_aigAIFilterGlobalObject.m_splines->GetPath(first);
    else
        firstPath = 0;
    if (second)
        secondPath = g_aigAIFilterGlobalObject.m_splines->GetPath(second);
    else
        secondPath = 0;
    g_scene.GetPlayer(0)->MoveOnPath(firstPath, secondPath, speed);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerScreenFlash(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int fromR = *(*stack - (count - 1));
    int fromG = *(*stack - (count - 2));
    int fromB = *(*stack - (count - 3));
    int fromA = *(*stack - (count - 4));
    int toR = *(*stack - (count - 5));
    int toG = *(*stack - (count - 6));
    int toB = *(*stack - (count - 7));
    int toA = *(*stack - (count - 8));
    float duration = *(float*)(*stack - (count - 9));
    g_screenflash.m_time = 0.0f;
    g_screenflash.SetFrom(CColor(fromR, fromG, fromB, fromA));
    g_screenflash.SetTo(CColor(toR, toG, toB, toA));
    g_screenflash.m_duration = duration;
    CFader::SetControl(&g_screenflash);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}
