// A fragment of compartment.cpp (0x80074438): CCompartment::DrawNodeShadows.
// For a visible portal-tree node whose box the character shadow's box
// reaches (IntersectNode), it renders the node's geometry into the shadow
// bin and recurses into both children; the compiler inlines the recursion
// two levels deep (the second level calls the weak CVector3 copy
// constructor, GetBox and CVolBox constructor, the third calls
// IntersectNode). IntersectNode and those weak functions are compiled here
// as well; their original copies are placed by compartment_intersect and
// compartment_volbox. The file name is this project's; the original record
// is compartment.cpp. The functions and classes are named by the mangled
// symbols; the volume classes and the shadow are the shared headers
// (IVolume's weak copies are weak duplicates); the node layout (basis,
// centre, children, item list, visible bit), the render-list call and the
// compartment view are inferred (as in compartment_intersect.cpp). DrawNodeShadows inlines IntersectNode, which
// the image places after it, so this unit is compiled with deferred
// inlining. The rest of the file is in other units.
#include "game/CCollision.h"




#include "game/CVector3.h"


#include "game/CCharacterShadow.h"

#include "game/CPTFile.h"


static bool IntersectNode(CPTNode& node, CCharacterShadow* shadow) {
    CVolBox box;
    box.SetBasis(node.right, node.forward, node.up);
    box.SetCenter(node.center);
    box.SetWidth(2.0f * node.right.w);
    box.SetDepth(2.0f * node.forward.w);
    box.SetHeight(2.0f * node.up.w);
    const CVolBox& other = shadow->GetBox(); /* read before the collision is built */
    CCollision collision;
    if (box.TestCollision(other, collision, false) == 1)
        return false;
    return true;
}


class CRenderBin;
class CRenderList {
public:
    void Render(CRenderBin&, void*);
};
extern CRenderList* g_pRenderList;
extern CRenderBin g_CptShadowBin;

class CCompartment {
public:
    void DrawNodeShadows(CPTNode&, CCharacterShadow&);
};

void CCompartment::DrawNodeShadows(CPTNode& node, CCharacterShadow& shadow) {
    if (node.m_visible && IntersectNode(node, &shadow)) {
        if (node.m_chunks)
            g_pRenderList->Render(g_CptShadowBin, &node);
        if (node.m_children[0])
            DrawNodeShadows(*node.m_children[0], shadow);
        if (node.m_children[1])
            DrawNodeShadows(*node.m_children[1], shadow);
    }
}
