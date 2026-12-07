// SoundSchedule: the scheduled sounds (g_SoundSchedule): sounds attached to scene nodes or positions, updated each
// frame and stopped by handle; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the functions and the nested ESoundScheduleObjectType (mangled names), the size (8
// bytes, g_SoundSchedule). Inferred: the result types and the members and their names (soundschedule.cpp, which
// defines the functions).
#ifndef GAME_SOUNDSCHEDULE_H
#define GAME_SOUNDSCHEDULE_H

class ISceneNode;
class CVector3;
struct BSObject;
class SoundScheduleRegistrationRecord;

#ifndef GAME_EBSEVENTENUM
#define GAME_EBSEVENTENUM
// A script event id (the mangled names' EBSEventEnum); enumerators not known.
enum EBSEventEnum {};
#endif

class SoundSchedule {
public:
    enum ESoundScheduleObjectType {};

    SoundSchedule();
    ~SoundSchedule();
    void Init();
    void Update(int);
    void Shutdown();
    void UpdateSound(int, void*, int);
    void RemoveSound(int, bool);
    void AddSound(ESoundScheduleObjectType, ISceneNode*, CVector3*, void*, int, int, int, int, int, BSObject*,
                  EBSEventEnum, float, bool, int);
    // Inferred inline (no symbol), defined by soundschedule.cpp (z3): the record with an AEMS handle.
    inline SoundScheduleRegistrationRecord* Find(int handle);

    int m_count;                            // +0x0
    SoundScheduleRegistrationRecord* m_records;
};

#endif
