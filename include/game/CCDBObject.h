// CCDBObject: a collision-database volume (IVolume subclass over a loaded CDB), shared by every file that uses
// it (PortReadiness step 3.3).
//
// From the original: __vt__10CCDBObject: IVolume's table with the destructor, the 13 IVolume TestCollision
// overrides, GetExtents and the CCSGVolume TestCollision overridden (Create, TransformedCopy and TestVisibility
// stay IVolume's). The CCDBObject, CWorldVolume, CVector3, CPlane and CTriangle tests are weak copies returning
// false (inline here, as cdbobject.cpp places them); the other tests, GetExtents, the destructor, both
// constructors, Init, DisablePassThru and GetIntersectingTris are out of line (cdbobject*.cpp). The two node
// test templates are declared only: their instances are weak, defined by cdbobject_trigroups/cdbobject_leaf
// (TestCDBBranchNodeCollision<CLine3> is global). Member functions and parameter types from the mangled
// names, result types from the defining fragments.
//
// Inferred, not in any mangled name: the member names (cdbobject_init's: the database at +4 and its extents
// at +8/+0x18). 0x28 bytes.
#ifndef GAME_CCDBOBJECT_H
#define GAME_CCDBOBJECT_H

#include "game/IVolume.h"
#include "game/DwiContainers.h"

class CCSGVolume;
class CDB;
struct CDBTri;
struct CDBTriGroup;
struct CDBLeafNode;
struct CDBBranchNode;

class CCDBObject : public IVolume {
public:
    CCDBObject(CDB*);
    CCDBObject(const CCDBObject&);
    virtual ~CCDBObject();
    virtual bool TestCollision(const IVolume&, CCollision&, bool) const;
    virtual bool TestCollision(const CVolBox&, CCollision&, bool) const;
    virtual bool TestCollision(const CVolSphere&, CCollision&, bool) const;
    virtual bool TestCollision(const CVolCapsule&, CCollision&, bool) const;
    virtual bool TestCollision(const CCDBObject&, CCollision&, bool) const { return false; }
    virtual bool TestCollision(const CVolFiber&, CCollision&, bool) const;
    virtual bool TestCollision(const CAnimatedVolume&, CCollision&, bool) const;
    virtual bool TestCollision(const CWorldVolume&, CCollision&, bool) const { return false; }
    virtual bool TestCollision(CVector3, CCollision&, bool) const { return false; }
    virtual bool TestCollision(const CLine3&, CCollision&, bool) const;
    virtual bool TestCollision(const CPlane&, CCollision&, bool) const { return false; }
    virtual bool TestCollision(const CTriangle&, CCollision&, bool) const { return false; }
    virtual void GetExtents(CVector3&, CVector3&) const;
    virtual bool TestCollision(const CCSGVolume&, CCollision&, bool) const;

    static void DisablePassThru(bool);
    void Init(CDB*);
    void GetIntersectingTris(dwi::fast_vec<const CDBTri*>&, const CVolSphere&) const;
    template <class T>
    int TestCDBBranchNodeCollision(const CDBBranchNode&, const T&, CCollision&, bool,
                                   dwi::fast_vec<CDBTriGroup*>&) const;
    template <class T>
    int TestCDBLeafNodeCollision(const CDBLeafNode&, const T&, CCollision&, bool,
                                 dwi::fast_vec<CDBTriGroup*>&) const;

    CDB* m_db;                              // +0x4
    CVector3 m_min;                         // +0x8
    CVector3 m_max;                         // +0x18
};

#endif
