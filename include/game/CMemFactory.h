// CMemFactory: a pool of equal blocks with a free list (CWorldObject's member).
//
// From the original: the name (its symbols). Inferred: the members and the inline functions (world_object.cpp).
#ifndef GAME_CMEMFACTORY_H
#define GAME_CMEMFACTORY_H

extern "C" void MEM_free(void*);

namespace dwi {
class CMemFactory {
public:
    CMemFactory() : m_data(0), m_free(0), m_size(0), m_count(0), m_used(0), m_owned(false) {}
    void Init(void* data, int size, int count) {
        m_data = data;
        m_free = 0;
        m_size = size;
        m_count = count;
        m_used = 0;
        m_owned = true;
        for (int i = count - 1; i >= 0; i--) {
            *(void**)((char*)m_data + m_size * i) = (void*)m_free;
            m_free = (int)((char*)m_data + m_size * i);
        }
    }
    ~CMemFactory() {
        if (m_owned)
            MEM_free(m_data);
        m_data = 0;
        m_free = 0;
        m_size = 0;
        m_count = 0;
        m_used = 0;
    }

    void* m_data;
    int m_free;
    int m_size;
    int m_count;
    int m_used;
    bool m_owned;
};
}

#endif
