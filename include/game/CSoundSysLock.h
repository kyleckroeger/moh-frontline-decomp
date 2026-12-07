// CSoundSysLock: a scoped lock on the sound system (constructed on the stack around sound-system calls); shared by
// every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the constructor and the destructor (mangled names). It has no data.
#ifndef GAME_CSOUNDSYSLOCK_H
#define GAME_CSOUNDSYSLOCK_H

class CSoundSysLock {
public:
    CSoundSysLock();
    ~CSoundSysLock();
};

#endif
