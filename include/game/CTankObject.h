// CTankObject: a tank, a hierarchical object whose sub-objects carry up to three weapons, driven by its AI doodad;
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the base (CHierObject), the member functions (mangled names; Tank_object.cpp
// defines them) and the table's overrides (__vt__11CTankObject; the destructor is the key function).
// VerifyAIDataSize is static: mainloop calls it with no object. The in-class inlines are weak copies placed at the
// start of Tank_object.cpp. Inferred, not in any mangled name: the data and the result types. Members by offset
// (Tank_object.cpp's names, decision (c)): the doodad +0x740, the look sub-object +0x794, the path-node timer, the
// sub-object -> weapon slot map, the three weapons, two spheres; the aim targets at +0x810/+0x820 are
// bsbifunc_hierfire's (the definer doesn't touch them). +0x830 is the storage CAITankDoodad::Init places its
// CAIFilterTankObject in (`new ((char*)tank + 2096)`); 0x1000 bytes in all (staticobjfactory's new[] element size).
#ifndef GAME_CTANKOBJECT_H
#define GAME_CTANKOBJECT_H

#include "game/CHierObject.h"
#include "game/CAITankDoodad.h"
#include "game/CVolSphere.h"

class CStaticMesh;
class CWeapon;
class CBullet;
class CCollision;
class CDrawContext;
class CMatrix;

class CTankObject : public CHierObject {
public:
    virtual ~CTankObject();
    CTankObject(CStaticMesh*, int, int, int, int, int, CStaticObject::MotionFrame*);
    CTankObject();

    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    virtual CAIDoodad* GetAIDoodad() { return &m_aiDoodad; }
    virtual const CAIDoodad* GetAIDoodad() const { return &m_aiDoodad; }
    virtual CTankObject* AsHierTankObject() { return this; }
    virtual void CleanUp();
    virtual void InitAI();

    void FireSubObject(int);
    void MapWeaponSlot(int, int);
    bool AddWeapon(int, int);
    void GetLookMatrix(CMatrix&);
    static void VerifyAIDataSize();

    CAITankDoodad m_aiDoodad;                   // +0x740
    int m_lookSubObject;                        // +0x794
    int m_pathNodeTimer;
    int m_weaponSlot[8];                        // +0x79c: sub-object -> weapon slot (-1: none)
    CWeapon* m_weapons[3];                      // +0x7bc
    unsigned char unknown7c8[8];
    CVolSphere m_sphere0;                       // +0x7d0
    CVolSphere m_sphere1;                       // +0x7f0
    CVector3 m_aimTarget;                       // +0x810
    CVector3 m_altAimTarget;                    // +0x820
    unsigned char m_aiFilterStorage[0x7cc];     // +0x830: the doodad's CAIFilterTankObject
};

#endif
