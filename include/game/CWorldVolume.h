// CWorldVolume: the collision volume that holds the world's CDB objects (one per compartment) in a list of
// sub-volumes and tests other volumes against each of them; shared by every file that uses it (PortReadiness
// step 3.3).
//
// From the original: the name, the base (IVolume), the functions and the table (__vt__12CWorldVolume, 0x80189714;
// world_volume.cpp defines it: the destructor is out of line and the key function). TestCollision(const CCSGVolume&)
// is a virtual of its own after IVolume's slots. TestCollisionWithSubVolumes is a member template (its weak instances
// are world_volume.cpp's). Inferred: the data (world_volume.cpp: the list at +0x04, the extents at +0x28 and +0x38,
// the word at +0x48). world_volume.cpp itself keeps its own view: its CVector3 is file-private (question 17) and its
// list's out-of-line weak members are explicitly placed there, which DwiContainers.h's in-class members can't give.
#ifndef GAME_CWORLDVOLUME_H
#define GAME_CWORLDVOLUME_H

#include "game/IVolume.h"
#include "game/CVector3.h"
#include "game/DwiContainers.h"

class CCollision;
class CCSGVolume;

class CWorldVolume : public IVolume {
public:
    CWorldVolume(int);
    virtual ~CWorldVolume();
    virtual int TestCollision(const IVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CVolBox&, CCollision&, bool) const;
    virtual int TestCollision(const CVolSphere&, CCollision&, bool) const;
    virtual int TestCollision(const CVolCapsule&, CCollision&, bool) const;
    virtual int TestCollision(const CCDBObject&, CCollision&, bool) const;
    virtual int TestCollision(const CVolFiber&, CCollision&, bool) const;
    virtual int TestCollision(const CAnimatedVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CWorldVolume&, CCollision&, bool) const;
    virtual int TestCollision(CVector3, CCollision&, bool) const;
    virtual int TestCollision(const CLine3&, CCollision&, bool) const;
    virtual int TestCollision(const CPlane&, CCollision&, bool) const;
    virtual int TestCollision(const CTriangle&, CCollision&, bool) const;
    virtual void GetExtents(CVector3&, CVector3&) const;
    virtual int TestCollision(const CCSGVolume&, CCollision&, bool) const;
    void RemoveSubVolume(dwi::list_iter<const CCDBObject*>);
    void RemoveSubVolume(const CCDBObject&);
    void AddSubVolume(const CCDBObject&);
    template <class T> int TestCollisionWithSubVolumes(const T&, CCollision&, bool) const;

    dwi::list<const CCDBObject*> m_subVolumes;  // +0x04
    CVector3 m_min;                             // +0x28
    CVector3 m_max;                             // +0x38
    int data48;                                 // +0x48
};

#endif
