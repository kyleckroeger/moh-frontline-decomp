#ifndef GAME_RCMP_H
#define GAME_RCMP_H

/* RCMP, EA's movie player library (rcmpbase.cpp, rcmp_mpc_codec.cpp, avplayer.cpp, audioplayer.cpp, the two video displays): its classes,
   named by the mangled symbols. Their members and the virtual functions' names are inferred from the uses, but for m_Shape and the
   functions the symbols name. */

/* A frame's picture, an EA shape: the Y plane, then the half-size U and V planes. */
struct FrameShapeView {
    unsigned char type;              /* 'l' */
    unsigned char unknown01[3];
    short width;
    short height;
    unsigned char unknown08[4];
    unsigned char unknown0c_0 : 3;
    unsigned char hasDataOffset : 1; /* the planes are at dataOffset, not after these 16 bytes */
    unsigned char unknown0c_1 : 4;
    unsigned char unknown0d[3];
    int dataOffset;

    unsigned char* Data() { return hasDataOffset ? (unsigned char*)this + dataOffset : (unsigned char*)this + 16; }
};

namespace RCMP {

class AV_PLAYER;
class CHUNK;
class DECODER;

/* the library's allocator */
class RCMP_SYSTEM {
public:
    RCMP_SYSTEM() : m_alloc(0), m_free(0) {}
    virtual ~RCMP_SYSTEM() {}
    void SetREALDefaults();
    bool IsReady() const {
        bool ready = false;
        if (m_alloc && m_free)
            ready = true;
        return ready;
    }

    void* (*m_alloc)(const char* name, int size, int align, int offset, int flags);
    int (*m_free)(void*);
    int m_allocFlags;                /* the memory class, and MEM_alloc's other flags */
};

extern RCMP_SYSTEM rcmp_sys;

/* a decoded frame; the codec derives its own from it */
class FRAME {
public:
    ~FRAME();
    void operator delete(void* p) { rcmp_sys.m_free(p); }

    int m_value;                     /* only ever set to 0 */
    FrameShapeView* m_Shape;         /* the name is in the allocation's, "MPC_FRAME::m_Shape" */
};

/* a chunk of the movie's stream */
class CHUNK {
public:
    CHUNK();
    ~CHUNK() {}
    void* operator new(unsigned long size) { return rcmp_sys.m_alloc("", size, 0, 0, rcmp_sys.m_allocFlags); }
    void operator delete(void* p) { rcmp_sys.m_free(p); }

    void* m_block;                   /* the stream's block, to be released */
    void* m_data;                    /* the codec's data: after the block's tag and size */
    unsigned int m_size;
};

/* what the chunks come from */
class STREAMER {
public:
    STREAMER() : m_player(0) {}
    ~STREAMER() {}
    void operator delete(void* p) { rcmp_sys.m_free(p); }

    AV_PLAYER* m_player;
};

typedef void (*GETCHUNKFUNC)(DECODER*, STREAMER*, CHUNK**);
typedef void (*RELEASECHUNKFUNC)(DECODER*, STREAMER*, CHUNK*);

class CODEC_IDATA {
public:
    CODEC_IDATA() {
        m_extraFrames = 2;
        m_streamer = 0;
        m_getChunk = 0;
        m_releaseChunk = 0;
    }
    CODEC_IDATA(STREAMER*, GETCHUNKFUNC, RELEASECHUNKFUNC, unsigned int);
    ~CODEC_IDATA() {}
    void operator delete(void* p) { rcmp_sys.m_free(p); }

    STREAMER* m_streamer;
    GETCHUNKFUNC m_getChunk;
    RELEASECHUNKFUNC m_releaseChunk;
    unsigned int m_extraFrames;      /* how many frames the codec keeps besides its two reference frames */
};

class CODEC {
public:
    CODEC() {}
    virtual ~CODEC();                /* inline, in MPC_CODEC_INTERNAL.h */
    virtual int Init(DECODER*, CHUNK*) = 0; /* 2: the first chunk is good */
    virtual FRAME* GetFrame(unsigned int) = 0;
    virtual unsigned int GetCurrentFrameNumber() = 0;
    virtual float GetFrameRate() = 0;
    virtual void ReleaseFrame(FRAME*) = 0;
    void* operator new(unsigned long size) { return rcmp_sys.m_alloc("", size, 0, 0, rcmp_sys.m_allocFlags); }
    void operator delete(void* p) { rcmp_sys.m_free(p); }
};

class DECODER {
public:
    DECODER(const CODEC_IDATA*);
    virtual ~DECODER();
    void* operator new(unsigned long size) { return rcmp_sys.m_alloc("", size, 0, 0, rcmp_sys.m_allocFlags); }
    void operator delete(void* p) { rcmp_sys.m_free(p); }
    int ChooseCodec(CODEC*, CHUNK*);
    void FreeChosenCodec();
    unsigned int GetCurrentFrameNumber();
    float GetFrameRate();
    FRAME* GetFrame(unsigned int);
    void ReleaseFrame(FRAME*);
    CHUNK* GetChunk();
    void ReleaseChunk(CHUNK*);

    CHUNK* m_pending;
    CODEC_IDATA m_idata;
    CODEC* m_codec;
};

bool MPC_CODEC_is_chunk_for_codec(unsigned int);
CODEC* MPC_CODEC_create();

/* the movie's sound, a stream tapped from the player's */
class AUDIO_PLAYER {
public:
    AUDIO_PLAYER(int, int);
    ~AUDIO_PLAYER();
    void* operator new(unsigned long size) { return rcmp_sys.m_alloc("", size, 0, 0, rcmp_sys.m_allocFlags); }
    void operator delete(void* p) { rcmp_sys.m_free(p); }
    bool IsAudioFinished();
    int StartSound();
    int SetSpeed(unsigned int);

    float m_speed;
    void* m_buffer;
    int m_unknown08;                 /* not used */
    int m_stream;
    int m_request;
};

class AV_MS_TIMER;

class AV_PLAYER {
public:
    enum LOAD_ENUM { LOAD_STREAM, LOAD_MEMORY };
    enum SOUND_ENUM { SOUND_ON, SOUND_OFF };

    AV_PLAYER(const char*, int, const char*, int, LOAD_ENUM, SOUND_ENUM);
    ~AV_PLAYER();
    void* operator new(unsigned long size) { return rcmp_sys.m_alloc("", size, 0, 0, rcmp_sys.m_allocFlags); }
    void operator delete(void*);     /* defined in avplayer.cpp and rcmp_main.cpp */
    void Init(const char*, int, const char*, int, LOAD_ENUM, SOUND_ENUM);
    static void StaticReleaseRCMPChunk(DECODER*, STREAMER*, CHUNK*);
    static void StaticGetRCMPChunk(DECODER*, STREAMER*, CHUNK**);
    void GetRCMPChunk(DECODER*, CHUNK**);
    int UnPause();
    int Pause();
    bool IsAudioFinished();
    bool IsTimeForDecode();
    FRAME* GetFrame(float);
    FRAME* GetFirstFrame(unsigned int, int);

    AUDIO_PLAYER* m_audio;
    void* m_videoBuffer;
    void* m_audioBuffer;
    unsigned char m_separateAudio;
    unsigned char unknown0d[3];
    LOAD_ENUM m_load;
    SOUND_ENUM m_noAudio;
    void* m_videoData;
    int m_videoFile;
    void* m_audioData;
    int m_audioFile;
    int m_stream;
    int m_audioStream;
    int m_videoQueue;
    int m_audioQueue;
    unsigned int m_startTime;
    unsigned int m_frame;
    float m_time;
    int m_offset;
    int m_audioPosition;
    int m_audioSynced;
    int m_drift;
    AV_MS_TIMER* m_timer;
    STREAMER m_streamer;
    DECODER* m_decoder;
};

/* what shows the frames: GCHW_VD (hwvideodisplaylist.cpp) or GCSW_VD (swvideodisplaylist.cpp) */
class VIDEO_DRIVER {
public:
    VIDEO_DRIVER(DECODER* decoder) : m_decoder(decoder) {}
    inline virtual ~VIDEO_DRIVER();  /* empty; defined in the two displays' files */
    virtual void SetPosition(float, float, float) = 0;
    virtual void SetScale(float, float) = 0;
    virtual void Draw(FRAME*) = 0;
    virtual void ReDraw() = 0;
    virtual void CompleteDraw();     /* empty; inline in hwvideodisplaylist.cpp */
    void* operator new(unsigned long size) { void* p = rcmp_sys.m_alloc("", size, 0, 0, rcmp_sys.m_allocFlags); return p; }

    DECODER* m_decoder;
};

VIDEO_DRIVER* MOHFL_VD_create(DECODER*, FRAME*);
}

#endif
