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
// core, script-object, player and shell views are inferred; the core's
// position is a plain three-float record, converted with CVector3's float
// constructor (its arguments are evaluated before the stores), and the half
// goes through a local. The constants are entries of the file's .sdata2 pool
// and the message a .rodata one. The rest of the file is not part of this unit.
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/GamePtr32.h"

/* inferred: the trigger's position, three floats */
struct TriggerPositionView {
    float x;
    float y;
    float z;
};

struct TriggerCoreView {
    unsigned char unknown00[16];
    TriggerPositionView position;
    CQuaternion rotation;
    unsigned char unknown2c[9];
    bool created;
    unsigned char unknown36[22];
    GAME_PTR32(char) scriptName;
    unsigned char unknown50[32];
    unsigned char health;
};

struct TriggerObject_struct {
    unsigned int flags;
    TriggerCoreView* core;
};

class BSObject;
class BSGO_Basic;
class CPlayerObject;

int CreateBSObject(const char*, BSObject**, BSGO_Basic*, TriggerObject_struct*, void**);
int BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void DebugMsg(const char*, ...);

/* inferred: the player's script object, embedded in the player at +0x770 */
struct BSGO_PlayerView {
    BSObject* object;
    unsigned char unknown04[12];
    int health;
    unsigned char unknown14[8];
    void* data;
    unsigned char unknown20[12];
    CPlayerObject* owner;
    int field30;
    int field34;
    int field38;
    int field3c;
};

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

BSGO_PlayerView* CreatePlayer(TriggerObject_struct* trigger, int index) {
    int health;
    int mission;
    BSGO_PlayerView* script;
    CPlayerObject* player;
    TriggerCoreView* core;
    int stage;

    core = trigger->core;
    player = g_pPlayers[index];

    core->created = true;
    script = (BSGO_PlayerView*)(&player->m_scriptObject);
    {
        CMatrix matrix;

        core->rotation.GetMatrix(matrix);
        matrix.SetPos(CVector3(core->position.x, core->position.y, core->position.z));
        player->SetTMLocalToWorld(matrix);
    }
    script->owner = player;
    script->field34 = 0;
    script->field30 = 0;
    script->field3c = 0;
    script->field38 = 0;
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
            health = core->health;
            break;
        case 2: {
            float scale = 0.5f;
            health = (float)health < core->health * scale ? (int)(core->health * scale) : health;
            break;
        }
        case 3:
            break;
        default:
            DebugMsg("Unknown difficulty level.  Assuming Level TE\n");
            health = core->health;
            break;
        }
    } else if (g_bInMultiplayerMode) {
        health = g_Shell.mpHealth[player->m_controller];
    } else {
        health = core->health;
    }
    script->health = health;
    CreateBSObject(core->scriptName, &script->object, (BSGO_Basic*)script, trigger, &script->data);
    player->SetScript(script->object);
    if (g_bInMultiplayerMode)
        BSObjectTriggerEvent(script->object, 44, 0, 0, true);
    else
        BSObjectTriggerEvent(script->object, 44, 0, 0, false);
    player->InitAI();
    return script;
}
