// Morph blend buffers, the functions at the start of the file: CMemBuffer
// (frees its memory when it owns it), and the blend-buffer cache whose
// entries each hold two memory buffers. CMemBuffer, CBlendBufferCache and
// BufferCacheData are named by the mangled symbols; the members are inferred
// from offsets; the entry's destructor is implicit (a weak symbol in the
// original). The blending functions and the rest of the file are not part
// of this unit.
extern "C" void MEM_free(void*);

#include "game/CBlendBufferCache.h"


CMemBuffer::~CMemBuffer() {
    if (m_owned)
        MEM_free(m_data);
}

CMemBuffer::CMemBuffer() {
    m_data = 0;
    m_size = 0;
    m_used = 0;
    m_owned = false;
}

CBlendBufferCache::~CBlendBufferCache() {
    delete[] m_entries;
}

CBlendBufferCache::BufferCacheData::BufferCacheData() : m_owner(0), m_frame(0) {
}
