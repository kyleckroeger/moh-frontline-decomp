// collision.cpp: CCollision. ClearContacts returns every contact to the
// file's contact pool and counts them off. Test asks the first node's volume
// (of the kind the collision selects) to test the second's: in single mode
// once; otherwise it bisects the time step (at most MAX_NUM_LOOPS halvings
// down to TIME_STEP_EPSILON) until a contact is found, reporting the fraction
// of the step reached, and when none converges it resets both nodes to the
// start of the step, excludes the pair from further collision and clears the
// contacts. Then SwapOrder, AddContact, the assignment operator, the
// destructor, the two constructors and the file's static initialisation.
// Contacts are taken from the contact pool (g_contactPool over the static
// g_aClsnContacts array, both file-local) and linked through the word at +44.
// The pool's constructor runs its inline Init, which chains every element onto
// the free list from the last one down; the free-list address and the element
// slot are indexed by two counters (the slot by a pre-decremented one), as the
// original keeps two offsets. The pool's destructor is the weak template copy
// that ends the file; the contact's empty constructor, passed to the array
// construction, is a weak copy whose original sits in csg_volume.cpp.
// CCollision, SClsnContact, dwi::CFactory, the statics and the called
// functions are named by the symbols; the members, the pool's inline helpers
// and the result codes are inferred. The scene nodes are ISceneNode.h's (the
// failed search halts each node through AsMovingNode()->Halt() and clears the
// players' m_collided through AsPlayerObject(); those inline slots' copies are
// weak duplicates). The pool's
// Allocate constructs the element with an empty placement new, which leaves
// the null compare without a branch seen in the original. The assignment
// copies a contact field by field and leaves the link alone (inferred), and
// the destructor repeats the ClearContacts loop rather than calling it inline
// (calling it changes register assignment). The file compiles with -inline auto,deferred; the
// definitions are written last to first, and the compiler emits them in reverse.
extern "C" void MEM_free(void*);
#include "game/DwiContainers.h"  // placement new
void* DWI_allocalign(const char*, int, int, int);



#include "game/CVector3.h"


#include "game/SClsnContact.h"


namespace dwi {
template <class T, class P>
class CFactory {
public:
    CFactory(const char* name, T* storage, int count) { Init(name, storage, count); }
    ~CFactory();

    void Init(const char* name, T* storage, int count) {
        if (m_owned)
            MEM_free(m_memory);
        T* memory = !storage ? (T*)DWI_allocalign(name, count * sizeof(T), 16, 1024) : storage;
        m_free = 0;
        m_used = 0;
        m_memory = memory;
        m_capacity = count;
        m_owned = storage == 0;
        Reset();
    }
    void Reset() {
        m_free = 0;
        m_used = 0;
        int j = m_capacity;
        for (int i = m_capacity; i > 0;) {
            --j;
            *(P*)&m_memory[--i] = m_free;
            m_free = &m_memory[j];
        }
    }
    P Allocate() {
        P p = m_free;
        P next = *(P*)p;
        T* t = new (p) T;
        m_free = next;
        m_used++;
        return t;
    }
    void Free(P p) {
        m_used--;
        *(P*)p = m_free;
        m_free = p;
    }

    T* m_memory;
    P m_free;
    int m_capacity;
    int m_used;
    bool m_owned;
};

template <class T, class P> __declspec(weak) CFactory<T, P>::~CFactory() {
    if (m_owned)
        MEM_free(m_memory);
    m_memory = 0;
    m_free = 0;
    m_capacity = 0;
    m_used = 0;
}
}

static SClsnContact g_aClsnContacts[300];
static dwi::CFactory<SClsnContact, SClsnContact*> g_contactPool("Collision Contact Pool", g_aClsnContacts, 300);

extern "C" int sprintf(char*, const char*, ...);

class CCollision;

#include "game/IVolume.h"

#include "game/IMovingSceneNode.h"

#include "game/CPlayerObject.h"

#include "game/CScene.h"


extern CScene g_scene;
extern const float TIME_STEP_EPSILON;
// The distance that counts as contact, read by the volume tests too.
extern const float CONTACT_EPSILON = 0.015625f;
extern const float CONTACT_EPSILON_SQRD = CONTACT_EPSILON * CONTACT_EPSILON;

#include "game/CCollision.h"


CCollision::CCollision()
    : m_first(0), m_second(0), m_time(-1.0f), m_scale(1.0f), m_scaleTime(0), m_single(0), m_volume(0),
      m_result(0), m_contacts(0), m_numContacts(0) {
}

CCollision::CCollision(const CCollision& other)
    : m_first(other.m_first), m_second(other.m_second), m_time(other.m_time), m_scale(other.m_scale),
      m_scaleTime(other.m_scaleTime), m_single(other.m_single), m_volume(other.m_volume), m_result(other.m_result),
      m_contacts(0), m_numContacts(0) {
    for (SClsnContact* c = other.m_contacts; c; c = c->m_next)
        AddContact(*c);
}

CCollision::~CCollision() {
    while (m_contacts) {
        SClsnContact* c = m_contacts;
        SClsnContact* next = c->m_next;
        g_contactPool.Free(c);
        m_contacts = next;
        m_numContacts--;
    }
}

CCollision& CCollision::operator=(const CCollision& other) {
    if (&other != this) {
        while (m_contacts) {
            SClsnContact* next = m_contacts->m_next;
            g_contactPool.Free(m_contacts);
            m_contacts = next;
        }
        m_contacts = 0;
        m_numContacts = 0;
        m_first = other.m_first;
        m_second = other.m_second;
        m_time = other.m_time;
        m_scale = other.m_scale;
        m_scaleTime = other.m_scaleTime;
        m_single = other.m_single;
        m_volume = other.m_volume;
        m_result = other.m_result;
        for (SClsnContact* c = other.m_contacts; c; c = c->m_next)
            AddContact(*c);
    }
    return *this;
}

void CCollision::AddContact(const SClsnContact& contact) {
    SClsnContact* p = g_contactPool.Allocate();
    *p = contact;
    p->m_next = m_contacts;
    m_contacts = p;
    m_numContacts++;
}

void CCollision::SwapOrder() {
    ISceneNode* first = m_first;
    m_first = m_second;
    m_second = first;
}

int CCollision::Test(float& fraction) {
    static bool isCSFWarningEnabled = true;
    int volumes[3] = {0, 1, 2};
    ISceneNode::EVolumeType volume = (ISceneNode::EVolumeType)volumes[m_volume];
    IVolume* first = m_first->GetWorldBoundingVolume(volume);
    IVolume* second = m_second->GetWorldBoundingVolume(volume);
    int result = 0;
    if (m_single) {
        result = first->TestCollision(*second, *this, false);
    } else {
        float start = m_time;
        float lo = 0.0f;
        float hi = start;
        static const int MAX_NUM_LOOPS = (int)(1.0f / TIME_STEP_EPSILON) + 1;
        int i;
        for (i = 1; i <= MAX_NUM_LOOPS; i++) {
            if (m_time < TIME_STEP_EPSILON)
                break;
            int hit = first->TestCollision(*second, *this, i == 1);
            if (hit > result)
                result = hit;
            switch (hit) {
            case 2:
                fraction = m_time / start;
                if (m_scaleTime)
                    m_time *= m_scale;
                goto found;
            case 1:
                lo = m_time;
                m_scaleTime = 0;
                if (i == 1)
                    goto found;
                break;
            case 3:
                hi = m_time;
                ClearContacts();
                break;
            }
            m_time = 0.5f * (lo + hi);
            m_first->AttemptUpdate(m_time);
            first = m_first->GetWorldBoundingVolume(volume);
            m_second->AttemptUpdate(m_time);
            second = m_second->GetWorldBoundingVolume(volume);
        }
        if (isCSFWarningEnabled) {
            char message[260];
            sprintf(message, "\n\tContact search failed (inner loop): %d of %d iterations", i, MAX_NUM_LOOPS);
            isCSFWarningEnabled = false;
        }
        IMovingSceneNode* controller = m_first->AsMovingNode();
        if (controller)
            controller->Halt();
        m_first->AttemptUpdate(0.0f);
        m_first->CommitUpdate();
        controller = m_second->AsMovingNode();
        if (controller)
            controller->Halt();
        m_second->AttemptUpdate(0.0f);
        m_second->CommitUpdate();
        g_scene.ExcludeCollision(*m_first, *m_second, 10);
        CPlayerObject* player1 = m_first->AsPlayerObject();
        CPlayerObject* player2 = m_second->AsPlayerObject();
        if (player1)
            player1->m_collided = 0;
        if (player2)
            player2->m_collided = 0;
        Reset();
        return 1;
    found:
        isCSFWarningEnabled = true;
    }
    return result;
}

void CCollision::ClearContacts() {
    while (m_contacts) {
        SClsnContact* next = m_contacts->m_next;
        g_contactPool.Free(m_contacts);
        m_contacts = next;
        m_numContacts--;
    }
}

// Inferred: a collision made reusable after a failed search. Test expands it; its constants stand
// in the original's .sdata2 where this function was compiled before the linker dropped it.
void CCollision::Reset() {
    m_result = 0;
    m_scale = 1.0f;
    ClearContacts();
}
