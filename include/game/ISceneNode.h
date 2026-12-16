// ISceneNode: the base of everything in the scene, shared by every file that uses it
// (PortReadiness step 3.3), with its bases IDestructible, ISubject and IObserver.
//
// Hierarchy, from the original's RTTI (__RTTI__10ISceneNode lists IDestructible, ISubject,
// IObserver, all at offset 0) and vtables:
//   __vt__13IDestructible: MarkForDestruction__13IDestructible, __dt__, Destroy
//   __vt__8ISubject:       MarkForDestruction__8ISubject (override), __dt__, Destroy
//   __vt__9IObserver:      MarkForDestruction__8ISubject, __dt__, Destroy
//   __vt__10ISceneNode:    the three above, then the 52 slots declared below, in order
// Out of line in the original: IDestructible::MarkForDestruction, ISubject::
// MarkForDestruction, ~ISubject, ~IObserver. Weak (inline) copies: ~IDestructible,
// IDestructible::Destroy, ~ISceneNode and every ISceneNode virtual (0x8001ada0..0x8001b064).
// Bodies follow src/game/Moh2.cpp, the matched unit that emits those weak copies.
//
// Inferred, not in any mangled name: the pointer return types (Moh2.cpp's), and the data
// members. ISceneNode is 0x24 bytes; the bases have no data (their destructors store only
// the vtable pointer), so +4..+0x20 are ISceneNode's, named by offset as the matched
// constructor views name them (the scene's list links are among them; not resolved).
#ifndef GAME_ISCENENODE_H
#define GAME_ISCENENODE_H

#include "game/CMatrix.h"
#include "game/SubjectEvent.h"

class CCollision;
class CDrawContext;
class CBullet;
class CLight;
class CStaticObject;
class CHierObject;
class CWorldObject;
class CAnimObject;
class CSoldierObject;
class CPlayerObject;
class CPlayerWeaponObject;
class CAnimatedPlayerObject;
class CCollisionVolume;
class CAIDoodad;
class IMovingSceneNode;
class IVolume;
struct BSObject;

// A collision class id (SetCollisionId__10ISceneNodeF7EClsnId); enumerators not known.
enum EClsnId {};

class IDestructible {
public:
    IDestructible() {}
    virtual void MarkForDestruction(int);
    virtual ~IDestructible() {}
    virtual void Destroy() {}
};

class ISubject : public IDestructible {
public:
    ISubject() {}
    virtual void MarkForDestruction(int);
    virtual ~ISubject();
    void NotifyObservers(ESubjectEvent);    // inline in the original: its weak copy is placed by publisher (decision (y))
};

class IObserver : public ISubject {
public:
    IObserver() {}
    virtual ~IObserver();
    // A member template; its one instance SetSubject<ISubject> is a file-local copy placed by publisher.
    template <class T> void SetSubject(T** slot, T* subject, SubjectCallback callback);
};

class ISceneNode : public IObserver {
public:
    enum EVolumeType {};
    // One end of a node's extent on a sweep axis (CScene's dwi::list<ISceneNode::SExtent>,
    // 16 bytes; SweepExtents reads the node and whether this is the start). The record is a POD base
    // (SExtentData, this project's name) under an SExtent with an empty user constructor: the
    // original copies an extent as one 16-byte block (AddNodeExtents: the node, then the other three
    // words from the stack temporary), while dwi::list's sentinel T() is left uninitialised and
    // copied word by word (list<SExtent>::reserve, CScene's destructor). A user constructor on the
    // record itself makes CW copy member by member (__copy for the byte array), and no constructor
    // makes T() zero the sentinel; only the base form gives both.
    struct SExtentData {
        ISceneNode* node;
        bool start;
        unsigned char unknown5[3];
        float value;                   // the sort key (SweepAllExtents)
        unsigned char unknown0c[4];
    };
    struct SExtent : SExtentData {
        SExtent() {}
        // The sweep order: by value, a start before an end at the same value. Inferred (no symbol), defined by
        // scene.cpp, whose list sort inlines it (decision (z3)).
        inline bool operator<(const SExtent&) const;
    };

    ISceneNode() : m_scenePrev(0), m_sceneNext(0), m_extentMinX(0), m_extentMaxX(0), m_extentMinY(0), m_extentMaxY(0), data1c(0), data20(0) {}
    virtual ~ISceneNode() {}
    virtual void BeginUpdate(float) {}
    virtual void UpdateAI(float) {}
    virtual void CommitAI() {}
    virtual void ConstrainVelocity() {}
    virtual void AttemptUpdate(float) {}
    virtual void OnCollision(const CCollision&) {}
    virtual void CommitUpdate() {}
    virtual void Draw(CDrawContext&) {}
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const { return 0; }
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const { return 0; }
    virtual void GetTMLocalToWorld(CMatrix& matrix) const { matrix.Ident(); }
    virtual void GetPosition(CVector3& position) const { position.d.v[0] = position.d.v[1] = position.d.v[2] = 0.0f; }
    virtual void GetRightward(CVector3& direction) const { direction.Set(1.0f, 0.0f, 0.0f); }
    virtual void GetForward(CVector3& direction) const { direction.Set(0.0f, 1.0f, 0.0f); }
    virtual void GetUpward(CVector3& direction) const { direction.Set(0.0f, 0.0f, 1.0f); }
    virtual bool IsVisible(CDrawContext&) const { return false; }
    virtual bool IsDrawEnabled() const { return false; }
    virtual EClsnId GetCollisionId() const { return (EClsnId)-1; }
    virtual void SetCollisionId(EClsnId) {}
    virtual BSObject* GetScriptObject() const { return 0; }
    virtual void TriggerScriptEvent(int, void*, bool) {}
    virtual void HandleBulletCollision(CBullet*, const CCollision&) {}
    virtual IMovingSceneNode* AsMovingNode() { return 0; }
    virtual const IMovingSceneNode* AsMovingNode() const { return 0; }
    virtual CStaticObject* AsStaticObject() { return 0; }
    virtual const CStaticObject* AsStaticObject() const { return 0; }
    virtual CHierObject* AsHierObject() { return 0; }
    virtual const CHierObject* AsHierObject() const { return 0; }
    virtual CWorldObject* AsWorldObject() { return 0; }
    virtual const CWorldObject* AsWorldObject() const { return 0; }
    virtual CAnimObject* AsAnimObject() { return 0; }
    virtual const CAnimObject* AsAnimObject() const { return 0; }
    virtual CSoldierObject* AsSoldierObject() { return 0; }
    virtual const CSoldierObject* AsSoldierObject() const { return 0; }
    virtual CPlayerObject* AsPlayerObject() { return 0; }
    virtual const CPlayerObject* AsPlayerObject() const { return 0; }
    virtual CPlayerWeaponObject* AsPlayerWeaponObject() { return 0; }
    virtual const CPlayerWeaponObject* AsPlayerWeaponObject() const { return 0; }
    virtual CAnimatedPlayerObject* AsAnimatedPlayerObject() { return 0; }
    virtual const CAnimatedPlayerObject* AsAnimatedPlayerObject() const { return 0; }
    virtual CLight* AsLight() { return 0; }
    virtual const CLight* AsLight() const { return 0; }
    virtual CBullet* AsBullet() { return 0; }
    virtual const CBullet* AsBullet() const { return 0; }
    virtual CCollisionVolume* AsCollisionVolume() { return 0; }
    virtual const CCollisionVolume* AsCollisionVolume() const { return 0; }
    virtual CAIDoodad* GetAIDoodad() { return 0; }
    virtual const CAIDoodad* GetAIDoodad() const { return 0; }
    virtual void SetAttachedLight(CLight*, CVector3) {}
    virtual CLight* GetAttachedLight() const { return 0; }

    // unlinks nothing, only forgets the scene links (before CScene::Reset re-adds the node); name inferred from
    // mainloop_game (Gameloop_Restart: the camera, the player's camera, the sky box)
    void ClearNodes() {
        m_sceneNext = 0;
        m_scenePrev = 0;
    }

    // the scene's list of every node (CScene m_head/m_tail): scene.cpp walks it through +0x8
    ISceneNode* m_scenePrev;
    ISceneNode* m_sceneNext;
    // the node's entries in the scene's sorted extent lists: scene.cpp links them (AddNodeExtents stores &*insert() of
    // its dwi::list<SExtent>); every node class stores its bounds' min x, max x, min y, max y into their value
    SExtent* m_extentMinX;
    SExtent* m_extentMaxX;
    SExtent* m_extentMinY;
    SExtent* m_extentMaxY;
    int data1c;
    int data20;
};

#endif
