// CThrownObject: a static object thrown or knocked loose (grenades, helmets, dropped weapons), moved by its own
// velocity and collisions until it settles; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the base (CStaticObject), the member functions (mangled names; thrown_obj.cpp defines
// them) and the table (__vt__13CThrownObject; CleanUp is its own slot at +0x164). The in-class virtual bodies are weak
// copies placed at the start of thrown_obj.cpp. Inferred, not in any mangled name: the data and the result types, and
// the inline helpers only thrown_obj.cpp uses (declared here, defined there: decision (z3)). Members are
// thrown_obj.cpp's (decision (c)); +0x2b8 is player_weapon_object_head's and player_commit's m_rotation, the
// definer's m_orientation; +0x2f8 is set to -1 by the constructor and to 0/1 by bsbifunc_distance, whose name (m_drop)
// it takes (decision (l)). 0x300 bytes (staticobjfactory's view).
#ifndef GAME_CTHROWNOBJECT_H
#define GAME_CTHROWNOBJECT_H

#include "game/CStaticObject.h"
#include "game/CQuaternion.h"
#include "game/BSGO_Dummy.h"

class CStaticMesh;
class CCollision;
class CDrawContext;
class CBullet;
class ISceneNode;
struct SClsnContact;
struct LevelFileContentsStruct_;

class CThrownObject : public CStaticObject {
public:
    CThrownObject(CStaticMesh*, int, int, int, int, int, CStaticObject::MotionFrame*, LevelFileContentsStruct_*);
    CThrownObject();
    virtual void MarkForDestruction(int);
    virtual ~CThrownObject();
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual void ConstrainVelocity();
    virtual void AttemptUpdate(float);
    virtual void OnCollision(const CCollision&);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    virtual void Init();
    virtual int GetObjectType() const { return 4; }
    virtual CThrownObject* AsThrownObject() { return this; }
    virtual void TranslateFromScript(CVector3&, CVector3&, EBSEventEnum) {}
    virtual void RotateFromScript(CVector3&, CVector3&, EBSEventEnum) {}
    virtual void ScaleFromScript(float, float, EBSEventEnum) {}
    virtual void CleanUp();

    void SetDeleted(bool);
    void SetVelocity(CVector3&);
    // thrown_obj.cpp's inline helpers (inferred; only it uses them)
    inline void SetBounds(const CVector3& low, const CVector3& high);
    inline CVector3 PositionRow() const;
    inline void SaveState();
    inline void ClampVelocity();
    inline void PickImpactSound(ISceneNode* other, const SClsnContact* contact);

    float m_lifetime;                           // +0x280
    unsigned char unknown284[4];
    CVector3 m_lastVelocity;                    // +0x288
    CVector3 m_push;
    CVector3 m_step;
    CQuaternion m_orientation;                  // +0x2b8
    LevelFileContentsStruct_* m_definition;     // +0x2c8
    int m_pendingSound;
    BSGO_Dummy m_scriptObject;                  // +0x2d0 (its scene node +0x2e0, proximity +0x2e4: thrown_obj's m_self, m_value2e4)
    int m_value2e8;                             // +0x2e8
    int m_value2ec;
    int m_value2f0;
    unsigned char flag0 : 1;                    // +0x2f4
    unsigned char flag1 : 1;
    unsigned char flag2 : 1;
    unsigned char flag3 : 1;
    unsigned char deleted : 1;
    unsigned char markedForDestruction : 1;
    unsigned char flag6 : 1;
    unsigned char flag7 : 1;
    unsigned char unknown2f5[3];
    int m_drop;                                 // +0x2f8
    int m_impactSound;
};

#endif
