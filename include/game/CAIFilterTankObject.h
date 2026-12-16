// CAIFilterTankObject: the AI filter of a tank (CTankObject keeps the storage, AITankDoodad.cpp creates it).
//
// From the original: the name, the functions and the table. The empty operator delete is inferred: no delete expression
// frees the object.
#ifndef GAME_CAIFILTERTANKOBJECT_H
#define GAME_CAIFILTERTANKOBJECT_H

#include "game/CAIFilterObject.h"

class CAIFilterTankObject : public CAIFilterObject {
public:
    CAIFilterTankObject();
    virtual ~CAIFilterTankObject();
    virtual void* ChooseTarget(float);
    virtual void SetTargetMode(aifilter_target_mode);
    virtual void ResetTargetMatchList(aifilter_target_mode);
    virtual void SetupTargetMatchList(aifilter_target_mode, aistatus_match*, int);
    virtual void GetLookDirection(CAIFilterRealVector3&, CAIFilterRealVector3&);
    void UpdateFromGameObject();
    void Update(float);
    void PreUpdate();
    void UpdateManualUpdateVars();
    void SetOneTimeVars();
    static void* operator new(unsigned long, void*);
    static void operator delete(void*) {}
};

#endif
