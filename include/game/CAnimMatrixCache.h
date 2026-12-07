// CAnimMatrixCache: the per-frame cache of skinned objects' bone vectors and matrices (double-buffered slots, found by
// key with an age); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: GetEntry's result (a slot: the vectors and
// matrices of one entry), the members and the records (animated.cpp, which defines the functions).
#ifndef GAME_CANIMMATRIXCACHE_H
#define GAME_CANIMMATRIXCACHE_H

// One cached vector and one cached matrix (only their sizes are established).
struct AnimCacheVector {
    unsigned char unknown00[16];
};

struct AnimCacheMatrix {
    unsigned char unknown00[48];
};

// An entry's owner and the frames since it was used.
struct AnimCacheEntry {
    void* key;
    int age;
};

// One entry's vectors and matrices in the current buffer.
struct AnimCacheSlot {
    AnimCacheSlot(AnimCacheVector* v, AnimCacheMatrix* m) : vectors(v), matrices(m) {}

    AnimCacheVector* vectors;
    AnimCacheMatrix* matrices;
};

class CAnimMatrixCache {
public:
    CAnimMatrixCache(int, int, int);
    AnimCacheSlot GetEntry(void*, bool&);
    void Update();

    AnimCacheSlot Slot(int index) {
        return AnimCacheSlot(m_vectors[m_buffer] + index * m_vectorCount,
                             m_matrices[m_buffer] + index * m_matrixCount);
    }

    int m_count;
    int m_vectorCount;
    int m_matrixCount;
    int m_buffer;                           // +0x0c: the current buffer (0 or 1)
    AnimCacheEntry* m_entries;
    AnimCacheVector* m_vectors[2];
    AnimCacheMatrix* m_matrices[2];
};

#endif
