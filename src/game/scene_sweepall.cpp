// A fragment of scene.cpp (0x800d8bac): CScene::SweepAllExtents sorts the
// extent list of each sweep axis, collects the axis' overlapping node pairs
// (SweepExtents) and sorts the pairs by key (dwi::quick_sort with
// CmpNodePairs). CScene, the extents, the dwi containers and the three
// functions called are named by the mangled symbols. The list's sort is an
// inferred inline: it moves the smallest extent to the front, so the insertion
// sort after it needs no end test. SweepExtents and quick_sort are file-local
// in the original (scene_cmppairs, scene_quicksort). The rest of the file is
// not part of this unit.
extern "C" unsigned long OSGetTick();

#include "game/ISceneNode.h"
#include "game/DwiContainers.h"
#include "game/CScene.h"

inline bool ISceneNode::SExtent::operator<(const SExtent& other) const {
    bool less = false;
    if (value < other.value || (value == other.value && start && !other.start))
        less = true;
    return less;
}

namespace dwi {
template <class T>
inline void list<T>::sort() {
    if (m_count > 1) {
        list_node<T>* head = &m_head;
        list_node<T>* first = m_head.m_next;
        for (iterator p = begin(); p != iterator(head); ++p) {
            if (*p < first->m_data)
                first = p.m_node;
        }
        list_node<T>* next = first->m_next;
        list_node<T>* prev = first->m_prev;
        prev->m_next = next;
        next->m_prev = prev;
        list_node<T>* front = m_head.m_next;
        first->m_next = front;
        front->m_prev = first;
        m_head.m_next = first;
        first->m_prev = head;
        for (list_node<T>* p = first->m_next; p != head; p = p->m_next) {
            iterator q = p;
            do {
                --q;
            } while (p->m_data < *q);
            list_node<T>* before = p->m_prev;
            if (q.m_node != before) {
                list_node<T>* after = p->m_next;
                before->m_next = after;
                after->m_prev = before;
                list_node<T>* qnext = q.m_node->m_next;
                p->m_next = qnext;
                qnext->m_prev = p;
                q.m_node->m_next = p;
                p->m_prev = q.m_node;
                p = q.m_node;
            }
        }
    }
}
}

void SweepExtents(dwi::list<ISceneNode::SExtent>&, dwi::fast_vec<CScene::UNodePair>&,
                  dwi::fast_vec<CScene::SExclusionEntry>&);
bool CmpNodePairs(const CScene::UNodePair&, const CScene::UNodePair&);

namespace dwi {
template <class I, class C>
void quick_sort(I first, I last, C comp);
}

// Three profiling timers nothing reads. The original calls OSGetTick around each step of both axes, keeps the first three
// starts' negated results in registers and drops every other timer operation. One-pass loops on the second axis' starts
// give exactly that; the loops are inferred (accepted 2026-12-14, docs/Remaining.md).
void CScene::SweepAllExtents() {
    long t0, t2, t1;
    m_pairsX.m_size = 0;
    t0 = -OSGetTick();
    m_extentsX.sort();
    t0 += OSGetTick();
    t1 = -OSGetTick();
    SweepExtents(m_extentsX, m_pairsX, m_exclusions);
    t1 += OSGetTick();
    t2 = -OSGetTick();
    dwi::quick_sort(m_pairsX.m_data, m_pairsX.m_data + m_pairsX.m_size, CmpNodePairs);
    t2 += OSGetTick();
    m_pairsY.m_size = 0;
    for (int k = 0; k < 1; k++)
        t0 -= OSGetTick();
    m_extentsY.sort();
    t0 += OSGetTick();
    for (int k = 0; k < 1; k++)
        t1 -= OSGetTick();
    SweepExtents(m_extentsY, m_pairsY, m_exclusions);
    t1 += OSGetTick();
    for (int k = 0; k < 1; k++)
        t2 -= OSGetTick();
    dwi::quick_sort(m_pairsY.m_data, m_pairsY.m_data + m_pairsY.m_size, CmpNodePairs);
    t2 += OSGetTick();
}
