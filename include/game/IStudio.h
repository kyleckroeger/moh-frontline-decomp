// IStudio: the game's wrapper of the UIS (iSiren) screen system, a member of CShellMenu (+0x18f0), shared by every
// file that uses it (PortReadiness step 3.3).
//
// From the original: the mangled names of the constructor, destructor and the iSiren* functions (IStudio.cpp).
// Inferred, not in any mangled name: the result types (void, as the defining file IStudio.cpp has them), the members
// and the size, 24 bytes, as IStudio.cpp uses them (decision (c)): the UIS state and the memory parameters
// ISirenStartup passes to UISGetMemSize.
#ifndef GAME_ISTUDIO_H
#define GAME_ISTUDIO_H

struct UISInfo_t;

class IStudio {
public:
    IStudio();
    ~IStudio();
    void iSirenUpdate(unsigned long);
    void iSirenDrawProcessFnc(unsigned long);
    void iSirenEventProcessFnc();
    void iSirenActivateScreen(unsigned short, unsigned short);
    void iSirenLoadScreen(unsigned short, unsigned short);
    void iSirenShutDown();
    void ISirenStartup(unsigned long, unsigned long, unsigned long, unsigned long, unsigned long);

    UISInfo_t* m_info;                  // +0x00
    int m_memParam04;
    int m_memParam08;
    int m_memParam0c;
    int m_memParam10;                   // +0x10
    int m_field14;
};

#endif
