// CCDBVolBox: a box volume built from a collision-database box record (cdbgeom.cpp), shared by that file and
// the files that use it (cdbobject_leaf, cdbobject_intersect).
//
// From the original: the constructor from a CDBBox (__ct__10CCDBVolBoxFRC6CDBBox), the destructor, and the
// TestCollision overrides of its table (__vt__10CCDBVolBox, 0x80183978): every one of CVolBox's TestCollision
// slots; Create, TransformedCopy, TestVisibility and GetExtents stay CVolBox's. No data of its own (the members
// are CVolBox's). Weak in the original, all placed by cdbgeom.cpp, so inline here: the destructor (implicit: the
// original's comes before every other weak member in that file) and the overrides for IVolume, CVolBox, CCDBObject,
// CVector3 and CWorldVolume.
//
// Inferred: the declaration order. TestCollision(const CVolSphere&) is declared first so it is the key function
// and only cdbgeom.cpp emits the table; the other overrides follow the table's slot order.
#ifndef GAME_CCDBVOLBOX_H
#define GAME_CCDBVOLBOX_H

#include "game/CVolBox.h"

struct CDBBox;

class CCDBVolBox : public CVolBox {
public:
    virtual int TestCollision(const CVolSphere&, CCollision&, bool) const;
    CCDBVolBox(const CDBBox&);
    virtual int TestCollision(const IVolume& other, CCollision& collision, bool flag) const {
        return CVolBox::TestCollision(other, collision, flag);
    }
    virtual int TestCollision(const CVolBox& other, CCollision& collision, bool flag) const {
        return CVolBox::TestCollision(other, collision, flag);
    }
    virtual int TestCollision(const CVolCapsule&, CCollision&, bool) const;
    virtual int TestCollision(const CCDBObject& other, CCollision& collision, bool flag) const {
        return CVolBox::TestCollision(other, collision, flag);
    }
    virtual int TestCollision(const CVolFiber&, CCollision&, bool) const;
    virtual int TestCollision(const CAnimatedVolume&, CCollision&, bool) const;
    virtual int TestCollision(CVector3 point, CCollision& collision, bool flag) const {
        return CVolBox::TestCollision(point, collision, flag);
    }
    virtual int TestCollision(const CLine3&, CCollision&, bool) const;
    virtual int TestCollision(const CPlane&, CCollision&, bool) const;
    virtual int TestCollision(const CTriangle&, CCollision&, bool) const;
    virtual int TestCollision(const CCSGVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CWorldVolume&, CCollision&, bool) const { return 0; }
};

#endif
