// CAIFilterSoldierObject: the soldier's AI filter (CAIFilterObject subclass), shared by every file that uses
// it (PortReadiness step 3.3).
//
// From the original: __vt__22CAIFilterSoldierObject (0x801837dc): the destructor, ChooseTarget, SetTargetMode,
// ResetTargetMatchList, SetupTargetMatchList, SetMoveTarget and GetLookDirection overridden. SetMoveTarget and
// GetLookDirection are weak (0x8005dc64, 0x8005dc8c) but need CAnimObject/CSoldierObject complete, so they are
// declared only here: their weak copies are placed by their own fragment (AIFilter_soldier_movetarget.cpp), as
// CSoldierObject.h does for SetMood. Every other member is out of line in AIFilter.cpp (0x8005b494..0x8005be1c).
// Member functions and parameter types from the mangled names.
//
// Inferred, not in any mangled name: the result types (ChooseTarget as CAIFilterObject.h has it), the empty
// inline operator delete (the filter is constructed in place in its owner, CSoldierObject +0x44b0, and never
// deleted through it: AIFilter_soldier_dtor.cpp). It adds no data: CAISoldierDoodad::Init's placement new passes
// sizeof 0x14 (CAIFilterObject's size; AIFilter_soldier_ctor.cpp's 0x7d8-byte storage view was not the class's).
#ifndef GAME_CAIFILTERSOLDIEROBJECT_H
#define GAME_CAIFILTERSOLDIEROBJECT_H

#include "game/CAIFilterObject.h"

class CAIFilterSoldierObject : public CAIFilterObject {
public:
    CAIFilterSoldierObject();
    virtual ~CAIFilterSoldierObject();
    virtual void* ChooseTarget(float);
    virtual void SetTargetMode(aifilter_target_mode);
    virtual void ResetTargetMatchList(aifilter_target_mode);
    virtual void SetupTargetMatchList(aifilter_target_mode, aistatus_match*, int);
    virtual void SetMoveTarget(const CAIFilterRealPosition&);
    virtual void GetLookDirection(CAIFilterRealVector3&, CAIFilterRealVector3&);
    void UpdateToGameObject(float);
    void UpdateFromGameObject();
    void Update(float);
    void PreUpdate();
    void UpdateManualUpdateVars();
    void SetOneTimeVars();
    static void* operator new(unsigned long, void*);
    static void operator delete(void*) {}
};

#endif
