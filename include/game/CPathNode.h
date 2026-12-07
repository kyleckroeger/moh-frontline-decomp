// CPathNode: a node of the level's A* path graph (24 bytes; CPathNodeList holds them in one array and buckets them
// in a hash map by position). Shared by every file that reads path nodes (port-first item 1, decision (da)).
//
// From the original: the class name (mangled names: CAIObject::ComputeAStarPath, GetNextPathNode,
// AddChildrenToSearchNodeQueue, CSearchNode::Setup); "children" follows AddChildrenToSearchNodeQueue. Inferred: the
// members and their offsets (AIObject_visionseek, SearchNode, PathNodeList_closest/_disable, AIFilter_runaway).
// The position is three floats: m_searchNode follows at +0xc, so it is not a 16-byte CAIFilterRealPosition
// (decision (ct)). CPathNodePosition is this project's name, not attested.
#ifndef GAME_CPATHNODE_H
#define GAME_CPATHNODE_H

class CSearchNode;

struct CPathNodePosition {
    float x;
    float y;
    float z;
};

class CPathNode {
public:
    CPathNodePosition m_position;           // +0x00
    CSearchNode* m_searchNode;              // +0x0c: the A* search node while searching (CSearchNode::Setup)
    unsigned char m_childCount;             // +0x10: number of entries in m_children
    unsigned char m_enabled : 1;            // +0x11
    unsigned char m_flags : 7;
    unsigned short* m_children;             // +0x14: indices of the neighbouring nodes in CPathNodeList's array
};

#endif
