// CHierObject: a hierarchical scene object (a static object made of sub-objects in a tree: tanks' turrets, doors,
// destructible parts), with its CSG collision volume and its attached nodes; shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: the name, the base (CAttachableObject), the member functions (mangled names; hierobject.cpp
// defines them) and the table's overrides. Inferred, not in any mangled name: the data and the inline helpers
// (hierobject.cpp's view: damage ranges, the attached list, ResetPathMotion), AttachedEntry (the attached list's
// entry; the name is this project's) and the result types.
#ifndef GAME_CHIEROBJECT_H
#define GAME_CHIEROBJECT_H

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/DwiContainers.h"
#include "game/CCSGVolume.h"
#include "game/CAttachableObject.h"

class CStaticMesh;
class CQuaternion;
struct BPDLightVolume;
struct MotionData;
class CCollision;
class CDrawContext;

// The attached list's entry (inferred; the name is this project's).
struct AttachedEntry {
    AttachedEntry(ISceneNode* node) : m_node(node) {}
    AttachedEntry& operator=(AttachedEntry other) {
        m_node = other.m_node;
        return *this;
    }

    ISceneNode* m_node;
};

class CHierObject : public CAttachableObject {
public:
    CHierObject(CStaticMesh*, int, int, int, int, int, CStaticObject::MotionFrame*);
    CHierObject();
    virtual ~CHierObject();
    virtual void Init() { CStaticObject::Init(); }
    virtual int GetObjectType() const { return 8; }
    virtual CHierObject* AsHierObject() { return this; }
    virtual const CHierObject* AsHierObject() const { return this; }
    virtual void BeginUpdate(float);
    virtual void ConstrainVelocity();
    virtual void AttemptUpdate(float);
    virtual void OnCollision(const CCollision&);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
    virtual CVector3 GetWorldLinearVelocity() const;
    virtual BPDLightVolume* GetLightVolume();
    virtual void StartMotionPlayback(int, int, EBSEventEnum);
    virtual void AttemptScriptMotionUpdate(float);
    virtual void AttemptAnimMotionUpdate(float);
    virtual void CommitScriptMotionUpdate();
    virtual void CommitAnimMotionUpdate();
    virtual void CleanUp();
    virtual void BeginScriptMotionUpdate(float);
    virtual void BeginAnimMotionUpdate(float);

    struct DamageRange {
        int minimum;
        int maximum;
        float multiplier;
    };

    float DamageMultiplier(int bulletClass) const {
        for (int i = 0; i < 2; i++) {
            if (bulletClass >= m_damageRanges[i].minimum && bulletClass <= m_damageRanges[i].maximum)
                return m_damageRanges[i].multiplier;
        }
        return 0.0f;
    }

    void AddDamageRange(int minimum, int maximum, float multiplier) {
        for (int i = 0; i < 2; i++) {
            if (m_damageRanges[i].minimum == -1) {
                m_damageRanges[i].minimum = minimum;
                m_damageRanges[i].maximum = maximum;
                m_damageRanges[i].multiplier = multiplier;
                return;
            }
        }
    }

    /* inferred: adds a node to the attached list while there is room */
    bool AttachedFull() const { return m_buffer.m_size >= m_buffer.m_capacity; }
    void StoreAttached(AttachedEntry entry) { ((AttachedEntry*)m_buffer.m_data)[m_buffer.m_size++] = entry; }
    void AddAttached(AttachedEntry entry) {
        if (!AttachedFull())
            StoreAttached(entry);
    }
    /* inferred inline helper: its temporary's stack slot needs it */
    void ResetPathMotion() {
        m_matrix.SetPos(m_pathPosition);
        m_speed = m_pathSpeed = 0.0f;
    }

    float GetBulletDamageMultiplierByClass(int, int);
    void RegisterBulletDamage(int, int, int, float);
    void SwapOut(CStaticMesh*, MotionData*);
    void SetInheritedMatrix(CMatrix&);
    IVolume* GetSubVolume(int) const;
    bool SetHierCollisionState(int);
    void DoBeginUpdate(float, bool);
    bool RemoveObjectFromTree(CHierObject*, int);
    void GetAttachPointMatrix(int, CMatrix&);
    CHierObject* GetSubObject(int);
    void SetRotation(CQuaternion&);
    void Init(CHierObject*, int, int, int, CVector3&);

    CHierObject* m_firstChild;
    CHierObject* m_nextSibling;
    bool m_paused : 1;
    bool m_independent : 1;
    bool m_isRoot : 1;
    bool m_active : 1;
    unsigned char m_flags588b : 4;
    unsigned char unknown589[3];
    int m_index;
    CHierObject* m_root;
    CCSGVolume m_volume;
    CHierObject* m_subObjects[20];
    CMatrix m_mountMatrix;
    CMatrix m_matrix630;
    CVector3 m_animPosition;
    CVector3 m_animDelta;
    dwi::fast_vec<ISceneNode*> m_buffer;   // the attached nodes (the weak fast_vec<ISceneNode*> destructor)
    ISceneNode* m_inline[32];              // m_buffer's storage (reserve(m_inline, 32))
    DamageRange m_damageRanges[2];
};

#endif
