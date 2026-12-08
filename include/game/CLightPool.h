// CLightPool: the compartments' pool of light records for shadows (256 entries on a free list; g_LightPool); shared by
// every file that uses it (PortReadiness step 3.3).
//
// Inferred: the names (after g_LightPool), the members and the inline Init and Reset (no symbols; the compartment
// files' views; the entry's first two words from CCompartment::DrawNode).
#ifndef GAME_CLIGHTPOOL_H
#define GAME_CLIGHTPOOL_H

class CLight;

struct CLightPoolEntry {
    CLightPoolEntry* m_link;  // the next light of the node that holds this entry (CCompartment::DrawNode)
    CLight* m_light;
    CLightPoolEntry* m_next;  // the pool's free or used list
};

struct CLightPool {
    CLightPool() : m_data(0), m_used(0), m_free(0), m_capacity(0), m_count(0) {}
    void Init(int capacity) {
        m_capacity = capacity;
        m_data = m_storage;
        Reset();
    }
    void Reset() {
        m_used = 0;
        m_free = m_data;
        m_count = 0;
        m_data[m_capacity - 1].m_next = 0;
        for (int i = 0; i < m_capacity - 1; i++)
            m_free[i].m_next = &m_free[i + 1];
    }

    CLightPoolEntry m_storage[256];
    CLightPoolEntry* m_data;                // +0xc00
    CLightPoolEntry* m_used;
    CLightPoolEntry* m_free;
    int m_capacity;
    int m_count;
};

#endif
