// PathNodeList.cpp: the level's path nodes and the map from a 5-unit grid cell to
// the nodes in and around it.
// The constructor (file base, file offset of the nodes, count) byte-swaps the
// nodes loaded from the disc and their neighbour lists, then enters every node
// under the keys of its own cell and the eight around it: one pass counts the
// nodes of each cell, the second hands out parts of one table of pointers and
// fills them. A key packs the y and x cell indices, offset by 16384, as 15-bit
// fields.
// GetClosestNode(position, ignore collision) returns the closest enabled node of
// the position's cell within 5.0 that has a clear line to it.
// GetClosestNode(position, direction) prefers, among the enabled nodes ahead
// (direction dot product above 0.01), the one with the least squared distance
// over that product, else the nearest of the rest. GreedySearchAwayFromPoint
// starts at the node closest to the position and keeps moving to the neighbour
// farthest from the point to avoid until the wanted distance is reached.
// DisableCollidingNodes disables the nodes of the cells at the volume's two
// extent corners whose 1.0-radius sphere does not collide with it, and clears
// the marked flag of a cell it changed; EnableAll enables the nodes of every
// such cell again.
//
// Compiled with deferred inlining, so the image holds the functions in the
// reverse of this order. The classes, methods and statics are named by the
// symbols. Inferred: the members, the cell-key, byte-swap and DisableNodes
// helpers, and that BPDPathFindingNode* carries a file offset here. EnableAll
// walks the node table by byte offset, as the original does.
extern "C" {
#include <math.h>
}

class CMatrix;
#include "game/CCollision.h"
#include "game/CVector3.h"
#include "game/IVolume.h"
#include "game/CVolSphere.h"
#include "game/CAIFilterRealPosition.h"
class CAIFilterObject;
#include "game/CAIFilterRealVector3.h"
#include "game/CAIFilterGlobal.h"
#include "game/CPathNode.h"
#include "game/DwiHashMap.h"

void* operator new[](unsigned long, char*);

namespace dwi {
template <class T> inline const T& max(const T& a, const T& b) {
    return a < b ? b : a;
}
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
        bool operator!=(const PathNodes& o) const { return nodes != o.nodes; }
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
    static unsigned int MakeKey(const CVector3& p) {
        int cy = (int)((p.d.v[1] + 2.5f) / 5.0f) + 16384;
        int cx = (int)((p.d.v[0] + 2.5f) / 5.0f) + 16384;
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

    static bool DisableNodes(PathNodes cell, const IVolume* volume) {
        CVolSphere sphere;
        sphere.SetRadius(1.0f);
        bool changed = false;
        for (int i = 0; i < cell.count; i++) {
            CCollision collision;
            CPathNode* node = cell.nodes[i];
            const CPathNodePosition& n = node->m_position;
            const CAIFilterRealPosition& position = CAIFilterRealPosition(n.x, n.y, n.z);
            const CVector3& center = CVector3(position.x, position.y, position.z);
            sphere.SetCenter(center);
            if (sphere.TestCollision(*volume, collision, false) != 1) {
                node->m_enabled = 0;
                changed = true;
            }
        }
        return changed;
    }

    void DisableCollidingNodes(const IVolume* volume);

    static void EnableAll();
    CPathNode* GetPathNodeByID(int) const;
    CPathNode* GreedySearchAwayFromPoint(const CAIFilterRealPosition&, const CAIFilterRealPosition&, float) const;

    static dwi::hash_map<unsigned int, PathNodes> s_pathNodeMap;
    static CPathNode** s_pPathNodeMapEntries;
    static CPathNodeList* s_pnlCurrent;

    CPathNode* m_nodes;
    int m_count;
};

CPathNodeList* CPathNodeList::s_pnlCurrent;
CPathNode** CPathNodeList::s_pPathNodeMapEntries;
dwi::hash_map<unsigned int, CPathNodeList::PathNodes> CPathNodeList::s_pathNodeMap;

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

CPathNode* CPathNodeList::GetPathNodeByID(int id) const {
    return &m_nodes[id];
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

void CPathNodeList::DisableCollidingNodes(const IVolume* volume) {
    CVector3 min;
    CVector3 max;
    volume->GetExtents(min, max);
    PathNodes cell;
    unsigned int key = MakeKey(min);
    dwi::hash_map<unsigned int, PathNodes>::iterator it = s_pathNodeMap.find(key);
    if (it != s_pathNodeMap.end()) {
        cell = it->second;
        if (DisableNodes(cell, volume)) {
            cell.marked = false;
            s_pathNodeMap.erase(it);
            s_pathNodeMap.insert(key, cell);
        }
    }
    key = MakeKey(max);
    dwi::hash_map<unsigned int, PathNodes>::iterator it2 = s_pathNodeMap.find(key);
    if (it2 != s_pathNodeMap.end() && it2->second != cell) {
        cell = it2->second;
        if (DisableNodes(cell, volume)) {
            cell.marked = false;
            s_pathNodeMap.erase(it2);
            s_pathNodeMap.insert(key, cell);
        }
    }
}
