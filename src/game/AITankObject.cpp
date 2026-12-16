// AITankObject.cpp: CAITankObject, the whole file, with the class's virtual
// table and RTTI record (slot order from __vt__13CAITankObject; the
// destructor is the key function). Choosing a target (the
// first AI object in the list that is not this tank and is on another team,
// or none), copying the target match list (without its count) and resetting
// it to the built-in list for the current target mode, warning for the two
// special modes. CAITankObject, CAIObject,
// aifilter_target_mode and aistatus_match are named by the mangled symbols;
// the members are inferred from offsets. Init and Update follow, then the
// placement operator new, the destructor (its table pointer, then CAIObject's
// destructor; never freed, as the class's operator delete does nothing) and
// the constructor (CAIObject's constructor, its table pointer, three
// positions at +1912 built through their constructor, the owner kept at +8,
// target mode 3), then the weak, empty CAIFilterRealPosition constructor
// emitted after it. The empty operator delete is inferred.
// The file is compiled with deferred inlining, so its functions are written
// here in reverse of their order in the original.

#include "game/CAIStatus.h"

void DebugMsg(const char*, ...);

#include "game/CAIFilterRealPosition.h"

#include "game/CAITankObject.h"

CAITankObject::CAITankObject(void* owner) {
    m_filter = (CAIFilterObject*)owner;
    m_targetMode = (aifilter_target_mode)3;
}

CAITankObject::~CAITankObject() {
}

void* CAITankObject::operator new(unsigned long, void* place) {
    return place;
}

void CAITankObject::PreUpdate() {
}

void CAITankObject::Update(float) {
    if (UpdateReactionTime() && m_target)
        UpdateTargetPosition();
    switch (m_parameters.m_moveMode) {
    case 1:
        WalkNextSplinePathPoint();
        break;
    case 2:
        WalkAStarPath();
        break;
    case 3:
        WalkToCoverPointDirect();
        break;
    case 4:
        WalkToCoverPointIndirect();
        break;
    case 9:
        WalkToCoverPoint();
        break;
    case 5:
        CheckCoverpointUsefulness();
        break;
    case 8:
        WalkToArbitraryPoint();
        break;
    }
    if (m_avoidObstacles)
        ProcessObstacleAvoidance();
    m_status.m_values[0] = 15.0f * (m_health / m_maxHealth) + 0.999f;
    m_status.m_values[3] = 4;
    m_status.m_values[4] = 1;
}

void CAITankObject::Init() {
    CAIObject::Init();
    m_status.m_values[0] = 15.0f * (m_health / m_maxHealth) + 0.999f;
    m_status.m_values[1] = m_unknown015;
    m_status.m_values[2] = m_parameters.m_unknown24;
    m_status.m_values[3] = 4;
    m_status.m_values[4] = 1;
    m_status.m_values[5] = m_team;
    m_status.m_values[8] = 0;
    m_targetMode = (aifilter_target_mode)3;
}

void CAITankObject::ResetTargetMatchList(aifilter_target_mode) {
    switch (m_targetMode) {
    case 0:
    case 1:
        DebugMsg("WARNING: ResetTargetMatchList called on special target mode.  This is okay for now, but not if multiple mode override is implemented");
        break;
    case 2:
        m_matches[0].var = (aistatus_var)0;
        m_matches[0].value = 9;
        m_matches[0].comparison = 3;
        m_matches[1].var = (aistatus_var)3;
        m_matches[1].value = 5;
        m_matches[1].comparison = 3;
        m_matches[2].var = (aistatus_var)1;
        m_matches[2].value = 5;
        m_matches[2].comparison = 3;
        m_matches[3].var = (aistatus_var)2;
        m_matches[3].value = 5;
        m_matches[3].comparison = 3;
        m_matchCount = 4;
        break;
    case 3:
        m_matches[0].var = (aistatus_var)0;
        m_matches[0].value = 9;
        m_matches[0].comparison = 3;
        m_matches[1].var = (aistatus_var)3;
        m_matches[1].value = 5;
        m_matches[1].comparison = 3;
        m_matches[2].var = (aistatus_var)1;
        m_matches[2].value = 5;
        m_matches[2].comparison = 3;
        m_matches[3].var = (aistatus_var)2;
        m_matches[3].value = 5;
        m_matches[3].comparison = 3;
        m_matchCount = 4;
        break;
    case 4:
        m_matches[0].var = (aistatus_var)0;
        m_matches[0].value = 4;
        m_matches[0].comparison = 2;
        m_matches[1].var = (aistatus_var)1;
        m_matches[1].value = 5;
        m_matches[1].comparison = 2;
        m_matchCount = 2;
        break;
    case 5:
        m_matches[0].var = (aistatus_var)4;
        m_matches[0].value = 5;
        m_matches[0].comparison = 3;
        m_matches[1].var = (aistatus_var)4;
        m_matches[1].value = 11;
        m_matches[1].comparison = 2;
        m_matches[2].var = (aistatus_var)3;
        m_matches[2].value = 4;
        m_matches[2].comparison = 3;
        m_matches[3].var = (aistatus_var)1;
        m_matches[3].value = 4;
        m_matches[3].comparison = 3;
        m_matchCount = 4;
        break;
    case 6:
        m_matches[0].var = (aistatus_var)0;
        m_matches[0].value = 4;
        m_matches[0].comparison = 2;
        m_matches[1].var = (aistatus_var)1;
        m_matches[1].value = 5;
        m_matches[1].comparison = 2;
        m_matchCount = 2;
        break;
    }
}

void CAITankObject::SetupTargetMatchList(aifilter_target_mode, aistatus_match* matches, int count) {
    aistatus_match* match = m_matches;

    for (int i = 0; i < count; i++, match++, matches++)
        *match = *matches;
}

CAIObject* CAITankObject::ChooseTarget(CAIObject* candidates, float) {
    for (CAIObject* candidate = candidates; candidate; candidate = candidate->m_next) {
        if (candidate != this && candidate->m_team != m_team) {
            SetTarget(candidate);
            return candidate;
        }
    }
    SetTarget(0);
    return 0;
}
