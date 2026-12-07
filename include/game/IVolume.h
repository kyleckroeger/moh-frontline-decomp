// IVolume: the base of every collision volume (boxes, spheres, capsules, fibers, CDB objects,
// world volumes), shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__7IVolume (weak) holds the destructor, then the 16 slots declared below in
// this order. Every one of them is inline in the original: weak copies at 0x8001c078..0x8001c138,
// placed by src/game/volume_query_test.cpp, the matched unit these bodies follow. Each TestCollision
// overload reports no collision, Create returns no copy, TestVisibility says not visible, and
// TransformedCopy and GetExtents do nothing. IVolume has no data: its destructor stores only the
// vtable pointer.
//
// Create is only declared here (decisions (x)/(y)): the original's IVolume had a key function, since
// files that store __vt__7IVolume (hearingvolume's CHearingVolume constructor) did not emit the table;
// with every virtual inline, every includer that constructed a volume emitted the table, its RTTI and
// its weak copies. Its weak copy is volume_query_test's; which virtual was the key is not attested
// (Create is never called directly, so declaring it changes no caller's code).
//
// Inferred, not in any mangled name: the result types. The tests return int: callers compare the
// result with 1 at full width (PathNodeList_disable's `!= 1` does not verify with bool; Rising Sun
// has an EClsnState enum here, whose enumerator names Frontline doesn't attest). TestVisibility
// returns bool and Create a volume pointer, as volume_query_test.cpp and the other views have them.
#ifndef GAME_IVOLUME_H
#define GAME_IVOLUME_H

// CVector3 must be complete before this header: the shared game/CVector3.h, or a file's own view
// (many fragments still keep one; see research/notes/shared-headers.md).

class CCollision;
class CMatrix;
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CCDBObject;
class CVolFiber;
class CAnimatedVolume;
class CWorldVolume;
class CLine3;
class CPlane;
class CTriangle;
class CDrawContext;

class IVolume {
public:
    virtual ~IVolume() {}
    virtual IVolume* Create() const;                // key function: weak copy placed by volume_query_test (decisions (x)/(y))
    virtual void TransformedCopy(const IVolume&, const CMatrix&) {}
    virtual int TestCollision(const IVolume&, CCollision&, bool) const { return 0; }
    virtual int TestCollision(const CVolBox&, CCollision&, bool) const { return 0; }
    virtual int TestCollision(const CVolSphere&, CCollision&, bool) const { return 0; }
    virtual int TestCollision(const CVolCapsule&, CCollision&, bool) const { return 0; }
    virtual int TestCollision(const CCDBObject&, CCollision&, bool) const { return 0; }
    virtual int TestCollision(const CVolFiber&, CCollision&, bool) const { return 0; }
    virtual int TestCollision(const CAnimatedVolume&, CCollision&, bool) const { return 0; }
    virtual int TestCollision(const CWorldVolume&, CCollision&, bool) const { return 0; }
    virtual int TestCollision(CVector3, CCollision&, bool) const { return 0; }
    virtual int TestCollision(const CLine3&, CCollision&, bool) const { return 0; }
    virtual int TestCollision(const CPlane&, CCollision&, bool) const { return 0; }
    virtual int TestCollision(const CTriangle&, CCollision&, bool) const { return 0; }
    virtual bool TestVisibility(CDrawContext&) const { return false; }
    virtual void GetExtents(CVector3&, CVector3&) const {}
};

#endif
