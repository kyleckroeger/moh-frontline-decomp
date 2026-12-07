// ESubjectEvent and the subscription callback type, shared by ISceneNode.h (ISubject::NotifyObservers,
// IObserver::SetSubject) and CPublisher.h.
//
// From the original's mangled names: PublishEvent__10CPublisherFR8ISubject13ESubjectEvent and the callback type
// `void (*)(IObserver&, ISubject**, ESubjectEvent)` (AddSubscription, SetSubject<8ISubject>). Enumerators not known;
// the units pass the values through casts (ruling 10).
#ifndef GAME_SUBJECTEVENT_H
#define GAME_SUBJECTEVENT_H

class ISubject;
class IObserver;

enum ESubjectEvent {};

typedef void (*SubjectCallback)(IObserver&, ISubject**, ESubjectEvent);

#endif
