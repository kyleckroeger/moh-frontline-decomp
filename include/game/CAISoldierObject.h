// CAISoldierObject: the AI-side state of a soldier (AISoldierObject.cpp; AIFilter.cpp builds it inside the soldier).
//
// From the original: the name, the functions and the virtual table. Inferred: the members and the empty operator delete
// (the destructor never frees the object).
#ifndef GAME_CAISOLDIEROBJECT_H
#define GAME_CAISOLDIEROBJECT_H

#include "game/CAIObject.h"
#include "game/CAIFilterObject.h"

class CAISoldierObject : public CAIObject {
public:
    CAISoldierObject(void*);
    virtual ~CAISoldierObject();
    virtual void Update(float);
    virtual void PreUpdate();
    static void* operator new(unsigned long, void*);
    static void operator delete(void*) {}
    void Init();
    void SetUpperLocation(CAIFilterRealPosition&);
    CAIObject* ChooseTarget(CAIObject*, float);
    void SetupTargetMatchList(aifilter_target_mode, aistatus_match*, int);
    void ResetTargetMatchList(aifilter_target_mode);

    CAIFilterRealPosition m_aimOffset;      // +0x738: copied from the soldier
    CAIFilterRealPosition m_upperLocation;  // +0x748
    CAIFilterRealPosition m_unknown758;
    float m_health;                         // +0x768
    float m_maxHealth;
    aifilter_target_mode m_targetMode;      // +0x770
    aistatus_match m_matches[4];            // what makes another object a target in that mode
    int m_matchCount;
    unsigned char unknown7a8[32];           // the size from AIFilter.cpp, which allocates 0x7c8 bytes
};

#endif
