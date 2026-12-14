// A fragment of PathNodeList.cpp (0x80055028): CPathNodeList::EnableAll
// walks the path-node map and sets the enabled flag of every node of each
// entry that is not marked (the node loop's byte offset is written out, as
// the compiler's own strength reduction colours it differently). CPathNodeList's
// GreedySearchAwayFromPoint starts at the node closest to the position and
// keeps moving to the neighbour farthest from the point to avoid while that
// is farther and the distance is still below the wanted one, returning the
// node reached when it is far enough (else none); the node's neighbour count
// (+16) and neighbour indices (+20) are inferred, as is the pointer through
// which it copies and measures each position. CPathNodeList::GetClosestNode
// (position, ignore collision) looks up the path-node map entry for the
// position's 5-unit grid cell (the cell's key packs the y and x cell indices,
// offset by 16384, as 15-bit fields) and returns the closest enabled node of
// that cell within 5.0, skipping nodes whose line to the position collides
// unless collisions are ignored (none when the cell has no entry). The
// classes, the template and the functions are named by the mangled symbols;
// the node view (enabled flag bit 7 of +17), the map's find and iterator
// (as in publisher_reset.cpp, with its begin and ++), the inline cell-key
// helper and distance, and the copy of each node's position it works on are
// inferred. The rest of the
// file is in other units. The second GetClosestNode(position, direction)
// prefers, among the cell's enabled nodes ahead (direction dot product above
// 0.01), the one with the least squared distance over that product, else the
// nearest of the rest (squared distance, both below 25 and with a clear line);
// GetPathNodeByID indexes the node array (+0). The constructor (file base, file
// offset of the nodes, count) byte-swaps the nodes loaded from the disc and their
// neighbour lists, then enters every node under the keys of its own cell and the
// eight around it: one pass counts the nodes of each cell, the second hands out
// parts of one table of pointers and fills them. BPDPathFindingNode (the third
// parameter's type) holds a file offset here. The swap helpers, the neighbour keys and
// the map's Resize, clear, add, Data and Next are inferred inlines.
extern "C" {
#include <math.h>
}

#include "game/CAIFilterRealPosition.h"

class CAIFilterObject;

#include "game/CAIFilterRealVector3.h"

#include "game/CAIFilterGlobal.h"


#include "game/CPathNode.h"

void* DWI_allocalign(const char*, int, int, int);
void* operator new[](unsigned long, char*);

namespace dwi {
static const unsigned long dwi_prime_list[27] = {
    53,        97,        193,       389,       769,       1543,      3079,      6151,      12289,
    24593,     49157,     98317,     196613,    393241,    786433,    1572869,   3145739,   6291469,
    12582917,  25165843,  50331653,  100663319, 201326611, 402653189, 805306457, 1610612741, 3221225473u,
};

template <class T> inline const T& max(const T& a, const T& b) {
    return a < b ? b : a;
}

template <class K, class V>
class hash_map {
public:
    struct value_type {
        K first;
        V second;
    };

    class iterator {
    public:
        iterator(value_type* p) : m_p(p) {}
        bool IsValid() const {
            K key = m_p->first;
            return (int)key != -1 && (int)key != -2;
        }
        iterator& operator++() {
            while ((int)(++m_p)->first == -1)
                ;
            return *this;
        }
        bool operator==(const iterator& other) const { return m_p == other.m_p; }
        bool operator!=(const iterator& other) const { return m_p != other.m_p; }
        value_type* operator->() const { return m_p; }
        value_type* m_p;
    };

    iterator begin() {
        iterator it(m_data);
        if (!it.IsValid())
            ++it;
        return it;
    }
    iterator end() { return iterator(m_data + m_size); }

    value_type* Data() const { return m_data; }
    // the slot after p, wrapping at the end of the table
    value_type* Next(value_type* p) const {
        if (++p == m_data + m_size)
            p = m_data;
        return p;
    }
    value_type* Next(value_type* p, value_type* data) const {
        if (++p == data + m_size)
            p = data;
        return p;
    }

    iterator find(K key) {
        if (m_count == 0)
            return end();
        value_type* p = m_data + (unsigned long)key % m_size;
        while ((int)p->first != -1) {
            if (p->first == key)
                return iterator(p);
            p = Next(p);
        }
        return end();
    }

    // Adds an entry for a key the map doesn't have. game/DwiHashMap.h's insert (which erase, PathNodeList_erase.cpp,
    // uses to put entries back) does the same but reads m_data at each step.
    void add(K key, V value) {
        value_type* data = Data();
        value_type* p = data + (unsigned long)key % m_size;
        while ((int)p->first != -1) {
            p = Next(p, data);
        }
        p->first = key;
        p->second = value;
        m_count++;
    }

    static int NextPrime(int n) {
        const unsigned long* p = dwi_prime_list;
        const unsigned long* end = dwi_prime_list + 27;
        for (; p != end; p++) {
            if ((int)*p >= n)
                return *p;
        }
        return *(end - 1);
    }

    void clear() {
        for (value_type* it = m_data; it != m_data + m_size; ++it)
            it->first = (K)-1;
        m_data[-1].first = (K)-2;
        m_data[m_size].first = (K)-2;
        m_count = 0;
    }

    void Resize(int count, const char* name) {
        int size = NextPrime(count);
        m_size = size;
        m_data = (value_type*)DWI_allocalign(name, (size + 2) * sizeof(value_type), 16, 1024) + 1;
        clear();
    }

    value_type* m_data;
    int m_size;
    int m_count;
};
}

struct BPDPathFindingNode;

inline void ChangeEndian(short& value) {
    unsigned char bytes[2];
    *reinterpret_cast<short*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = c;
    value = *reinterpret_cast<short*>(bytes);
}

inline void ChangeEndian(int& value) {
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
}

template <class T> inline void ChangeEndian(T& value) {
    ChangeEndian(*reinterpret_cast<int*>(&value));
}

inline void EndianSwap(float& value, bool) {
    ChangeEndian(*reinterpret_cast<int*>(&value));
}

inline void ChangeEndian(float& value) {
    float& f = value;
    EndianSwap(f, true);
}

class CPathNodeList {
public:
    struct PathNodes {
        PathNodes() : count(0), nodes(0), marked(true) {}
        int count;
        CPathNode** nodes;
        bool marked;
    };

    CPathNodeList(void* base, BPDPathFindingNode* nodes, int count);

    CPathNode* GetClosestNode(const CAIFilterRealPosition&, bool) const;
    CPathNode* GetClosestNode(const CAIFilterRealPosition&, const CAIFilterRealVector3&) const;
    static unsigned int MakeKey(const CAIFilterRealPosition& p) {
        int cy = (int)((p.y + 2.5f) / 5.0f) + 16384;
        int cx = (int)((p.x + 2.5f) / 5.0f) + 16384;
        return ((cy & 0x7fff) << 16) + ((cx & 0x7fff) << 1);
    }
    static unsigned int MakeKey2(float x, float y) {
        int cy = (int)((y + 2.5f) / 5.0f) + 16384;
        int cx = (int)((x + 2.5f) / 5.0f) + 16384;
        return ((cy & 0x7fff) << 16) + ((cx & 0x7fff) << 1);
    }
    static unsigned int MakeKey(int cx, int cy) {
        return ((cy & 0x7fff) << 16) + ((cx & 0x7fff) << 1);
    }
    static int GetX(unsigned int key) { return (key >> 1) & 0x7fff; }
    static int GetY(unsigned int key) { return (key >> 16) & 0x7fff; }

    static void EnableAll();
    CPathNode* GetPathNodeByID(int) const;
    CPathNode* GreedySearchAwayFromPoint(const CAIFilterRealPosition&, const CAIFilterRealPosition&, float) const;

    static dwi::hash_map<unsigned int, PathNodes> s_pathNodeMap;
    static CPathNode** s_pPathNodeMapEntries;
    static CPathNodeList* s_pnlCurrent;

    CPathNode* m_nodes;
    int m_count;
};

void CPathNodeList::EnableAll() {
    for (dwi::hash_map<unsigned int, PathNodes>::iterator it = s_pathNodeMap.begin(); it != s_pathNodeMap.end(); ++it) {
        if (!it->second.marked) {
            int offset;
            int i;
            for (i = 0, offset = 0; i < it->second.count; i++, offset += 4)
                (*(CPathNode**)((char*)it->second.nodes + offset))->m_enabled = true;
        }
    }
}

CPathNode* CPathNodeList::GreedySearchAwayFromPoint(const CAIFilterRealPosition& from,
                                                    const CAIFilterRealPosition& away, float distance) const {
    CPathNode* node = GetClosestNode(from, false);
    if (!node)
        return 0;
    const CPathNodePosition& n = node->m_position;
    CAIFilterRealPosition position(n.x, n.y, n.z);
    CAIFilterRealPosition* p = &position;
    float best = p->GetDistance(away);
    bool moved = true;
    while (best < distance && moved) {
        moved = false;
        unsigned short* neighbour = node->m_children;
        unsigned short* end = neighbour + node->m_childCount;
        for (; neighbour < end; neighbour++) {
            CPathNode* other = &m_nodes[*neighbour];
            const CPathNodePosition& o = other->m_position;
            p->Set(o.x, o.y, o.z);
            float d = p->GetDistance(away);
            if (d > best) {
                best = d;
                node = other;
                moved = true;
            }
        }
    }
    if (best >= distance)
        return node;
    return 0;
}

CPathNode* CPathNodeList::GetClosestNode(const CAIFilterRealPosition& position, bool ignoreCollision) const {
    dwi::hash_map<unsigned int, PathNodes>::iterator it = s_pathNodeMap.find(MakeKey(position));
    if (it == s_pathNodeMap.end())
        return 0;
    int count = it->second.count;
    float best = 5.0f;
    CPathNode** nodes = it->second.nodes;
    CPathNode* closest = 0;
    for (int i = 0; i < count; nodes++, i++) {
        CPathNode* node = *nodes;
        if (node->m_enabled) {
            const CPathNodePosition& n = node->m_position;
            CAIFilterRealPosition copy __attribute__((aligned(8)))(n.x, n.y, n.z);
            float d = copy.GetDistance(position);
            if (d < best) {
                bool blocked;
                if (ignoreCollision)
                    blocked = false;
                else
                    blocked = CAIFilterGlobal::CheckCollisionLineToEnvironment(copy, position, 0);
                if (!blocked) {
                    best = d;
                    closest = node;
                }
            }
        }
    }
    return closest;
}

CPathNode* CPathNodeList::GetClosestNode(const CAIFilterRealPosition& position,
                                         const CAIFilterRealVector3& direction) const {
    dwi::hash_map<unsigned int, PathNodes>::iterator it = s_pathNodeMap.find(MakeKey(position));
    if (it == s_pathNodeMap.end())
        return 0;
    float bestAhead = 25.0f;
    int count = it->second.count;
    CPathNode** nodes = it->second.nodes;
    CPathNode* ahead = 0;
    CPathNode* closest = 0;
    float best = bestAhead;
    for (int i = 0; i < count; nodes++, i++) {
        CPathNode* node = *nodes;
        if (node->m_enabled) {
            const CPathNodePosition& n = node->m_position;
            CAIFilterRealPosition copy __attribute__((aligned(8)))(n.x, n.y, n.z);
            float dx = copy.x - position.x;
            float dy = copy.y - position.y;
            float dz = copy.z - position.z;
            float dot = dx * direction.x + dy * direction.y + dz * direction.z;
            if (dot > 0.01) {
                float score = (dx * dx + dy * dy + dz * dz) / dot;
                if (score < bestAhead && !CAIFilterGlobal::CheckCollisionLineToEnvironment(copy, position, 0)) {
                    bestAhead = score;
                    ahead = node;
                }
            } else {
                float d = dx * dx + dy * dy + dz * dz;
                if (d < best && !CAIFilterGlobal::CheckCollisionLineToEnvironment(copy, position, 0)) {
                    best = d;
                    closest = node;
                }
            }
        }
    }
    if (ahead)
        return ahead;
    return closest;
}

CPathNode* CPathNodeList::GetPathNodeByID(int id) const {
    return &m_nodes[id];
}

CPathNodeList::CPathNodeList(void* base, BPDPathFindingNode* nodes, int count) {
    m_nodes = (CPathNode*)((char*)base + (int)nodes);
    m_count = count;
    CPathNode* end = m_nodes + m_count;
    for (CPathNode* p = m_nodes; p < end; p++) {
        ChangeEndian(p->m_position.x);
        ChangeEndian(p->m_position.y);
        ChangeEndian(p->m_position.z);
        ChangeEndian(p->m_searchNode);
        ChangeEndian(p->m_children);
        p->m_enabled = 1;
        p->m_searchNode = 0;
        p->m_children = (unsigned short*)((char*)base + (int)p->m_children);
        for (int j = 0; j < p->m_childCount; j++)
            ChangeEndian((short&)p->m_children[j]);
    }

    s_pathNodeMap.Resize(dwi::max(m_count * 2 + 1, 1543), "AI Path Node Map");

    int total = 0;
    for (int i = 0; i < m_count; i++) {
        unsigned int key = MakeKey2(m_nodes[i].m_position.x, m_nodes[i].m_position.y);
        int x = GetX(key);
        int y = GetY(key);
        // the first key reads the cell back from the key instead of x and y
        unsigned int keys[9] = {
            MakeKey(GetX(key) - 1, GetY(key) - 1), MakeKey(x - 1, y), MakeKey(x - 1, y + 1),
            MakeKey(x, y - 1),     MakeKey(x, y),     MakeKey(x, y + 1),
            MakeKey(x + 1, y - 1), MakeKey(x + 1, y), MakeKey(x + 1, y + 1),
        };
        for (int k = 0; k < 9; k++) {
            unsigned int cellKey = keys[k];
            dwi::hash_map<unsigned int, PathNodes>::iterator it = s_pathNodeMap.find(cellKey);
            if (it == s_pathNodeMap.end()) {
                PathNodes entry;
                entry.count = 1;
                entry.nodes = 0;
                s_pathNodeMap.add(cellKey, entry);
            } else {
                it->second.count++;
            }
            total++;
        }
    }

    CPathNode** entries = s_pPathNodeMapEntries = new ("AI Path Node Map Entries") CPathNode*[total];
    for (int i = 0; i < m_count; i++) {
        unsigned int key = MakeKey2(m_nodes[i].m_position.x, m_nodes[i].m_position.y);
        CPathNode* node = &m_nodes[i];
        int x = GetX(key);
        int y = GetY(key);
        unsigned int keys[9] = {
            MakeKey(GetX(key) - 1, GetY(key) - 1), MakeKey(x - 1, y), MakeKey(x - 1, y + 1),
            MakeKey(x, y - 1),     MakeKey(x, y),     MakeKey(x, y + 1),
            MakeKey(x + 1, y - 1), MakeKey(x + 1, y), MakeKey(x + 1, y + 1),
        };
        for (int k = 0; k < 9; k++) {
            unsigned int cellKey = keys[k];
            dwi::hash_map<unsigned int, PathNodes>::iterator it = s_pathNodeMap.find(cellKey);
            PathNodes& cell = it->second;
            if (cell.nodes == 0) {
                cell.nodes = entries;
                for (int j = 0; j < cell.count; j++)
                    cell.nodes[j] = 0;
                entries += cell.count;
            }
            CPathNode** slots = cell.nodes;
            int j;
            for (j = 0; slots[j]; j++)
                ;
            slots[j] = node;
        }
    }
    s_pnlCurrent = this;
}
