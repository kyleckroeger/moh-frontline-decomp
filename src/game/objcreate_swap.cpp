// A fragment of objcreate.cpp (0x8003d130): DestroySubHierObject cleans up a
// hierarchical object's sub-object (CleanUp, slot 0x164); SwapHierObject swaps a
// sub-object of a hierarchical object to the static mesh and motion data
// of another index of the object's type (the script object's trigger core
// crc). The functions and classes are named by the symbols and come from the
// shared headers (CTankObject.h, CHierObject.h, CStaticObjectFactory.h); the
// parameter meanings are inferred from the calls.
// CreateSubHierObject follows: it allocates the sub-object for the parent's
// type, builds its box volume in a pool element from the mesh's box (axis
// lengths give width, height and depth: 2.4 for a tank part in mission 4
// stage 2 outside multiplayer, 1.8/1.9/1.6 with the centre nudged by 0.1 and
// -0.1 for other tank parts, else 2.0; the normalised axes and the centre
// become its basis and centre), installs it as the local volumes and a copy
// as the world volumes, hands over the parent's script object and initialises
// the sub-object under the parent with a zero offset. The mesh and box views,
// the parameter names and the scale meanings are inferred; the vector view
// copies through a double pair (an init-list union copy, so the squared
// lengths stay in registers as in the original).
// CreateRootHierObject follows (0x8003dde8): it takes a tank game object from
// BSGO_Tank's pool and links it at the head of g_pTankList, allocates the
// static object for the trigger's type as a hierarchical object (and its tank
// view), places it at the trigger's position and rotation, builds its box
// volume like CreateSubHierObject (the world copy through AllocateBoxVolume,
// which objcreate.cpp defines earlier; compiled here as a file duplicate so CW
// can inline it), then creates the script object, sends it event 44 with the
// flag and, for a tank, sets collision id 23 and the core's three weapons. The
// trigger core view and the single-use helpers AllocHier and TankOf are
// inferred. The helpers and BSGO_Tank's operator new return through a named
// local: that makes the object, the tank and the game object compiler
// temporaries, so the box (the new-expression's own temporary, its constructor
// stores through r3 as in the original) ranks below them as in the original.
// The box is the shared game/CVolBox.h: IVolume's weak table and inline
// members its construction brings, and the deleting destructor's operator
// delete, link to the original's. The rest of the file is not part of this
// unit.
class CStaticMesh;
class CTankObject;
class MotionData;
class CStaticObject;
class CHierObject;

#include "game/PlacementNew.h"


#include "game/CVector3.h"


#include "game/BSUtilObjectInstanceMemoryAllocator.h"


extern BSUtilObjectInstanceMemoryAllocator g_pVolumeAllocator;
extern BSUtilObjectInstanceMemoryAllocator g_pObjectAllocators[2];

#include "game/CMatrix.h"


#include "game/CQuaternion.h"


#include "game/GamePtr32.h"

/* inferred: the trigger's core record */
#include "game/BPDRecords.h"

#include "game/TriggerObject_struct.h"


#include "game/BSGO_Basic.h"

#include "game/BSGO_Tank.h"

inline void* BSGO_Tank::operator new(unsigned long) {
    void* memory = g_pObjectAllocators[1].GetFreeElement(true);
    return memory;
}

extern BSGO_Basic* g_pTankList;

int CreateBSObject(const char*, BSObject**, BSGO_Basic*, TriggerObject_struct*, void**);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void ForceUpdateProximityTriggerStatus(BSGO_Basic*, bool);


#include "game/CVolBox.h"

#include "game/StaticMeshFile.h"  // the root node's box: axes (+0x10) and centre (+0x40)


#include "game/ISceneNode.h"


#include "game/CScene.h"


extern CScene g_scene;

#include "game/CStaticObject.h"


#include "game/CStaticObjectFactory.h"

enum DWI_ATTACHMENT_CRC_ENUM {};

#include "game/CShellMenu.h"

extern bool g_bInMultiplayerMode;

#include "game/CTankObject.h"
#include "game/CStaticMesh.h"
#include "game/BSObject.h"

void* AllocateBoxVolume() {
    CVolBox* box = (CVolBox*)g_pVolumeAllocator.GetFreeElement(true);
    return new (box) CVolBox;
}

void DestroySubHierObject(CHierObject* object, int sub) {
    object->GetSubObject(sub)->CleanUp();
}

void SwapHierObject(CHierObject* object, int sub, int index) {
    int type = object->GetScriptObject()->triggerObject->core->crc;
    CStaticMesh* mesh = CStaticObjectFactory::GetStaticMesh(type, index);
    MotionData* motion = CStaticObjectFactory::GetMotionData(type, index);
    object->GetSubObject(sub)->SwapOut(mesh, motion);
}

void CreateSubHierObject(CHierObject* parent, int sub, int index, DWI_ATTACHMENT_CRC_ENUM attachment) {
    int type = parent->GetScriptObject()->triggerObject->core->crc;
    CHierObject* object = CStaticObjectFactory::AllocateStaticObject(type, sub)->AsHierObject();
    CTankObject* tank = parent->AsHierTankObject();
    CVolBox* box = new (g_pVolumeAllocator.GetFreeElement(true)) CVolBox;
    MSHNode* source = object->m_mesh->m_mesh->nodes;
    CVector3 a(source->axis0);
    CVector3 b(source->axis1);
    CVector3 c(source->axis2);
    CVector3 center(source->center);
    if (tank) {
        if (g_Shell.Get_currentMission() == 4 && g_Shell.Get_currentStage() == 2 && !g_bInMultiplayerMode) {
            center.d.v[0] += 0.0f * a.Length();
            center.d.v[1] += 0.0f * c.Length();
            center.d.v[2] += 0.0f * b.Length();
            box->SetWidth(2.4f * a.Length());
            box->SetHeight(2.4f * c.Length());
            box->SetDepth(2.4f * b.Length());
        } else {
            center.d.v[0] += 0.0f * a.Length();
            center.d.v[1] += 0.1f * c.Length();
            center.d.v[2] += -0.1f * b.Length();
            box->SetWidth(1.8f * a.Length());
            box->SetHeight(1.9f * c.Length());
            box->SetDepth(1.6f * b.Length());
        }
    } else {
        box->SetWidth(2.0f * a.Length());
        box->SetHeight(2.0f * c.Length());
        box->SetDepth(2.0f * b.Length());
    }
    a.Normalize();
    b.Normalize();
    c.Normalize();
    box->SetBasis(a, b, c);
    box->SetCenter(center);
    ((CStaticObject*)object)->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, box);
    ((CStaticObject*)object)->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, box);
    CVolBox* world = new (g_pVolumeAllocator.GetFreeElement(true)) CVolBox;
    *world = *box;
    ((CStaticObject*)object)->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    ((CStaticObject*)object)->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);
    object->SetScript(parent->GetScriptObject());
    CVector3 offset(0.0f, 0.0f, 0.0f);
    object->Init(parent, sub, index, attachment, offset);
}

static inline void AttachScript(TriggerObject_struct* trigger, int flag, MOH_tank_Struct* record, BSGO_Tank* go, CHierObject* object, CTankObject* tank) {
    CreateBSObject(record->core.scriptName, &go->m_object, go, trigger, &go->m_scriptData);
    object->SetScript(go->m_object);
    BSObjectTriggerEvent(go->m_object, 44, (void*)flag, 0, false);
    if (tank) {
        tank->SetCollisionId((EClsnId)23);
        tank->AddWeapon(0, record->weapons[0]);
        tank->AddWeapon(1, record->weapons[1]);
        tank->AddWeapon(2, record->weapons[2]);
        tank->InitAI();
    }
}

/* inferred: single-use helpers */
static inline CHierObject* AllocHier(int type) {
    CHierObject* object = CStaticObjectFactory::AllocateStaticObject(type, 0)->AsHierObject();
    return object;
}

static inline CTankObject* TankOf(CHierObject* object) {
    CTankObject* tank = object->AsHierTankObject();
    return tank;
}

BSGO_Basic* CreateRootHierObject(TriggerObject_struct* trigger, int flag) {
    BSGO_Tank* go;
    CHierObject* object;
    CTankObject* tank;
    CVolBox* box;
    MOH_tank_Struct* record;
    CVolBox* world;
    record = (MOH_tank_Struct*)trigger->core;
    go = new BSGO_Tank;
    if (g_pTankList)
        g_pTankList->m_prev = go;
    go->m_next = g_pTankList;
    go->m_prev = 0;
    g_pTankList = go;
    object = AllocHier(record->core.crc);
    tank = TankOf(object);
    CMatrix matrix;
    CVector3 position(record->core.position[0], record->core.position[1], record->core.position[2]);
    record->core.rotation.GetMatrix(matrix);
    matrix.SetPos(position);
    object->SetTMLocalToWorld(matrix);
    box = new (g_pVolumeAllocator.GetFreeElement(true)) CVolBox;
    MSHNode* source = object->m_mesh->m_mesh->nodes;
    CVector3 a(source->axis0);
    CVector3 b(source->axis1);
    CVector3 c(source->axis2);
    CVector3 center(source->center);
    if (tank) {
        if (g_Shell.Get_currentMission() == 4 && g_Shell.Get_currentStage() == 2 && !g_bInMultiplayerMode) {
            center.d.v[0] += 0.0f * a.Length();
            center.d.v[1] += 0.0f * c.Length();
            center.d.v[2] += 0.0f * b.Length();
            box->SetWidth(2.4f * a.Length());
            box->SetHeight(2.4f * c.Length());
            box->SetDepth(2.4f * b.Length());
        } else {
            center.d.v[0] += 0.0f * a.Length();
            center.d.v[1] += 0.1f * c.Length();
            center.d.v[2] += -0.1f * b.Length();
            box->SetWidth(1.8f * a.Length());
            box->SetHeight(1.9f * c.Length());
            box->SetDepth(1.6f * b.Length());
        }
    } else {
        box->SetWidth(2.0f * a.Length());
        box->SetHeight(2.0f * c.Length());
        box->SetDepth(2.0f * b.Length());
    }
    a.Normalize();
    b.Normalize();
    c.Normalize();
    box->SetBasis(a, b, c);
    box->SetCenter(center);
    ((CStaticObject*)object)->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, box);
    ((CStaticObject*)object)->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, box);
    world = (CVolBox*)AllocateBoxVolume();
    *world = *box;
    ((CStaticObject*)object)->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    ((CStaticObject*)object)->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);
    matrix.Ident();
    object->Init(object, 0, 0, 0, position);
    g_scene.Add(*(ISceneNode*)object);
    go->m_node = (ISceneNode*)object;
    go->m_proximity[1] = 0;
    go->m_proximity[0] = 0;
    go->m_proximity[3] = 0;
    go->m_proximity[2] = 0;
    go->m_health = record->health;
    AttachScript(trigger, flag, record, go, object, tank);
    ForceUpdateProximityTriggerStatus(go, true);
    return go;
}
