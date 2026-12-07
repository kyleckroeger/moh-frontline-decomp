// CDestructorQueue: objects whose destruction is deferred a number of frames (the singleton sm_pSingleton); shared by
// every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the static functions and sm_pSingleton (mangled names). Inferred: the members and the
// inline constructor, destructor and container helpers (no symbols; destructor_queue.cpp defines them, z3).
#ifndef GAME_CDESTRUCTORQUEUE_H
#define GAME_CDESTRUCTORQUEUE_H

class IDestructible;

class CDestructorQueue {
public:
    // One deferred object and the frames left before it is destroyed.
    struct Entry {
        IDestructible* object;
        int delay;
    };

    inline CDestructorQueue(int capacity);
    inline ~CDestructorQueue();
    Entry* begin() { return m_entries; }
    Entry* end() { return m_entries + m_count; }
    inline void push_back(IDestructible* object, int delay);

    static void Execute();
    static void Shutdown();
    static void Reset();
    static void Init(int);

    Entry* m_entries;
    int m_capacity;
    int m_count;

    static CDestructorQueue* sm_pSingleton;
};

#endif
