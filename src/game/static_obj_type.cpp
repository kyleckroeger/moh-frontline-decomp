// A fragment of static_obj.cpp (0x800ae804): CStaticObject::GetObjectType (a weak copy of
// a header inline returning 0, so it is defined __declspec(weak)), Destroy (the script owner
// destroys the object when there is one; a dumped object goes back to the dump list, others
// to the static-object factory) and MarkForDestruction (ISubject's, then the object leaves
// g_scene and its script owner forgets its index). MarkForDestruction is the class's key
// function, so this unit compiles with RTTI on and also owns static_obj.cpp's CStaticObject
// virtual table and the RTTI records of its chain (IDestructible .. CStaticObject), as the
// original file did, while the rest of the file stays in its other fragments (a stepping
// stone, accepted 2026-11-13: docs/Remaining.md).
//
// The names come from the mangled symbols; the class chain and the table from
// __RTTI__13CStaticObject and __vt__13CStaticObject (ISceneNode's and IMovingSceneNode's slots
// from the shared headers). CStaticObject is the shared header's (GetObjectType declared there,
// defined weak here: decision (y)); the script object is seen through this file's owner view; the
// members and views are inferred. The compiled copies of the inline virtuals
// are weak or file duplicates, linked to the original copies.
/* inferred: this file's CVector3 is the shared game/CVector3.h with the assignment through the
   double-pair union (both doublewords loaded before either is stored) */
#include "game/msl_sqrtf.h"

#include "game/CVector3.h"











#include "game/CPlayerObject.h"
#include "game/CScene.h"


extern CScene g_scene;
void DebugMsg(const char*, ...);
extern "C" void MEM_free(void*);
void FreeBoxVolume(void*);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

/* inferred views */
/* inferred: the object's script owner, its table at +12 */
class StaticOwnerView {
public:
    unsigned char unknown00[12];

    virtual void Destroy();

    unsigned char unknown10[4];
    int m_index;
};

/* inferred: the script object as this file sees it: its owner at +12, the owner's index at +16 */
struct BSObject {
    unsigned char unknown00[12];
    StaticOwnerView* m_owner;
    int m_index;
};

#include "game/CQuaternion.h"



/* inferred: the volumes' virtual slots used here (TransformedCopy +0x10, GetExtents +0x48) */
#include "game/IVolume.h"


#include "game/CVolBox.h"


class CHierObject;

class CCSGVolume {
public:
    CCSGVolume();
    ~CCSGVolume();
    void Init(int, CHierObject*);

    unsigned char unknown00[12];
};

#include "game/CStaticMesh.h"


class CStaticAnimMesh {
public:
    int numFrames() const;
    int ticksPerFrame() const;
};

#include "game/MotionData.h"



/* a collision contact: position, collision state, next contact */
#include "game/SClsnContact.h"


#include "game/CCollision.h"

#include "game/CStaticObject.h"




void DestroyDumpObject(CStaticObject*);

class CStaticObjectFactory {
public:
    static void DeallocateStaticObject(CStaticObject*);
};

__declspec(weak) int CStaticObject::GetObjectType() const {
    return 0;
}

void CStaticObject::Destroy() {
    if (m_script && m_script->m_owner)
        m_script->m_owner->Destroy();
    else if (m_dumped)
        DestroyDumpObject(this);
    else
        CStaticObjectFactory::DeallocateStaticObject(this);
}

void CStaticObject::MarkForDestruction(int flag) {
    ISubject::MarkForDestruction(flag);
    g_scene.Remove(*this);
    if (m_script)
        m_script->m_index = -1;
}
