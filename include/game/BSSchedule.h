// BSSchedule: a script schedule (the distance, target, corpse and mounted-gun checks): registered script objects whose
// callback runs a few at a time each frame; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names, the callback's type among them), the size (28
// bytes, g_TargetSearchSchedule and the other schedule symbols). Inferred: the members and their names and Register's
// result type (bsschedule.cpp, which defines the functions).
#ifndef GAME_BSSCHEDULE_H
#define GAME_BSSCHEDULE_H

struct BSObject;
struct BSScheduleRegistrationRecord_struct;

typedef bool (*BSScheduleCallback)(BSObject*, int, int, int, int*, int*);

class BSSchedule {
public:
    BSSchedule();
    ~BSSchedule();
    void Init(BSScheduleCallback, int, int);
    void Reset(BSScheduleCallback, int, int);
    void Shutdown();
    BSScheduleRegistrationRecord_struct* Register(BSObject*, unsigned short, bool, int, int, int);
    void Unregister(BSScheduleRegistrationRecord_struct*);
    void Unregister(BSObject*);
    void Update();
    // Inferred inline (no symbol), defined by bsschedule.cpp (z3): the object's registration record.
    inline BSScheduleRegistrationRecord_struct* Find(BSObject* object);

    bool m_active;                          // +0x00
    int m_count;
    BSScheduleRegistrationRecord_struct* m_head;
    BSScheduleCallback m_callback;          // +0x0c
    int m_frame;
    int m_period;
    int m_maxPerUpdate;                          // +0x18
};

#endif
