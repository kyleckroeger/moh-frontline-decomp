#ifndef GAME_MPC_CODEC_INTERNAL_H
#define GAME_MPC_CODEC_INTERNAL_H

/* The movie player's MPEG codec (rcmp_mpc_codec.cpp, with the reference decoder's getpic.cpp). The classes and templates are named by
   the mangled symbols, the members and the inline functions inferred. */
#include "game/RCMP.h"

extern "C" void MEM_fill(void*, int, int);

inline RCMP::CODEC::~CODEC() {
}

namespace RCON {
template <class T>
class TDLNODE {
public:
    ~TDLNODE();
    void Unlink() {
        TDLNODE* next = m_next;
        TDLNODE* prev = m_prev;
        prev->m_next = next;
        next->m_prev = prev;
    }

    TDLNODE* m_next;
    TDLNODE* m_prev;
};

template <class T> __declspec(weak) TDLNODE<T>::~TDLNODE() {
}

template <class T>
class TDLIST {
public:
    TDLIST() {
        TDLNODE<T>* head = &m_head;
        head->m_next = head;
        head->m_prev = head;
    }
    /* inferred: the list's destructor deletes every node */
    ~TDLIST() { DeleteAll(); }
    void DeleteAll() {
        TDLNODE<T>* node;
        while ((node = m_head.m_next) != &m_head) {
            node->Unlink();
            delete static_cast<T*>(node);
        }
    }
    TDLNODE<T>* First() { return m_head.m_next; }
    TDLNODE<T>* End() { return &m_head; }
    T* RemoveHead() {
        TDLNODE<T>* node = m_head.m_next;
        node->Unlink();
        return static_cast<T*>(node);
    }
    void AddHead(T* item) {
        TDLNODE<T>* node = item;
        TDLNODE<T>* head = &m_head;
        TDLNODE<T>* first = m_head.m_next;
        head->m_next = node;
        first->m_prev = node;
        node->m_prev = head;
        node->m_next = first;
    }
    void AddTail(T* item) {
        TDLNODE<T>* node = item;
        TDLNODE<T>* head = &m_head;
        TDLNODE<T>* tail = m_head.m_prev;
        head->m_prev = node;
        tail->m_next = node;
        node->m_next = head;
        node->m_prev = tail;
    }

    TDLNODE<T> m_head;
};
}

class MPC_FRAME : public RCMP::FRAME, public RCON::TDLNODE<MPC_FRAME> {
public:
    MPC_FRAME(unsigned int width, unsigned int height) {
        m_refs = 0;
        m_value = 0;
        m_Shape = (FrameShapeView*)RCMP::rcmp_sys.m_alloc("MPC_FRAME::m_Shape",
            height * width + (height >> 1) * (width >> 1) * 2 + 16, 0, 16, RCMP::rcmp_sys.m_allocFlags);
        MEM_fill(m_Shape, 0, 16);
        m_Shape->type = 'l';
        m_Shape->width = width;
        m_Shape->height = height;
    }
    ~MPC_FRAME() {
        if (m_Shape) {
            RCMP::rcmp_sys.m_free(m_Shape);
            m_Shape = 0;
        }
    }
    static MPC_FRAME* Create(unsigned int width, unsigned int height) {
        return new MPC_FRAME(width, height);
    }
    static void* operator new(unsigned long size) {
        return RCMP::rcmp_sys.m_alloc("", size, 0, 0, RCMP::rcmp_sys.m_allocFlags);
    }
    void operator delete(void*);

    int m_refs;
};

/* inferred: a chunk's data, its start code at +3 and picture type in +5 */
struct ChunkDataView {
    unsigned char unknown0[3];
    unsigned char m_code;
    unsigned char unknown4;
    unsigned char m_flags;
};

class MPC_CODEC_INTERNAL : public RCMP::CODEC {
public:
    MPC_CODEC_INTERNAL() { m_starting = 1; }
    virtual ~MPC_CODEC_INTERNAL();
    virtual int Init(RCMP::DECODER*, RCMP::CHUNK*);
    virtual RCMP::FRAME* GetFrame(unsigned int);
    virtual unsigned int GetCurrentFrameNumber();
    virtual float GetFrameRate();
    virtual void ReleaseFrame(RCMP::FRAME*);

    MPC_FRAME* CreateB();
    MPC_FRAME* CreateIorP();

    /* inferred inline helpers */
    void NextChunk(RCMP::CHUNK** chunk) {
        if (*chunk)
            m_decoder->ReleaseChunk(*chunk);
        *chunk = m_decoder->GetChunk();
        m_chunksRead++;
        if (!*chunk) {
            if (m_endState == 0)
                m_endState = 1;
            else
                m_endState = 2;
        }
    }
    void UseFrame(MPC_FRAME* frame) {
        frame->Unlink();
        m_used.AddTail(frame);
        frame->m_refs++;
    }
    void LowLevelDecodeChunk(RCMP::CHUNK*);
    static int ChunkType(RCMP::CHUNK* chunk) {
        if (chunk) {
            ChunkDataView* data = (ChunkDataView*)chunk->m_data;
            if (data->m_code == 0xb8)
                return 1;
            return (data->m_flags >> 3) & 3;
        }
        return 1;
    }
    void SkipChunks(RCMP::CHUNK**, unsigned int);
    RCMP::FRAME* DecodeChunk(RCMP::CHUNK**);

    MPC_FRAME* m_forward;            /* the two reference frames, the frame being decoded, and the next to show (getpic.cpp) */
    MPC_FRAME* m_backward;
    MPC_FRAME* m_current;
    MPC_FRAME* m_output;
    int m_endState;                  /* 1: the chunks have run out, 2: and were asked for again */
    unsigned char unknown18[4];
    int m_starting;                  /* the first chunk, which starts the sequence, is not decoded yet */
    int m_chunksRead; /* the current frame number */
    RCON::TDLIST<MPC_FRAME> m_used;
    RCON::TDLIST<MPC_FRAME> m_free;
    RCMP::DECODER* m_decoder;
};

void Decode_Picture(MPC_CODEC_INTERNAL*, int);

#endif
