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
// and the message a .rodata one.
// CreateDestructable follows (0x8003c93c): it takes a destructable from the
// object pool and links it at the head of g_pBoxList, allocates the static
// object of the core's type and places it, builds its box volume from the
// mesh's box (twice the axis lengths, the normalised axes and the centre),
// with the world copy through AllocateBoxVolume (which objcreate.cpp defines
// earlier; compiled here as a file duplicate so CW can inline it, as in
// objcreate_swap), then creates the script object and sends it event 44 with
// the parameter; a core with no script name is reported ten times. The rest of
// the file is not part of this unit.
#include "game/PlacementNew.h"
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/GamePtr32.h"

/* inferred: the trigger's position, three floats */
#include "game/BPDRecords.h"

#include "game/TriggerObject_struct.h"


class BSObject;
class BSGO_Basic;
class CPlayerObject;

int CreateBSObject(const char*, BSObject**, BSGO_Basic*, TriggerObject_struct*, void**);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void DebugMsg(const char*, ...);

#include "game/CPlayerObject.h"


#include "game/CShellMenu.h"
#include "game/ISceneNode.h"
#include "game/CScene.h"
#include "game/CVolBox.h"
#include "game/CStaticObject.h"
#include "game/CStaticMesh.h"
#include "game/StaticMeshFile.h"  // the root node's box: axes (+0x10) and centre (+0x40)
#include "game/CStaticObjectFactory.h"
#include "game/BSObject.h"
#include "game/BSUtilObjectInstanceMemoryAllocator.h"
#include "game/BSGO_Basic.h"
#include "game/BSGO_Destructable.h"

extern CScene g_scene;
extern BSUtilObjectInstanceMemoryAllocator g_pVolumeAllocator;
extern BSUtilObjectInstanceMemoryAllocator g_pObjectAllocators[2];
extern BSGO_Basic* g_pBoxList;

inline void* BSGO_Destructable::operator new(unsigned long) { return g_pObjectAllocators[0].GetFreeElement(true); }

void ForceUpdateProximityTriggerStatus(BSGO_Basic*, bool);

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
        mission = g_Shell.m_mp.mission;
        stage = g_Shell.m_mp.stage;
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
        health = g_Shell.m_mp.handicaps[player->m_controller];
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

void* AllocateBoxVolume() {
    CVolBox* box = (CVolBox*)g_pVolumeAllocator.GetFreeElement(true);
    return new (box) CVolBox;
}

BSGO_Destructable* CreateDestructable(TriggerObject_struct* trigger, int value) {
    CVolBox* box;
    int z;
    int y;
    int x;

    MOH_core_Struct* core = trigger->core;
    BSGO_Destructable* script = new BSGO_Destructable;
    if (g_pBoxList)
        g_pBoxList->m_prev = script;
    script->m_next = g_pBoxList;
    script->m_prev = 0;
    g_pBoxList = script;
    CStaticObject* object = CStaticObjectFactory::AllocateStaticObject(core->crc, -1);
    CMatrix matrix;
    CVector3 position(core->position[0], core->position[1], core->position[2]);
    core->rotation.GetMatrix(matrix);
    matrix.SetPos(position);
    object->SetTMLocalToWorld(matrix);
    box = new (g_pVolumeAllocator.GetFreeElement(true)) CVolBox;
    CStaticMesh* mesh = object->m_mesh;
    CVector3 right = mesh->m_mesh->nodes->axis0;
    CVector3 front = mesh->m_mesh->nodes->axis1;
    CVector3 up = mesh->m_mesh->nodes->axis2;
    box->SetWidth(2.0f * right.Length());
    box->SetHeight(2.0f * up.Length());
    box->SetDepth(2.0f * front.Length());
    right.Normalize();
    front.Normalize();
    up.Normalize();
    box->SetBasis(right, front, up);
    box->SetCenter(mesh->m_mesh->nodes->center);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, box);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, box);
    CVolBox* world = (CVolBox*)AllocateBoxVolume();
    *world = *box;
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);
    object->Init();
    g_scene.Add(*object);
    script->m_node = object;
    script->m_proximity[1] = 0;
    script->m_proximity[0] = 0;
    script->m_proximity[3] = 0;
    script->m_proximity[2] = 0;
    script->m_health = ((MOH_mechanic_Struct*)core)->health;
    if (core->scriptName) {
        CreateBSObject(core->scriptName, &script->m_object, script, trigger, &script->m_scriptData);
        object->SetScript(script->m_object);
        BSObjectTriggerEvent(script->m_object, 44, (void*)value, 0, false);
    } else {
        x = position.d.v[0];
        y = position.d.v[1];
        z = position.d.v[2];
        DebugMsg("SOON TO BE ERROR! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
    }
    ForceUpdateProximityTriggerStatus(script, true);
    return script;
}
