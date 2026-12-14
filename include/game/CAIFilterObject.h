// CAIFilterObject: the AI filter a game object drives its AI object through, shared by every file
// that uses it (PortReadiness step 3.3).
//
// From the original: __vt__15CAIFilterObject (0x80183800): the destructor, ChooseTarget,
// SetTargetMode, ResetTargetMatchList, SetupTargetMatchList, SetMoveTarget, GetLookDirection.
// SetMoveTarget and GetLookDirection are weak empty copies (0x8004a0d8, 0x80048560), so they are
// inline here; every other member is out of line in AIFilter.cpp (0x8005a4d0..0x8005c9c8).
// LinkGameObject stores its argument at +4; GetTargetScript reads the AI object at +8; the destructor
// stores only the table pointer. The derived filters (soldier, tank, player) start their own storage
// at +0x14.
//
// Inferred, not in any mangled name: the result types (ChooseTarget returns 0 in a register:
// void* as AIFilter_soldier_ctor.cpp has it; ShouldILeaveMMG and ChooseMMGPoint as
// AIFilter_queries.cpp defines them), and the data members: +4 the game object (void*, as
// LinkGameObject takes it), +8 the AI object, +0xc the script object (BSObject* in 5 of the 10 views
// that read it through a CAIFilterObject*) and +0x10 the script user (AIObject_visionseek.cpp). The
// derived filters' views pad their base to +0x14, so both are taken as the base's.
#ifndef GAME_CAIFILTEROBJECT_H
#define GAME_CAIFILTEROBJECT_H

class CAIObject;
class CAIFilterRealPosition;
class CAIFilterRealVector3;
class ISceneNode;
struct BSObject;
struct aistatus_match;
class BSGO_Basic;

enum aifilter_target_mode {};

class CAIFilterObject {
public:
    virtual ~CAIFilterObject();
    virtual void* ChooseTarget(float);
    virtual void SetTargetMode(aifilter_target_mode);
    virtual void ResetTargetMatchList(aifilter_target_mode);
    virtual void SetupTargetMatchList(aifilter_target_mode, aistatus_match*, int);
    virtual void SetMoveTarget(const CAIFilterRealPosition&) {}
    virtual void GetLookDirection(CAIFilterRealVector3&, CAIFilterRealVector3&) {}

    void LinkGameObject(void*);
    void* GetTargetScript() const;
    bool ShouldILeaveMMG(BSObject*);
    void* ChooseMMGPoint();
    void GetTargetGuessPosition(CAIFilterRealPosition&);
    bool FindRunAwayPoint(const ISceneNode*, float, CAIFilterRealPosition*);

    void* m_gameObject;
    CAIObject* m_aiObject;
    BSObject* m_script;
    BSGO_Basic* m_user;
};

#endif
