// A fragment of publisher.cpp (0x800d7bb0): CPublisher::CancelSubscription
// finds the observer's subscription to the subject in the slot (same key,
// observer and slot) and erases it; AddSubscription inserts a subscription
// keyed by the slot's subject at the first free bucket from the key's hash
// (wrapping at the end); RemoveObserver erases every subscription of the
// observer. CPublisher::Shutdown deletes the
// publisher (the hash map's destructor frees the table, whose allocation
// starts one entry before the first bucket, and clears the members) and
// CPublisher::Reset empties the map (every bucket key set to -1, the sentinel
// keys before the first and after the last bucket set to -2, the count
// cleared). CPublisher::Init creates the publisher (its map sized to the first
// prime above the count from the header's prime list, allocated with a spare
// entry on each side, then cleared). CPublisher, its SItem, ISubject,
// IObserver and the dwi::hash_map template and its iterator are named by the
// mangled symbols (hash_map<ISubject*, CPublisher::SItem>); the members are
// inferred views, and the map's constructor, destructor, clear, find, insert,
// begin and end, the iterator's members, SItem's constructor and comparison
// (observer and slot) and NextPrime are inline (the names of NextPrime, find,
// insert and IsValid are inferred). The map's erase is the weak instance
// before this fragment, called here (its compiled copy, from the header, is a
// weak duplicate). The compiler also emits an unreferenced
// weak copy of the map's destructor, which the original does not contain; it
// is discarded. The rest of the file is not part of this unit.
#include "game/CPublisher.h"

void CPublisher::CancelSubscription(IObserver& observer, ISubject** slot) {
    dwi::hash_map<ISubject*, SItem>::iterator it = sm_pThePublisher->m_map.find(*slot, SItem(observer, slot, 0));
    if (it != sm_pThePublisher->m_map.end())
        sm_pThePublisher->m_map.erase(it);
}

void CPublisher::AddSubscription(IObserver& observer, ISubject** slot, SubjectCallback callback) {
    sm_pThePublisher->m_map.insert(*slot, SItem(observer, slot, callback));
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

void CPublisher::Shutdown() {
    delete sm_pThePublisher;
}

void CPublisher::Reset() {
    sm_pThePublisher->m_map.clear();
}

void CPublisher::Init(int count) {
    sm_pThePublisher = new CPublisher(count);
}
