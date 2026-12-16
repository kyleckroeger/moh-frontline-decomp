// CDestructorQueue: objects marked for destruction wait a number of
// Execute calls before their Destroy virtual runs. The queue is a singleton
// holding an array of (object, delay) entries; IDestructible::MarkForDestruction
// adds an object with its delay unless it is already queued (then it reports
// the duplicate). The whole file: MarkForDestruction is IDestructible's key
// function, so the file holds its virtual table, type information and class
// name (compiled with RTTI on); its inline destructor and Destroy are weak
// duplicates. The class and
// member function names come from the symbols; the member names, the entry
// view and the inline constructor, destructor, begin/end and push_back
// helpers are inferred (push_back indexes through the singleton, as the code
// reloads it). The vtable order of IDestructible (MarkForDestruction, the
// destructor, Destroy) follows __vt__13IDestructible. The file compiles with -inline auto,deferred; the
// definitions are written last to first, and the compiler emits them in reverse.
extern "C" void MEM_free(void*);
void DebugMsg(const char*, ...);
void* DWI_allocalign(const char*, int, int, int);

class IDestructible {
public:
    virtual void MarkForDestruction(int);
    virtual ~IDestructible() {}
    virtual void Destroy() {}
};

#include "game/CDestructorQueue.h"

inline CDestructorQueue::CDestructorQueue(int capacity) {
    m_entries = (Entry*)DWI_allocalign(0, capacity * sizeof(Entry), 16, 1024);
    m_capacity = capacity;
    m_count = 0;
}

inline CDestructorQueue::~CDestructorQueue() {
    MEM_free(m_entries);
    m_entries = 0;
    m_capacity = 0;
    m_count = 0;
}

inline void CDestructorQueue::push_back(IDestructible* object, int delay) {
    Entry* entry = &sm_pSingleton->m_entries[m_count++];
    entry->object = object;
    entry->delay = delay;
}

CDestructorQueue* CDestructorQueue::sm_pSingleton;

void IDestructible::MarkForDestruction(int delay) {
    CDestructorQueue* queue = CDestructorQueue::sm_pSingleton;
    for (CDestructorQueue::Entry* it = queue->begin(); it != queue->end(); it++) {
        if (it->object == this) {
            DebugMsg("Object already added to destructor queue. Ignoring duplicate request\n");
            return;
        }
    }
    queue->push_back(this, delay);
}

void CDestructorQueue::Init(int capacity) {
    sm_pSingleton = new CDestructorQueue(capacity);
}

void CDestructorQueue::Reset() {
    sm_pSingleton->m_count = 0;
}

void CDestructorQueue::Shutdown() {
    delete sm_pSingleton;
    sm_pSingleton = 0;
}

void CDestructorQueue::Execute() {
    CDestructorQueue::Entry* dst = sm_pSingleton->m_entries;
    CDestructorQueue::Entry* src = sm_pSingleton->m_entries;
    CDestructorQueue::Entry* end = sm_pSingleton->m_entries + sm_pSingleton->m_count;

    for (; src != end; src++) {
        if (src->delay-- <= 0) {
            src->object->Destroy();
            sm_pSingleton->m_count--;
        } else {
            *dst++ = *src;
        }
    }
}
