// CMemoryCard: the game's memory card layer over the SDK's CARD library (MemoryCardGC.cpp), shared by every file that
// uses it (PortReadiness step 3.3). CShellMenu holds one (m_card).
//
// From the original: the member functions' mangled names. Inferred, not in any mangled name: the result types, the
// members and the size (0x14160 bytes, as ShellMenu.cpp allocates it), all as the defining file MemoryCardGC.cpp
// has them (decision (c)). m_fileInfo is the SDK's CARDFileInfo (dolphin/card.h, 20 bytes); this header doesn't pull
// in the SDK, so it is declared as its bytes here, and MemoryCardGC.cpp, which includes the SDK and reads its fields,
// keeps its own view of the class with the SDK type until a game header may include the SDK (same layout).
#ifndef GAME_CMEMORYCARD_H
#define GAME_CMEMORYCARD_H

class CMemoryCard {
public:
    CMemoryCard();
    ~CMemoryCard();
    void Initialize();
    bool QuerySlot(int);
    bool OpenSlot(int);
    bool IsEncodingCorrect(int);
    bool IsAnyDeviceInPort(int);
    bool Is8KCard(int);
    int MountPortIfRequired(int);
    int GetMaxBlocksOnCard(int);
    int IsFormated();
    int GetAvailableMemory();               // int and unsigned long as ShellMenu.cpp compares them (the definer's
                                            // bytes are the same either way)
    unsigned long GetFilesFree(int);
    long GetCheckCardStatus();
    int GetNumSaveGames();
    bool CreateNewSaveGame(unsigned int*, char*);
    bool Format();
    void RewindSaveGameList();
    int GetNextSaveGame(unsigned int*, unsigned int*, char*);
    bool IsSaveGamePresent(int);
    bool DeleteSaveGame(unsigned int);
    bool DeletePrefFile(int);
    bool Open(unsigned int, bool);
    bool Close();
    bool Read(unsigned char*, unsigned int);
    bool Write(unsigned char*, unsigned int);
    bool CreatePrefs();
    bool SavePrefs(unsigned char*, unsigned int);
    bool LoadPrefs(unsigned char*, unsigned int);
    bool ArePrefsPresent();
    int GetSaveGameOverheadSize(bool);
    int GetPort();

    unsigned char unknown00000[4];
    int m_slot;                             // +0x4
#ifdef _DOLPHIN_CARD_H_
    CARDFileInfo m_fileInfo;                // +0x8
#else
    unsigned char m_fileInfo[20];
#endif
    unsigned long m_sectorSize;             // +0x1c
    unsigned short m_saveGameIndex;
    unsigned short m_lastSaveGame;
    bool m_isSave[127];                     // +0x24
    bool m_seen[127];
    bool m_mounted[2];
    unsigned char unknown00124[28];
    unsigned char m_workArea[81920];        // +0x140
    char m_name[32];                        // +0x14140 (the corrupt file's name, ShellMenu.cpp)
};

#endif
