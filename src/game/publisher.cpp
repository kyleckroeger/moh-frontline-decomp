// CPublisher, the subject/observer switchboard, with the out-of-line functions of ISubject and IObserver.
//
// CPublisher keeps one subscription per observer slot in a hash map keyed by the subject. Init creates the
// publisher with room for the given count; AddSubscription and CancelSubscription insert and erase one
// subscription, RemoveObserver erases all of an observer's, and PublishEvent calls every subscription of a
// subject with the event; for event 3 (the subject is destroyed) each one called is also erased. A subject
// publishes event 2 when it is marked for destruction and 3 from its destructor; an observer's destructor
// removes its subscriptions. SetSubject points an observer's slot at a new subject, and
// SECB_NullifyPointerOnMarked is the callback that clears the slot when the subject is marked.
//
// The classes, functions and sm_pThePublisher are named by the symbols; members and the map's inline
// functions are inferred (game/CPublisher.h, game/DwiHashMap.h).
//
// This is the whole of publisher.cpp, from the last function to the first: the original was compiled with
// deferred inlining, which emits functions in reverse source order. The original keeps a file-local copy of
// SetSubject<ISubject> in front of its first user, where the compiler of that build put it; here an explicit
// weak instance stands at that place.
#include "game/CPublisher.h"
#include "game/ISceneNode.h"

CPublisher* CPublisher::sm_pThePublisher;

ISubject::~ISubject() {
    NotifyObservers((ESubjectEvent)3);
}

inline void ISubject::NotifyObservers(ESubjectEvent event) {
    CPublisher::PublishEvent(*this, event);
}

void ISubject::MarkForDestruction(int flag) {
    IDestructible::MarkForDestruction(flag);
    NotifyObservers((ESubjectEvent)2);
}

IObserver::~IObserver() {
    CPublisher::RemoveObserver(*this);
}

template <class T>
__declspec(weak) void IObserver::SetSubject(T** slot, T* subject, SubjectCallback callback) {
    if (subject == *slot)
        return;
    if (slot)
        CPublisher::CancelSubscription(*this, slot);
    *slot = subject;
    if (subject)
        CPublisher::AddSubscription(*this, slot, callback);
}

void SECB_NullifyPointerOnMarked(IObserver& observer, ISubject** slot, ESubjectEvent event) {
    if (event == 2)
        observer.SetSubject(slot, (ISubject*)0, 0);
}

template void IObserver::SetSubject<ISubject>(ISubject**, ISubject*, SubjectCallback);

void CPublisher::Init(int count) {
    sm_pThePublisher = new CPublisher(count);
}

void CPublisher::Reset() {
    sm_pThePublisher->m_map.clear();
}

void CPublisher::Shutdown() {
    delete sm_pThePublisher;
}

void CPublisher::RemoveObserver(IObserver& observer) {
    dwi::hash_map<ISubject*, SItem>::value_type* p = sm_pThePublisher->m_map.m_data;
    bool valid = (int)p->first != -1 && (int)p->first != -2;
    if (!valid) {
        while ((int)(++p)->first == -1)
            ;
    }
    while (p != sm_pThePublisher->m_map.m_data + sm_pThePublisher->m_map.m_size) {
        if (p->second.m_observer == &observer) {
            sm_pThePublisher->m_map.erase(p);
        } else {
            while ((int)(++p)->first == -1)
                ;
        }
    }
}

void CPublisher::AddSubscription(IObserver& observer, ISubject** slot, SubjectCallback callback) {
    sm_pThePublisher->m_map.insert(*slot, SItem(observer, slot, callback));
}

void CPublisher::CancelSubscription(IObserver& observer, ISubject** slot) {
    dwi::hash_map<ISubject*, SItem>::iterator it = sm_pThePublisher->m_map.find(*slot, SItem(observer, slot, 0));
    if (it != sm_pThePublisher->m_map.end())
        sm_pThePublisher->m_map.erase(it);
}

void CPublisher::PublishEvent(ISubject& subject, ESubjectEvent event) {
    if (sm_pThePublisher->m_map.m_count == 0)
        return;
    if (event == 3) {
        dwi::hash_map<ISubject*, SItem>::iterator it;
        while ((it = sm_pThePublisher->m_map.find(&subject)) != sm_pThePublisher->m_map.end()) {
            SItem& item = it->second;
            IObserver& observer = *item.m_observer;
            SubjectCallback callback = item.m_callback;
            if (&subject == *item.m_slot) {
                callback(observer, item.m_slot, event);
                sm_pThePublisher->m_map.erase(it);
            }
        }
    } else {
        // end() is the object of the comparison here: that order of the temporaries gives the original's registers
        dwi::hash_map<ISubject*, SItem>::iterator it = sm_pThePublisher->m_map.find(&subject);
        while (sm_pThePublisher->m_map.end().Differs(it)) {
            SItem& item = it->second;
            IObserver& observer = *item.m_observer;
            SubjectCallback callback = item.m_callback;
            ISubject** slot = item.m_slot;
            if (&subject == *slot)
                callback(observer, slot, event);
            it = sm_pThePublisher->m_map.find_next(it);
        }
    }
}
