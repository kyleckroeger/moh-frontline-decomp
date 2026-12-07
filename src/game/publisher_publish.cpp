// A fragment of publisher.cpp (0x800d7718): CPublisher::PublishEvent calls
// every subscription of the subject (the hash map's buckets keyed by the
// subject, found with find and then find_next from the last hit); for event 3
// each matching subscription is called and erased and the search starts over.
// It is followed by the weak instance of
// dwi::hash_map<ISubject*, CPublisher::SItem>::erase (PublishEvent is its
// first user; CW instantiates the header's template at the end of the unit),
// which closes the hole left by the erased bucket by pulling forward entries
// of the same home bucket (open addressing with linear probing), then
// re-inserts every entry of the rest of the cluster. CPublisher, its SItem,
// ISubject, IObserver and the dwi::hash_map template and its iterator are
// named by the mangled symbols (hash_map<ISubject*, CPublisher::SItem>); they
// come from game/CPublisher.h and game/DwiHashMap.h (the file's prime table is
// publisher_reset's, pooled here), and the map's members, the
// iterator's members and SItem's constructor are inline (the names of find,
// find_next, Hash, Next, insert, IsValid and Differs are inferred).
// PublishEvent's second loop tests its end as 'end().Differs(it)' (end() as
// the object, the compare still reads the iterator first): the original
// colours that iterator after the subject and the event, which this order of
// the inline temporaries gives ('it != end()' colours the iterator first).
// The rest of the file is not part of this unit.
#include "game/CPublisher.h"

CPublisher* CPublisher::sm_pThePublisher;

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
