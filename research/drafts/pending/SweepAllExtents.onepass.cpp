// Score 0 in the harness (loop15 mAQ, 2026-12-13). NOT LANDED: it waits for the maintainer's ruling on the one-pass
// timer loops (`for (int k = 0; k < 1; k++)`). research/notes/sweepallextents-row82.md.
extern "C" unsigned long OSGetTick();

class ISceneNode {
public:
    struct SExtent {
        ISceneNode* m_node;
        bool m_max;
        unsigned char unknown05[3];
        float m_value;
        unsigned char unknown0c[4];

        bool operator<(const SExtent& other) const {
            bool less = false;
            if (m_value < other.m_value || (m_value == other.m_value && m_max && !other.m_max))
                less = true;
            return less;
        }
    };
};

namespace dwi {
template <class T>
struct list_node {
    list_node* m_prev;
    list_node* m_next;
    T m_data;
};

template <class T>
class list {
public:
    class iterator {
    public:
        iterator() {}
        iterator(list_node<T>* node) : m_node(node) {}
        iterator(const iterator& other) : m_node(other.m_node) {}
        T& operator*() const { return m_node->m_data; }
        iterator& operator++() { m_node = m_node->m_next; return *this; }
        iterator& operator--() { m_node = m_node->m_prev; return *this; }
        bool operator!=(const iterator& other) const { return m_node != other.m_node; }
        list_node<T>* m_node;
    };
    iterator begin() { return iterator(m_head.m_next); }
    iterator end() { return iterator(&m_head); }
    void sort() {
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

    int m_count;
    int m_unknown4;
    list_node<T>* m_pool;
    list_node<T>* m_free;
    list_node<T> m_head;
    bool m_owned;
};

template <class T>
class fast_vec {
public:
    T* m_data;
    int m_unknown4;
    int m_size;
    int m_capacity;
    bool m_owned;
    int m_growth;
};
}

class CScene {
public:
    void SweepAllExtents();
    struct SExclusionEntry;
    union UNodePair {
        struct {
            ISceneNode* first;
            ISceneNode* second;
            signed char order;
        } nodes;
        unsigned long long key;
        unsigned char data[16];
    };

    unsigned char unknown000[128];
    dwi::list<ISceneNode::SExtent> m_extents128;
    dwi::list<ISceneNode::SExtent> m_extents172;
    dwi::fast_vec<UNodePair> m_pairs;
    dwi::fast_vec<UNodePair> m_pairs2;
    unsigned char unknown108[16];
    dwi::fast_vec<SExclusionEntry> m_exclusions; /* +0x118, as in src/game/scene_visit.cpp */
};

void SweepExtents(dwi::list<ISceneNode::SExtent>&, dwi::fast_vec<CScene::UNodePair>&,
                  dwi::fast_vec<CScene::SExclusionEntry>&);
bool CmpNodePairs(const CScene::UNodePair&, const CScene::UNodePair&);

namespace dwi {
template <class I, class C>
void quick_sort(I first, I last, C comp);
}

typedef bool (*NodePairCompare)(const CScene::UNodePair&, const CScene::UNodePair&);

// The original keeps the first three timer starts' negated OSGetTick results in r29-r31 and drops every other timer
// operation. The one-pass loops on the second half's starts give that; nothing reads the timers.
void CScene::SweepAllExtents() {
    long t0, t2, t1;
    m_pairs.m_size = 0;
    t0 = -OSGetTick();
    m_extents128.sort();
    t0 += OSGetTick();
    t1 = -OSGetTick();
    SweepExtents(m_extents128, m_pairs, m_exclusions);
    t1 += OSGetTick();
    t2 = -OSGetTick();
    dwi::quick_sort(m_pairs.m_data, m_pairs.m_data + m_pairs.m_size, CmpNodePairs);
    t2 += OSGetTick();
    m_pairs2.m_size = 0;
    for (int k = 0; k < 1; k++)
        t0 -= OSGetTick();
    m_extents172.sort();
    t0 += OSGetTick();
    for (int k = 0; k < 1; k++)
        t1 -= OSGetTick();
    SweepExtents(m_extents172, m_pairs2, m_exclusions);
    t1 += OSGetTick();
    for (int k = 0; k < 1; k++)
        t2 -= OSGetTick();
    dwi::quick_sort(m_pairs2.m_data, m_pairs2.m_data + m_pairs2.m_size, CmpNodePairs);
    t2 += OSGetTick();
}
