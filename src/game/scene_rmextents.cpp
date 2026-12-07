// A fragment of scene.cpp (0x800da178): CScene::RemoveNodeExtents removes the
// node's two extents (the max entry, then the min entry) from each of the
// scene's two extent lists, returning each list node to the list's free list,
// and clears the node's four extent links; CScene::AddNodeExtents appends the
// node's max and min extents to each list and keeps the four links. The file
// name is this project's. CScene, ISceneNode, its SExtent and the dwi::list
// template are named by the mangled symbols; CScene, ISceneNode and the list
// are the shared headers. AddNodeExtents appends each extent with the list's
// insert(end(), extent) and keeps the address of the inserted element (insert
// returns the new node's iterator). The inline search/removal helper and its
// predicate are inferred (the removal is the list's erase written out: through
// erase() the code differs). The compiler emits the two
// functions in reverse source order here, so AddNodeExtents is written
// first. The rest of the file is not part of this unit.
#include "game/ISceneNode.h"

#include "game/DwiContainers.h"
#include "game/CScene.h"

/* inferred inline predicate */
inline bool IsExtent(const ISceneNode::SExtent& e, ISceneNode* node, bool max) {
    return e.node == node && e.start == max;
}

/* inferred inline helper: removes the node's extent of the given kind */
inline void RemoveExtent(dwi::list<ISceneNode::SExtent>& extents, ISceneNode* node, bool max) {
    dwi::list_node<ISceneNode::SExtent>* p;
    for (p = extents.m_head.m_next; p != &extents.m_head; p = p->m_next) {
        if (IsExtent(p->m_data, node, max))
            break;
    }
    if (p != &extents.m_head) {
        dwi::list_node<ISceneNode::SExtent>* prev = p->m_prev;
        dwi::list_node<ISceneNode::SExtent>* next = p->m_next;
        prev->m_next = next;
        next->m_prev = prev;
        p->m_prev = 0;
        p->m_next = extents.m_free;
        extents.m_free = p;
        extents.m_count--;
    }
}

void CScene::AddNodeExtents(ISceneNode& node) {
    ISceneNode::SExtent extent;
    extent.node = &node;
    extent.start = true;
    node.m_extentMinX = &*m_extentsX.insert(m_extentsX.end(), extent);
    extent.start = false;
    node.m_extentMaxX = &*m_extentsX.insert(m_extentsX.end(), extent);
    extent.start = true;
    node.m_extentMinY = &*m_extentsY.insert(m_extentsY.end(), extent);
    extent.start = false;
    node.m_extentMaxY = &*m_extentsY.insert(m_extentsY.end(), extent);
}

void CScene::RemoveNodeExtents(ISceneNode& node) {
    RemoveExtent(m_extentsX, &node, true);
    node.m_extentMinX = 0;
    RemoveExtent(m_extentsX, &node, false);
    node.m_extentMaxX = 0;
    RemoveExtent(m_extentsY, &node, true);
    node.m_extentMinY = 0;
    RemoveExtent(m_extentsY, &node, false);
    node.m_extentMaxY = 0;
}
