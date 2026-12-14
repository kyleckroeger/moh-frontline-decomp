// A fragment of objcreate.cpp (0x8003f8b8): the dump-object list functions:
// EnableDumpCollisionsByType (sets collision id 14, or -1 to disable, on the
// dumped objects of a type and, unless -1, subtype), DestroyOldestDumpObject
// (marks the head object for destruction and unlinks its node),
// DestroyDumpObject (returns the object to the static-object factory and
// its type-3 local and world volumes to the volume allocator),
// MarkDumpObjectForDestruction (the same for a given node) and HitDumpObject
// (finds an object's node and reports its values). CreateDumpObject drops an
// object of a type at a position: it places the object, gives it sphere
// volumes round the mesh's centre, lets the player collide with it unless it
// is a health pickup he doesn't need or a weapon whose ammunition is full,
// plays the drop sound for a weapon, and appends a node to the list, taking
// the oldest node when all 25 are in use. The functions, classes
// and globals are named by the symbols (g_DumpObjectContainer and
// g_pVolumeAllocator are file-local in the original and declared extern
// here; their sizes are their symbols'); the list and node views and
// the unlink, find and allocate helpers are inferred. The rest of the file is
// not part of this unit.
enum EDumpType {};
#include "game/PlacementNew.h"
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/CVolSphere.h"
#include "game/ISceneNode.h"
#include "game/CStaticObject.h"
#include "game/CStaticMesh.h"
#include "game/StaticMeshFile.h"  // the root node's centre (+0x40)
#include "game/CScene.h"
#include "game/CPlayerObject.h"
#include "game/CPlayerWeaponObject.h"
#include "game/CWeapon.h"
#include "game/CSoundTable.h"
#include "game/BPDRecords.h"
#include "game/TriggerObject_struct.h"
#include "game/BSObject.h"
#include "game/BSGO_Dummy.h"
#include "game/CStaticObjectFactory.h"
#include "game/BSUtilObjectInstanceMemoryAllocator.h"

extern CScene g_scene;
extern bool g_bInMultiplayerMode;
extern float g_fDumpObjectCollisionRadius;  // file-local in the original

void DebugMsg(const char*, ...);
void PlayScriptedSound(ISceneNode*, CVector3, const CSoundTable::SSoundParms&, int, BSObject*);
void ForceUpdateProximityTriggerStatus(BSGO_Basic*, bool);


extern BSUtilObjectInstanceMemoryAllocator g_pVolumeAllocator;

/* inferred: a dumped object's node */
struct DumpNode {
    CStaticObject* m_object;
    int m_value4;
    int m_value8;
    EDumpType m_type;
    int m_subtype;
    DumpNode* m_next;
    DumpNode* m_prev;
};

/* inferred: the list of dumped objects */
struct DumpObjectContainer {
    DumpNode* m_nodes;
    DumpNode* m_head;
    DumpNode* m_tail;
    int m_count;
};

extern DumpObjectContainer g_DumpObjectContainer;

/* inferred: unlinks a node from the dump list */
inline void UnlinkDumpNode(DumpNode* node) {
    if (g_DumpObjectContainer.m_head == node) {
        g_DumpObjectContainer.m_head = node->m_next;
        if (g_DumpObjectContainer.m_tail == node)
            g_DumpObjectContainer.m_tail = 0;
        else
            node->m_next->m_prev = 0;
    } else if (g_DumpObjectContainer.m_tail == node) {
        g_DumpObjectContainer.m_tail = node->m_prev;
        g_DumpObjectContainer.m_tail->m_next = 0;
    } else {
        node->m_next->m_prev = node->m_prev;
        node->m_prev->m_next = node->m_next;
    }
    node->m_value4 = 0;
    g_DumpObjectContainer.m_count--;
}

void EnableDumpCollisionsByType(EDumpType type, int subtype, bool enable) {
    EClsnId id;
    DumpNode* node = g_DumpObjectContainer.m_head;
    if (enable)
        id = (EClsnId)14;
    else
        id = (EClsnId)-1;
    for (; node; node = node->m_next) {
        if (node->m_type == type && (subtype == -1 || node->m_subtype == subtype))
            node->m_object->SetCollisionId(id);
    }
}

void DestroyOldestDumpObject() {
    if (g_DumpObjectContainer.m_count > 0) {
        DumpNode* node = g_DumpObjectContainer.m_head;
        node->m_object->MarkForDestruction(0);
        node->m_object = 0;
        UnlinkDumpNode(node);
    }
}

void DestroyDumpObject(CStaticObject* object) {
    CStaticObjectFactory::DeallocateStaticObject(object);
    if (object->GetLocalBoundingVolume((ISceneNode::EVolumeType)3))
        g_pVolumeAllocator.FreeElement(object->GetLocalBoundingVolume((ISceneNode::EVolumeType)3));
    if (object->GetWorldBoundingVolume((ISceneNode::EVolumeType)3))
        g_pVolumeAllocator.FreeElement(object->GetWorldBoundingVolume((ISceneNode::EVolumeType)3));
}

void MarkDumpObjectForDestruction(void* p) {
    DumpNode* node = (DumpNode*)p;
    node->m_object->MarkForDestruction(0);
    node->m_object = 0;
    UnlinkDumpNode(node);
}

DumpNode* HitDumpObject(CStaticObject* object, int* value8, int* value4, EDumpType* type, int* subtype) {
    DumpNode* node = g_DumpObjectContainer.m_head;
    while (node->m_object != object)
        node = node->m_next;
    *value8 = node->m_value8;
    *value4 = node->m_value4;
    *type = node->m_type;
    if (subtype)
        *subtype = node->m_subtype;
    return node;
}

/* inferred: the first unused node of the pool, or none */
static inline DumpNode* FindFreeDumpNode() {
    DumpNode* node = g_DumpObjectContainer.m_nodes;
    int i;
    for (i = 0; i < 25 && node->m_value4 != 0; i++, node++) {
    }
    if (i == 25)
        return 0;
    return node;
}

/* inferred: a free node, taking the oldest object's when there is none */
static inline DumpNode* AllocateDumpNode() {
    DumpNode* node = FindFreeDumpNode();
    if (!node) {
        node = g_DumpObjectContainer.m_head;
        MarkDumpObjectForDestruction(node);
    }
    return node;
}

CStaticObject* CreateDumpObject(const CVector3& position, const CQuaternion& rotation, int type, int value) {
    DumpNode* node;
    int kind;
    int extra;
    CStaticObject* object = CStaticObjectFactory::AllocateStaticObject(type, -1);
    if (!object) {
        DebugMsg("\nERROR: Unable to create DumpObject type 0x%x.\n  CRP might not be in level file.\n", type);
        DebugMsg("Or it's possible the static object pool is all used up\n\n");
        MarkDumpObjectForDestruction(g_DumpObjectContainer.m_head);
        return 0;
    }
    CMatrix tm;
    CQuaternion q = rotation;
    q.GetMatrix(tm);
    tm.SetPos(position);
    object->SetTMLocalToWorld(tm);
    CStaticMesh* mesh = object->m_mesh;
    object->Init();
    CVolSphere* local = new (g_pVolumeAllocator.GetFreeElement(true)) CVolSphere;
    CVector3 center(0.0f, 0.0f, g_fDumpObjectCollisionRadius / 2.0f);
    center += mesh->m_mesh->nodes->center;
    local->SetCenter(center);
    local->SetRadius(g_fDumpObjectCollisionRadius);
    CVolSphere* world = new (g_pVolumeAllocator.GetFreeElement(true)) CVolSphere;
    *world = *local;
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, local);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, local);
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);
    g_scene.Add(*object);
    switch (type) {
    case 0x598e4105:
    case 0x10efeba2:
    case (int)0xf7baddb9:
    case 0x72441aa1: {
        BSObject* script = g_scene.GetPlayer(0)->GetScriptObject();
        MOH_mechanic_Struct* record = (MOH_mechanic_Struct*)script->triggerObject->core;
        int health = *(int*)script->basic->GetScriptData();  // the script data's first word
        if (health == record->health)
            object->SetCollisionId((EClsnId)-1);
        else
            object->SetCollisionId((EClsnId)14);
        kind = 0;
        extra = 0;
        break;
    }
    default: {
        CPlayerObject* player = g_scene.GetPlayer(0);
        object->SetCollisionId((EClsnId)-1);
        CWeapon* weapon = player->GetWeaponByCRC(type)->m_weapon;
        if (g_bInMultiplayerMode || (weapon && (unsigned int)weapon->m_reserve < (unsigned int)weapon->m_properties->maxReserve))
            object->SetCollisionId((EClsnId)14);
        CSoundTable::SSoundParms parms;
        if (g_soundMapSingleton.GetSoundEvent(457, -1, 87, &parms))
            PlayScriptedSound(object, position, parms, -1, 0);
        extra = weapon->m_type;
        kind = 1;
        break;
    }
    }
    node = AllocateDumpNode();
    node->m_object = object;
    node->m_value4 = type;
    node->m_value8 = value;
    node->m_type = (EDumpType)kind;
    node->m_subtype = extra;
    node->m_next = 0;
    node->m_prev = g_DumpObjectContainer.m_tail;
    if (g_DumpObjectContainer.m_tail)
        g_DumpObjectContainer.m_tail->m_next = node;
    g_DumpObjectContainer.m_tail = node;
    if (!g_DumpObjectContainer.m_head)
        g_DumpObjectContainer.m_head = node;
    g_DumpObjectContainer.m_count++;
    object->m_dumped = true;
    BSGO_Dummy dummy;
    dummy.m_proximity[1] = 0;
    dummy.m_proximity[0] = 0;
    dummy.m_proximity[3] = 0;
    dummy.m_proximity[2] = 0;
    dummy.m_object = 0;
    dummy.m_sceneNode = object;
    ForceUpdateProximityTriggerStatus(&dummy, true);
    return object;
}
