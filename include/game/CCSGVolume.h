// CCSGVolume: a collision volume made of a hierarchical object's parts (Init with their count and the object; the
// tests run against each part and CheckContacts keeps the nearest); shared by every file that uses it (PortReadiness
// step 3.3).
//
// From the original: the name, the base (__RTTI__10CCSGVolume), the functions and the table (mangled names; the
// TestCollision overloads override IVolume's). Inferred: the members (csg_volume.cpp, which defines the functions).
#ifndef GAME_CCSGVOLUME_H
#define GAME_CCSGVOLUME_H

#include "game/IVolume.h"

class CMatrix;
class CVector3;
class CCollision;
class CAnimatedVolume;
class CWorldVolume;
class CVolFiber;
class CTriangle;
class CPlane;
class CCDBObject;
class CVolCapsule;
class CVolSphere;
class CVolBox;
class CLine3;
class CHierObject;

class CCSGVolume : public IVolume {
public:
    virtual ~CCSGVolume();
    virtual IVolume* Create() const;
    virtual void TransformedCopy(const IVolume&, const CMatrix&);
    void GetExtents(CVector3&, CVector3&) const;
    virtual int TestCollision(const CCSGVolume&, CCollision&, bool) const;
    int TestCollision(const CAnimatedVolume&, CCollision&, bool) const;
    int TestCollision(const CWorldVolume&, CCollision&, bool) const;
    int TestCollision(const CVolFiber&, CCollision&, bool) const;
    int TestCollision(const CTriangle&, CCollision&, bool) const;
    int TestCollision(const CPlane&, CCollision&, bool) const;
    int TestCollision(CVector3, CCollision&, bool) const;
    int TestCollision(const CCDBObject&, CCollision&, bool) const;
    int TestCollision(const CVolCapsule&, CCollision&, bool) const;
    int TestCollision(const CVolSphere&, CCollision&, bool) const;
    int TestCollision(const CVolBox&, CCollision&, bool) const;
    int TestCollision(const IVolume&, CCollision&, bool) const;
    int TestCollision(const CLine3&, CCollision&, bool) const;
    int CheckContacts(int*, float*, CCollision*, int, CCollision&, bool) const;
    void Init(int, CHierObject*);
    CCSGVolume();

    CHierObject* m_object;                  // +0x04: the hierarchy whose parts it combines
    int m_count;
};

#endif
