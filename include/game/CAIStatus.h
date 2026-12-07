// CAIStatus: an AI object's status values, matched against a script's status lists (CAIObject's m_status);
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the names of the class, its functions and statics (mangled names). Inferred: the size (56 bytes,
// the gap it fills in CAIObject), the value array, GetVarValue's result type (AIStatus.cpp).
#ifndef GAME_CAISTATUS_H
#define GAME_CAISTATUS_H

#ifndef GAME_AISTATUS_VAR
#define GAME_AISTATUS_VAR
enum aistatus_var {};
#endif

// One status test of a match list (MatchStatusList): the variable, the value and how they compare.
struct aistatus_match {
    aistatus_var var;
    int value;
    int comparison;
};
class CAIObject;

class CAIStatus {
public:
    CAIStatus();
    ~CAIStatus();
    bool MatchStatusList(aistatus_match*, int);
    int GetVarValue(aistatus_var) const;

    int m_values[14];

    static CAIObject* s_paioAttacker;
    static CAIObject* s_paioTarget;
};

#endif
