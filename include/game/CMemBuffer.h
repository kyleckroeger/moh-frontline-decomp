// CMemBuffer: an owned (or borrowed) block of memory and the part used; shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: the name, the constructor and the destructor (mangled names). Inferred: the members and the
// inline Allocate (no symbol; declared inline here and defined by dmmorph.cpp, z3).
#ifndef GAME_CMEMBUFFER_H
#define GAME_CMEMBUFFER_H

class CMemBuffer {
public:
    CMemBuffer();
    ~CMemBuffer();
    inline void Allocate(int size);

    void* m_data;
    int m_size;
    int m_used;
    bool m_owned;                           // +0x0c: m_data is freed with the buffer
};

#endif
