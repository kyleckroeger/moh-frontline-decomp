// CCDBVolBox: a box volume built from a collision-database box record (cdbgeom.cpp), shared by the files that
// define its members (cdbgeom_volbox, cdbgeom_volbox_ctor, cdbgeom_volbox_line, cdbgeom_fiber, cdbgeom) and use it
// (cdbobject_leaf, cdbobject_intersect).
//
// From the original: the constructor from a CDBBox (__ct__10CCDBVolBoxFRC6CDBBox), the destructor (weak, so
// inline here), and the TestCollision overrides of its table (__vt__10CCDBVolBox, 0x80183978): every one of
// CVolBox's TestCollision slots; Create, TransformedCopy, TestVisibility and GetExtents stay CVolBox's. No data of
// its own (the members are CVolBox's).
//
// Weak in the original, all placed by cdbgeom.cpp: the destructor and the TestCollision overrides for IVolume,
// CVolBox, CCDBObject, CVector3 and CWorldVolume. The destructor and TestCollision(const CVolBox&) keep in-class
// bodies because includers inline them (cdbobject_leaf calls CVolBox::TestCollision directly); the other four are
// only declared here and defined weak in cdbgeom (decisions (y), (bl)), so cdbgeom keeps its own view until
// cdbgeom.cpp is merged.
//
// Inferred: the declaration order. TestCollision(const CVolSphere&) is declared first so it is the key function
// and the table is emitted with it in cdbgeom_volbox, whose .data holds the original's table (decision (x)); the
// other overrides follow the table's slot order.
#ifndef GAME_CCDBVOLBOX_H
#define GAME_CCDBVOLBOX_H

#include "game/CVolBox.h"

struct CDBBox;

class CCDBVolBox : public CVolBox {
public:
    virtual int TestCollision(const CVolSphere&, CCollision&, bool) const;
    CCDBVolBox(const CDBBox&);
    virtual ~CCDBVolBox() {}
    virtual int TestCollision(const IVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CVolBox& other, CCollision& collision, bool flag) const {
        return CVolBox::TestCollision(other, collision, flag);
    }
    virtual int TestCollision(const CVolCapsule&, CCollision&, bool) const;
    virtual int TestCollision(const CCDBObject&, CCollision&, bool) const;
    virtual int TestCollision(const CVolFiber&, CCollision&, bool) const;
    virtual int TestCollision(const CAnimatedVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CWorldVolume&, CCollision&, bool) const;
    virtual int TestCollision(CVector3, CCollision&, bool) const;
    virtual int TestCollision(const CLine3&, CCollision&, bool) const;
    virtual int TestCollision(const CPlane&, CCollision&, bool) const;
    virtual int TestCollision(const CTriangle&, CCollision&, bool) const;
    virtual int TestCollision(const CCSGVolume&, CCollision&, bool) const;
};

#endif
