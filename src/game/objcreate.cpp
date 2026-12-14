// objcreate.cpp: the script's game objects (the whole file). It holds the pools they and their collision volumes come
// from, creates the object a level's trigger record describes, queues soldiers that can't be created yet and objects
// that are to be destroyed, and keeps the list of dropped pickups and weapons (the "dump objects").
//
// - CreateObject picks the creator by the record's type: players, destructables, collision volumes, soldiers
//   ("Germans"), particle systems and lights. Each creator takes its BSGO_* object from a pool, links it into its
//   kind's list, places the scene node at the record's position and rotation, creates the script object when the
//   record names a script and sends it event 44. A record without a script is reported ten times.
// - CreateGerman queues the trigger when the soldier limit is reached. UpdateObjectCreation counts the requests that
//   have waited more than six frames, has NonVisDestructFarthestSoldiers remove that many soldiers (event 45, the
//   farthest from the player first) and creates the queued ones until one fails. It also destroys the objects
//   DelayDestroyObject's queue has held for two frames.
// - CreateDumpObject drops a pickup or a weapon: the player can collide with it unless he doesn't need it. The list
//   has 25 nodes; the oldest object makes room when all are in use.
//
// From the original's symbols: the functions, the classes and the globals (which of them are file-local too). Inferred:
// the members of the views below, the parameter names, the single-use helpers marked so, and the reading of the event
// and collision ids. The file is compiled with deferred inlining and RTTI, so the functions stand in reverse order of
// their addresses. It owns the tables of BSGO_Player, BSGO_Dummy, BSGO_Basic, BSGO_Destructable, BSGO_Tank and
// BSGO_Soldier; the accessors defined `inline` here are weak copies in the original.
#include "game/PlacementNew.h"
#include "game/CVector3.h"
#include "game/DwiHashMap.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/GamePtr32.h"
#include "game/BPDRecords.h"
#include "game/BPDFile.h"
#include "game/TriggerObject_struct.h"
#include "game/LevelFileContents.h"
#include "game/BSObject.h"
#include "game/BSUtilObjectInstanceMemoryAllocator.h"
#include "game/BSGO_Basic.h"
#include "game/BSGO_Player.h"
#include "game/BSGO_Dummy.h"
#include "game/BSGO_Destructable.h"
#include "game/BSGO_Tank.h"
#include "game/BSGO_Soldier.h"
#include "game/GermanCreationEntry.h"
#include "game/ISceneNode.h"
#include "game/CScene.h"
#include "game/CVolSphere.h"
#include "game/CVolBox.h"
#include "game/CAnimatedVolume.h"
#include "game/CStaticMesh.h"
#include "game/StaticMeshFile.h"
#include "game/CStaticObject.h"
#include "game/CThrownObject.h"
#include "game/CTankObject.h"
#include "game/CStaticObjectFactory.h"
#include "game/CAnimObject.h"
#include "game/CSoldierObject.h"
#include "game/CPlayerObject.h"
#include "game/CPlayerWeaponObject.h"
#include "game/CWeapon.h"
#include "game/CAnimObjectFactory.h"
#include "game/CSoundTable.h"
#include "game/CShellMenu.h"
#include "game/CParticleSystem.h"
#include "game/CLight.h"

extern "C" void* memset(void*, int, unsigned long);
enum EDumpType {};
enum DWI_ATTACHMENT_CRC_ENUM {};

/* a collision volume's scene node (collisionvolume.cpp defines it): reduced to what is used here */
class CCollisionVolume : public ISceneNode {
public:
    virtual void MarkForDestruction(int);   // the key function (collisionvolume.cpp has the table)
    CCollisionVolume();
    void Init(IVolume*, CMatrix*, EClsnId);
    virtual void SetScript(BSObject*);

    unsigned char unknown24[84];
    BSObject* m_script;                     // +0x78
};

extern CScene g_scene;
extern CPlayerObject* g_pPlayers[4];
extern bool g_bInMultiplayerMode;

void DebugMsg(const char*, ...);
void* BSUtilGetMemory(int, int);
int CreateBSObject(const char*, BSObject**, BSGO_Basic*, TriggerObject_struct*, void**);
void DestroyBSObject(BSObject*);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void BSSendMessage(unsigned short, BSObject*, TriggerObject_struct*, BSObject*, void*);
void ForceUpdateProximityTriggerStatus(BSGO_Basic*, bool);
void PlayScriptedSound(ISceneNode*, CVector3, const CSoundTable::SSoundParms&, int, BSObject*);

void NonVisDestructFarthestSoldiers(int);
void* AllocateBoxVolume();
BSGO_Player* CreatePlayer(TriggerObject_struct*, int);
BSGO_Destructable* CreateDestructable(TriggerObject_struct*, int);
BSGO_Destructable* CreateCollisionVolume(TriggerObject_struct*, int);
BSGO_Soldier* CreateGerman(TriggerObject_struct*, int, bool);
void DestroyDelayedObject();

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

/* the dumped objects, a list in a pool of 25 nodes (members inferred) */
class CDumpObjectContainer {
public:
    CDumpObjectContainer() {
        m_nodes = (DumpNode*)new char[25 * sizeof(DumpNode)];
        Reset();
    }
    ~CDumpObjectContainer();
    void Reset() {
        memset(m_nodes, 0, 25 * sizeof(DumpNode));
        m_tail = 0;
        m_head = 0;
        m_count = 0;
    }

    DumpNode* m_nodes;
    DumpNode* m_head;
    DumpNode* m_tail;
    int m_count;
};

/* inferred: a delayed destruction and the frame it was queued in */
struct DelayDestroyEntry {
    BSGO_Basic* m_object;
    unsigned int m_frame;
};

static BSUtilObjectInstanceMemoryAllocator g_pObjectAllocators[2];  // destructables; soldiers and tanks
static BSUtilObjectInstanceMemoryAllocator g_pVolumeAllocator;      // spheres and boxes
static BSUtilObjectInstanceMemoryAllocator g_pAnimatedVolumeAllocator;
static BSUtilObjectInstanceMemoryAllocator g_pEnvModMechAllocator;  // collision volumes' scene nodes
static CDumpObjectContainer g_DumpObjectContainer;
static GermanCreationEntry g_pGermanCreationQueue[15];
static DelayDestroyEntry g_pDelayDestroyList[10];

int g_iGermanCreationQueueHeadIndex;
int g_iGermanCreationQueueTailIndex;
static int g_iNumGermansQueuedThisFrame;
static int g_delayDestroyHead;
static int g_delayDestroyTail;
static unsigned int g_frameCounter;
BSGO_Basic* g_pBoxList;
BSGO_Basic* g_pGermanList;
BSGO_Basic* g_pTankList;
int g_numActiveSoldiers;
int g_maxActiveSoldiers;
static float g_fDumpObjectCollisionRadius;
int g_iNumberOfEnemiesSpawned;

inline void* BSGO_Destructable::operator new(unsigned long) { return g_pObjectAllocators[0].GetFreeElement(true); }

inline void* BSGO_Soldier::operator new(unsigned long) { return g_pObjectAllocators[1].GetFreeElement(true); }

inline void* BSGO_Tank::operator new(unsigned long) {
    void* memory = g_pObjectAllocators[1].GetFreeElement(true);
    return memory;
}


inline void* BSGO_Soldier::GetEmbeddedHitReactionInfo() {
    return m_hitReaction;
}

inline _ProximityData* BSGO_Soldier::GetProximityData() {
    return (_ProximityData*)m_proximity;
}

inline ISceneNode* BSGO_Soldier::GetSceneNode() {
    return m_soldier;
}

inline void* BSGO_Soldier::GetScriptData() {
    return &m_health;
}

inline _ProximityData* BSGO_Tank::GetProximityData() {
    return (_ProximityData*)m_proximity;
}

inline ISceneNode* BSGO_Tank::GetSceneNode() {
    return m_node;
}

inline void* BSGO_Tank::GetScriptData() {
    return &m_health;
}

inline _ProximityData* BSGO_Destructable::GetProximityData() {
    return (_ProximityData*)m_proximity;
}

inline ISceneNode* BSGO_Destructable::GetSceneNode() {
    return m_node;
}

inline void* BSGO_Destructable::GetScriptData() {
    return &m_health;
}

CDumpObjectContainer::~CDumpObjectContainer() {
    delete[] (char*)m_nodes;
    m_nodes = 0;
}

// The memory needed by the file's allocators, each block after the first
// two padded to 16 bytes.
int CreateObjectGetMemoryRequirements() {
    int size = 0;
    size += g_pObjectAllocators[0].ComputeNeededSize(48, 200, 0);
    size += g_pObjectAllocators[1].ComputeNeededSize(248, 25, 0);
    size += (16 - (size & 15)) & 15;
    size += g_pVolumeAllocator.ComputeNeededSize(80, 450, 16);
    size += (16 - (size & 15)) & 15;
    size += g_pEnvModMechAllocator.ComputeNeededSize(128, 50, 16);
    size += (16 - (size & 15)) & 15;
    size += g_pAnimatedVolumeAllocator.ComputeNeededSize(1984, 50, 16);
    return size;
}

void InitObjectCreators() {
    int size = CreateObjectGetMemoryRequirements();
    char* memory = (char*)BSUtilGetMemory(size, 16);
    g_pObjectAllocators[0].Init(memory, 48, 200, 0);
    memory += g_pObjectAllocators[0].ComputeNeededSize(48, 200, 0);
    g_pObjectAllocators[1].Init(memory, 248, 25, 0);
    memory += g_pObjectAllocators[1].ComputeNeededSize(248, 25, 0);
    memory += (16 - ((int)memory & 15)) & 15;
    g_pVolumeAllocator.Init(memory, 80, 450, 16);
    memory += g_pVolumeAllocator.ComputeNeededSize(80, 450, 16);
    memory += (16 - ((int)memory & 15)) & 15;
    g_pEnvModMechAllocator.Init(memory, 128, 50, 16);
    memory += g_pEnvModMechAllocator.ComputeNeededSize(128, 50, 16);
    memory += (16 - ((int)memory & 15)) & 15;
    g_pAnimatedVolumeAllocator.Init(memory, 1984, 50, 16);
    memory += g_pAnimatedVolumeAllocator.ComputeNeededSize(1984, 50, 16);
    for (int i = 0; i < 10; i++) {
        g_pDelayDestroyList[i].m_frame = 0;
        g_pDelayDestroyList[i].m_object = 0;
    }
    g_pBoxList = 0;
    g_pGermanList = 0;
    g_pTankList = 0;
    g_frameCounter = 3;
    g_delayDestroyHead = 0;
    g_delayDestroyTail = 0;
    g_numActiveSoldiers = 0;
    g_maxActiveSoldiers = TLT_RESOURCE_DATA(TLTLevelResource, TLT_FindNextResourceByType((TLTResourceID)13, 0))->maxActiveSoldiers.value;
    g_iNumGermansQueuedThisFrame = 0;
    g_iGermanCreationQueueHeadIndex = 0;
    g_iGermanCreationQueueTailIndex = 0;
    for (int j = 0; j < 15; j++) {
        g_pGermanCreationQueue[j].m_trigger = 0;
        g_pGermanCreationQueue[j].m_index = -1;
        g_pGermanCreationQueue[j].m_wait = 0;
    }
    g_fDumpObjectCollisionRadius = TLT_RESOURCE_DATA(TLTSettingsResource, TLT_FindNextResourceByType((TLTResourceID)11, 0))->dumpCollisionRadius.value;
    g_DumpObjectContainer.Reset();
    g_iNumberOfEnemiesSpawned = 0;
}

void ShutdownObjectCreators() {
    while (g_delayDestroyHead != g_delayDestroyTail)
        DestroyDelayedObject();
    g_pBoxList = 0;
    g_pGermanList = 0;
    g_pTankList = 0;
}

void UpdateObjectCreation() {
    while (g_delayDestroyHead != g_delayDestroyTail && g_frameCounter - g_pDelayDestroyList[g_delayDestroyHead].m_frame >= 2)
        DestroyDelayedObject();
    int waited = 0;
    for (int i = g_iGermanCreationQueueHeadIndex; i != g_iGermanCreationQueueTailIndex; i = i + 1 >= 15 ? 0 : i + 1) {
        g_pGermanCreationQueue[i].m_wait++;
        if (g_pGermanCreationQueue[i].m_wait > 6)
            waited++;
    }
    NonVisDestructFarthestSoldiers(g_iNumGermansQueuedThisFrame + waited);
    g_iNumGermansQueuedThisFrame = 0;
    while (g_iGermanCreationQueueHeadIndex != g_iGermanCreationQueueTailIndex) {
        void* german = CreateGerman(g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].m_trigger, g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].m_index, false);
        if (!german)
            break;
        BSObjectTriggerEvent(g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].m_trigger->bsObject, 243, german, 0, false);
        g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].m_trigger = 0;
        g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].m_index = -1;
        g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].m_wait = 0;
        g_iGermanCreationQueueHeadIndex++;
        g_iGermanCreationQueueHeadIndex = g_iGermanCreationQueueHeadIndex >= 15 ? 0 : g_iGermanCreationQueueHeadIndex;
    }
    g_frameCounter++;
}

/* inferred: the player creation types by CRC */
inline void* CreateUnique(TriggerObject_struct* trigger, int index, void* data) {
    switch (trigger->core->crc) {
    case 0x271bd574:
    case (int)0xfd092133:
        return CreatePlayer(trigger, (int)data);
    }
    return CreateDestructable(trigger, index);
}

void* CreateObject(TriggerObject_struct* trigger, int index, void* data) {
    void* object = 0;
    MOH_core_Struct* core = trigger->core;
    switch (core->type) {
    case 2:
        object = CreateUnique(trigger, index, data);
        break;
    case 8:
        object = CreateCollisionVolume(trigger, index);
        break;
    case 3:
        object = CreateGerman(trigger, index, true);
        break;
    case 4:
        object = CreateDestructable(trigger, index);
        break;
    case 9:
        object = CParticleSystem::Create(core);
        if (((MOH_particle_Struct*)trigger->core)->params.values.field88 != 0.0f)
            object = 0;
        break;
    case 14:
        object = CLight::Create(core);
        if (!((MOH_animatedLight_Struct*)trigger->core)->mode)
            object = 0;
        break;
    case 0:
        DebugMsg("How is a UNIQUE_PROP trying to create something?\n");
        break;
    }
    return object;
}

inline BSObject* CPlayerObject::GetScriptObject() const {
    return m_script;
}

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

void MarkDumpObjectForDestruction(void*);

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

void MarkDumpObjectForDestruction(void* p) {
    DumpNode* node = (DumpNode*)p;
    node->m_object->MarkForDestruction(0);
    node->m_object = 0;
    UnlinkDumpNode(node);
}

void DestroyDumpObject(CStaticObject* object) {
    CStaticObjectFactory::DeallocateStaticObject(object);
    if (object->GetLocalBoundingVolume((ISceneNode::EVolumeType)3))
        g_pVolumeAllocator.FreeElement(object->GetLocalBoundingVolume((ISceneNode::EVolumeType)3));
    if (object->GetWorldBoundingVolume((ISceneNode::EVolumeType)3))
        g_pVolumeAllocator.FreeElement(object->GetWorldBoundingVolume((ISceneNode::EVolumeType)3));
}

void DestroyOldestDumpObject() {
    if (g_DumpObjectContainer.m_count > 0) {
        DumpNode* node = g_DumpObjectContainer.m_head;
        node->m_object->MarkForDestruction(0);
        node->m_object = 0;
        UnlinkDumpNode(node);
    }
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

inline void CAnimObject::SetScript(BSObject* script) {
    m_script = script;
}

BSGO_Soldier* CreateGerman(TriggerObject_struct* trigger, int param, bool queueIfFull) {
    if (g_numActiveSoldiers >= g_maxActiveSoldiers) {
        if (queueIfFull) {
            int tail = g_iGermanCreationQueueTailIndex;
            g_iNumGermansQueuedThisFrame++;
            g_pGermanCreationQueue[tail].m_trigger = trigger;
            g_pGermanCreationQueue[tail].m_index = param;
            g_iGermanCreationQueueTailIndex = tail + 1;
            g_pGermanCreationQueue[tail].m_wait = 0;
            g_iGermanCreationQueueTailIndex = g_iGermanCreationQueueTailIndex >= 15 ? 0 : g_iGermanCreationQueueTailIndex;
            static int guysLostCount = 0;
            if (g_iGermanCreationQueueTailIndex == g_iGermanCreationQueueHeadIndex) {
                guysLostCount++;
                g_iNumberOfEnemiesSpawned--;
                g_iGermanCreationQueueTailIndex--;
                g_iGermanCreationQueueTailIndex = g_iGermanCreationQueueTailIndex < 0 ? 14 : g_iGermanCreationQueueTailIndex;
                g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].m_trigger = 0;
                g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].m_index = -1;
                g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].m_wait = 0;
            } else {
                guysLostCount = 0;
            }
        }
        return 0;
    }

    int z, y, x;
    g_numActiveSoldiers++;
    MOH_enemy_Struct* record = (MOH_enemy_Struct*)trigger->core;
    BSGO_Soldier* object = new BSGO_Soldier;
    if (g_pGermanList)
        g_pGermanList->m_prev = object;
    object->m_next = g_pGermanList;
    object->m_prev = 0;
    g_pGermanList = object;

    CSoldierObject* soldier = (CSoldierObject*)(g_AnimObjFactory.AllocateObject(trigger->core->crc, (EObjectClass)1));
    int team;
    switch (record->core.state.team) {
    case 1:
        team = 5;
        break;
    case 2:
        team = 2;
        g_iNumberOfEnemiesSpawned++;
        break;
    case 0:
        team = 7;
        break;
    default:
        team = -1;
        DebugMsg("Unknown team affiliation\n");
        break;
    }
    ((ISceneNode*)soldier)->SetCollisionId((EClsnId)team);

    if (record->weapons[0] == 0)
        soldier->AddWeapon(0, 0x5760e46d);
    else
        soldier->AddWeapon(0, record->weapons[0]);
    soldier->AddWeapon(1, record->weapons[1]);
    soldier->AddWeapon(2, record->weapons[2]);

    CVector3 position;
    position.d.v[0] = record->core.position[0];
    position.d.v[1] = record->core.position[1];
    position.d.v[2] = record->core.position[2];
    soldier->Reset();
    soldier->SetPosition(position);

    {
        CMatrix matrix;
        record->core.rotation.GetMatrix(matrix);
        float rx, ry, rz;
        matrix.ToEulerXYZ(rx, ry, rz);
        soldier->Yaw(rz);
    }

    g_scene.Add(*soldier);
    object->m_soldier = soldier;
    object->m_proximity[1] = 0;
    object->m_proximity[0] = 0;
    object->m_proximity[3] = 0;
    object->m_proximity[2] = 0;
    object->m_health = record->health;

    if (record->core.scriptName) {
        CreateBSObject(record->core.scriptName, &object->m_object, object, trigger, &object->m_scriptData);
        soldier->SetScript(object->m_object);
        BSObjectTriggerEvent(object->m_object, 44, (void*)param, 0, false);
    } else {
        x = (int)position.d.v[0];
        y = (int)position.d.v[1];
        z = (int)position.d.v[2];
        DebugMsg("SOON TO BE ERROR! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
        DebugMsg("(repeated for importance)! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", x, y, z);
    }
    soldier->InitAI();

    soldier->SelectWeapon(0);

    position.Set(0.0f, 0.0f, 1.0f);
    soldier->m_doodad.m_soldier->SetAimDirection(position);
    soldier->m_doodad.m_soldier->SetAimPitchLimits(-1.2217305f, 1.5707964f);
    soldier->m_doodad.m_soldier->SetAimYawLimits(-0.34906584f, 0.34906584f);
    ForceUpdateProximityTriggerStatus(object, false);
    return object;
}

inline void CCollisionVolume::SetScript(BSObject* script) {
    m_script = script;
}

BSGO_Destructable* CreateCollisionVolume(TriggerObject_struct* trigger, int param) {
    MOH_mechanicEnvMod_Struct* record;
    int const c_param = param;
    TriggerObject_struct* const c_trigger = trigger;
    int z;
    int y;
    int x;
    record = (MOH_mechanicEnvMod_Struct*)c_trigger->core;
    CCollisionVolume* node;
    IVolume* volume;
    BSGO_Destructable* object = new BSGO_Destructable;
    if (g_pBoxList)
        g_pBoxList->m_prev = object;
    object->m_next = g_pBoxList;
    object->m_prev = 0;
    g_pBoxList = object;

    node = (CCollisionVolume*)g_pEnvModMechAllocator.GetFreeElement(true);
    node = new (node) CCollisionVolume;

    CMatrix matrix;
    CVector3 position;
    position.d.v[0] = record->core.position[0];
    position.d.v[1] = record->core.position[1];
    position.d.v[2] = record->core.position[2];
    record->core.rotation.GetMatrix(matrix);
    matrix.SetPos(position);

    volume = 0;
    if (record->core.shape == 0) {
        CVolSphere* sphere = new (g_pVolumeAllocator.GetFreeElement(true)) CVolSphere;
        sphere->SetRadius((float)record->core.size[0] / 16.0f);
        sphere->SetCenter(CVector3(0.0f, 0.0f, 0.0f));
        sphere->TransformedCopy(*sphere, matrix);
        volume = sphere;
    } else if (record->core.shape == 2) {
        CVolBox* box = new (g_pVolumeAllocator.GetFreeElement(true)) CVolBox;
        box->SetWidth((float)record->core.size[0] / 16.0f);
        box->SetDepth(-((float)record->core.size[2] / 16.0f));
        box->SetHeight((float)record->core.size[1] / 16.0f);
        box->SetCenter(CVector3(0.0f, 0.0f, 0.0f));
        box->SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
        box->TransformedCopy(*box, matrix);
        volume = box;
    }
    node->Init(volume, &matrix, (EClsnId)12);
    g_scene.Add(*node);
    object->m_node = node;
    object->m_health = record->health;

    if (record->core.scriptName) {
        CreateBSObject(record->core.scriptName, &object->m_object, object, c_trigger, &object->m_scriptData);
        node->SetScript(object->m_object);
        BSObjectTriggerEvent(object->m_object, 44, (void*)c_param, 0, false);
    } else {
        x = (int)position.d.v[0];
        y = (int)position.d.v[1];
        z = (int)position.d.v[2];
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
    return object;
}

CThrownObject* CreateSpecialThrownObject(TriggerObject_struct* trigger, int type, int value) {
    CStaticObject* object;
    CThrownObject* thrown;
    MOH_mechanic_Struct* record;
    BSGO_Destructable* go;
    object = CStaticObjectFactory::AllocateStaticObject(type, -1);
    if (!object)
        return 0;
    thrown = object->AsThrownObject();
    thrown->Init();
    thrown->SetCollisionId((EClsnId)18);
    g_scene.Add(*(ISceneNode*)thrown);
    if (trigger) {
        record = (MOH_mechanic_Struct*)trigger->core;
        if (record->core.scriptName) {
            go = new BSGO_Destructable;
            go->m_node = thrown;
            go->m_proximity[1] = 0;
            go->m_proximity[0] = 0;
            go->m_proximity[3] = 0;
            go->m_proximity[2] = 0;
            go->m_health = record->health;
            CreateBSObject(record->core.scriptName, &go->m_object, go, trigger, &go->m_scriptData);
            thrown->SetScript(go->m_object);
            BSObjectTriggerEvent(go->m_object, 44, (void*)value, 0, false);
        }
    }
    return thrown;
}

void DeleteSpecialThrownObject(CThrownObject* object) {
    object->CleanUp();
    CStaticObjectFactory::DeallocateStaticObject(object);
    BSObject* script = object->GetScriptObject();
    if (script) {
        g_pObjectAllocators[0].FreeElement(script->basic);
        DestroyBSObject(script);
    }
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

void SwapHierObject(CHierObject* object, int sub, int index) {
    int type = object->GetScriptObject()->triggerObject->core->crc;
    CStaticMesh* mesh = CStaticObjectFactory::GetStaticMesh(type, index);
    MotionData* motion = CStaticObjectFactory::GetMotionData(type, index);
    object->GetSubObject(sub)->SwapOut(mesh, motion);
}

void DestroySubHierObject(CHierObject* object, int sub) {
    object->GetSubObject(sub)->CleanUp();
}

inline void CStaticObject::SetScript(BSObject* script) {
    m_script = script;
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

void BSGO_Soldier::Destroy() {
    g_numActiveSoldiers--;
    Unlink(g_pGermanList);
    m_soldier->CleanUp();
    g_AnimObjFactory.ReleaseObject((CAnimObject*)m_soldier);
    DestroyBSObject(m_object);
    m_object = 0;
    m_soldier = 0;
    g_pObjectAllocators[1].FreeElement(this);
}

void BSGO_Tank::Destroy() {
    Unlink(g_pTankList);
    g_scene.Remove(*m_node);
    ((CTankObject*)m_node)->CleanUp();
    DestroyBSObject(m_object);
    m_object = 0;
    m_node = 0;
    g_pObjectAllocators[1].FreeElement(this);
}

void BSGO_Destructable::Destroy() {
    Unlink(g_pBoxList);
    g_scene.Remove(*m_node);
    void* local = m_node->GetLocalBoundingVolume((ISceneNode::EVolumeType)3);
    if (local)
        g_pVolumeAllocator.FreeElement(local);
    void* world = m_node->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
    if (world && world != local)
        g_pVolumeAllocator.FreeElement(world);
    switch (m_object->triggerObject->core->type) {
    case 8:
        g_pEnvModMechAllocator.FreeElement(m_node);
        break;
    case 2:
    case 4:
        CStaticObjectFactory::DeallocateStaticObject((CStaticObject*)m_node);
        break;
    }
    DestroyBSObject(m_object);
    m_object = 0;
    m_node = 0;
    g_pObjectAllocators[0].FreeElement(this);
}

void BSGO_Player::Destroy() {
    m_player->CleanUp();
    DestroyBSObject(m_object);
    m_object = 0;
    m_player = 0;
}

void DelayDestroyObject(BSGO_Basic* object) {
    if (object->GetSceneNode())
        object->GetSceneNode()->MarkForDestruction(2);
    if (object->m_object)
        object->m_object->uniqueID = -1;
}

// inferred (no symbol: the original linker dropped the copy its two callers leave unused): destroys the oldest object
// of the delayed-destruction queue
void DestroyDelayedObject() {
    BSGO_Basic* object = g_pDelayDestroyList[g_delayDestroyHead].m_object;
    BSSendMessage(441, object->m_object, object->m_object->triggerObject, object->m_object, object->m_object);
    object->Destroy();
    g_pDelayDestroyList[g_delayDestroyHead].m_frame = 0;
    g_pDelayDestroyList[g_delayDestroyHead].m_object = 0;
    g_delayDestroyHead++;
    if (g_delayDestroyHead >= 10)
        g_delayDestroyHead = 0;
}

inline void BSGO_Basic::Destroy() {
}

void* AllocateAnimatedVolume() {
    return new (g_pAnimatedVolumeAllocator.GetFreeElement(true)) CAnimatedVolume;
}

void FreeAnimatedVolume(void* volume) {
    g_pAnimatedVolumeAllocator.FreeElement(volume);
}

void* AllocateBoxVolume() {
    CVolBox* box = (CVolBox*)g_pVolumeAllocator.GetFreeElement(true);
    return new (box) CVolBox;
}

void FreeBoxVolume(void* volume) {
    g_pVolumeAllocator.FreeElement(volume);
}

void* AllocateSphereVolume() {
    return new (g_pVolumeAllocator.GetFreeElement(true)) CVolSphere;
}

void FreeSphereVolume(void* volume) {
    g_pVolumeAllocator.FreeElement(volume);
}

void NonVisDestructFarthestSoldiers(int count) {
    count -= g_maxActiveSoldiers - g_numActiveSoldiers;
    if (count <= 0)
        return;
    DebugMsg("-----The maximum number of soldiers in existance has been reached.\n");
    DebugMsg("-----This number is currently %d.  It is controled by commondata.crp\n", g_maxActiveSoldiers);
    DebugMsg("-----Attempting to remove %d soldiers\n", count);

    CVector3 playerPos;
    g_scene.GetPlayer(0)->GetPosition(playerPos);

    float distance[128];
    ISceneNode* nodes[128];
    int found = 0;
    for (BSGO_Basic* g = g_pGermanList; g; g = g->m_next, found++) {
        ISceneNode* node = g->GetSceneNode();
        if (((CSoldierObject*)node)->m_flag3160) {
            found--;
            continue;
        }
        CVector3 pos;
        node->GetPosition(pos);
        pos -= playerPos;
        nodes[found] = node;
        distance[found] = pos.LengthSq();
    }

    float limit = 1.0e35f;
    int removed = 0;
    while (removed < count) {
        float best = 0.0f;
        ISceneNode* farthest = 0;
        for (int i = 0; i < found; i++) {
            if (distance[i] > best && distance[i] < limit) {
                farthest = nodes[i];
                best = distance[i];
            }
        }
        limit = best;
        if (farthest) {
            if (BSObjectTriggerEvent(farthest->GetScriptObject(), 45, 0, 0, true)) {
                removed++;
                DebugMsg("-----I found a suitable candidate.\n");
            }
        } else {
            DebugMsg("WARNING:WARNING: I tried to NonVisDestruct %d soldiers because there\n", count);
            DebugMsg("WARNING:WARNING: are too many in existance, but I was only able to\n");
            DebugMsg("WARNING:WARNING: NonVisDestruct %d soldiers.  I'll try again later\n", removed);
            return;
        }
    }
}

inline _ProximityData* BSGO_Player::GetProximityData() {
    return (_ProximityData*)m_proximityData;
}

inline ISceneNode* BSGO_Player::GetSceneNode() {
    return m_player;
}

inline void* BSGO_Player::GetScriptData() {
    return &m_health;
}
