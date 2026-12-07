// A fragment of cdbgeom.cpp (0x8006f3d4): CCDBVolBox's collision test against
// fibers, which sets the collision's line flag and tests the fiber's line
// (virtual, in the order of __vt__7IVolume). The plane test after it is not
// reconstructed. The classes come from the mangled symbols; CCDBVolBox
// redeclares IVolume's virtual functions with its destructor first (defined
// elsewhere, so its virtual table is not emitted here) and the collision flag
// is an inferred bit-field view.
class CMatrix;
class CVector3;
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


#include "game/CVector3.h"
#include "game/IVolume.h"


#include "game/CCSGVolume.h"


#include "game/CVolSphere.h"


#include "game/CVolCapsule.h"


#include "game/CVolFiber.h"


#include "game/CVolBox.h"


#include "game/CCDBVolBox.h"


#include "game/CAnimatedVolume.h"


int CCDBVolBox::TestCollision(const CVolFiber& fiber, CCollision& collision, bool flag) const {
    collision.m_scaleTime = 1;
    return TestCollision(fiber.GetLine(), collision, flag);
}
