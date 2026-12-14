/* staticobjfactory.cpp: the static object templates and the object pools.
   PatchUpMVDFile byte-swaps a loaded motion data file in place (the header's
   count, a word at +4 and the relative flag, then each frame's position and
   rotation); a relative file then turns its per-frame position deltas into
   running sums, copying each frame's rotation through a local.
   DoesHelmetTypeStopBullets looks the object's template up by id and tests a
   flag in its definition data; the template's weak destructor follows it.
   Init counts the static, level, AI and variant resources, allocates the
   template array and fills one template per resource (id, flags, contents,
   variant, motion data, and the static or animated mesh built in place in the
   template's mesh slot, with lighting and fog turned off when the definition
   asks), then reads the pool sizes and allocates the object pools and their
   free lists. Reset links each object pool into its free list (static,
   hierarchy, attachable, thrown and static AI objects, through
   CStaticObject::m_link), clears the recycling and allocator indices, points
   the allocator table at three of the free lists and allocates the shared
   grenade, stick grenade, knife, wrench and bazooka objects by id.
   GetMotionData and GetStaticMesh binary-search the sorted templates by id and
   variant. DeallocateStaticObject reports the object and returns it to the
   free list of its kind. AllocateStaticObject finds the template, takes a slot
   of its kind (tank or hierarchy, attachable, thrown with the recycled ring,
   else a static object from the three alternate lists, destroying the oldest
   dump object when all are empty) and constructs the object in place.
   CompareStaticObjectDefinitions orders the templates for the sort.

   The functions, the globals and StaticObjectTemplate are named by the symbols.
   Inferred: the template's members (a mesh slot whose index is -1 when empty;
   the embedded mesh's size is not known), the byte-swap and mesh-slot helpers,
   the resource views and the case order. The variant loop's '(int)(i * 3)'
   keeps the original's register order; it is otherwise the same as 'i * 3'. */
#include "game/LevelFileContents.h"
extern "C" void* bsearch(const void*, const void*, unsigned long, unsigned long, int (*)(const void*, const void*));

#include "game/PlacementNew.h"
class CDrawContext;
#include "game/CStaticMesh.h"


class CStaticObject;

struct MotionData;  // game/MotionData.h, after CVector3.h

/* inferred views */
struct HELMETVIEW {
    unsigned char unknown000[164];
    int field164;
};

struct TEMPLATEDATAVIEW {
    unsigned char unknown0[8];
    HELMETVIEW* helmet;
};

/* inferred: the template's mesh slot (an index, -1 when empty, and storage
   for the mesh); its own name is not known */
struct MESHSLOTVIEW {
    MESHSLOTVIEW() { m_index = -1; }
    ~MESHSLOTVIEW() {
        if (Get())
            Get()->~CStaticMesh();
        m_index = -1;
    }
    CStaticMesh* Get() { return m_index >= 0 ? (CStaticMesh*)m_mesh : 0; }

    int m_index;
    unsigned char m_mesh[16];
};

class CStaticAnimMesh : public CStaticMesh {
public:
    CStaticAnimMesh() { m_anim = 0; }
    virtual ~CStaticAnimMesh();
    virtual void Draw(CDrawContext&, int);
    void Init(void*, bool);
    int numFrames() const;
    int ticksPerFrame() const;

    void* m_anim;
};


struct StaticObjectTemplate {
    CStaticMesh* GetMesh() { if (m_meshSlot.m_index >= 0) return (CStaticMesh*)m_meshSlot.m_mesh; return 0; }
    bool IsAnimated() const { return m_meshSlot.m_index >= 0 && (m_meshSlot.m_index & 2); }
    int NumFrames() { if (m_meshSlot.m_index >= 0 && (m_meshSlot.m_index & 2)) return ((CStaticAnimMesh*)&m_meshSlot.m_mesh)->numFrames(); return 0; }
    int TicksPerFrame() { if (m_meshSlot.m_index >= 0 && (m_meshSlot.m_index & 2)) return ((CStaticAnimMesh*)&m_meshSlot.m_mesh)->ticksPerFrame(); return 0; }
    void CreateAnimMesh(void* data, bool flag) {
        CStaticAnimMesh* mesh = (CStaticAnimMesh*)m_meshSlot.m_mesh;
        m_meshSlot.m_index = 2;
        (new (mesh) CStaticAnimMesh)->Init(data, flag);
    }
    void CreateStaticMesh(void* data, bool flag) {
        CStaticMesh* mesh = (CStaticMesh*)m_meshSlot.m_mesh;
        m_meshSlot.m_index = 0;
        (new (mesh) CStaticMesh)->Init(data, flag);
    }

    MESHSLOTVIEW m_meshSlot;
    int m_id;
    int m_flags;
    MotionData* m_motionData;
    LevelFileContentsStruct_* m_contents;
    TEMPLATEDATAVIEW* m_data;
    int m_variant;
};

class CCollision;
class CDrawContext;
class CMatrix;
class CBullet;
class CPlayerObject;
class CLight;
class BSObject;
class BPDLightVolume;
struct CAIDoodad;

#include "game/CVector3.h"
#include "game/MotionData.h"

class CThrownObject;

/* inferred virtual-table views (slot order from the original tables) */
#include "game/ISceneNode.h"


#include "game/IMovingSceneNode.h"
#include "game/CStaticObject.h"
#include "game/CThrownObject.h"

#include "game/CTankObject.h"

void DestroyOldestDumpObject();

// The file's globals in the original's section order.
CStaticObject* g_pStaticObjectGrenade;
CStaticObject* g_pStaticObjectBazooka;
CStaticObject* g_pStaticObjectStickGrenade;
CStaticObject* g_pStaticObjectKnife;
CStaticObject* g_pStaticObjectWrench;

#include "game/CStaticObjectFactory.h"


static int g_iStaticAIObjectPoolSize;
static int g_iStaticObjectPoolSize;
static int g_iAttachObjectPoolSize;
static int g_iHierObjectPoolSize;
static int g_numTemplates;
static int g_iMaxThrownObjects;
static int g_iMaxRecycledThrownObjects;
static int g_iRecycledThrownObjectsIndex;
static StaticObjectTemplate* g_pStaticObjectTemplates;
static int g_currentAlternateAllocatorArrayIndex;
static CStaticObject* g_pStaticObjectArray;
static CHierObject* g_pHierObjectArray;
static CHierObject* g_pHierObjectFreeList;
static CTankObject* g_pStaticAIObjectArray;
static CTankObject* g_pStaticAIObjectFreeList;
static CAttachableObject* g_pAttachableObjectArray;
static CThrownObject* g_pThrownObjectArray;
static CThrownObject* g_pRecycledThrownObjectArray;
static CStaticObject* g_pStaticObjectFreeList;
static CAttachableObject* g_pAttachableObjectFreeList;
static CThrownObject* g_pThrownObjectFreeList;
static void** g_ppAllocatorFreeLists[3];

int CompareStaticObjectDefinitions(const void*, const void*);

#include "game/DwiHashMap.h"

void DebugMsg(const char*, ...);
LevelFileContentsStruct_* TLT_FindNextResourceByTypeAndVal(TLTResourceID, int, int, LevelFileContentsStruct_*);
void* TLT_LoadFromRepository(const char*, int*, bool*);
extern "C" void qsort(void*, unsigned long, unsigned long, int (*)(const void*, const void*));

inline void Unlit(CStaticMesh* m) { m->EnableLighting(false); }
inline void Unfog(CStaticMesh* m) { m->EnableFogging(false); }
#define DEF(type, r) TLT_RESOURCE_DATA(type, r)

inline void ChangeEndian(int& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
#endif
}

inline void EndianSwap(float& value, bool) {
    ChangeEndian(*reinterpret_cast<int*>(&value));
}

/* inferred: the vector's byte swap, inline (no CVector3::EndianSwap symbol) */
inline void EndianSwap(CVector3& v) {
    EndianSwap(v.d.v[0], true);
    EndianSwap(v.d.v[1], true);
    EndianSwap(v.d.v[2], true);
}

void CStaticObjectFactory::PatchUpMVDFile(MotionData* data) {
    ChangeEndian(data->count);
    ChangeEndian(data->ticks);
    ChangeEndian(data->transform);
    for (int i = 0; i < data->count; i++) {
        EndianSwap(data->keys[i].m_position);
        data->keys[i].m_rotation.EndianSwap();
    }
    if (data->transform) {
        CVector3 sum(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < data->count; i++) {
            sum += data->keys[i].m_position;
            CQuaternion q(data->keys[i].m_rotation);
            data->keys[i].m_rotation = q;
            data->keys[i].m_position = sum;
        }
    }
}

bool CStaticObjectFactory::DoesHelmetTypeStopBullets(int type) {
    StaticObjectTemplate key;
    StaticObjectTemplate* found;

    key.m_id = type;
    key.m_variant = -1;
    found = (StaticObjectTemplate*)bsearch(&key, g_pStaticObjectTemplates, g_numTemplates, sizeof(StaticObjectTemplate), CompareStaticObjectDefinitions);
    return !found->m_data->helmet->field164;
}

void CStaticObjectFactory::Init() {
    LevelFileContentsStruct_* r;
    for (r = TLT_FindNextResourceByType((TLTResourceID)10, 0); r; r = TLT_FindNextResourceByType((TLTResourceID)10, r))
        if (DEF(TLTStaticObjectResource, r)->mesh.value)
            g_numTemplates++;
    for (r = TLT_FindNextResourceByType((TLTResourceID)19, 0); r; r = TLT_FindNextResourceByType((TLTResourceID)19, r))
        g_numTemplates++;
    for (r = TLT_FindNextResourceByType((TLTResourceID)9, 0); r; r = TLT_FindNextResourceByType((TLTResourceID)9, r))
        if (DEF(TLTAnimObjectResource, r)->helmetMesh.value)
            g_numTemplates++;
    for (r = TLT_FindNextResourceByType((TLTResourceID)21, 0); r; r = TLT_FindNextResourceByType((TLTResourceID)21, r))
        g_numTemplates += DEF(TLTVariantObjectResource, r)->count.value;
    if (g_numTemplates > 0) {
        g_pStaticObjectTemplates = new StaticObjectTemplate[g_numTemplates];
        int count = 0;
        for (r = TLT_FindNextResourceByType((TLTResourceID)10, 0); r; r = TLT_FindNextResourceByType((TLTResourceID)10, r)) {
            if (DEF(TLTStaticObjectResource, r)->mesh.value) {
                g_pStaticObjectTemplates[count].m_id = DEF(TLTStaticObjectResource, r)->id.value;
                g_pStaticObjectTemplates[count].m_flags = DEF(TLTStaticObjectResource, r)->flags.value;
                g_pStaticObjectTemplates[count].m_contents = r;
                g_pStaticObjectTemplates[count].m_variant = -1;
                if (DEF(TLTStaticObjectResource, r)->motion.value) {
                    int size = 0;
                    bool cached = false;
                    g_pStaticObjectTemplates[count].m_motionData =
                        (MotionData*)TLT_LoadFromRepository(DEF(TLTStaticObjectResource, r)->motion.value, &size, &cached);
                    if (!cached)
                        PatchUpMVDFile(g_pStaticObjectTemplates[count].m_motionData);
                } else {
                    g_pStaticObjectTemplates[count].m_motionData = 0;
                }
                int size;
                bool cached;
                void* data = TLT_LoadFromRepository(DEF(TLTStaticObjectResource, r)->mesh.value, &size, &cached);
                if (g_pStaticObjectTemplates[count].m_flags & 2)
                    g_pStaticObjectTemplates[count].CreateAnimMesh(data, !cached);
                else
                    g_pStaticObjectTemplates[count].CreateStaticMesh(data, !cached);
                if (DEF(TLTStaticObjectResource, r)->noLighting.value)
                    Unlit(g_pStaticObjectTemplates[count].GetMesh());
                if (DEF(TLTStaticObjectResource, r)->noFog.value)
                    Unfog(g_pStaticObjectTemplates[count].GetMesh());
                count++;
            }
        }
        r = TLT_FindNextResourceByType((TLTResourceID)19, 0);
        while (r) {
            g_pStaticObjectTemplates[count].m_id = DEF(TLTPlayerWeaponResource, r)->id.value;
            g_pStaticObjectTemplates[count].m_flags = 0;
            g_pStaticObjectTemplates[count].m_motionData = 0;
            g_pStaticObjectTemplates[count].m_contents = r;
            g_pStaticObjectTemplates[count].m_variant = -1;
            int size;
            bool cached;
            void* data = TLT_LoadFromRepository(DEF(TLTPlayerWeaponResource, r)->staticMesh.value, &size, &cached);
            int flags = g_pStaticObjectTemplates[count].m_flags;
            DebugMsg("Loading static mesh file %s\n", DEF(TLTPlayerWeaponResource, r)->staticMesh.value);
            if (flags & 2)
                g_pStaticObjectTemplates[count].CreateAnimMesh(data, !cached);
            else
                g_pStaticObjectTemplates[count].CreateStaticMesh(data, !cached);
            r = TLT_FindNextResourceByType((TLTResourceID)19, r);
            count++;
        }
        LevelFileContentsStruct_* thrown = TLT_FindNextResourceByTypeAndVal((TLTResourceID)10, 1, 0x7d06eb90, 0);
        for (r = TLT_FindNextResourceByType((TLTResourceID)9, 0); r; r = TLT_FindNextResourceByType((TLTResourceID)9, r)) {
            if (DEF(TLTAnimObjectResource, r)->helmetMesh.value) {
                g_pStaticObjectTemplates[count].m_id = DEF(TLTAnimObjectResource, r)->id.value;
                g_pStaticObjectTemplates[count].m_flags = 4;
                g_pStaticObjectTemplates[count].m_motionData = 0;
                g_pStaticObjectTemplates[count].m_contents = thrown;
                g_pStaticObjectTemplates[count].m_data = (TEMPLATEDATAVIEW*)r;
                g_pStaticObjectTemplates[count].m_variant = -1;
                int size;
                bool cached;
                void* data = TLT_LoadFromRepository(DEF(TLTAnimObjectResource, r)->helmetMesh.value, &size, &cached);
                g_pStaticObjectTemplates[count].CreateStaticMesh(data, !cached);
                count++;
            }
        }
        for (r = TLT_FindNextResourceByType((TLTResourceID)21, 0); r; r = TLT_FindNextResourceByType((TLTResourceID)21, r)) {
            for (int i = 0; i < DEF(TLTVariantObjectResource, r)->count.value; i++) {
                g_pStaticObjectTemplates[count].m_id = DEF(TLTVariantObjectResource, r)->id.value;
                g_pStaticObjectTemplates[count].m_flags = TLT_RESOURCE_DATA(TLTPair, r)[(int)(i * 3) + 6].value;
                g_pStaticObjectTemplates[count].m_flags |= 8;
                g_pStaticObjectTemplates[count].m_contents = r;
                g_pStaticObjectTemplates[count].m_variant = i;
                if (((GAME_PTR32(const char)*)&TLT_RESOURCE_DATA(TLTPair, r)[i * 3 + 7])[1]) {
                    int size = 0;
                    bool cached = false;
                    g_pStaticObjectTemplates[count].m_motionData =
                        (MotionData*)TLT_LoadFromRepository(((GAME_PTR32(const char)*)&TLT_RESOURCE_DATA(TLTPair, r)[i * 3 + 7])[1], &size, &cached);
                    if (!cached)
                        PatchUpMVDFile(g_pStaticObjectTemplates[count].m_motionData);
                } else {
                    g_pStaticObjectTemplates[count].m_motionData = 0;
                }
                int size;
                bool cached;
                void* data = TLT_LoadFromRepository(TLT_RESOURCE_DATA(TLTStringPair, r)[(int)(i * 3) + 5].value, &size, &cached);
                if (g_pStaticObjectTemplates[count].m_flags & 2)
                    g_pStaticObjectTemplates[count].CreateAnimMesh(data, !cached);
                else
                    g_pStaticObjectTemplates[count].CreateStaticMesh(data, !cached);
                if (DEF(TLTVariantObjectResource, r)->noLighting.value)
                    Unlit(g_pStaticObjectTemplates[count].GetMesh());
                if (DEF(TLTVariantObjectResource, r)->noFog.value)
                    Unfog(g_pStaticObjectTemplates[count].GetMesh());
                count++;
            }
        }
    }
    g_iMaxRecycledThrownObjects = DEF(TLTSettingsResource, TLT_FindNextResourceByType((TLTResourceID)11, 0))->maxRecycledThrown.value;
    LevelFileContentsStruct_* pools = TLT_FindNextResourceByType((TLTResourceID)13, 0);
    g_iStaticObjectPoolSize = DEF(TLTLevelResource, pools)->staticPool.value;
    g_iAttachObjectPoolSize = DEF(TLTLevelResource, pools)->attachPool.value;
    g_iHierObjectPoolSize = DEF(TLTLevelResource, pools)->hierPool.value;
    g_iStaticAIObjectPoolSize = DEF(TLTLevelResource, pools)->staticAIPool.value;
    g_iMaxThrownObjects = DEF(TLTLevelResource, pools)->thrownPool.value;
    g_pStaticObjectArray = new CStaticObject[g_iStaticObjectPoolSize];
    g_pHierObjectArray = new CHierObject[g_iHierObjectPoolSize];
    g_pStaticAIObjectArray = new CTankObject[g_iStaticAIObjectPoolSize];
    g_pAttachableObjectArray = new CAttachableObject[g_iAttachObjectPoolSize];
    g_pThrownObjectArray = new CThrownObject[g_iMaxThrownObjects];
    g_pRecycledThrownObjectArray = new CThrownObject[g_iMaxRecycledThrownObjects];
    g_pStaticObjectFreeList = g_pStaticObjectArray;
    g_pHierObjectFreeList = g_pHierObjectArray;
    g_pStaticAIObjectFreeList = g_pStaticAIObjectArray;
    g_pAttachableObjectFreeList = g_pAttachableObjectArray;
    g_pThrownObjectFreeList = g_pThrownObjectArray;
    for (int i = 0; i < g_iStaticObjectPoolSize - 1; i++)
        g_pStaticObjectArray[i].m_link = &g_pStaticObjectArray[i + 1];
    g_pStaticObjectArray[g_iStaticObjectPoolSize - 1].m_link = 0;
    for (int i = 0; i < g_iHierObjectPoolSize - 1; i++)
        g_pHierObjectArray[i].m_link = &g_pHierObjectArray[i + 1];
    g_pHierObjectArray[g_iHierObjectPoolSize - 1].m_link = 0;
    for (int i = 0; i < g_iAttachObjectPoolSize - 1; i++)
        g_pAttachableObjectArray[i].m_link = &g_pAttachableObjectArray[i + 1];
    g_pAttachableObjectArray[g_iAttachObjectPoolSize - 1].m_link = 0;
    for (int i = 0; i < g_iMaxThrownObjects; i++)
        g_pThrownObjectArray[i].m_link = &g_pThrownObjectArray[i + 1];
    g_pThrownObjectArray[g_iMaxThrownObjects - 1].m_link = 0;
    for (int i = 0; i < g_iStaticAIObjectPoolSize; i++)
        g_pStaticAIObjectArray[i].m_link = &g_pStaticAIObjectArray[i + 1];
    g_pStaticAIObjectArray[g_iStaticAIObjectPoolSize - 1].m_link = 0;
    qsort(g_pStaticObjectTemplates, g_numTemplates, sizeof(StaticObjectTemplate), CompareStaticObjectDefinitions);
    g_currentAlternateAllocatorArrayIndex = 0;
    g_ppAllocatorFreeLists[0] = (void**)&g_pHierObjectFreeList;
    g_ppAllocatorFreeLists[1] = (void**)&g_pAttachableObjectFreeList;
    g_ppAllocatorFreeLists[2] = (void**)&g_pThrownObjectFreeList;
    g_pStaticObjectGrenade = AllocateStaticObject(0xa55dda2d, -1);
    g_pStaticObjectStickGrenade = AllocateStaticObject(0x83674487, -1);
    g_pStaticObjectKnife = AllocateStaticObject(0x7b81b72c, -1);
    g_pStaticObjectWrench = AllocateStaticObject(0x60531a56, -1);
    g_pStaticObjectBazooka = AllocateStaticObject(0xd23d51cf, -1);
}

void CStaticObjectFactory::Reset() {
    g_pStaticObjectFreeList = g_pStaticObjectArray;
    g_pHierObjectFreeList = g_pHierObjectArray;
    g_pStaticAIObjectFreeList = g_pStaticAIObjectArray;
    g_pAttachableObjectFreeList = g_pAttachableObjectArray;
    g_pThrownObjectFreeList = g_pThrownObjectArray;
    for (int i = 0; i < g_iStaticObjectPoolSize - 1; i++)
        g_pStaticObjectArray[i].m_link = &g_pStaticObjectArray[i + 1];
    g_pStaticObjectArray[g_iStaticObjectPoolSize - 1].m_link = 0;
    for (int i = 0; i < g_iHierObjectPoolSize - 1; i++)
        g_pHierObjectArray[i].m_link = &g_pHierObjectArray[i + 1];
    g_pHierObjectArray[g_iHierObjectPoolSize - 1].m_link = 0;
    for (int i = 0; i < g_iAttachObjectPoolSize - 1; i++)
        g_pAttachableObjectArray[i].m_link = &g_pAttachableObjectArray[i + 1];
    g_pAttachableObjectArray[g_iAttachObjectPoolSize - 1].m_link = 0;
    for (int i = 0; i < g_iMaxThrownObjects; i++)
        g_pThrownObjectArray[i].m_link = &g_pThrownObjectArray[i + 1];
    g_pThrownObjectArray[g_iMaxThrownObjects - 1].m_link = 0;
    for (int i = 0; i < g_iStaticAIObjectPoolSize; i++)
        g_pStaticAIObjectArray[i].m_link = &g_pStaticAIObjectArray[i + 1];
    g_pStaticAIObjectArray[g_iStaticAIObjectPoolSize - 1].m_link = 0;
    g_iRecycledThrownObjectsIndex = 0;
    g_currentAlternateAllocatorArrayIndex = 0;
    g_ppAllocatorFreeLists[0] = (void**)&g_pHierObjectFreeList;
    g_ppAllocatorFreeLists[1] = (void**)&g_pAttachableObjectFreeList;
    g_ppAllocatorFreeLists[2] = (void**)&g_pThrownObjectFreeList;
    g_pStaticObjectGrenade = AllocateStaticObject(0xa55dda2d, -1);
    g_pStaticObjectStickGrenade = AllocateStaticObject(0x83674487, -1);
    g_pStaticObjectKnife = AllocateStaticObject(0x7b81b72c, -1);
    g_pStaticObjectWrench = AllocateStaticObject(0x60531a56, -1);
    g_pStaticObjectBazooka = AllocateStaticObject(0xd23d51cf, -1);
}

MotionData* CStaticObjectFactory::GetMotionData(int id, int variant) {
    StaticObjectTemplate key;
    StaticObjectTemplate* found;

    key.m_id = id;
    key.m_variant = variant;
    found = (StaticObjectTemplate*)bsearch(&key, g_pStaticObjectTemplates, g_numTemplates, sizeof(StaticObjectTemplate), CompareStaticObjectDefinitions);
    if (!found)
        return 0;
    return found->m_motionData;
}

CStaticMesh* CStaticObjectFactory::GetStaticMesh(int id, int variant) {
    StaticObjectTemplate key;
    StaticObjectTemplate* found;

    key.m_id = id;
    key.m_variant = variant;
    found = (StaticObjectTemplate*)bsearch(&key, g_pStaticObjectTemplates, g_numTemplates, sizeof(StaticObjectTemplate), CompareStaticObjectDefinitions);
    if (!found)
        return 0;
    return found->m_meshSlot.Get();
}

void CStaticObjectFactory::DeallocateStaticObject(CStaticObject* object) {
    void* address = object;
    DebugMsg("Deallocating static object %x <<<d %x>>>\n", address, address);
    switch (object->GetObjectType()) {
    case 8:
        if (object->AsHierTankObject()) {
            object->m_link = g_pStaticAIObjectFreeList;
            g_pStaticAIObjectFreeList = static_cast<CTankObject*>(object);
        } else {
            object->m_link = g_pHierObjectFreeList;
            g_pHierObjectFreeList = static_cast<CHierObject*>(object);
        }
        break;
    case 0:
        if (object >= g_pStaticObjectArray &&
            object < g_pStaticObjectArray + g_iStaticObjectPoolSize) {
            object->m_link = g_pStaticObjectFreeList;
            g_pStaticObjectFreeList = object;
        } else if ((CAttachableObject*)object >= g_pAttachableObjectArray &&
                   (CAttachableObject*)object < g_pAttachableObjectArray + g_iAttachObjectPoolSize) {
            object->m_link = g_pAttachableObjectFreeList;
            g_pAttachableObjectFreeList = static_cast<CAttachableObject*>(object);
        } else if ((CThrownObject*)object >= g_pThrownObjectArray &&
                   (CThrownObject*)object < g_pThrownObjectArray + g_iMaxThrownObjects) {
            object->m_link = g_pThrownObjectFreeList;
            g_pThrownObjectFreeList = static_cast<CThrownObject*>(object);
        } else if ((CHierObject*)object >= g_pHierObjectArray &&
                   (CHierObject*)object < g_pHierObjectArray + g_iHierObjectPoolSize) {
            object->m_link = g_pHierObjectFreeList;
            g_pHierObjectFreeList = static_cast<CHierObject*>(object);
        }
        break;
    case 1:
        object->m_link = g_pAttachableObjectFreeList;
        g_pAttachableObjectFreeList = static_cast<CAttachableObject*>(object);
        break;
    case 4: {
        CThrownObject* thrown = object->AsThrownObject();
        if (thrown->flag3) {
            thrown->SetDeleted(true);
        } else {
            object->m_link = g_pThrownObjectFreeList;
            g_pThrownObjectFreeList = static_cast<CThrownObject*>(object);
        }
        break;
    }
    }
}

static inline CStaticObject* PopFreeSlot() {
    CStaticObject** list;
    if (g_pStaticObjectFreeList) {
        list = &g_pStaticObjectFreeList;
    } else {
        int index = g_currentAlternateAllocatorArrayIndex;
        if (*g_ppAllocatorFreeLists[index])
            list = (CStaticObject**)g_ppAllocatorFreeLists[index];
        else if (*g_ppAllocatorFreeLists[(index + 1) % 3])
            list = (CStaticObject**)g_ppAllocatorFreeLists[(index + 1) % 3];
        else if (*g_ppAllocatorFreeLists[(index + 2) % 3])
            list = (CStaticObject**)g_ppAllocatorFreeLists[(index + 2) % 3];
        else {
            DestroyOldestDumpObject();
            if (g_pStaticObjectFreeList)
                list = &g_pStaticObjectFreeList;
            else
                return 0;
        }
    }
    CStaticObject* slot = *list;
    *list = slot->m_link;
    g_currentAlternateAllocatorArrayIndex++;
    g_currentAlternateAllocatorArrayIndex = g_currentAlternateAllocatorArrayIndex >= 3 ? 0 : g_currentAlternateAllocatorArrayIndex;
    return slot;
}

CStaticObject* CStaticObjectFactory::AllocateStaticObject(int id, int variant) {
    StaticObjectTemplate key;
    StaticObjectTemplate* t;
    CStaticObject* object;

    key.m_id = id;
    key.m_variant = variant;
    t = (StaticObjectTemplate*)bsearch(&key, g_pStaticObjectTemplates, g_numTemplates, sizeof(StaticObjectTemplate), CompareStaticObjectDefinitions);
    if (t->m_flags & 8) {
        if (variant == 0 && TLT_RESOURCE_DATA(TLTVariantObjectResource, t->m_contents)->hasAI.value != 0) {
            CTankObject* slot = g_pStaticAIObjectFreeList;
            if (!slot) {
                DebugMsg("Static object factory memory is used up.  Unable to allocate hierobject with AI 0x%x\n", id);
                return 0;
            }
            g_pStaticAIObjectFreeList = (CTankObject*)slot->m_link;
            CTankObject* mem = (CTankObject*)slot;
            DebugMsg("Allocating static object CRC: %x, obj num %d, returned %x <<<a AIObj %x,%x>>>\n", id, variant, slot, id, slot);
            if (t->m_motionData)
                object = (CStaticObject*)new (mem) CTankObject(t->GetMesh(), t->NumFrames(), t->TicksPerFrame(), t->m_motionData->count, t->m_motionData->ticks, t->m_motionData->transform, (CStaticObject::MotionFrame*)t->m_motionData->keys);
            else
                object = (CStaticObject*)new (mem) CTankObject(t->GetMesh(), t->NumFrames(), t->TicksPerFrame(), 0, 0, 0, 0);
        } else {
            if (!g_pHierObjectFreeList) {
                DebugMsg("Static object factory memory is used up.  Unable to allocate hierobject without AI 0x%x\n", id);
                return 0;
            }
            CHierObject* slot = g_pHierObjectFreeList;
            g_pHierObjectFreeList = (CHierObject*)slot->m_link;
            DebugMsg("Allocating static object CRC: %x, obj num %d, returned %x <<<a Hier %x,%x>>>\n", id, variant, slot, id, slot);
            if (t->m_motionData)
                object = (CStaticObject*)new (slot) CHierObject(t->GetMesh(), t->NumFrames(), t->TicksPerFrame(), t->m_motionData->count, t->m_motionData->ticks, t->m_motionData->transform, (CStaticObject::MotionFrame*)t->m_motionData->keys);
            else
                object = (CStaticObject*)new (slot) CHierObject(t->GetMesh(), t->NumFrames(), t->TicksPerFrame(), 0, 0, 0, 0);
        }
    } else if (t->m_flags & 1) {
        if (!g_pAttachableObjectFreeList) {
            DebugMsg("Attachable static object factory memory is used up.  Unable to allocate object 0x%x\n", id);
            return 0;
        }
        CAttachableObject* slot = g_pAttachableObjectFreeList;
        g_pAttachableObjectFreeList = (CAttachableObject*)slot->m_link;
        DebugMsg("Allocating static object CRC: %x, obj num %d, returned %x <<<a Attach %x,%x>>>\n", id, variant, slot, id, slot);
        if (t->m_motionData)
            object = (CStaticObject*)new (slot) CAttachableObject(t->GetMesh(), t->NumFrames(), t->TicksPerFrame(), t->m_motionData->count, t->m_motionData->ticks, t->m_motionData->transform, (CStaticObject::MotionFrame*)t->m_motionData->keys);
        else
            object = (CStaticObject*)new (slot) CAttachableObject(t->GetMesh(), t->NumFrames(), t->TicksPerFrame(), 0, 0, 0, 0);
    } else if (t->m_flags & 4) {
        void* slot;
        if (TLT_RESOURCE_DATA(TLTStaticObjectResource, t->m_contents)->recycled.value != 0) {
            int index = g_iRecycledThrownObjectsIndex % g_iMaxRecycledThrownObjects;
            if (g_iRecycledThrownObjectsIndex >= g_iMaxRecycledThrownObjects) {
                int last = index > 0 ? index - 1 : g_iMaxRecycledThrownObjects - 1;
                while (index != last) {
                    if (g_pRecycledThrownObjectArray[index].deleted)
                        break;
                    index = index == g_iMaxRecycledThrownObjects - 1 ? 0 : index + 1;
                    g_iRecycledThrownObjectsIndex++;
                }
                if (index == last) {
                    g_pRecycledThrownObjectArray[index].MarkForDestruction(0);
                    return 0;
                }
            } else {
                g_iRecycledThrownObjectsIndex++;
            }
            slot = &g_pRecycledThrownObjectArray[index];
        } else {
            slot = g_pThrownObjectFreeList;
            g_pThrownObjectFreeList = (CThrownObject*)((CThrownObject*)slot)->m_link;
        }
        DebugMsg("Allocating static object CRC: %x, obj num %d, returned %x <<<a Thrown %x,%x>>>\n", id, variant, slot, id, slot);
        object = (CStaticObject*)new (slot) CThrownObject(t->GetMesh(), t->NumFrames(), t->TicksPerFrame(), 0, 0, 0, 0, t->m_contents);
    } else {
        CStaticObject* slot;
        slot = PopFreeSlot();
        if (!slot) {
            DebugMsg("Static object factory memory is used up.  Unable to allocate object 0x%x\n", id);
            return 0;
        }
        DebugMsg("Allocating static object CRC: %x, obj num %d, returned %x <<<a Normal %x,%x>>>\n", id, variant, slot, id, slot);
        if (t->m_motionData)
            object = (CStaticObject*)new (slot) CStaticObject(t->GetMesh(), t->NumFrames(), t->TicksPerFrame(), t->m_motionData->count, t->m_motionData->ticks, t->m_motionData->transform, (CStaticObject::MotionFrame*)t->m_motionData->keys);
        else
            object = (CStaticObject*)new (slot) CStaticObject(t->GetMesh(), t->NumFrames(), t->TicksPerFrame(), 0, 0, 0, 0);
    }
    return object;
}

int CompareStaticObjectDefinitions(const void* a, const void* b) {
    const StaticObjectTemplate* x = (const StaticObjectTemplate*)a;
    const StaticObjectTemplate* y = (const StaticObjectTemplate*)b;

    if (x->m_id < y->m_id)
        return -1;
    if (x->m_id > y->m_id)
        return 1;
    if (x->m_variant < y->m_variant)
        return -1;
    return x->m_variant > y->m_variant;
}
