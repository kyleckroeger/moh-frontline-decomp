// A fragment of cdbobject.cpp (0x800712e0): the CCDBObject destructor, which is the
// class's key function, so this unit also owns the file's CCDBObject virtual table and
// RTTI records (.data, .sdata, .rodata, .sdata2), as the original file did. The rest
// of cdbobject.cpp stays in its other fragments until they can merge into one unit
// (a stepping stone, accepted 2026-11-13: docs/Remaining.md).
//
// The file name is this project's; the original record is cdbobject.cpp, and the
// destructor follows cdbobject_csg.cpp. IVolume and CCDBObject are named by the mangled
// symbols. IVolume's 17 virtuals are declared in the virtual table's slot order;
// the TestCollision overloads return int (a result compared with 1 at full width, as in
// PathNodeList_disable; see IVolume.h). IVolume's destructor is inline (weak in the original), so the
// compiler's copies of it and of IVolume's weak virtual table are weak duplicates,
// linked to the original copies. CCDBObject declares its destructor first, then the
// overrides in IVolume's order, then its own TestCollision(const CCSGVolume&) last.
class CCollision;
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CVolFiber;
class CAnimatedVolume;
class CWorldVolume;
class CLine3;
class CPlane;
class CTriangle;
class CDrawContext;
class CMatrix;
class CCSGVolume;
class CCDBObject;

#include "game/CVector3.h"

#include "game/IVolume.h"


class CCDBObject : public IVolume {
public:
    virtual ~CCDBObject();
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
};

CCDBObject::~CCDBObject() {
}
