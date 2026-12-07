// A fragment of box.cpp: CVolBox's double-dispatch collision tests (against
// CAnimatedVolume, CVolFiber and a point). Swapped tests reverse the
// collision order and let the other volume test this one; fiber tests set
// the collision's line flag and test the fiber's line; the point test builds
// a temporary sphere of radius CONTACT_EPSILON around the point and tests
// it (the sphere view's inline constructor, radius at +12 and centre at +16
// are inferred, as is CVector3's doubleword-pair view). The file name is this project's; the
// original record is box.cpp and the functions around these are not part of
// this unit. The classes come from the mangled symbols; IVolume's virtual
// functions are declared in the order of __vt__7IVolume and CVolBox redeclares
// them with its destructor first (defined elsewhere, so its virtual table is
// not emitted here); CAnimatedVolume derives from CVolSphere (its tests call
// the sphere's), and the collision flag is an inferred bit-field view.
class CMatrix;
// Inferred: CVector3 as four floats overlaid with two doubles (its copies
// move doubleword pairs).


#include "game/CVector3.h"

class CTriangle;
class CPlane;
class CLine3;
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CVolFiber;
class CCDBObject;
class CWorldVolume;
class CAnimatedVolume;

#include "game/CCollision.h"


#include "game/IVolume.h"


class CCSGVolume : public IVolume {};

#include "game/CVolSphere.h"


class CVolFiber : public IVolume {
public:
    const CLine3& GetLine() const;
};

#include "game/CVolBox.h"


extern const float CONTACT_EPSILON;

class CAnimatedVolume : public CVolSphere {
public:
};

int CVolBox::TestCollision(const CAnimatedVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolBox::TestCollision(const CVolFiber& other, CCollision& collision, bool flag) const {
    collision.m_scaleTime = 1;
    return TestCollision(other.GetLine(), collision, flag);
}

int CVolBox::TestCollision(CVector3 point, CCollision& collision, bool flag) const {
    CVolSphere sphere(point, CONTACT_EPSILON);
    return TestCollision(sphere, collision, flag);
}
