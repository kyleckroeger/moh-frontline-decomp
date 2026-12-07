// GermanCreationEntry: a queued soldier ("German") creation: its trigger object, its index and the frames it has
// waited (g_pGermanCreationQueue[15], objcreate); shared by every file that uses it (PortReadiness step 3.3).
//
// Inferred: the name (after g_pGermanCreationQueue), the members and their names (objcreate_create.cpp's view).
#ifndef GAME_GERMANCREATIONENTRY_H
#define GAME_GERMANCREATIONENTRY_H

struct TriggerObject_struct;

struct GermanCreationEntry {
    TriggerObject_struct* m_trigger;
    int m_index;                            // +0x04: -1 when the slot is free
    int m_wait;
};

#endif
