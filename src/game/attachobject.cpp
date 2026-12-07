// attachobject.cpp: CAttachableObject, the whole file, with its vtable and the RTTI records
// of its chain (IDestructible .. CAttachableObject): the weak destructor and object type and
// the weak copies of CStaticObject's inline script-event trigger, casts, draw-enabled flag
// and attached light (kept from this file); the update hooks (CStaticObject's, then each
// attached object moved along), DetachObject, the three AttachObject overloads and the two
// constructors.
//
// The names come from the mangled symbols; the class chain and the vtable from
// __RTTI__17CAttachableObject and __vt__17CAttachableObject (ISceneNode's and
// IMovingSceneNode's slots from the shared headers, CStaticObject's from +0x124, as
// __vt__13CStaticObject). The bodies of the inline base virtuals follow the matched units
// that keep their weak copies (bsbifunc_distance, bsbifunc_mmg, objcreate_setscript_static,
// bsbifunc_particle, bsbifunc_asweapon, bsbifunc_hierfire).
//
// CStaticObject and CPlayerObject are the shared headers' (CStaticObject.h declares IsDrawEnabled
// after AsStaticObject so this file emits the weak copies in the original's order, decision (x)).
// Inferred, not in any mangled name: CAttachableObject's members (the ten attachment slots from
// +0x280), the result types, the per-slot inline UpdateAttachedObject (its name too), and the
// views of the mesh's attach points, the script object and CAnimObject (file-private views at
// their offsets). The unit is compiled
// -inline auto,deferred, which emits the functions in reverse source order (and lets
// CommitUpdate inline the later UpdateAttachedObjects), so they are written last to first.
#include "game/ISceneNode.h"
#include "game/IMovingSceneNode.h"

class CThrownObject;
class CWeapon;
class CTankObject;
#include "game/CStaticObject.h"

/* inferred views */
struct BSObject {
    unsigned char unknown00[16];
    int id;
};

// The mesh's attach points, 80 bytes each (a matrix, then the id at +64), reached through
// the object's mesh (+48) and its data (+4).
#include "game/StaticMeshFile.h"

class CStaticMesh {
public:
    unsigned char unknown00[4];
    StaticMesh* data;
};

bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);



class CAttachableObject : public CStaticObject {
public:
    virtual ~CAttachableObject() {}
    CAttachableObject(CStaticMesh*, int, int, int, int, int, CStaticObject::MotionFrame*);
    CAttachableObject();
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void CommitAI();
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual bool IsVisible(CDrawContext&) const;
    virtual int GetObjectType() const { return 1; }

    void UpdateAttachedObjects();
    bool DetachObject(ISceneNode*);
    int AttachObject(CAnimObject*, int);
    int AttachObject(CPlayerObject*, int, bool);
    int AttachObject(CStaticObject*, int);
    void UpdateAttachedObject(int);

    ISceneNode* m_attached[10];
    unsigned char unknown2a8[8];
    CMatrix m_attachMatrix[10];
    int m_attachFlag[10];
    int m_attachScriptId[10];
};

/* inferred views */
class CAnimObject : public IMovingSceneNode {
public:
    void SetAttached(bool);

    unsigned char unknown024[3868];
    CMatrix m_unknownF40;
    unsigned char unknown0f80[5428];
    bool m_unknown24b4;
};

#include "game/CPlayerObject.h"

#include "game/CScene.h"


extern CScene g_scene;

inline void CAttachableObject::UpdateAttachedObject(int i) {
    CMatrix tm;
    if (m_attached[i]->GetScriptObject()->id != m_attachScriptId[i]) {
        m_attached[i] = 0;
    } else {
        tm = m_matrix;
        tm.Multiply(m_attachMatrix[i], tm);
        switch (m_attachFlag[i]) {
        case 1:
            m_attached[i]->AsStaticObject()->SetTMLocalToWorld(tm);
            break;
        case 2: {
            CAnimObject* anim = m_attached[i]->AsAnimObject();
            if (anim->m_unknown24b4) {
                CMatrix inverse;
                inverse.Inverse(anim->m_unknownF40);
                tm.Multiply(inverse, tm);
            }
            anim->SetTMLocalToWorld(tm);
            break;
        }
        case 3:
            if (m_attached[i]->AsPlayerObject()->m_flag396_01)
                m_attached[i]->AsPlayerObject()->m_scriptPosition = tm.GetPos();
            else
                m_attached[i]->AsPlayerObject()->SetTMLocalToWorld(tm);
            break;
        }
    }
}

CAttachableObject::CAttachableObject() {
    for (int i = 0; i < 10; i++)
        m_attached[i] = 0;
}

CAttachableObject::CAttachableObject(CStaticMesh* mesh, int a, int b, int c, int d, int e,
                                     CStaticObject::MotionFrame* frame)
    : CStaticObject(mesh, a, b, c, d, e, frame) {
    for (int i = 0; i < 10; i++)
        m_attached[i] = 0;
}

int CAttachableObject::AttachObject(CStaticObject* object, int id) {
    int index = 0;
    if (!object)
        return 0;
    StaticMesh* data = m_mesh->data;
    MSHAttachNode* point = data->attachNodes;
    for (int i = 0; i < data->attachNodeCount; i++, point++) {
        if (point->m_crc == id) {
            index = i;
            m_attachMatrix[i] = point->m_matrix;
            break;
        }
    }
    m_attached[index] = object;
    m_attachScriptId[index] = object->GetScriptObject()->id;
    m_attachFlag[index] = 1;
    g_scene.ExcludeCollision(*this, *object, -1);
    return 1;
}

int CAttachableObject::AttachObject(CPlayerObject* player, int id, bool hideWeapon) {
    int index = 0;
    if (!player)
        return 0;
    StaticMesh* data = m_mesh->data;
    MSHAttachNode* point = data->attachNodes;
    for (int i = 0; i < data->attachNodeCount; i++, point++) {
        if (point->m_crc == id) {
            index = i;
            m_attachMatrix[i] = point->m_matrix;
            break;
        }
    }
    m_attached[index] = player;
    m_attachScriptId[index] = ((ISceneNode*)player)->GetScriptObject()->id;
    m_attachFlag[index] = 3;
    player->m_noExplosionPush = 1;
    player->m_flag396_01 = !hideWeapon;
    player->SetHideWeapon(hideWeapon);
    g_scene.ExcludeCollision(*this, *player, -1);
    UpdateAttachedObject(index);
    return 1;
}

int CAttachableObject::AttachObject(CAnimObject* object, int id) {
    int index = 0;
    if (!object)
        return 0;
    StaticMesh* data = m_mesh->data;
    MSHAttachNode* point = data->attachNodes;
    for (int i = 0; i < data->attachNodeCount; i++, point++) {
        if (point->m_crc == id) {
            index = i;
            m_attachMatrix[i] = point->m_matrix;
            break;
        }
    }
    m_attached[index] = object;
    m_attachScriptId[index] = object->GetScriptObject()->id;
    m_attachFlag[index] = 2;
    object->SetAttached(this);
    g_scene.ExcludeCollision(*this, *object, -1);
    return 1;
}

bool CAttachableObject::DetachObject(ISceneNode* object) {
    bool found = false;
    for (int i = 0; i < 10; i++) {
        if (m_attached[i] == object) {
            found = true;
            if (m_attachFlag[i] == 2) {
                m_attached[i]->AsAnimObject()->SetAttached(false);
            } else if (m_attachFlag[i] == 3) {
                m_attached[i]->AsPlayerObject()->SetNoExplosionPush(false);
                m_attached[i]->AsPlayerObject()->SetFlag396_01(true);
                m_attached[i]->AsPlayerObject()->SetHideWeapon(false);
            }
            m_attached[i] = 0;
            m_attachFlag[i] = 0;
        }
    }
    return found;
}

void CAttachableObject::Draw(CDrawContext& context) {
    CStaticObject::Draw(context);
}

bool CAttachableObject::IsVisible(CDrawContext& context) const {
    return CStaticObject::IsVisible(context);
}

void CAttachableObject::UpdateAttachedObjects() {
    for (int i = 0; i < 10; i++) {
        if (m_attached[i])
            UpdateAttachedObject(i);
    }
}

void CAttachableObject::BeginUpdate(float time) {
    CStaticObject::BeginUpdate(time);
}

void CAttachableObject::UpdateAI(float) {
}

void CAttachableObject::CommitAI() {
}

void CAttachableObject::AttemptUpdate(float time) {
    CStaticObject::AttemptUpdate(time);
}

void CAttachableObject::CommitUpdate() {
    CStaticObject::CommitUpdate();
    UpdateAttachedObjects();
}
