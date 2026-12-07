// BSUtilObjectInstanceMemoryAllocator: a fixed-size element pool with a free list (the script objects', events',
// timers' and game objects' allocators); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the member functions and the weak (inline) constructor and destructor, the
// size (28 bytes, g_pBSObjectAllocator and the other allocator symbols). Inferred: the members and their names
// (bsutil.cpp, which defines the functions).
#ifndef GAME_BSUTILOBJECTINSTANCEMEMORYALLOCATOR_H
#define GAME_BSUTILOBJECTINSTANCEMEMORYALLOCATOR_H

class BSUtilObjectInstanceMemoryAllocator {
public:
    BSUtilObjectInstanceMemoryAllocator() {}
    ~BSUtilObjectInstanceMemoryAllocator(); // empty; bsevents defines it inline, which places the one weak copy (decision (y))
    int ComputeNeededSize(int, int, int);
    void Init(void*, int, int, int);
    void* GetFreeElement(bool);
    void FreeElement(void*);
    bool DoWeOwnThisMemory(void*);
    // Inferred inlines (no symbols), defined by bsutil.cpp, the one file that uses them (z3).
    inline bool OwnsElement(void* element);
    inline void LinkElements(int elementWords, int strideWords);

    int m_elementWords;                     // +0x00
    int m_strideWords;
    int m_maxCount;
    int m_count;                            // +0x0c
    int m_totalWords;
    unsigned long* m_base;
    unsigned long* m_free;                  // +0x18
};

#endif
