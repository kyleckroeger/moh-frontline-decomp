// A fragment of ShellMenu.cpp (0x800e4738): CShellMenu::MemoryCardLoadGame
// loads a saved game: with the slot open and the file opened it reads the
// shell's save block (from the start of the object to +6368, the CRC at +6364)
// into a new buffer, closing the card (and failing) when the read or close
// fails; it then resets the language, checks the block's CRC
// and on a match copies the block over the shell - keeping the current sound
// mode byte (+42) when it or the loaded one is 2 - and resets the audio
// (returns 1); a CRC failure is reported (-1). The language switch (SetLanguage) and the slot check are
// CShellMenu.h's inferred inlines; ResetAudio is the out-of-line member, inlined; the 'self' local is inferred.
// Then the memory card queries: the corrupt file's name
// (copied from the card at +82240) and the files-free, any-device, maximum
// blocks, encoding and 8K-sector checks of a port, passed to the card at
// +6412. CShellMenu and CMemoryCard are named by the mangled symbols; the
// members are inferred from offsets. The rest of the file is in other units.
extern "C" char* strcpy(char*, const char*);
extern "C" {
void* memset(void*, int, unsigned long);
int sprintf(char*, const char*, ...);
}

class CSoundStream;
extern CSoundStream* pSoundStream;

extern "C" unsigned long OSGetSoundMode(void);

#include "game/CSoundSysLock.h"


#include "game/CSoundStream.h"


enum ESoundMode {};

void SoundSetVolumes(float, float);
void SoundSetMode(ESoundMode);
extern "C" void OSSetSoundMode(unsigned long);
extern "C" void* memcpy(void*, const void*, unsigned long);
void DebugMsg(const char*, ...);

#include "game/CShellMenu.h"

// The inline CShellMenu.h declares and ShellMenu_ctor also defines (decision (z3)).
// The value of `language++` is a compiler temporary, which gives ResetShell its register order; the increment itself is dead
// (inferred spelling, accepted 2026-12-14, docs/Remaining.md). Every unit with this inline has the same body.
inline void CShellMenu::SetLanguage(int language) {
    switch (m_language = language++) {
    case 1:
        m_languageSuffix = "";
        m_languageSubtitleIndex = 0;
        break;
    case 2:
        m_languageSuffix = "s";
        m_languageSubtitleIndex = 1;
        break;
    case 3:
        m_languageSuffix = "i";
        m_languageSubtitleIndex = 2;
        break;
    case 4:
        m_languageSuffix = "";
        m_languageSubtitleIndex = 0;
        break;
    case 5:
        m_languageSuffix = "";
        m_languageSubtitleIndex = 3;
        break;
    default:
        m_languageSuffix = "";
        m_languageSubtitleIndex = 0;
        break;
    }
}

// CShellMenu::ResetAudio (ShellMenu_audio) is inlined into MemoryCardLoadGame, as ShellMenu_shelloff does with
// FadeTheVolume: the original file defined it before this function.
inline void CShellMenu::ResetAudio() {
    int current[3];
    int settings[3];

    current[0] = m_audio.Get(0);
    current[1] = m_audio.Get(1);
    current[2] = m_audio.Get(2);
    memcpy(settings, current, sizeof(current));
    m_audio.Store(0, settings[0]);
    m_audio.Store(1, settings[1]);
    m_audio.Store(2, settings[2]);
    float effects = (m_audio.Get(0) - 1) / 6.0f;
    float music = (m_audio.Get(1) - 1) / 6.0f;
    SoundSetVolumes(effects, music);
    {
        CSoundSysLock lock;
        if (pSoundStream)
            pSoundStream->SetVolume(127.0f * (m_audio.Get(1) - 1) / 6.0f);
    }
    switch (m_audio.Get(2)) {
    case 0:
        SoundSetMode((ESoundMode)1);
        OSSetSoundMode(1);
        break;
    case 1:
        SoundSetMode((ESoundMode)2);
        OSSetSoundMode(1);
        break;
    case 2:
        SoundSetMode((ESoundMode)0);
        OSSetSoundMode(0);
        break;
    }
}

int CShellMenu::MemoryCardLoadGame(int slot, unsigned int file) {
    CShellMenu* const self = this;
    if (!IsSlotOpen(slot))
        return 0;
    if (!m_card->Open(file, false))
        return 0;
    int size = (char*)m_afterSaved - (char*)self;
    int crcOffset = (char*)&m_crc - (char*)self;
    unsigned char* data = new unsigned char[size];
    if (!m_card->Read(data, size)) {
        m_card->Close();
        delete[] data;
        return 0;
    }
    if (!m_card->Close()) {
        delete[] data;
        return 0;
    }
    SetLanguage(1);
    m_languageSuffix = "";
    unsigned long crc = 0;
    memcpy(&crc, data + crcOffset, sizeof(crc));
    if (CheckDataCRC(data, size - 4, crc)) {
        unsigned char soundMode = ((unsigned char*)m_audio.m_settings)[2];
        memcpy(self, data, size);
        if (((unsigned char*)m_audio.m_settings)[2] == 2 || soundMode == 2)
            ((unsigned char*)m_audio.m_settings)[2] = soundMode;
        delete[] data;
        ResetAudio();
        return 1;
    }
    DebugMsg("CRC check on load game failed: %x\n", crc);
    delete[] data;
    return -1;
}

void CShellMenu::MemoryCardGetCorruptFileName(char* name, int) {
    strcpy(name, m_card->m_name);
}

int CShellMenu::MemoryCardNumFilesFree(int port) {
    return m_card->GetFilesFree(port);
}

bool CShellMenu::MemoryCardIsAnyObjectInSlot(int port) {
    return m_card->IsAnyDeviceInPort(port);
}

int CShellMenu::MemoryCardGetMaxBlocks(int port) {
    return m_card->GetMaxBlocksOnCard(port);
}

bool CShellMenu::MemoryCardIsEncodingCorrect(int port) {
    return m_card->IsEncodingCorrect(port);
}

bool CShellMenu::MemoryCardIs8KSectorSize(int port) {
    return m_card->Is8KCard(port);
}
