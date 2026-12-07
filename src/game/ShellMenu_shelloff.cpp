// A fragment of ShellMenu.cpp (0x800e6f4c): shutting the shell down (deleting
// the two owned objects at +6616 and +6612, unloading the sound modules,
// shutting the interface studio down, deleting the memory card, unloading the
// message table and the shell's big file), turning the shell on (setting the
// flag, creating the sound stream, queueing the stream file when one is named
// and setting its volume from option 1, then setting the two sound volumes
// from options 0 and 1, each (setting - 1) / 6), turning it off (fading the
// sound stream out, which inlines FadeTheVolume, defined earlier in the file;
// then setting the flag at +6569, purging and destroying the stream and
// clearing the stream request), whether the shell is on, and drawing the
// shell's interface studio while it is on. CShellMenu, IStudio, CSoundStream,
// CSoundSysLock, CMemoryCard, CUserMessageTable and the functions are named
// by the mangled symbols; the members are inferred (the owned objects are the shell's sprite and font,
// the volumes are the audio options). FadeTheVolume itself is in ShellMenu_fade.cpp; the
// rest of the file is not part of this unit.
class CSoundSysLock {
public:
    CSoundSysLock();
    ~CSoundSysLock();
};

class CSoundStream {
public:
    CSoundStream(int, int);
    int QueueFile(const char*, int, int);
    void SetVolume(int);
    ~CSoundStream();
    int GetVolume() const;
    void FadeVolume(int, int);
    void PurgeQueue();

    unsigned char unknown00[32];
};

extern CSoundStream* pSoundStream;
extern int g_soundStreamRequest;
extern char g_soundStreamFilename[];

void SoundSetVolumes(float, float);
void UnloadShellSoundModules();
void UnloadShellBigFile();


void UpdateREAL();

#include "game/CShellMenu.h"
#include "game/CSprite.h"
#include "game/CFont.h"

inline int CShellMenu::FadeTheVolume(int volume) {
    int previous = 0;

    if (pSoundStream) {
        CSoundSysLock lock;
        previous = pSoundStream->GetVolume();
        pSoundStream->FadeVolume(1500, volume);
    }
    if (pSoundStream) {
        int current;
        do {
            UpdateREAL();
            CSoundSysLock lock;
            current = pSoundStream->GetVolume();
        } while (current != volume);
    }
    return previous;
}

void CShellMenu::ShutdownShell() {
    delete m_font;
    delete m_sprite;
    UnloadShellSoundModules();
    m_studio.iSirenShutDown();
    delete m_card;
    m_card = 0;
    m_messages.Unload();
    UnloadShellBigFile();
}

void CShellMenu::TurnShellOn() {
    m_shellOn = true;
    pSoundStream = new CSoundStream(1, 50);
    if (g_soundStreamFilename[0]) {
        g_soundStreamRequest = pSoundStream->QueueFile(g_soundStreamFilename, 50, 0);
        CSoundSysLock lock;
        pSoundStream->SetVolume(127.0f * (m_audio.Get(1) - 1) / 6.0f);
    }
    float first = (m_audio.Get(0) - 1) / 6.0f;
    float second = (m_audio.Get(1) - 1) / 6.0f;
    SoundSetVolumes(first, second);
}

void CShellMenu::TurnShellOff() {
    FadeTheVolume(0);
    m_flag6569 = true;
    if (pSoundStream) {
        pSoundStream->PurgeQueue();
        g_soundStreamRequest = -1;
        delete pSoundStream;
        pSoundStream = 0;
    }
    m_shellOn = false;
}

bool CShellMenu::bIsShellOn() {
    return m_shellOn;
}

void CShellMenu::ShellDraw(unsigned long time) {
    if (m_shellOn)
        m_studio.iSirenDrawProcessFnc(time);
}
