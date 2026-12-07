// A fragment of AIFilter.cpp (0x8005add4): CAIFilterTankObject's
// UpdateFromGameObject (the AI object's flag words kept and masked, then the
// tank's location and axes, the velocity since the previous location, the
// speed (SDK sqrtf) and the script record's value read back) and Update (the
// AI object's Update, the flag words copied to the game object, the AI
// object's +200 and +240 vectors given to the tank when it has a target and
// flag 2 of +432 (an inferred inline), and the global filter time stored).
// The file name is this project's; the original record is AIFilter.cpp. The
// classes and functions are named by the mangled symbols; the views, members
// and result types not given by the symbols are inferred. The tank filter
// class declares GetLookDirection (defined elsewhere) first, so its global
// virtual table is not emitted here.
extern "C" {
#include <math.h>
}

#include "game/CAIFilterObject.h"
struct aistatus_match;
class CAIFilterRealPosition;
class CAIFilterRealVector3;



#include "game/CVector3.h"


#include "game/BSGO_Tank.h"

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

void CAIFilterTankObject::UpdateFromGameObject() {
    {
        CAITankObject* ai = (CAITankObject*)m_aiObject;
        ai->m_previousFlags = ai->m_flags;
        ai->m_flags &= 3;
    }
    CAITankDoodad* game = ((CAITankDoodad*)m_gameObject);
    CAITankObject* ai = (CAITankObject*)m_aiObject;
    CVector3 rightward;
    CVector3 forward;
    CVector3 upward;
    CVector3 position;
    game->m_tank->GetPosition(position);
    ai->SetLocation((CAIFilterRealPosition&)position);
    game->m_tank->GetRightward(rightward);
    game->m_tank->GetForward(forward);
    game->m_tank->GetUpward(upward);
    ai->SetCoordinateAxisDirection((CAIFilterRealVector3&)rightward, (CAIFilterRealVector3&)forward, (CAIFilterRealVector3&)upward);
    ai->m_velocity[0] = ai->m_location[0] - ai->m_previousLocation[0];
    ai->m_velocity[1] = ai->m_location[1] - ai->m_previousLocation[1];
    ai->m_velocity[2] = ai->m_location[2] - ai->m_previousLocation[2];
    float z = ai->m_location[2];
    float y = ai->m_location[1];
    float x = ai->m_location[0];
    ai->m_previousLocation[0] = x;
    ai->m_previousLocation[1] = y;
    ai->m_previousLocation[2] = z;
    ai->m_speed = sqrtf(ai->m_velocity[0] * ai->m_velocity[0] + ai->m_velocity[1] * ai->m_velocity[1] + ai->m_velocity[2] * ai->m_velocity[2]);
    ai->m_unknown738 = static_cast<BSGO_Tank*>(m_user)->m_health;
}

void CAIFilterTankObject::Update(float time) {
    CAIObject* object = m_aiObject;
    object->Update(time);
    {
        CAITankDoodad* game = ((CAITankDoodad*)m_gameObject);
        CAITankObject* ai = (CAITankObject*)m_aiObject;
        game->m_flags = ai->m_flags;
        game->m_previousFlags = ai->m_previousFlags;
    }
    CAITankDoodad* game = ((CAITankDoodad*)m_gameObject);
    CAITankObject* ai = (CAITankObject*)m_aiObject;
    if (HasMoveGoal(ai)) {
        game->m_tank->m_aimTarget = ai->m_unknown0c8;
        game->m_tank->m_altAimTarget = ai->m_unknown0f0;
    }
    object->m_unknown00c = g_aigAIFilterGlobalObject.m_time;
}
