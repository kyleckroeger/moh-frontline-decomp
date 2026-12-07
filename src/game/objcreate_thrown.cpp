// A fragment of objcreate.cpp (0x8003eb40): DeleteSpecialThrownObject (the
// thrown object cleans up, returns to the static-object factory, and its
// script object's game object goes back to the first object allocator before
// the script object is destroyed), then CreateSpecialThrownObject. A
// static object of the requested type is allocated from the factory (none:
// null); its thrown-object interface is initialised, given collision id 18
// and added to the scene. When the trigger names a script, a destructable
// script game object is allocated from the file's first object allocator
// (a class operator new, inferred) and built by the inline BSGO_Basic and
// BSGO_Destructable constructors; it is given the thrown object as its scene
// node, its proximity words are cleared and it takes the record's health byte;
// its script object is created and handed to the thrown object, and the
// script receives event 44 with the given value. The
// thrown object is returned. The file name is this project's; the original
// record is objcreate.cpp. The classes, functions and globals are named by
// the symbols; the members, the record kind (the mechanic record: its +0x70 health goes to the
// destructable's health, as in objcreate_german), the event and collision
// values and the result type are inferred. CStaticObject is the shared header's
// (its inline SetCollisionId/GetScriptObject copies are weak
// duplicates); CThrownObject's CleanUp is the slot at +356 after them, and the
// tables stay elsewhere.
class BSObject;
class ISceneNode;
class CThrownObject;

#include "game/GamePtr32.h"

#include "game/BPDRecords.h"

struct TriggerObject_struct {
    int unknown00;
    MOH_core_Struct* core;
};

#include "game/CStaticObject.h"


// CThrownObject (no shared header yet): CleanUp is its first slot after CStaticObject's (+0x164)
class CThrownObject : public CStaticObject {
public:
    virtual void CleanUp();
};

class CStaticObjectFactory {
public:
    static CStaticObject* AllocateStaticObject(int, int);
    static void DeallocateStaticObject(CStaticObject*);
};

#include "game/CScene.h"


extern CScene g_scene;

class BSUtilObjectInstanceMemoryAllocator {
public:
    void* GetFreeElement(bool);
    void FreeElement(void*);
};

extern BSUtilObjectInstanceMemoryAllocator g_pObjectAllocators[];

#include "game/BSGO_Basic.h"

class BSGO_Destructable : public BSGO_Basic {
public:
    static void* operator new(unsigned long) { return g_pObjectAllocators[0].GetFreeElement(true); }
    BSGO_Destructable() {}
    virtual void Destroy();

    int m_health;
    unsigned char unknown14[4];
    void* m_scriptData;
    ISceneNode* m_sceneNode;
    int m_proximity[4];
};

void CreateBSObject(const char*, BSObject**, BSGO_Basic*, TriggerObject_struct*, void**);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

/* Inferred: the script object's game object at +12. */
struct BSObjectView {
    unsigned char unknown00[12];
    void* gameObject;
};

void DestroyBSObject(BSObject*);

void DeleteSpecialThrownObject(CThrownObject* object) {
    object->CleanUp();
    CStaticObjectFactory::DeallocateStaticObject(object);
    BSObject* script = object->GetScriptObject();
    if (script) {
        g_pObjectAllocators[0].FreeElement(((BSObjectView*)script)->gameObject);
        DestroyBSObject(script);
    }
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
            go->m_sceneNode = (ISceneNode*)thrown;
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
