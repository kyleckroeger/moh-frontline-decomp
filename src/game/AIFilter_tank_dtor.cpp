// A fragment of AIFilter.cpp (0x8005b068): CAIFilterTankObject's PreUpdate
// (UpdateFromGameObject, then the AI object's PreUpdate), its target-list
// forwards to its CAITankObject (SetTargetMode only stores the mode at
// +1856), ChooseTarget (the tank's choice from the global AI object list; the
// chosen object's owner record (+8) word at +12, or null), the empty
// UpdateManualUpdateVars, SetOneTimeVars (the script objects at +12/+16, then
// AI tuning values from the tank's script properties as for the soldier
// filter, with 7 for the soldier's 4 and a weapon type of 7; then
// UpdateFromGameObject) and its placement operator new; then the
// CAIFilterTankObject destructor (its virtual table pointer, the AI object at
// +8 deleted through its virtual destructor, then CAIFilterObject's table
// pointer). The filter has no delete call: it is constructed in place in its
// owner's memory (see AITankDoodad.cpp), so its operator delete is an inferred
// empty inline. The file name is this project's; the original record is
// AIFilter.cpp. The classes and functions are named by the mangled symbols;
// the views, members and result types not given by the symbols are inferred,
// and the constants are .sdata2 pool entries. CAIFilterObject's destructor is
// defined later in the same original file (AIFilter_caifilterobject_dtor.cpp)
// and inlined here; this fragment cannot hold it, so the view declares it
// inline. The tank filter class declares GetLookDirection (defined elsewhere)
// first, so its global virtual table is not emitted here.
extern "C" {
#include <math.h>
}

#include "game/CAIFilterObject.h"

// AIFilter.cpp's base destructor (placed by AIFilter_caifilterobject_dtor): the original's derived destructors in
// this file auto-inline it, so this fragment compiles it too, before its use (a file duplicate, as is the
// CAIFilterObject table its definition emits here; the compiled copies are stripped).
CAIFilterObject::~CAIFilterObject() {
}
struct aistatus_match;
class CAIFilterRealPosition;
class CAIFilterRealVector3;



#include "game/CVector3.h"

#include "game/BPDRecords.h"
#include "game/BSObject.h"
#include "game/TriggerObject_struct.h"

#include "game/CTankObject.h"

class CAIObject {
public:
    virtual ~CAIObject();
    virtual void PreUpdate();
    virtual void Update(float);

    static CAIObject* GetGlobalListStart();
    void SetLocation(CAIFilterRealPosition&);
    void SetCoordinateAxisDirection(CAIFilterRealVector3&, CAIFilterRealVector3&, CAIFilterRealVector3&);

    unsigned char unknown004[4];
    struct {
        unsigned char unknown00[12];
        void* result;
    }* m_owner;
    float m_unknown00c;
};

/* Inferred: the tank AI object's members by offset. */
class CAITankObject : public CAIObject {
public:
    void SetupTargetMatchList(aifilter_target_mode, aistatus_match*, int);
    void ResetTargetMatchList(aifilter_target_mode);
    CAIObject* ChooseTarget(CAIObject*, float);

    unsigned char m_unknown010[4];
    unsigned char m_unknown014;
    unsigned char m_unknown015;
    short m_unknown016;
    float m_location[4];
    float m_previousLocation[4];
    unsigned char unknown038[104];
    float m_speed;
    unsigned char unknown0a4[4];
    float m_velocity[3];
    unsigned char unknown0b4[16];
    CAIObject* m_target;
    CVector3 m_unknown0c8;
    unsigned char unknown0d8[24];
    CVector3 m_unknown0f0;
    unsigned char unknown100[168];
    unsigned int m_flags;
    unsigned int m_previousFlags;
    unsigned int m_unknown1b0;
    unsigned char unknown1b4[60];
    float m_unknown1f0;
    float m_unknown1f4;
    float m_unknown1f8;
    float m_unknown1fc;
    unsigned char unknown200[4];
    float m_unknown204;
    float m_unknown208;
    unsigned char unknown20c[4];
    float m_unknown210;
    int m_unknown214;
    unsigned char unknown218[1296];
    int m_weaponType;
    unsigned char unknown72c[12];
    float m_unknown738;
    float m_unknown73c;
    aifilter_target_mode m_targetMode;
};

#include "game/CAIFilterGlobal.h"





class CAIFilterTankObject : public CAIFilterObject {
public:
    virtual void GetLookDirection(CAIFilterRealVector3&, CAIFilterRealVector3&);
    virtual void* ChooseTarget(float); /* result type inferred */
    virtual ~CAIFilterTankObject();
    void UpdateFromGameObject();
    void Update(float);
    void PreUpdate();
    void SetupTargetMatchList(aifilter_target_mode, aistatus_match*, int);
    void ResetTargetMatchList(aifilter_target_mode);
    void SetTargetMode(aifilter_target_mode);
    void UpdateManualUpdateVars();
    void SetOneTimeVars();
    static void* operator new(unsigned long, void*);

    static void operator delete(void*) {}

};

/* Inferred: whether the target's move goal applies (a target and flag 2). */
inline bool HasMoveGoal(CAITankObject* ai) {
    if (ai->m_target && (ai->m_unknown1b0 & 2) == 2)
        return true;
    return false;
}

void CAIFilterTankObject::PreUpdate() {
    UpdateFromGameObject();
    m_aiObject->PreUpdate();
}

void CAIFilterTankObject::SetupTargetMatchList(aifilter_target_mode mode, aistatus_match* list, int count) {
    ((CAITankObject*)m_aiObject)->SetupTargetMatchList(mode, list, count);
}

void CAIFilterTankObject::ResetTargetMatchList(aifilter_target_mode mode) {
    ((CAITankObject*)m_aiObject)->ResetTargetMatchList(mode);
}

void CAIFilterTankObject::SetTargetMode(aifilter_target_mode mode) {
    ((CAITankObject*)m_aiObject)->m_targetMode = mode;
}

void* CAIFilterTankObject::ChooseTarget(float time) {
    CAITankObject* tank = (CAITankObject*)m_aiObject;
    CAIObject* target = tank->ChooseTarget(CAIObject::GetGlobalListStart(), time);
    return target ? target->m_owner->result : 0;
}

void CAIFilterTankObject::UpdateManualUpdateVars() {
}

void CAIFilterTankObject::SetOneTimeVars() {
    CAITankDoodad* doodad = ((CAITankDoodad*)m_gameObject);
    CAITankObject* ai = (CAITankObject*)m_aiObject;
    m_script = doodad->GetSceneNode()->GetScriptObject();
    m_user = m_script->basic;
    MOH_tank_Struct* props = (MOH_tank_Struct*)doodad->m_tank->GetScriptObject()->triggerObject->core;
    if (props->searchScale == 0)
        ai->m_unknown1f0 = 0.1f;
    else
        ai->m_unknown1f0 = 0.1f * props->searchScale;
    switch (props->field75) {
    case 0:
        ai->m_unknown1f8 = 0.5f;
        break;
    case 1:
        ai->m_unknown1f8 = 1.0f;
        break;
    case 2:
        ai->m_unknown1f8 = 2.0f;
        break;
    }
    switch (props->field73) {
    case 0:
        ai->m_unknown1f4 = 0.05235988f;
        ai->m_unknown1fc = 1.25f;
        break;
    case 1:
        ai->m_unknown1f4 = 0.034906585f;
        ai->m_unknown1fc = 0.75f;
        break;
    case 2:
        ai->m_unknown1f4 = 0.017453292f;
        ai->m_unknown1fc = 0.333f;
        break;
    }
    ai->m_unknown204 = 0.0625f * props->field7e;
    ai->m_unknown208 = 0.0625f * props->field80;
    ai->m_unknown210 = 0.0625f * props->field82;
    ai->m_unknown214 = props->field72;
    ai->m_unknown014 = props->core.state.team;
    ai->m_unknown015 = 7;
    ai->m_unknown016 = props->core.field38;
    ai->m_unknown73c = props->health;
    ai->m_unknown738 = ai->m_unknown73c;
    ai->m_weaponType = 7;
    UpdateFromGameObject();
}

void* CAIFilterTankObject::operator new(unsigned long, void* place) {
    return place;
}

CAIFilterTankObject::~CAIFilterTankObject() {
    delete m_aiObject;
}
