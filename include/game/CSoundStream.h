// CSoundStream: a streamed sound channel (music and speech: queue files, fade, pause); shared by every file that uses
// it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: the result types, the size (32 bytes) and
// the members (sound.cpp, which defines the functions; m_play is the play options it passes to the sound library).
#ifndef GAME_CSOUNDSTREAM_H
#define GAME_CSOUNDSTREAM_H

// The sound library's status records GetStatus and GetRequestStatus fill (only the request state is established).
struct SSndStreamStatus {
    unsigned char unknown00[12];
};

struct SSndStrmRequestStatus {
    int m_state;
    unsigned char unknown04[12];
};

class CSoundStream {
public:
    // The sound library's play options as sound.cpp sets them (24 bytes; only the volume and +8 established).
    struct PlayOpts {
        signed char volume;
        unsigned char unknown01[7];
        short m_unknown08;
        unsigned char unknown0a[14];
    };

    CSoundStream(int, int);
    ~CSoundStream();
    void Unpause();
    void Pause();
    void FadeVolume(int, int);
    int GetVolume() const;
    int GetRequestStatus(int, SSndStrmRequestStatus&) const;
    int GetStatus(SSndStreamStatus&) const;
    void SetVolume(int);
    void PurgeQueue();
    int QueueFile(const char*, int, int);

    int m_stream;                           // +0x00: the library's stream handle
    void* m_overhead;
    PlayOpts m_play;                        // +0x08
};

#endif
