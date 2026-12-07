// A fragment of compartment.cpp (0x80074a78): the file-local IntersectNode,
// which builds a box volume from a portal-tree node (three basis vectors, the
// centre, and twice the half extents kept in the basis vectors' fourth words)
// and reports whether the character shadow's box misses it. The file name is
// this project's; the original record is compartment.cpp. The function and
// classes are named by the mangled symbols; the node layout, the collision
// test's int result and IntersectNode's result type are inferred (the shadow is
// game/CCharacterShadow.h, its box at +16). The body is the one
// compartment_nodeshadows.cpp inlines (one body for both, ready for the
// whole-file merge). The weak GetBox, CVector3 copy constructor and CVolBox
// constructor emitted after it are not part of this unit.
#include "game/CCollision.h"


#include "game/CVector3.h"


#include "game/IVolume.h"


#include "game/CVolBox.h"


#include "game/CPTFile.h"

#include "game/CCharacterShadow.h"


static bool IntersectNode(CPTNode& node, CCharacterShadow* shadow) {
    CVolBox box;
    box.SetBasis(node.right, node.forward, node.up);
    box.SetCenter(node.center);
    box.SetWidth(2.0f * node.right.d.v[3]);
    box.SetDepth(2.0f * node.forward.d.v[3]);
    box.SetHeight(2.0f * node.up.d.v[3]);
    const CVolBox& other = shadow->GetBox(); /* read before the collision is built */
    CCollision collision;
    if (box.TestCollision(other, collision, false) == 1)
        return false;
    return true;
}
