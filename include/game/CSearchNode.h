// CSearchNode, CSearchNodeList, CSearchNodeQueue: the A* search's nodes (a fixed pool), its node list and its open
// queue (a heap); shared by every file that uses them (PortReadiness step 3.3).
//
// From the original: the names and member functions (mangled names; CSearchNodeList's base CLinkedList from its
// destructor's calls). Inferred: the members and their names (SearchNode.cpp, which defines CSearchNode's functions
// and links the pool through m_next; Setup stores the parent there; SearchNodeList.cpp for the queue).
#ifndef GAME_CSEARCHNODE_H
#define GAME_CSEARCHNODE_H

#include "game/CLinkedList.h"

class CPathNode;

class CSearchNode : public CLinkedListElement {
public:
    CSearchNode();
    ~CSearchNode();
    static void Reset();
    static void operator delete(void*, unsigned long);
    static void* operator new(unsigned long);
    float GetCostValue(const CSearchNode*);
    CSearchNode* Setup(CSearchNode*, CPathNode*, const CPathNode*);

    CSearchNode* m_next;                    // +0x04: the parent while searching, the next free node in the pool
    CPathNode* m_node;
    float m_cost;                           // +0x0c
    float m_estimate;
    float m_total;                          // +0x14: cost + estimate
    bool m_open;                            // +0x18
};

class CSearchNodeList : public CLinkedList {
public:
    CSearchNodeList();
    ~CSearchNodeList();
};

class CSearchNodeQueue {
public:
    void Clear();
    CSearchNode* PopFirst();
    void ReplaceElement(CSearchNode*, CSearchNode*);
    void Insert(CSearchNode*);

    int m_count;
    CSearchNode* m_nodes[1];                // the heap (the queue sits at the start of a scratch buffer)
};

#endif
