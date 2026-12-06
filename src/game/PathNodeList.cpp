// The static initialisation of PathNodeList.cpp (0x80055f1c): the path-node
// map starts with no table (its weak destructor registered). The rest of the
// file is in other units or not reconstructed. CPathNodeList, PathNodes, the
// hash map and s_pathNodeMap are named by the symbols; the map's members and
// default constructor are inferred (as in PathNodeList_hashmap.cpp).
namespace dwi {
template <class K, class V>
class hash_map {
public:
    hash_map() : m_data(0), m_size(0), m_count(0) {}
    ~hash_map();

    void* m_data;
    int m_size;
    int m_count;
};
}

struct CPathNode;

class CPathNodeList {
public:
    struct PathNodes;

    static CPathNodeList* s_pnlCurrent;
    static CPathNode** s_pPathNodeMapEntries;
    static dwi::hash_map<unsigned int, PathNodes> s_pathNodeMap;
};

// The file's two .sbss class statics (no matched function reads them yet; the
// types are inferred: the current list and the map's entry table).
CPathNodeList* CPathNodeList::s_pnlCurrent;
CPathNode** CPathNodeList::s_pPathNodeMapEntries;
dwi::hash_map<unsigned int, CPathNodeList::PathNodes> CPathNodeList::s_pathNodeMap;
