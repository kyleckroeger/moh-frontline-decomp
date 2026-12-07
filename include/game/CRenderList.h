// CRenderList: the frame's render list (theRenderList): a command buffer the render bins write into, kicked to the GPU
// each frame; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the member functions (mangled names), the size (theRenderList is 36 bytes).
// Inferred: the members and their names (renderlist.cpp, which defines the functions). On the PC the buffer is the port's own (the GX command stream is not replayed).
#ifndef GAME_CRENDERLIST_H
#define GAME_CRENDERLIST_H

class CRenderBin;
struct CDmaTag;

class CRenderList {
public:
    CRenderList(unsigned long, unsigned long);
    ~CRenderList();
    bool Finish();
    void FinishBin(CRenderBin*);
    void Wait();
    void Kick();
    void Restart();
    void Draw();
    void Render(CRenderBin&, void*);
    void UnRegister(CRenderBin&);
    void Register(CRenderBin&);

    unsigned int* m_buffer;                 // +0x00: m_count 16-byte entries
    void* m_end;
    unsigned char* m_current;               // +0x08: the write position
    CDmaTag* m_tag;
    unsigned int m_count;                   // +0x10
    unsigned int m_maxUsed;
    CRenderBin* m_bins;                     // +0x18: the registered bins
    unsigned char unknown1c[8];
};

#endif
