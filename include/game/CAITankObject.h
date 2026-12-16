// CAITankObject: the AI-side state of a tank (AITankObject.cpp; AIFilter.cpp builds it inside the tank).
//
// From the original: the name, the functions and the virtual table. Inferred: the members and the empty operator delete
// (the destructor never frees the object).
#ifndef GAME_CAITANKOBJECT_H
#define GAME_CAITANKOBJECT_H

#include "game/CAIObject.h"
#include "game/CAIFilterObject.h"

class CAITankObject : public CAIObject {
public:
    CAITankObject(void*);
    virtual ~CAITankObject();
    virtual void Update(float);
    virtual void PreUpdate();
    static void* operator new(unsigned long, void*);
    static void operator delete(void*) {}
    void Init();
    CAIObject* ChooseTarget(CAIObject*, float);
    void SetupTargetMatchList(aifilter_target_mode, aistatus_match*, int);
    void ResetTargetMatchList(aifilter_target_mode);

    float m_health;                         // +0x738
    float m_maxHealth;
    aifilter_target_mode m_targetMode;      // +0x740
    aistatus_match m_matches[4];            // what makes another object a target in that mode
    int m_matchCount;
    CAIFilterRealPosition m_positions[3];
};

#endif
