// CBlendBufferCache: the morph blending's buffers (per entry: its owner, the frame it was used and two CMemBuffers);
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, BufferCacheData, their constructors and destructors (mangled names; BufferCacheData's
// destructor is a weak implicit copy). Inferred: the members and the inline constructor (no symbol; declared inline here
// and defined by dmmorph.cpp, z3) and GetBuffer (defined by dmmorph_buffers.cpp).
#ifndef GAME_CBLENDBUFFERCACHE_H
#define GAME_CBLENDBUFFERCACHE_H

#include "game/CMemBuffer.h"

class CBlendBufferCache {
public:
    class BufferCacheData {
    public:
        BufferCacheData();

        void* m_owner;
        int m_frame;
        CMemBuffer m_buffers[2];
    };

    inline CBlendBufferCache(int count, int size);
    ~CBlendBufferCache();
    inline CMemBuffer* GetBuffer(void* owner);

    int m_count;
    int m_bufferSize;
    int m_current;
    BufferCacheData* m_entries;
};

#endif
