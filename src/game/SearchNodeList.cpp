// Search-node queue: a binary min-heap of search nodes ordered by cost, with
// the element count in the first word and the 1-based heap entries after it
// (so entry i is the word at index i); each node records its heap index.
// CSearchNodeList is a CLinkedList with nothing of its own. The class names
// come from the mangled symbols; the members and the heap view are inferred.
#include "game/CSearchNode.h"
// The queue keeps a node's heap position in its list link word (+0), which a queued node does not use.
static inline int& HeapIndex(CSearchNode* node) {
    return *(int*)&node->next;
}

#define HEAP(i) (m_nodes[(i) - 1])

void CSearchNodeQueue::Clear() {
    for (int i = 1; i < m_count; i++) {
        HeapIndex(HEAP(i)) = 0;
        delete HEAP(i);
    }
    m_count = 1;
}

CSearchNode* CSearchNodeQueue::PopFirst() {
    int next;
    CSearchNode* last;
    int hole;
    int child;
    CSearchNode* first;

    if (m_count <= 1)
        return 0;
    first = HEAP(1);
    last = HEAP(--m_count);
    hole = 1;
    while ((child = hole * 2) < m_count) {
        next = child + 1;
        if (next < m_count && HEAP(child + 1)->m_total < HEAP(child)->m_total)
            child = next;
        if (last->m_total < HEAP(child)->m_total)
            break;
        HEAP(hole) = HEAP(child);
        HeapIndex(HEAP(hole)) = hole;
        hole = child;
    }
    HEAP(hole) = last;
    HeapIndex(last) = hole;
    HeapIndex(first) = 0;
    return first;
}

void CSearchNodeQueue::ReplaceElement(CSearchNode* old, CSearchNode* node) {
    int parent;
    int i;
    int next;
    CSearchNode* last;
    int hole;
    int child;

    hole = HeapIndex(old);
    last = HEAP(--m_count);
    while ((child = hole * 2) < m_count) {
        next = child + 1;
        if (next < m_count && HEAP(child + 1)->m_total < HEAP(child)->m_total)
            child = next;
        if (last->m_total < HEAP(child)->m_total)
            break;
        HEAP(hole) = HEAP(child);
        HeapIndex(HEAP(hole)) = hole;
        hole = child;
    }
    HEAP(hole) = last;
    HeapIndex(last) = hole;

    i = m_count;
    m_count++;
    parent = i >> 1;
    while (i > 1 && node->m_total < HEAP(parent)->m_total) {
        HEAP(i) = HEAP(parent);
        HeapIndex(HEAP(i)) = i;
        i = parent;
        parent >>= 1;
    }
    HEAP(i) = node;
    HeapIndex(node) = i;
    HeapIndex(old) = 0;
}

void CSearchNodeQueue::Insert(CSearchNode* node) {
    int i = m_count++;
    int parent = i >> 1;
    while (i > 1 && node->m_total < HEAP(parent)->m_total) {
        HEAP(i) = HEAP(parent);
        HeapIndex(HEAP(i)) = i;
        i = parent;
        parent >>= 1;
    }
    HEAP(i) = node;
    HeapIndex(node) = i;
}

CSearchNodeList::~CSearchNodeList() {
}

CSearchNodeList::CSearchNodeList() {
}
