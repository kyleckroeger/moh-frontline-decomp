// LoadElf: the module loader (RunModule loads an ELF from the disc over the running program) and the hand-off block at
// its fixed address (Get: 0x80003100), which keeps the shell's state across a module switch; shared by every file that
// uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: Get's result type (static; the users take the
// block as a LoadElf*) and the block's members (the shell files' views).
#ifndef GAME_LOADELF_H
#define GAME_LOADELF_H

class LoadElf {
public:
    static LoadElf* Get();
    void RunModule(const char* path);

    unsigned char unknown0000[12288];
    int m_state;                            // +0x3000: why the module was entered
    int m_mission;
    int m_stage;                            // +0x3008
    bool m_hasData;                         // +0x300c: the block holds saved state
    unsigned char unknown300d[3];
    unsigned int m_marker;                  // +0x3010
};

#endif
