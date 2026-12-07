// A fragment of objcreate.cpp (0x8003c688): CreatePlayer. The trigger's core
// is marked created and the indexed player is placed at the core's rotation
// and position; the player's script object (embedded at +0x770) is bound to
// the player and its counters cleared. The starting health comes from the
// previous level's finished data when the shell says so (outside
// multiplayer), adjusted by difficulty: 1 takes the core's health, 2 at
// least half of it, 3 keeps it and any other reports an unknown level and
// takes the core's health; in multiplayer it is the shell's per-player
// health, else the core's. The script object is then created from the core's
// script name, attached to the player, sent event 44 (with the multiplayer
// flag) and the player's AI is initialised; the script object is returned.
// The functions, classes and globals are named by the symbols; the trigger
// core, player and shell views are inferred; the core's
// position is a plain three-float record, converted with CVector3's float
// constructor (its arguments are evaluated before the stores), and the half
// goes through a local. The constants are entries of the file's .sdata2 pool
// and the message a .rodata one. The rest of the file is not part of this unit.
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/GamePtr32.h"

/* inferred: the trigger's position, three floats */
#include "game/BPDRecords.h"

struct TriggerObject_struct {
    unsigned int flags;
    MOH_core_Struct* core;
};

class BSObject;
class BSGO_Basic;
class CPlayerObject;

int CreateBSObject(const char*, BSObject**, BSGO_Basic*, TriggerObject_struct*, void**);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void DebugMsg(const char*, ...);

#include "game/CPlayerObject.h"


class CShellMenu {
public:
    int Get_currentMission();
    int Get_currentStage();
    unsigned char Get_currentDifficulty();
    bool ShouldIUsePlayersFinishedLevelData(int, int);
    float GetPlayersFinishedLevelHealth(int, int);

    unsigned char unknown0000[5148];
    int mpMission;
    int mpStage;
    unsigned char unknown1424[24];
    int mpHealth[4];
    unsigned char unknown144c[400];
};

extern CShellMenu g_Shell;
extern CPlayerObject* g_pPlayers[4];
extern bool g_bInMultiplayerMode;

BSGO_Player* CreatePlayer(TriggerObject_struct* trigger, int index) {
    int health;
    int mission;
    BSGO_Player* script;
    CPlayerObject* player;
    MOH_mechanic_Struct* record;
    int stage;

    record = (MOH_mechanic_Struct*)trigger->core;
    player = g_pPlayers[index];

    record->core.state.created = true;
    script = &player->m_scriptObject;
    {
        CMatrix matrix;

        record->core.rotation.GetMatrix(matrix);
        matrix.SetPos(CVector3(record->core.position[0], record->core.position[1], record->core.position[2]));
        player->SetTMLocalToWorld(matrix);
    }
    script->m_player = player;
    script->m_proximityData[1] = 0;
    script->m_proximityData[0] = 0;
    script->m_proximityData[3] = 0;
    script->m_proximityData[2] = 0;
    if (g_bInMultiplayerMode) {
        mission = g_Shell.mpMission;
        stage = g_Shell.mpStage;
    } else {
        mission = g_Shell.Get_currentMission();
        stage = g_Shell.Get_currentStage();
    }
    if (!g_bInMultiplayerMode && g_Shell.ShouldIUsePlayersFinishedLevelData(mission, stage)) {
        health = (int)g_Shell.GetPlayersFinishedLevelHealth(mission, stage - 1);
        switch (g_Shell.Get_currentDifficulty()) {
        case 1:
            health = record->health;
            break;
        case 2: {
            float scale = 0.5f;
            health = (float)health < record->health * scale ? (int)(record->health * scale) : health;
            break;
        }
        case 3:
            break;
        default:
            DebugMsg("Unknown difficulty level.  Assuming Level TE\n");
            health = record->health;
            break;
        }
    } else if (g_bInMultiplayerMode) {
        health = g_Shell.mpHealth[player->m_controller];
    } else {
        health = record->health;
    }
    script->m_health = health;
    CreateBSObject(record->core.scriptName, &script->m_object, script, trigger, &script->m_handle);
    player->SetScript(script->m_object);
    if (g_bInMultiplayerMode)
        BSObjectTriggerEvent(script->m_object, 44, 0, 0, true);
    else
        BSObjectTriggerEvent(script->m_object, 44, 0, 0, false);
    player->InitAI();
    return script;
}
