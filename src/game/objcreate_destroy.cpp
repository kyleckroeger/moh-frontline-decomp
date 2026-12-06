// A fragment of objcreate.cpp (0x8003c3d0): BSGO_Destructable::Destroy,
// BSGO_Tank::Destroy and BSGO_Soldier::Destroy. Each unlinks the script game
// object from its list (the box list, the tank list, or the German list after
// counting one less active soldier) and releases its scene object: a
// destructable is removed from the scene, its local and world box volumes go
// back to the volume allocator (the world one only when it is a separate
// volume), and its object goes back to the static-object factory (script class
// types 2 and 4) or the environment-mechanic allocator (type 8); a tank is
// removed from the scene and cleaned up through its table; a soldier is cleaned
// up and returned to the animated-object factory. Each then destroys the script
// object, clears both pointers and returns the record to its object allocator
// (the first for a destructable, the second otherwise). Each Destroy is the key
// function of its class's table, so the unit holds __vt__17BSGO_Destructable,
// __vt__9BSGO_Tank and __vt__12BSGO_Soldier with their type records (RTTI on);
// BSGO_Basic's file-local type record is a file duplicate of objcreate_volumes'.
// The allocators belong to the file's .bss block, reached from its base
// register, so the block is defined here with size views and pooled. The file
// is compiled with deferred inlining (the tables come out in that order), so
// the functions are written in reverse image order. The classes, functions
// and globals are named by the symbols; BSGO_Basic's three words before its table pointer (the
// script object and the list links) follow objcreate_volumes.cpp, the
// scene-object members follow objcreate.cpp, and the tank's clean-up slot
// (+356), the destructable's scene object (+28) and volume slots, the script
// class view, the Unlink inline and the accessors' result types are inferred.
class BSObject;
void DestroyBSObject(BSObject*);

class BSUtilObjectInstanceMemoryAllocator {
public:
    void FreeElement(void*);

    unsigned char unknown00[28];
};

#include "game/ISceneNode.h"


/* inferred: the tank's scene object (a CTankObject: CleanUp is slot +356 of __vt__11CTankObject);
   the slots between ISceneNode's last (+0xd8) and CleanUp are placeholders */
class TankNodeView : public ISceneNode {
public:
    virtual void vf0dc();
    virtual void vf0e0();
    virtual void vf0e4();
    virtual void vf0e8();
    virtual void vf0ec();
    virtual void vf0f0();
    virtual void vf0f4();
    virtual void vf0f8();
    virtual void vf0fc();
    virtual void vf100();
    virtual void vf104();
    virtual void vf108();
    virtual void vf10c();
    virtual void vf110();
    virtual void vf114();
    virtual void vf118();
    virtual void vf11c();
    virtual void vf120();
    virtual void vf124();
    virtual void vf128();
    virtual void vf12c();
    virtual void vf130();
    virtual void vf134();
    virtual void vf138();
    virtual void vf13c();
    virtual void vf140();
    virtual void vf144();
    virtual void vf148();
    virtual void vf14c();
    virtual void vf150();
    virtual void vf154();
    virtual void vf158();
    virtual void vf15c();
    virtual void vf160();
    virtual void CleanUp();
};

#include "game/CScene.h"


extern CScene g_scene;

class CAnimObject;

class CSoldierObject {
public:
    void CleanUp();
};

class CAnimObjectFactory {
public:
    void ReleaseObject(CAnimObject*);

    unsigned char unknown00[28];
};

extern CAnimObjectFactory g_AnimObjFactory;

class BSGO_Basic {
public:
    BSObject* m_object;
    BSGO_Basic* m_next;
    BSGO_Basic* m_prev;

    virtual void Destroy();
    virtual void* GetScriptData(); /* result type not known */
    virtual ISceneNode* GetSceneNode();
    virtual void* GetProximityData(); /* result type not known */
    virtual void* GetEmbeddedHitReactionInfo(); /* result type not known */

    void Unlink(BSGO_Basic*& head) {
        if (m_prev)
            m_prev->m_next = m_next;
        if (m_next)
            m_next->m_prev = m_prev;
        if (head == this)
            head = m_next;
    }
};

class BSGO_Tank : public BSGO_Basic {
public:
    virtual void Destroy();
    virtual void* GetScriptData();
    virtual ISceneNode* GetSceneNode();
    virtual void* GetProximityData();

    unsigned char m_script[212];
    TankNodeView* m_tank;
    unsigned char m_proximity[4];
};

class BSGO_Soldier : public BSGO_Basic {
public:
    virtual void Destroy();
    virtual void* GetScriptData();
    virtual ISceneNode* GetSceneNode();
    virtual void* GetProximityData();
    virtual void* GetEmbeddedHitReactionInfo();

    unsigned char m_script[136];
    unsigned char m_hitReaction[76];
    CSoldierObject* m_soldier;
    unsigned char m_proximity[4];
};

/* inferred: a destructable's scene object; its bounding-volume overrides (out of line elsewhere)
   return volumes from the volume allocator */
class DestructableNodeView : public ISceneNode {
public:
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
};

class CStaticObject;
class CStaticObjectFactory {
public:
    static void DeallocateStaticObject(CStaticObject*);
};

/* inferred: the script class's info record (type at +12) */
struct BSClassInfoView {
    unsigned char unknown00[12];
    int m_type;
};
struct BSClassView {
    unsigned char unknown00[4];
    BSClassInfoView* m_info;
};
struct BSObjectView {
    unsigned char unknown00[8];
    BSClassView* m_class;
};

class BSGO_Destructable : public BSGO_Basic {
public:
    virtual void Destroy();
    virtual void* GetScriptData();
    virtual ISceneNode* GetSceneNode();
    virtual void* GetProximityData();

    unsigned char unknown10[12];
    DestructableNodeView* m_node;
};

// Five of objcreate.cpp's .sbss globals, in the original's order (the object
// lists and the active-soldier count and limit).
BSGO_Basic* g_pBoxList;
BSGO_Basic* g_pGermanList;
BSGO_Basic* g_pTankList;
int g_numActiveSoldiers;
int g_maxActiveSoldiers;

/* inferred: the file's .bss block (0x801a1120, 480 bytes) is reached from one
   base register, so it is defined here in original order with size views and
   pooled; each 12-byte entry is the destructor-chain record the compiler keeps
   for the static object after it. No constructors, so no initialiser is compiled;
   objcreate.cpp places the block. */
struct DtorChainView {
    unsigned char data[12];
};
/* view: sizes from the original */
struct DumpObjectContainerView {
    unsigned char data[0x10];
};
struct GermanCreationQueueView {
    unsigned char data[0xb4];
};
struct DelayDestroyListView {
    unsigned char data[0x50];
};
static DtorChainView s_chain861;
static BSUtilObjectInstanceMemoryAllocator g_pObjectAllocators[2];
static DtorChainView s_chain862;
static BSUtilObjectInstanceMemoryAllocator g_pVolumeAllocator;
static DtorChainView s_chain863;
static BSUtilObjectInstanceMemoryAllocator g_pAnimatedVolumeAllocator;
static DtorChainView s_chain864;
static BSUtilObjectInstanceMemoryAllocator g_pEnvModMechAllocator;
static DtorChainView s_chain865;
static DumpObjectContainerView g_DumpObjectContainer;
static GermanCreationQueueView g_pGermanCreationQueue;
static DelayDestroyListView g_pDelayDestroyList;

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
    g_scene.Remove(*m_tank);
    m_tank->CleanUp();
    DestroyBSObject(m_object);
    m_object = 0;
    m_tank = 0;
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
    switch (((BSObjectView*)m_object)->m_class->m_info->m_type) {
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
