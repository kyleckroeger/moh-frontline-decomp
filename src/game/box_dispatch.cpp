// A fragment of box.cpp: CVolBox's double-dispatch collision tests (against
// CCSGVolume, CWorldVolume, CCDBObject). Swapped tests reverse the collision order
// and let the other volume test this one; fiber tests set the collision's
// line flag and test the fiber's line. The file name is this project's; the
// original record is box.cpp and the functions around these are not part of
// this unit. The classes come from the shared headers.
#include "game/CVector3.h"
#include "game/CCollision.h"
#include "game/IVolume.h"
#include "game/CVolBox.h"
#include "game/CCSGVolume.h"
#include "game/CCDBObject.h"
#include "game/CWorldVolume.h"

int CVolBox::TestCollision(const CCSGVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolBox::TestCollision(const CWorldVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolBox::TestCollision(const CCDBObject& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}
