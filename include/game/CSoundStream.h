// CSoundStream: a streamed sound channel (music and speech: queue files, fade, pause); shared by every file that uses
// it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: the result types, the size (32 bytes) and
// the members (sound.cpp, which defines the functions). The status records are the sound library's (SNDStream.h).
#ifndef GAME_CSOUNDSTREAM_H
#define GAME_CSOUNDSTREAM_H

#include "game/SNDStream.h"

class CSoundStream {
public:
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
    SNDPLAYOPTS m_play;                      // +0x08
};

#endif
