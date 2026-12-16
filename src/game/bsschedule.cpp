// Behaviour-script schedules: circular lists of registration records (from a
// pool of 128) for objects run by a schedule's callback. BSSchedule,
// BSObject and BSScheduleRegistrationRecord_struct are named by the mangled
// symbols; the members and the inline record search are inferred.
#include "game/BSObject.h"

struct BSScheduleRegistrationRecord_struct {
    BSObject* object;
    int uniqueID;
    int argument0;
    int argument1;
    int argument2;
    BSScheduleRegistrationRecord_struct* next;
    BSScheduleRegistrationRecord_struct* prev;
    bool once;
    unsigned short eventNumber;
};


void* BSUtilGetMemory(int, int);
enum ETimerReplaceMethod {};
void BSRegisterTimerEvent(int, unsigned short, BSObject*, void*, ETimerReplaceMethod);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

static BSScheduleRegistrationRecord_struct* g_AllRecords;
static BSScheduleRegistrationRecord_struct* g_FreeRecordList;

#include "game/BSSchedule.h"

inline BSScheduleRegistrationRecord_struct* BSSchedule::Find(BSObject* object) {
    BSScheduleRegistrationRecord_struct* record = m_head;

    for (int i = 0; i < m_count; i++) {
        if (record->object == object)
            return record;
        record = record->next;
    }
    return 0;
}

// The file is compiled with deferred inlining, which emits functions in
// reverse source order (Unregister(BSObject*) inlines the record version
// defined above it), so the source lists them from the end of the image.
// BSSchedule::Update, the first function in the image, comes last: every
// m_period calls it runs up to m_maxPerUpdate live records through the callback
// (each returning event data and a delay: a delayed timer event or an
// immediate trigger, then dropping one-shot records) and frees records whose
// object stamp has changed, resuming from where it stopped next time.

int BSScheduleGetMemoryRequirements() {
    return 4096;
}

void BSInitSchedule() {
    BSScheduleRegistrationRecord_struct* record;
    int i;

    g_AllRecords = (BSScheduleRegistrationRecord_struct*)BSUtilGetMemory(4096, 0);
    record = g_AllRecords;
    for (i = 0; i < 127; i++, record++) {
        record->next = record + 1;
        record->prev = 0;
    }
    record->next = 0;
    g_FreeRecordList = g_AllRecords;
}

void BSEndSchedule() {
    g_AllRecords = 0;
    g_FreeRecordList = 0;
}

BSSchedule::BSSchedule() {
    m_active = false;
}

BSSchedule::~BSSchedule() {
}

void BSSchedule::Init(BSScheduleCallback callback, int maxPerUpdate, int period) {
    m_callback = callback;
    m_maxPerUpdate = maxPerUpdate;
    m_period = period;
    m_head = 0;
    m_active = true;
    m_count = 0;
    m_frame = 0;
}

void BSSchedule::Reset(BSScheduleCallback callback, int maxPerUpdate, int period) {
    m_callback = callback;
    m_maxPerUpdate = maxPerUpdate;
    m_period = period;
    m_head = 0;
    m_active = true;
    m_count = 0;
    m_frame = 0;
}

void BSSchedule::Shutdown() {
    BSScheduleRegistrationRecord_struct* head;

    m_active = false;
    head = m_head;
    if (head) {
        head->prev->next = g_FreeRecordList;
        g_FreeRecordList = head;
    }
    m_head = 0;
}

BSScheduleRegistrationRecord_struct* BSSchedule::Register(BSObject* object, unsigned short eventNumber, bool once,
                                                           int argument0, int argument1, int argument2) {
    bool found = true;
    BSScheduleRegistrationRecord_struct* record = Find(object);

    if (!record) {
        record = g_FreeRecordList;
        found = false;
        g_FreeRecordList = record->next;
    }
    record->object = object;
    record->eventNumber = eventNumber;
    record->argument0 = argument0;
    record->argument1 = argument1;
    record->argument2 = argument2;
    record->uniqueID = object->uniqueID;
    record->once = once;
    if (found)
        return record;
    record->next = m_head;
    if (m_head) {
        record->prev = m_head->prev;
        m_head->prev->next = record;
        m_head->prev = record;
    } else {
        m_head = record;
        record->next = record;
        record->prev = record;
    }
    m_count++;
    return record;
}

void BSSchedule::Unregister(BSScheduleRegistrationRecord_struct* record) {
    if (m_count > 1) {
        record->prev->next = record->next;
        record->next->prev = record->prev;
        if (m_head == record)
            m_head = record->next;
    } else {
        m_head = 0;
    }
    record->next = g_FreeRecordList;
    record->prev = 0;
    g_FreeRecordList = record;
    m_count--;
}

void BSSchedule::Unregister(BSObject* object) {
    BSScheduleRegistrationRecord_struct* record = Find(object);

    if (record)
        Unregister(record);
}

void BSSchedule::Update() {
    m_frame++;
    if (m_frame != m_period)
        return;
    m_frame = 0;
    if (!m_head)
        return;
    BSScheduleRegistrationRecord_struct* record = m_head;
    int processed = 0;
    while (processed < m_count) {
        if (record->uniqueID == record->object->uniqueID) {
            if (++processed <= m_maxPerUpdate) {
                BSScheduleRegistrationRecord_struct* current = record;
                record = record->next;
                int data;
                int delay = 0;
                if (m_callback(current->object, current->argument0, current->argument1, current->argument2, &data, &delay)) {
                    if (delay)
                        BSRegisterTimerEvent(delay, current->eventNumber, current->object, (void*)data, (ETimerReplaceMethod)1);
                    else
                        BSObjectTriggerEvent(current->object, current->eventNumber, (void*)data, 0, false);
                    if (current->once)
                        Unregister(current);
                }
            } else {
                m_head = record;
                return;
            }
        } else {
            BSScheduleRegistrationRecord_struct* current = record;
            record = record->next;
            Unregister(current);
        }
        if (m_count == 0)
            return;
    }
    m_head = record;
}
