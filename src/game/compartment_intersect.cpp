// A fragment of compartment.cpp (0x80074a78): the file-local IntersectNode,
// which builds a box volume from a portal-tree node (three basis vectors, the
// centre, and twice the half extents kept in the basis vectors' fourth words)
// and reports whether the character shadow's box misses it. The file name is
// this project's; the original record is compartment.cpp. The function and
// classes are named by the mangled symbols; the node layout and its extent
// accessor (this project's), the 16-byte vector view copied as two doubles
// (the frame is realigned), the shadow's box at +16, the collision test's
// int result and IntersectNode's result type are inferred. The weak GetBox, CVector3 copy constructor and
// CVolBox constructor emitted after it are not part of this unit.
#include "game/CCollision.h"


/* Inferred: a 16-byte vector copied as two doubles. */
struct CVector3View {
    double pair[2];
} __attribute__((aligned(16)));

#include "game/CVector3.h"


#include "game/IVolume.h"


#include "game/CVolBox.h"


#include "game/CPTFile.h"

class CCharacterShadow {
public:
    virtual bool IsDrawEnabled() const;
    const CVolBox& GetBox() { return m_box; }

    unsigned char unknown04[12];
    CVolBox m_box;
};

static bool IntersectNode(CPTNode& node, CCharacterShadow* shadow) {
    CVolBox box;
    box.SetBasis(node.right, node.forward, node.up);
    box.SetCenter(node.center);
    box.SetWidth(2.0f * node.Extent(0));
    box.SetDepth(2.0f * node.Extent(1));
    box.SetHeight(2.0f * node.Extent(2));
    CCollision collision;
    if (box.TestCollision(shadow->GetBox(), collision, false) == 1)
        return false;
    return true;
}

