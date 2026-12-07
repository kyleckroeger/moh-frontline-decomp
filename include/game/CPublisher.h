// CPublisher: the subject/observer switchboard (observers subscribe to a subject's slot with a callback; PublishEvent
// calls each subscriber of a subject); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the functions and their parameter types (mangled names: the callback's type
// `void (*)(IObserver&, ISubject**, ESubjectEvent)`), the nested SItem and the map
// (erase__Q23dwi41hash_map<P8ISubject,Q210CPublisher5SItem>), sm_pThePublisher. Inferred: SItem's members and
// operator==, the inline constructor, the member name (publisher*.cpp, which define the functions).
#ifndef GAME_CPUBLISHER_H
#define GAME_CPUBLISHER_H

#include "game/DwiHashMap.h"

class ISubject;
class IObserver;
// A subject event (PublishEvent__10CPublisherFR8ISubject13ESubjectEvent); enumerators not known.
enum ESubjectEvent {};

typedef void (*SubjectCallback)(IObserver&, ISubject**, ESubjectEvent);

class CPublisher {
public:
    struct SItem {
        SItem() {}      // view-only (no symbol): the map's erase default-constructs its value (inferred from publisher_publish)
        SItem(IObserver& observer, ISubject** slot, SubjectCallback callback)
            : m_observer(&observer), m_slot(slot), m_callback(callback) {}
        bool operator==(const SItem& other) const {
            return m_observer == other.m_observer && m_slot == other.m_slot;
        }
        IObserver* m_observer;
        ISubject** m_slot;
        SubjectCallback m_callback;
    };

    CPublisher(int count) : m_map(count) {}

    static void PublishEvent(ISubject&, ESubjectEvent);
    static void CancelSubscription(IObserver&, ISubject**);
    static void AddSubscription(IObserver&, ISubject**, SubjectCallback);
    static void RemoveObserver(IObserver&);
    static void Init(int);
    static void Shutdown();
    static void Reset();

    dwi::hash_map<ISubject*, SItem> m_map;

    static CPublisher* sm_pThePublisher;
};

#endif
