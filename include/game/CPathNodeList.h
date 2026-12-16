// CPathNodeList: the level's A* path nodes, found through a map of the 5-unit cells they touch (PathNodeList.cpp).
//
// From the original: the name, PathNodes, the out-of-line functions and the statics (mangled names). Inferred: the
// members, the cell keys and the other inline helpers (no symbols). The map is only declared here: DwiHashMap.h puts its
// table of primes into every file that includes it.
#ifndef GAME_CPATHNODELIST_H
#define GAME_CPATHNODELIST_H

#include "game/CVector3.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CAIFilterRealVector3.h"

class CPathNode;
class IVolume;
struct BPDPathFindingNode;

namespace dwi {
template <class K, class V> class hash_map;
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

    inline static bool DisableNodes(PathNodes cell, const IVolume* volume); // PathNodeList.cpp

    void DisableCollidingNodes(const IVolume* volume);

    void EnableAll();
    CPathNode* GetPathNodeByID(int) const;
    CPathNode* GreedySearchAwayFromPoint(const CAIFilterRealPosition&, const CAIFilterRealPosition&, float) const;

    static dwi::hash_map<unsigned int, PathNodes> s_pathNodeMap;
    static CPathNode** s_pPathNodeMapEntries;
    static CPathNodeList* s_pnlCurrent;

    CPathNode* m_nodes;
    int m_count;
};

#endif
