// AISoldierObject.cpp: CAISoldierObject, the whole file, with the class's virtual table and RTTI record (slot order
// from __vt__16CAISoldierObject; the destructor is the key function). SetUpperLocation keeps a position at +1864;
// ChooseTarget keeps the current target (its distance halved when its call at virtual slot +24 is true and it is
// nearer than 10, less 2 as a bias) and looks through the given object list for a nearer enemy (by the two team
// bytes at +20), alive (+436), in line of sight (the range halved for the flag at +1840 and times 0.75 when
// crouching), then sets and returns the target or clears it. The team test, the virtual-table view and the inline
// position assignment are inferred. Then the target match lists: the soldier's list of up to a few (status, value,
// weight) matches used when choosing targets, copied from the caller or reset to built-in lists by the current
// target mode. The class, enum and structure names come from the mangled symbols; the member names and the match
// fields are inferred. Init and Update follow: Init runs the base initialisation, sets the reaction counter (15
// times the ratio of two members, rounded up), copies a few settings and resets the match list for mode 3; Update
// refreshes the target position when reacting, steps the current walk mode (spline, A* path, cover points,
// arbitrary point), applies obstacle avoidance and resets the counter. The constants are entries of the file's
// .sdata2 pool. Last come the destructor (its table pointer, then CAIObject's destructor; the object is never
// freed, as the class's operator delete does nothing), the constructor (CAIObject's constructor, its table pointer,
// a vector at +1880 cleared, the owner kept at +8, target mode 3 and the matching target list) and the placement
// operator new. The empty operator delete and the 0.0 constants are inferred.

#include "game/CAIStatus.h"

#include "game/CAIFilterRealPosition.h"


#include "game/CAISoldierObject.h"

void* CAISoldierObject::operator new(unsigned long, void* place) {
    return place;
}

CAISoldierObject::CAISoldierObject(void* owner) {
    m_unknown758.x = 0.0f;
    m_unknown758.y = 0.0f;
    m_unknown758.z = 0.0f;
    m_filter = (CAIFilterObject*)owner;
    m_targetMode = (aifilter_target_mode)3;
    ResetTargetMatchList((aifilter_target_mode)3);
}

CAISoldierObject::~CAISoldierObject() {
}

void CAISoldierObject::PreUpdate() {
}

void CAISoldierObject::Update(float) {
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

void CAISoldierObject::Init() {
    CAIObject::Init();
    m_status.m_values[0] = 15.0f * (m_health / m_maxHealth) + 0.999f;
    m_status.m_values[1] = m_unknown015;
    m_status.m_values[2] = m_parameters.m_unknown24;
    m_status.m_values[3] = 4;
    m_status.m_values[4] = 1;
    m_status.m_values[5] = m_team;
    m_status.m_values[8] = 0;
    m_status.m_values[13] = 0;
    m_targetMode = (aifilter_target_mode)3;
    ResetTargetMatchList((aifilter_target_mode)3);
}

void CAISoldierObject::ResetTargetMatchList(aifilter_target_mode) {
    switch (m_targetMode) {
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

void CAISoldierObject::SetupTargetMatchList(aifilter_target_mode, aistatus_match* matches, int count) {
    aistatus_match* match = m_matches;

    m_matchCount = count;
    for (int i = 0; i < count; i++, match++, matches++)
        *match = *matches;
}

inline bool IsEnemyTeam(int team, int other) {
    switch (team) {
    case 1:
        switch (other) {
        case 0:
        case 1:
            return false;
        case 2:
            return true;
        }
        break;
    case 2:
        switch (other) {
        case 0:
        case 2:
            return false;
        case 1:
            return true;
        }
        break;
    case 0:
        switch (other) {
        case 0:
            return false;
        case 1:
        case 2:
            return true;
        }
        break;
    }
    return false;
}

CAIObject* CAISoldierObject::ChooseTarget(CAIObject* list, float range) {
    float value;
    CAIObject* best = 0;
    float bestDistance = 0.0f;
    CAIObject* object = m_target;
    if (object) {
        best = object;
        value = GetDistanceXYZReal(object);
        if (object->IsPlayer() && value < 10.0f)
            value *= 0.5f;
        bestDistance = value - 2.0f;
    }
    for (object = list; object; object = object->m_next) {
        if (object == this || object == best)
            continue;
        if (!IsEnemyTeam(m_team, object->m_team))
            continue;
        if (object->m_status.m_values[0] <= 0)
            continue;
        value = range;
        if (object->m_inShadow)
            value *= 0.5f;
        if (object->IsCrouching())
            value *= 0.75f;
        if (!IsObjectInLineOfSight(object->m_position, value, object->IsCrouching()))
            continue;
        value = GetDistanceXYZReal(object);
        if (object->IsPlayer() && value < 10.0f)
            value *= 0.5f;
        if (!best || value < bestDistance) {
            best = object;
            bestDistance = value;
        }
    }
    if (best) {
        SetTarget(best);
        return best;
    }
    SetTarget(0);
    return 0;
}

void CAISoldierObject::SetUpperLocation(CAIFilterRealPosition& location) {
    // the copy written out (decision (k)): the header's inline operator= numbers its registers differently here
    float y;
    float z = location.z;
    y = location.y;
    float x = location.x;
    m_upperLocation.x = x;
    m_upperLocation.y = y;
    m_upperLocation.z = z;
}
