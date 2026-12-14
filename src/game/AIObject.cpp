// AIObject.cpp: CAIObject, the state of one AI character: its target, aim, senses
// and walks. All but the constructor and destructors (AIObject_ctor.cpp).
// Targets: SetTarget and SetNonAITarget keep a count of the attackers on the target.
// CalculateTargetPosition and UpdateTargetPosition run three second-order tracking
// filters (position, velocity, random offset) that give the aim point, raised by aim
// mode and lowered for a crouching target. TestGrenadeShot rates a grenade throw.
// Senses: the line-of-sight and field-of-view functions test the distance, the angle
// and two vision lines to standing or crouching heights; their list modes walk the
// global object list for an object that matches a status list. The ComputeStatus
// functions give CAIStatus its computed variables, each 0 to 15.
// Walks: to an arbitrary point, along a spline path, to a cover point, and along an A*
// path over the level's path nodes, with obstacle avoidance engaged near the end.
// ChooseMMGPoint picks a free mounted gun; PropagateSoundToAllObjects sends a sound
// event to every object of a list that is near enough to hear it.
//
// Compiled with deferred inlining and RTTI on, so the image holds the functions in
// the reverse of this order. The classes, functions and globals are named by the
// symbols. Inferred: the members (named by offset where the use is unknown), the
// views and the inline helpers.
// Header-defined hash-table primes; every unit that includes the header carries a copy.
#include "game/DwiHashMap.h"

extern "C" {
#include <math.h>
int printf(const char*, ...);
void* memcpy(void*, const void*, unsigned long);
}

struct BSObject;
struct BS_STRUCT_Vector_struct;
struct _PropBSPLeaf;
class CAIObject;
enum EMovePointType {};
enum ECollisionTestDirection {};
enum ETimerReplaceMethod {};

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CAIFilterRealVector3.h"
#include "game/CAIFilterObject.h"
#include "game/CAIFilterGlobal.h"
#include "game/CAIStatus.h"
#include "game/CAISplinePathTraversal.h"
#include "game/CSearchNode.h"
#include "game/CPathNode.h"
#include "game/ISceneNode.h"
#include "game/_ProximityData.h"
#include "game/BSGO_Basic.h"
#include "game/BSObject.h"
#include "game/BPDRecords.h"
#include "game/TriggerObject_struct.h"

bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void* BSEventGetEventMemoryBlock(unsigned int);
void BSRegisterTimerEvent(int, unsigned short, BSObject*, void*, ETimerReplaceMethod);
void DebugMsg(const char*, ...);
float MathFunAtan2F(float, float);
float MathFunRandomReal(float, float);
float MathFunRandomRealSigned(float, float);
long long MathFunRandomI64(long long, long long);
long long MathFunGetRandomPercent();
bool MathFunTestPercent(long long, long long);
bool MathFunCloseToZero(float, float);

// The number of AI objects, and the head of their list.
int g_iAIObjectCount;
static CAIObject* g_paioAIObjectListStart;

// inferred inline getter (the tests read like an inlined bool return)
static inline bool IsOpen(const CSearchNode* node) {
    return node->m_open;
}

/* the cover point's object, oriented by the quaternion at +28 */
struct CoverPointObjectView {
    unsigned char unknown00[28];
    CQuaternion orientation;
};

class CCoverPoint {
public:
    void FlagAsUnoccupied(COVERPOINT_TYPE);
    bool FlagAsOccupied(COVERPOINT_TYPE);
    COVERPOINT_TYPE GetAvailablePeekPosition() const;
    void GetModifiedPosition(CAIFilterRealVector3&, COVERPOINT_TYPE) const;
    CAIFilterRealVector3 GetPeekLocation();
    bool ProvidesCover(const CAIFilterRealPosition&, const CAIFilterRealPosition*, const CAIObject*) const;

    unsigned char unknown00[4];
    CoverPointObjectView* m_object;
};

class CObstacleAvoidance {
public:
    CObstacleAvoidance();
    ~CObstacleAvoidance();
    void RunEnvironmentCollisionChecks();
    void DetermineNewObjectivePosition(CAIFilterRealPosition&);
    void PrepareForAvoidance(CAIFilterRealPosition&);

    unsigned char unknown000[872];
    CAIFilterRealPosition m_unknown368;
    unsigned char unknown378[16];
};

/* inferred: a sound the AI hears (PropagateSoundToAllObjects) and the event block it becomes */
class CAIFilterSoundInfo {
public:
    unsigned char unknown00[4];
    CAIFilterObject* m_source;
    float x;
    float y;
    float z;
    unsigned char unknown14[4];
    unsigned short m_sound;
    unsigned char unknown1a[2];
    int m_type;
    unsigned char unknown20[4];
    float m_volume;
    unsigned char m_status;
    unsigned char unknown29[3];
    int m_value2c;
};

struct SoundEventView {
    float x;
    float y;
    float z;
    int type;
    float volume;
    int notSound51;
    int value;
    int status;
};

// Inferred: the scene object a script object refers to, with its position.
struct BSPositionView {
    unsigned char unknown00[16];
    CAIFilterRealPosition position;
};

struct BSUserView {
    unsigned char unknown00[4];
    BSPositionView* node;
};

/* inferred: the AI tuning parameters and walk state at +496, with their defaults */
class CAIObjectParameters {
public:
    CAIObjectParameters()
        : m_unknown00(0.4f), m_unknown04(0.08726646f), m_trackPeriod(2.0f), m_trackSpread(2.0f), m_unknown14(20.0f),
          m_sightDistance(30.0f), m_hearing(20.0f), m_moveMode(0), m_nextCheck(0.0f), m_state(0) {}
    ~CAIObjectParameters();

    float m_unknown00;
    float m_unknown04;
    float m_trackPeriod;
    float m_trackSpread;
    unsigned char unknown10[4];
    float m_unknown14;
    float m_sightDistance;
    unsigned char unknown1c[4];
    float m_hearing;
    unsigned char unknown24[4];
    int m_moveMode;
    float m_nextCheck;
    float m_distanceSquared;
    bool m_closing;
    bool m_retried;
    unsigned char unknown36[2];
    unsigned long m_state;
    unsigned char unknown3c[4];
};

/* inferred: a vector whose default constructor clears it */
class CAIObjectVectorView {
public:
    CAIObjectVectorView() : x(0.0f), y(0.0f), z(0.0f) {}

    float x;
    float y;
    float z;
};

/* inferred: the tracking filter's vector, four floats copied as two doublewords. CAIFilterRealVector3's
   default constructor changes UpdateTargetPosition's code, so the filter has its own plain struct. */
struct CAIFilterTrackVectorPair {
    double d[2];
};
struct CAIFilterTrackVector {
    CAIFilterTrackVector& operator=(const CAIFilterTrackVector& o) {
        *(CAIFilterTrackVectorPair*)this = *(const CAIFilterTrackVectorPair*)&o;
        return *this;
    }
    void operator*=(float s) {
        x *= s;
        y *= s;
        z *= s;
    }
    void operator+=(const CAIFilterTrackVector& v) {
        x += v.x;
        y += v.y;
        z += v.z;
    }

    float x;
    float y;
    float z;
    float w;
} __attribute__((aligned(8)));

/* inferred: a second-order tracking filter (value, rate, two coefficients) */
struct CAIFilterTrackView {
    void Setup(float a, float b, const CAIFilterRealVector3& value, const CAIFilterRealVector3& rate) {
        m_a = a;
        m_b = b;
        m_value = *(const CAIFilterTrackVector*)&value;
        m_rate = *(const CAIFilterTrackVector*)&rate;
    }
    void Update(const CAIFilterTrackVector& target, const CAIFilterTrackVector& targetRate, float dt) {
        float t = dt;
        float step = 0.008333334f;
        if (t > 0.10000001f)
            t = 0.10000001f;
        for (; t; t -= step) {
            if (step > t)
                step = t;
            float bx, ax, bz, cz, cx, by, az, ay, cy, kb, ka;
            const CAIFilterTrackVector& rate = m_rate;
            ka = m_a;
            kb = m_b;
            ax = target.x - m_value.x;
            ax *= ka;
            bx = targetRate.x - rate.x;
            bx *= kb;
            ay = target.y - m_value.y;
            ay *= ka;
            az = target.z - m_value.z;
            by = targetRate.y - rate.y;
            by *= kb;
            az *= ka;
            bz = targetRate.z - rate.z;
            bz *= kb;
            CAIFilterTrackVector old;
            old = m_rate;
            cx = ax + bx;
            cy = ay + by;
            cz = az + bz;
            cx *= step;
            cy *= step;
            cz *= step;
            m_rate.x += cx;
            m_rate.y += cy;
            m_rate.z += cz;
            old += m_rate;
            old *= 0.5f * step;
            m_value += old;
        }
    }
    void Update2(const CAIFilterTrackVector& target, const CAIFilterTrackVector& targetRate, float dt) {
        float t = dt;
        float step = 0.008333334f;
        if (t > 0.10000001f)
            t = 0.10000001f;
        for (; t; t -= step) {
            if (step > t)
                step = t;
            float bx, ax, bz, kb, cx, by, az, cz, cy, ay, ka;
            const CAIFilterTrackVector& rate = m_rate;
            ka = m_a;
            kb = m_b;
            ax = target.x - m_value.x;
            ax *= ka;
            bx = targetRate.x - rate.x;
            bx *= kb;
            ay = target.y - m_value.y;
            ay *= ka;
            az = target.z - m_value.z;
            by = targetRate.y - rate.y;
            by *= kb;
            az *= ka;
            bz = targetRate.z - rate.z;
            bz *= kb;
            CAIFilterTrackVector old;
            old = m_rate;
            cx = ax + bx;
            cy = ay + by;
            cz = az + bz;
            cx *= step;
            cy *= step;
            cz *= step;
            m_rate.x += cx;
            m_rate.y += cy;
            m_rate.z += cz;
            old += m_rate;
            old *= 0.5f * step;
            m_value += old;
        }
    }

    CAIFilterTrackVector m_value;
    CAIFilterTrackVector m_rate;
    float m_a;
    float m_b;
};

/* inferred: a position set from three components (a path node's position) */
inline void Copy(CAIFilterRealPosition& d, float x, float y, float z) {
    d.x = x;
    d.y = y;
    d.z = z;
}

static inline CAIObject* GetListStart() { return g_paioAIObjectListStart; }

class CAIObject {
public:
    CAIObject();
    virtual ~CAIObject();
    virtual void PreUpdate();
    virtual void Update(float);
    virtual bool IsCrouching() const; /* result type not known */
    virtual bool IsPlayer() const; /* result type not known */

    void Init();
    void ResetGlobalList();
    CAIObject* GetGlobalListStart();
    void RemoveFromGlobalList();
    void RemovePointersTo(CAIObject*);
    bool UpdateReactionTime();
    CAIObject* SetTarget(CAIObject*);
    void SetNonAITarget(BSObject*);
    void CalculateTargetPosition();
    void UpdateTargetPosition();
    float TestGrenadeShot(float);
    void SetLocation(CAIFilterRealPosition&);
    void SetLocation(float, float, float);
    float PerformCollisionTest(ECollisionTestDirection, float);
    void GetCoordinateAxisDirection(CAIFilterRealVector3*, CAIFilterRealVector3*, CAIFilterRealVector3*);
    void SetCoordinateAxisDirection(CAIFilterRealVector3&, CAIFilterRealVector3&, CAIFilterRealVector3&);
    void SetCoordinateAxisDirection(float, float, float, float, float, float, float, float, float);
    float GetDistanceSquaredXYReal(CAIObject*);
    float GetDistanceSquaredXYZReal();
    float GetDistanceSquaredXYZReal(CAIObject*);
    float GetDistanceXYZReal(CAIObject*);
    void WalkNextSplinePathPoint();
    void StartSplinePathWalkForward(CAISplinePath*);
    bool IsObjectReachable(const CAIFilterRealPosition&);
    bool ShouldILeaveMMG(TriggerObject_struct*);
    TriggerObject_struct* ChooseMMGPoint();
    static void PropagateSoundToAllObjects(const CAIFilterSoundInfo&, CAIObject*);
    CAIObject* CheckVisionSeekingMode(); /* result type inferred */
    void SetupVisionSeekingMode(CAIObject*, CAIFilterRealPosition&, float);
    bool IsObjectInLineOfSight(CAIFilterRealPosition&, float, bool);
    bool IsObjectInLineOfSightFromEye(CAIFilterRealPosition&, float, bool);
    bool IsTargetInLineOfSight(float);
    CAIObject* CheckLineOfSightModeList();
    CAIObject* CheckLineOfSightModeObject(); /* result type inferred */
    void SetupLineOfSightModeList(aistatus_match*, int, float);
    void SetupLineOfSightModeObject(CAIObject*, float);
    bool IsObjectInFieldOfView(CAIFilterRealPosition&, float, float, bool);
    CAIObject* CheckFieldOfViewCorpse(); /* result type inferred */
    int GetAIStatusVar(aistatus_var) const;
    int ComputeStatusIsEnemy(CAIObject*);
    int ComputeStatusLOSValue(CAIObject*);
    int ComputeStatusThreatValue(CAIObject*);
    int ComputeStatusExponentialDistance(CAIObject*);
    int ComputeStatusDistance(CAIObject*);
    int ComputeStatusVisibility(CAIObject*);
    CAIObject* CheckFieldOfViewModeList();
    CAIObject* CheckFieldOfViewModeObject(); /* result type inferred */
    void SetupFieldOfViewCorpse(float, float);
    void SetupFieldOfViewModeList(aistatus_match*, int, float, float);
    void SetupFieldOfViewModeObject(CAIObject*, float, float);
    void ProcessObstacleAvoidance();
    void EngageObstacleAvoidance(bool, float, float, float);
    void SetupArbitraryPointUpdate(EMovePointType, BS_STRUCT_Vector_struct*, float);
    void StartWalkToArbitraryPoint(CAIFilterRealPosition&);
    void WalkToArbitraryPoint();
    void CheckCoverpointUsefulness();
    void WalkToCoverPoint();
    void WalkToCoverPointDirect();
    void WalkToCoverPointIndirect();
    bool StartCoverPointWalk(bool);
    void StartCoverPointWalkToStored(bool);
    void CommitCoverPointWalkToStored();
    void SetCoverPoint(int, bool);
    CCoverPoint* StoreClosestCoverPoint();
    void ChooseCoverPoint(ECoverPointSelectionType, const ISceneNode*, float, float);
    CPathNode* GetNextPathNode(CPathNode*, CPathNode*);
    CSearchNode* AddChildrenToSearchNodeQueue(CSearchNode*, const CPathNode*, CSearchNodeQueue&, CSearchNodeList&);
    bool ComputeAStarPath(CPathNode*, const CPathNode*, float, CSearchNodeQueue&, CSearchNodeList&);
    void CleanupAStarPathWalk();
    void WalkAStarPath();
    void UpdateAStarPathWalk();
    bool SetupAStarPathWalk(const CAIFilterRealVector3&, const CAIFilterRealVector3&, bool);
    bool SetupAStarPathWalkForPatrol(const CAIFilterRealVector3&);
    bool StartAStarPathWalk();
    bool StartAStarPathWalk(CAIObject*);

    /* inferred: the next object of the global list matching the watch list */
    CAIObject* FindListObject() {
        CAIObject* first = GetListStart();
        CAIObject* object;
        if (m_listObject)
            object = m_listObject;
        else
            object = first;
        for (;;) {
            object = object->m_next;
            if (!object)
                object = first;
            if (object != this && object->m_status.MatchStatusList(m_list, m_listCount)) {
                m_listObject = object;
                return m_listObject;
            }
            if (m_listObject) {
                if (object == m_listObject)
                    return 0;
            } else if (object == first) {
                return 0;
            }
        }
    }
    /* inferred: the next object of the global list matching the watch list */
    CAIObject* SearchList(CAIObject* object, CAIObject* first) {
        for (;;) {
            object = object->m_next;
            if (!object)
                object = first;
            if (object != this && object->m_status.MatchStatusList(m_list, m_listCount)) {
                m_listObject = object;
                return m_listObject;
            }
            if (m_listObject) {
                if (object == m_listObject)
                    return 0;
            } else if (object == first) {
                return 0;
            }
        }
    }
    bool IsThreatInLineOfSight(float distance) {
        CAIObject* threat = m_target;
        float range = distance;
        if (threat->m_unknown730)
            range *= 0.5f;
        if (threat->IsCrouching())
            range *= 0.75f;
        return CanSee(threat, range);
    }
    // inferred wrapper (see the file comment)
    bool CanSee(CAIObject* other, float distance) { return IsObjectInLineOfSight(other->m_position, distance, other->IsCrouching()); }
    /* inferred */
    void MoveTo(const CAIFilterRealPosition& p) {
        float y;
        float z;
        float x;
        z = p.z;
        y = p.y;
        x = p.x;
        m_moveTarget.x = x;
        m_moveTarget.y = y;
        m_moveTarget.z = z;
    }
    /* inferred: the move target set from three components (a path node's position) */
    void MoveTo(float x, float y, float z) {
        m_moveTarget.x = x;
        m_moveTarget.y = y;
        m_moveTarget.z = z;
    }

    CAIObject* m_next;
    CAIFilterObject* m_filter;
    float m_unknown00c;
    float m_targetTime;                     // +0x010
    unsigned char m_team;                   // +0x014
    unsigned char unknown015[3];
    CAIFilterRealVector3 m_position;        // +0x018
    unsigned char unknown028[40];
    CAIFilterRealVector3 m_moveTarget;      // +0x050
    float m_angle060;
    float m_value064;
    float m_angle068;
    unsigned char unknown06c[4];
    CAIFilterRealVector3 m_forward;         // +0x070
    CAIFilterRealVector3 m_left;
    CAIFilterRealVector3 m_up;
    unsigned char unknown0a0[8];
    CAIFilterRealVector3 m_velocity;        // +0x0a8
    unsigned char unknown0b8[8];
    bool m_unknown0c0;
    unsigned char unknown0c1[3];
    CAIObject* m_target;                    // +0x0c4
    CAIFilterTrackView m_positionFilter;    // +0x0c8
    CAIFilterRealPosition m_aimPoint;       // +0x0f0
    CAIFilterTrackView m_offsetFilter;      // +0x100
    CAIFilterTrackView m_velocityFilter;    // +0x128
    CAIFilterRealPosition m_unknown150;
    float m_reactionTime;                   // +0x160
    unsigned char unknown164[4];
    CAIObjectVectorView m_unknown168;
    unsigned char unknown174[4];
    CAIObjectVectorView m_unknown178;
    unsigned char unknown184[36];
    unsigned long m_flags1a8;
    int m_unknown1ac;
    unsigned long m_flags;                  // +0x1b0
    CAIStatus m_status;                     // +0x1b4
    int m_unknown1ec;
    CAIObjectParameters m_parameters;       // +0x1f0
    CAISplinePathTraversal m_spline;
    CSearchNodeList m_searchNodes;
    CPathNode* m_startNode;
    CPathNode* m_endNode;
    CPathNode* m_nextNode;
    CAIObject* m_followObject;
    unsigned char unknown274[4];
    CAIFilterRealPosition m_walkDestination;
    float m_nextRepath;
    bool m_walkArrived;
    unsigned char unknown28d[3];
    CCoverPoint* m_coverPoint;
    COVERPOINT_TYPE m_coverType;
    CAIFilterRealVector3 m_coverPosition;
    CCoverPoint* m_chosenCoverPoint;
    bool m_checkCover;
    unsigned char unknown2ad[3];
    CAIFilterRealPosition m_peekLocation;
    bool m_atCoverPoint;
    unsigned char unknown2c1[3];
    float m_nextCoverCheck;
    CAIFilterRealVector3 m_arbitraryPoint;
    int m_arbitraryPointType;
    float m_walkStopDistance;
    CAIFilterRealPosition* m_unknown2e0;
    bool m_unknown2e4;
    unsigned char unknown2e5[3];
    CObstacleAvoidance m_obstacleAvoidance; // +0x2e8
    CAIObject* m_unknown670;
    unsigned char unknown674[8];
    float m_unknown67c;
    unsigned char unknown680[8];
    CAIFilterRealPosition m_unknown688;
    CAIObject* m_listObject;
    CAIObject* m_seekObject;
    unsigned char unknown6a0[16];
    CAIFilterRealPosition m_seekPosition;
    CAIFilterRealPosition m_seekDirection;
    float m_seekSideways;
    float m_seekUp;
    bool m_unknown6d8;
    unsigned char unknown6d9[3];
    float m_listDistance;
    float m_visionDistance;
    float m_corpseDistance;
    float m_fovAngle;
    float m_listAngle;
    float m_corpseAngle;
    aistatus_match m_list[4];
    int m_listCount;
    int m_aimMode;                          // +0x728
    int m_aimChoice;
    bool m_unknown730;
    bool m_unknown731;
    unsigned char unknown732[2];
};

/* inferred: a position copy through the three components (z, y, x) */
inline void Copy(CAIFilterRealPosition& d, const CAIFilterRealPosition& s) {
    float y;
    float z;
    float x;
    z = s.z;
    y = s.y;
    x = s.x;
    d.x = x;
    d.y = y;
    d.z = z;
}

extern void* SPR_BEGIN;

static inline CCoverPoint* Select(CAIObject* self, const CAIFilterRealVector3& position,
                                  const CAIFilterRealPosition* from, int type, float distance, float range) {
    if (from)
        return g_aigAIFilterGlobalObject.ChooseCoverPointByType(
            self->m_filter->m_user->GetProximityData()->leaf, position, from, (ECoverPointSelectionType)type, distance,
            range, self);
    return g_aigAIFilterGlobalObject.GetClosestUsableCoverPoint(
        self->m_filter->m_user->GetProximityData()->leaf, position, 0, 0, 0, 0, distance, self);
}

static inline CAIObject* Me(CAIObject* p) { return p; }
static inline int TypeOf(ECoverPointSelectionType p) { return p; }

inline float PathCost(CSearchNode* node) {
    if (!node)
        return 0.0f;
    float cost = 0.0f;
    for (CSearchNode* next = (CSearchNode*)node->next; next; next = (CSearchNode*)next->next) {
        cost += next->GetCostValue(node);
        node = next;
    }
    return cost;
}

static inline CAIObject* Search2(CAIObject* self, CAIObject* first, CAIObject* object) {
    for (;;) {
        object = object->m_next;
        if (!object)
            object = first;
        if (object != self && object->m_status.MatchStatusList(self->m_list, self->m_listCount)) {
            self->m_listObject = object;
            return self->m_listObject;
        }
        if (self->m_listObject) {
            if (object == self->m_listObject)
                return 0;
        } else if (object == first) {
            return 0;
        }
    }
}

static inline bool AreEnemyTeams(unsigned char team, unsigned char other) {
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

// Inferred: the count of objects targeting this one and its value capped at 15 in the status.
static inline void AdjustTargetedCount(CAIObject* object, int delta) {
    object->m_unknown1ec += delta;
    if (object->m_unknown1ec <= 15)
        object->m_status.m_values[8] = object->m_unknown1ec;
    else
        object->m_status.m_values[8] = 15;
}

// The class's key function: placed by AIObject_ctor.cpp, compiled here as a file duplicate so that this unit emits the
// "CAIObject" type name where the original has it.
CAIObject::~CAIObject() {
    SetTarget(0);
    RemoveFromGlobalList();
    CSearchNode* node = (CSearchNode*)m_searchNodes.head;
    while (node) {
        m_searchNodes.RemoveElement(node);
        delete node;
        node = (CSearchNode*)m_searchNodes.head;
    }
}

void CAIObject::RemoveFromGlobalList() {
    CAIObject* previous = 0;
    CAIObject* object = g_paioAIObjectListStart;
    g_iAIObjectCount--;
    while (object) {
        if (object == this)
            break;
        previous = object;
        object = object->m_next;
    }
    if (previous)
        previous->m_next = m_next;
    else
        g_paioAIObjectListStart = m_next;
    for (object = g_paioAIObjectListStart; object; object = object->m_next)
        object->RemovePointersTo(this);
}

void CAIObject::RemovePointersTo(CAIObject* object) {
    if (m_target == object) {
        BSObjectTriggerEvent(m_filter->m_script, 67, 0, 0, true);
        SetTarget(0);
    }
    if (m_followObject == object) {
        BSObjectTriggerEvent(m_filter->m_script, 68, 0, 0, true);
        m_startNode = 0;
        m_endNode = 0;
        m_nextNode = 0;
        float z = m_arbitraryPoint.z;
        float y = m_arbitraryPoint.y;
        float x = m_arbitraryPoint.x;
        m_moveTarget.x = x;
        m_moveTarget.y = y;
        m_moveTarget.z = z;
        m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYZReal(m_moveTarget);
        m_parameters.m_closing = false;
        m_parameters.m_retried = false;
        m_parameters.m_moveMode = 0;
        CSearchNode* node = (CSearchNode*)m_searchNodes.head;
        while (node) {
            m_searchNodes.RemoveElement(node);
            delete node;
            node = (CSearchNode*)m_searchNodes.head;
        }
        m_followObject = 0;
    }
    if (m_listObject == object)
        m_listObject = 0;
    if (m_seekObject == object) {
        BSObjectTriggerEvent(m_filter->m_script, 67, 0, 0, true);
        m_seekObject = 0;
    }
}

CAIObject* CAIObject::GetGlobalListStart() {
    return g_paioAIObjectListStart;
}

void CAIObject::ResetGlobalList() {
    g_paioAIObjectListStart = 0;
    g_iAIObjectCount = 0;
}

bool CAIObject::UpdateReactionTime() {
    if (m_target == 0) {
        if (3.0f + m_reactionTime > g_aigAIFilterGlobalObject.m_time)
            m_unknown731 = false;
    } else if (m_unknown731) {
        m_reactionTime = g_aigAIFilterGlobalObject.m_time;
    }
    return true;
}

void CAIObject::PreUpdate() {
}

void CAIObject::Update(float) {
}

void CAIObject::Init() {
    m_next = g_paioAIObjectListStart;
    g_paioAIObjectListStart = this;
    g_iAIObjectCount++;
}

float CAIObject::TestGrenadeShot(float) {
    CAIFilterRealVector3 hand;
    CAIFilterRealVector3 apex;
    float x;
    float y;
    float z;
    float distance = m_position.GetDistanceXYReal(m_aimPoint);
    float rise = m_aimPoint.z - (0.5f + m_position.z);
    rise = 3.464f * rise;
    float throwDistance = distance + rise;
    if (throwDistance < 10.0f)
        return -1.0f;
    float reach = 0.95f * throwDistance;
    float speedSquared = reach;
    speedSquared *= 0.0062994817f;
    float speed = sqrtf(speedSquared);
    z = m_position.z;
    y = m_position.y;
    x = m_position.x;
    hand.x = x;
    hand.y = y;
    hand.z = z;
    hand.z += 0.5f;
    float half = 0.5f * speed;
    apex.x = 0.0f;
    apex.y = 0.5f * reach;
    apex.z = 91.65313f * (half * half);
    apex.RotateAboutZ(m_angle068);
    apex.x = apex.x + hand.x;
    apex.y = apex.y + hand.y;
    apex.z = apex.z + hand.z;
    if (CAIFilterGlobal::CheckCollisionLineToEnvironment(hand, apex, m_filter))
        return -1.0f;
    z = m_aimPoint.z;
    y = m_aimPoint.y;
    x = m_aimPoint.x;
    hand.x = x;
    hand.y = y;
    hand.z = z;
    if (CAIFilterGlobal::CheckCollisionLineToEnvironment(apex, hand, m_filter))
        return -1.0f;
    return 600.0f * (speed + MathFunRandomRealSigned(0.0f, 0.05f * (speed * m_parameters.m_trackSpread)));
}

#define X_POSF ((CAIFilterRealPosition&)m_positionFilter.m_value)

void CAIObject::UpdateTargetPosition() {
    float length, d, dx, dy, dz, k, dt, oz, ox, oy, distance;
    CAIFilterTrackVector zero;
    CAIFilterRealPosition position;
    CAIObject* target = m_target;
    if (m_unknown6d8)
        position = target->m_position;
    else
        position = m_unknown150;
    CAIFilterTrackVector relative = *(CAIFilterTrackVector*)&target->m_velocity;
    dt = g_aigAIFilterGlobalObject.m_time - m_targetTime;
    relative.x -= m_velocity.x;
    relative.y -= m_velocity.y;
    relative.z -= m_velocity.z;
    zero.x = zero.y = zero.z = 0.0f;
    m_velocityFilter.Update(relative, zero, dt);
    m_positionFilter.Update(*(CAIFilterTrackVector*)&position, relative, dt);
    distance = m_position.GetDistanceXYZReal(position);
    if (((volatile unsigned long&)m_flags & 0x10) == 0x10 && m_unknown6d8) {
        dx = position.x - m_position.x;
        dy = position.y - m_position.y;
        dz = position.z - m_position.z;
        k = 0.1f * m_parameters.m_trackSpread;
        CAIFilterTrackVector offset;
        offset.x = k * m_velocityFilter.m_value.x;
        offset.y = k * m_velocityFilter.m_value.y;
        offset.z = k * m_velocityFilter.m_value.z;
        length = sqrtf(dx * dx + dy * dy + dz * dz);
        if (length != 0.0f) {
            dx *= 1.0f / length;
            dy *= 1.0f / length;
            dz *= 1.0f / length;
        }
        d = dx * offset.x + dy * offset.y + dz * offset.z;
        dx *= d;
        dy *= d;
        dz *= d;
        offset.x -= dx;
        offset.y -= dy;
        offset.z -= dz;
        m_offsetFilter.Update2(offset, zero, dt);
    }
    if (((volatile unsigned long&)m_flags & 1) == 1) {
        (volatile unsigned long&)m_flags &= ~1;
        (volatile unsigned long&)m_flags &= ~0x10;
    }
    m_aimPoint = X_POSF;
    switch (m_aimMode) {
    case 0:
    case 1:
    case 2:
    case 9:
    default:
        m_aimPoint.z += 1.0f;
        if (m_target && m_target->IsCrouching())
            m_aimPoint.z += -0.8f;
        break;
    case 3:
        if (m_aimChoice == 0) {
            if (MathFunTestPercent(MathFunGetRandomPercent(), 10))
                m_aimChoice = 1;
            else
                m_aimChoice = 2;
        }
        if (m_aimChoice != 2)
            m_aimPoint.z += 1.2f;
        else
            m_aimPoint.z += 1.0f;
        if (m_target && m_target->IsCrouching())
            m_aimPoint.z += -0.8f;
        break;
    case 4:
        m_aimPoint.z += 1.0f;
        if (m_target && m_target->IsCrouching())
            m_aimPoint.z += -0.8f;
        break;
    case 5:
        if (m_aimChoice == 0) {
            long long percent = MathFunGetRandomPercent();
            if (MathFunTestPercent(percent, 10))
                m_aimChoice = 6;
            else if (MathFunTestPercent(percent, 80))
                m_aimChoice = 6;
            else
                m_aimChoice = 8;
        }
        switch (m_aimChoice) {
        case 6:
        default:
            m_aimPoint.z += 0.5f;
            if (m_target && m_target->IsCrouching())
                m_aimPoint.z += -0.8f;
            break;
        case 7:
            m_aimPoint.z += -0.5f;
            break;
        case 8:
            m_aimPoint.z += 0.5f;
            m_aimPoint.x += 1.25f;
            m_aimPoint.y += 1.25f;
            break;
        }
        break;
    case 6:
        break;
    case 7:
        m_aimPoint.z += 1.2f;
        if (m_target && m_target->IsCrouching())
            m_aimPoint.z += 1.2f;
        break;
    case 8:
        m_aimPoint.z += 1.0f;
        if (m_target && m_target->IsCrouching())
            m_aimPoint.z += -0.8f;
        break;
    }
    ox = distance * m_offsetFilter.m_value.x;
    oy = distance * m_offsetFilter.m_value.y;
    oz = distance * m_offsetFilter.m_value.z;
    m_aimPoint.x += ox;
    m_aimPoint.y += oy;
    m_aimPoint.z += oz;
    m_targetTime = g_aigAIFilterGlobalObject.m_time;
}

/* inferred: a forwarding inline (it keeps the result's registers as in the original) */
inline long long RandomPercent() { return MathFunGetRandomPercent(); }

void CAIObject::CalculateTargetPosition() {
    CAIFilterRealVector3 zero;
    CAIFilterRealVector3 v;
    m_aimChoice = 0;
    zero.x = zero.y = zero.z = 0.0f;
    CAIObject* target = m_target;
    float omega = 6.2831855f / m_parameters.m_trackPeriod;
    float omega2 = omega * omega;
    float decay = 2.30258489f / (3.0f * m_parameters.m_trackSpread * m_parameters.m_trackPeriod);
    float a = decay * decay + omega2;
    float b = 2.0f * decay;
    m_velocityFilter.Setup(a, b, target->m_velocity, zero);
    v.x = MathFunRandomRealSigned(m_parameters.m_trackSpread, 2.0f * m_parameters.m_trackSpread);
    v.y = MathFunRandomRealSigned(m_parameters.m_trackSpread, 2.0f * m_parameters.m_trackSpread);
    v.z = MathFunRandomRealSigned(m_parameters.m_trackSpread, 2.0f * m_parameters.m_trackSpread);
    v *= 0.05f;
    m_offsetFilter.Setup(a, b, v, zero);
    decay = 2.30258489f / m_parameters.m_trackPeriod;
    m_positionFilter.Setup(decay * decay + omega2, 2.0f * decay, *(CAIFilterRealVector3*)&target->m_position, zero);
    float distance = m_position.GetDistanceXYZReal((CAIFilterRealPosition&)m_positionFilter.m_value);
    m_aimPoint = (CAIFilterRealPosition&)m_positionFilter.m_value;
    switch (m_aimMode) {
    case 0:
    case 1:
    case 2:
    case 9:
    default:
        m_aimPoint.z += 1.0f;
        if (m_target && m_target->IsCrouching())
            m_aimPoint.z += -0.8f;
        break;
    case 3:
        if (m_aimChoice == 0) {
            if (MathFunTestPercent(MathFunGetRandomPercent(), 10))
                m_aimChoice = 1;
            else
                m_aimChoice = 2;
        }
        if (m_aimChoice != 2)
            m_aimPoint.z += 1.2f;
        else
            m_aimPoint.z += 1.0f;
        if (m_target && m_target->IsCrouching())
            m_aimPoint.z += -0.8f;
        break;
    case 4:
        m_aimPoint.z += 1.0f;
        if (m_target && m_target->IsCrouching())
            m_aimPoint.z += -0.8f;
        break;
    case 5:
        if (m_aimChoice == 0) {
            long long percent = RandomPercent();
            if (MathFunTestPercent(percent, 10))
                m_aimChoice = 6;
            else if (MathFunTestPercent(percent, 80))
                m_aimChoice = 6;
            else
                m_aimChoice = 8;
        }
        switch (m_aimChoice) {
        case 6:
        default:
            m_aimPoint.z += 0.5f;
            if (m_target && m_target->IsCrouching())
                m_aimPoint.z += -0.8f;
            break;
        case 7:
            m_aimPoint.z += -0.5f;
            break;
        case 8:
            m_aimPoint.z += 0.5f;
            m_aimPoint.x += 1.25f;
            m_aimPoint.y += 1.25f;
            break;
        }
        break;
    case 6:
        break;
    case 7:
        m_aimPoint.z += 1.2f;
        if (m_target && m_target->IsCrouching())
            m_aimPoint.z += 1.2f;
        break;
    case 8:
        m_aimPoint.z += 1.0f;
        if (m_target && m_target->IsCrouching())
            m_aimPoint.z += -0.8f;
        break;
    }
    v.x = distance * m_offsetFilter.m_value.x;
    v.y = distance * m_offsetFilter.m_value.y;
    v.z = distance * m_offsetFilter.m_value.z;
    m_aimPoint.x += v.x;
    m_aimPoint.y += v.y;
    m_aimPoint.z += v.z;
    m_targetTime = g_aigAIFilterGlobalObject.m_time;
}

float CAIObject::PerformCollisionTest(ECollisionTestDirection direction, float distance) {
    CAIFilterRealVector3 end;
    switch (direction) {
    case 0:
        end = m_left;
        end *= distance;
        break;
    case 1:
        end.x = m_left.x + m_forward.x;
        end.y = m_left.y + m_forward.y;
        end.z = m_left.z + m_forward.z;
        end *= 0.707f * distance;
        break;
    case 2:
        end = m_forward;
        end *= distance;
        break;
    case 3:
        end.x = m_forward.x - m_left.x;
        end.y = m_forward.y - m_left.y;
        end.z = m_forward.z - m_left.z;
        end *= 0.707f * distance;
        break;
    case 4:
        end = m_left;
        end *= -distance;
        break;
    case 5:
        end.x = m_left.x + m_forward.x;
        end.y = m_left.y + m_forward.y;
        end.z = m_left.z + m_forward.z;
        end *= 0.707f * -distance;
        break;
    case 6:
        end = m_forward;
        end *= -distance;
        break;
    case 7:
        end.x = m_forward.x - m_left.x;
        end.y = m_forward.y - m_left.y;
        end.z = m_forward.z - m_left.z;
        end *= 0.707f * -distance;
        break;
    }
    end.x += m_position.x;
    end.y += m_position.y;
    end.z += m_position.z;
    CAIFilterRealPosition start;
    start.x = m_position.x;
    start.y = m_position.y;
    start.z = m_position.z;
    end.z += 1.2f;
    start.z += 1.2f;
    distance = CAIFilterGlobal::GetCollisionDistLineToEnvironment(start, end, m_filter, distance);
    if (distance != -1.0f)
        return distance;
    end.z += -0.80000007f;
    start.z += -0.80000007f;
    distance = CAIFilterGlobal::GetCollisionDistLineToEnvironment(start, end, m_filter, distance);
    if (distance != -1.0f)
        return distance;
    start = *static_cast<const CAIFilterRealPosition*>(&end);
    distance = -0.8f;
    end.z += distance;
    if (CAIFilterGlobal::GetCollisionDistLineToEnvironment(start, end, m_filter, distance) == -1.0f)
        return 0.0f;
    return -1.0f;
}

void CAIObject::SetLocation(float x, float y, float z) {
    m_position.x = x;
    m_position.y = y;
    m_position.z = z;
}

void CAIObject::SetLocation(CAIFilterRealPosition& position) {
    m_position.Set(position.x, position.y, position.z);
}

void CAIObject::SetCoordinateAxisDirection(float forwardX, float forwardY, float forwardZ, float leftX, float leftY,
                                           float leftZ, float upX, float upY, float upZ) {
    m_forward.x = forwardX;
    m_forward.y = forwardY;
    m_forward.z = forwardZ;
    m_left.x = leftX;
    m_left.y = leftY;
    m_left.z = leftZ;
    m_up.x = upX;
    m_up.y = upY;
    m_up.z = upZ;
    m_angle068 = MathFunAtan2F(-m_forward.y, m_forward.x);
    CAIFilterRealVector3 rotated = m_left;
    rotated.RotateAboutZ(-m_angle068);
    m_value064 = 0.0f;
    m_angle060 = MathFunAtan2F(-rotated.z, rotated.y);
}

void CAIObject::SetCoordinateAxisDirection(CAIFilterRealVector3& forward, CAIFilterRealVector3& left,
                                           CAIFilterRealVector3& up) {
    m_forward = forward;
    m_left = left;
    m_up = up;
    m_angle068 = MathFunAtan2F(-m_forward.y, m_forward.x);
    CAIFilterRealVector3 rotated = m_left;
    rotated.RotateAboutZ(-m_angle068);
    m_value064 = 0.0f;
    m_angle060 = MathFunAtan2F(-rotated.z, rotated.y);
}

void CAIObject::GetCoordinateAxisDirection(CAIFilterRealVector3* forward, CAIFilterRealVector3* left,
                                           CAIFilterRealVector3* up) {
    *forward = m_forward;
    *left = m_left;
    *up = m_up;
}

float CAIObject::GetDistanceXYZReal(CAIObject* other) {
    return m_position.GetDistanceXYZReal(other->m_position);
}

float CAIObject::GetDistanceSquaredXYZReal(CAIObject* other) {
    return m_position.GetDistanceSquaredXYZReal(other->m_position);
}

float CAIObject::GetDistanceSquaredXYZReal() {
    return m_position.GetDistanceSquaredXYZReal(m_aimPoint);
}

float CAIObject::GetDistanceSquaredXYReal(CAIObject* other) {
    return m_position.GetDistanceSquaredXYReal(other->m_position);
}

CAIObject* CAIObject::SetTarget(CAIObject* target) {
    m_unknown0c0 = false;
    if (target == m_target)
        return m_target;
    m_unknown6d8 = false;
    CAIObject* old = m_target;
    m_target = target;
    if (target) {
        float z = target->m_position.z;
        float y = target->m_position.y;
        float x = target->m_position.x;
        m_unknown150.x = x;
        m_unknown150.y = y;
        m_unknown150.z = z;
        m_unknown6d8 = true;
        m_unknown731 = true;
        CalculateTargetPosition();
    } else if (m_parameters.m_moveMode == 8 || m_parameters.m_moveMode == 2) {
        if (m_arbitraryPointType == 1 || m_arbitraryPointType == 2)
            m_arbitraryPointType = 3;
    }
    if (target)
        AdjustTargetedCount(target, 1);
    if (old)
        AdjustTargetedCount(old, -1);
    return old;
}

void CAIObject::SetNonAITarget(BSObject* object) {
    SetTarget(0);
    m_unknown0c0 = true;
    if (object && object->triggerObject && object->triggerObject->core) {
        (CAIFilterRealPosition&)m_positionFilter.m_value = ((BSPositionView*)object->triggerObject->core)->position;
        m_aimPoint = (CAIFilterRealPosition&)m_positionFilter.m_value;
        m_unknown150 = (CAIFilterRealPosition&)m_positionFilter.m_value;
        m_unknown150.z -= 1.0f;
    }
}

int CAIObject::ComputeStatusVisibility(CAIObject*) {
    return 0;
}

int CAIObject::ComputeStatusDistance(CAIObject* other) {
    float distance = 0.1f * m_position.GetDistanceXYReal(other->m_position);
    if (distance >= 15.0f)
        return 15;
    return distance;
}

int CAIObject::ComputeStatusExponentialDistance(CAIObject* other) {
    float distance = m_position.GetDistanceXYZReal(other->m_position);
    if (distance < 64.0f) {
        if (distance < 16.0f) {
            if (distance < 4.0f) {
                if (distance < 1.0f)
                    return 0;
                return 1;
            }
            if (distance < 9.0f)
                return 2;
            return 3;
        }
        if (distance < 36.0f) {
            if (distance < 25.0f)
                return 4;
            return 5;
        }
        if (distance < 49.0f)
            return 6;
        return 7;
    }
    if (distance < 144.0f) {
        if (distance < 100.0f) {
            if (distance < 81.0f)
                return 8;
            return 9;
        }
        if (distance < 121.0f)
            return 10;
        return 11;
    }
    if (distance < 196.0f) {
        if (distance < 169.0f)
            return 12;
        return 13;
    }
    if (distance < 225.0f)
        return 14;
    return 15;
}

int CAIObject::ComputeStatusThreatValue(CAIObject* other) {
    int value = other->GetAIStatusVar((aistatus_var)3);
    int distance = ComputeStatusExponentialDistance(other);
    int count = other->GetAIStatusVar((aistatus_var)8);
    int threat = value + (15 - distance) * 2;
    threat /= count + 3;
    if (threat < 0)
        threat = 0;
    else if (threat > 15)
        threat = 15;
    return threat;
}

int CAIObject::ComputeStatusLOSValue(CAIObject* other) {
    float distance = m_parameters.m_sightDistance;
    if (other->m_unknown730)
        distance *= 0.5f;
    if (other->IsCrouching())
        distance *= 0.75f;
    return CanSee(other, distance) ? 15 : 0;
}

int CAIObject::ComputeStatusIsEnemy(CAIObject* other) {
    return AreEnemyTeams(m_team, other->m_team) ? 15 : 0;
}

void CAIObject::StartSplinePathWalkForward(CAISplinePath* path) {
    m_parameters.m_moveMode = 0;
    m_startNode = 0;
    m_endNode = 0;
    m_nextNode = 0;
    float z = m_arbitraryPoint.z;
    float y = m_arbitraryPoint.y;
    float x = m_arbitraryPoint.x;
    m_moveTarget.x = x;
    m_moveTarget.y = y;
    m_moveTarget.z = z;
    m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYZReal(m_moveTarget);
    m_parameters.m_closing = false;
    m_parameters.m_retried = false;
    m_parameters.m_moveMode = 0;
    CSearchNode* node = (CSearchNode*)m_searchNodes.head;
    while (node) {
        m_searchNodes.RemoveElement(node);
        delete node;
        node = (CSearchNode*)m_searchNodes.head;
    }
    m_spline.PrepareForTraversalForward(path, true, m_filter);
    m_parameters.m_moveMode = 1;
    WalkNextSplinePathPoint();
}

void CAIObject::WalkNextSplinePathPoint() {
    m_parameters.m_nextCheck = 0.1f + g_aigAIFilterGlobalObject.m_time;
    m_spline.GetNextPointForward(m_position, &m_moveTarget, m_filter);
}

bool CAIObject::StartAStarPathWalk(CAIObject* object) {
    m_parameters.m_moveMode = 0;
    m_startNode = 0;
    m_endNode = 0;
    m_nextNode = 0;
    MoveTo(m_arbitraryPoint);
    m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYZReal(m_moveTarget);
    m_parameters.m_closing = false;
    m_parameters.m_retried = false;
    m_parameters.m_moveMode = 0;
    CSearchNode* node = (CSearchNode*)m_searchNodes.head;
    while (node) {
        m_searchNodes.RemoveElement(node);
        delete node;
        node = (CSearchNode*)m_searchNodes.head;
    }
    m_followObject = 0;
    CAIFilterRealVector3 start(*(const CAIFilterRealVector3*)&m_position);
    start.z += 0.4f;
    CAIFilterRealVector3 end(*(const CAIFilterRealVector3*)&object->m_position);
    end.z += 0.4f;
    CAIFilterRealVector3 zero;
    zero.x = zero.y = zero.z = 0.0f;
    m_startNode = g_aigAIFilterGlobalObject.GetClosestAStarPathNode(start, zero);
    if (!m_startNode) {
        DebugMsg("StartAStarPathWalk: Could not find closest path node to start pos (%f,%f,%f), start dir (%f,%f,%f)\n",
                 start.x, start.y, start.z, zero.x, zero.y, zero.z);
        return false;
    }
    CAIFilterRealVector3 direction;
    direction.x = start.x - end.x;
    direction.y = start.y - end.y;
    direction.z = start.z - end.z;
    float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (length != 0.0f) {
        direction.x *= 1.0f / length;
        direction.y *= 1.0f / length;
        direction.z *= 1.0f / length;
    }
    CPathNode* endNode = g_aigAIFilterGlobalObject.GetClosestAStarPathNode(end, direction);
    if (!endNode) {
        DebugMsg("StartAStarPathWalk: Could not find closest path node to end pos (%f,%f,%f), end dir (%f,%f,%f)\n",
                 end.x, end.y, end.z, direction.x, direction.y, direction.z);
        return false;
    }
    m_endNode = 0;
    GetNextPathNode(m_startNode, endNode);
    if (!m_nextNode) {
        DebugMsg("StartAStartPathWalk: Could not compute AStar path from node (%f,%f,%f), to node (%f,%f,%f)\n",
                 m_startNode->m_position.x, m_startNode->m_position.y, m_startNode->m_position.z,
                 endNode->m_position.x, endNode->m_position.y, endNode->m_position.z);
        return false;
    }
    m_parameters.m_moveMode = 2;
    m_followObject = object;
    Copy(m_walkDestination, object->m_position);
    m_walkDestination.z += 0.4f;
    CAIFilterRealVector3 target;
    if (m_nextNode)
        Copy(target, m_nextNode->m_position.x, m_nextNode->m_position.y, m_nextNode->m_position.z);
    else
        Copy(target, m_walkDestination);
    m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYReal(target);
    m_parameters.m_closing = false;
    m_parameters.m_retried = false;
    EngageObstacleAvoidance(false, 0.0f, 0.0f, 0.0f);
    return true;
}

bool CAIObject::SetupAStarPathWalk(const CAIFilterRealVector3& startDir, const CAIFilterRealVector3& endDir, bool engage) {
    CAIFilterRealVector3 start;
    CAIFilterRealVector3 end;
    Copy(start, m_position);
    start.z += 0.4f;
    Copy(end, m_arbitraryPoint);
    end.z += 0.4f;
    m_followObject = 0;
    Copy(m_walkDestination, m_arbitraryPoint);
    m_walkDestination.z += 0.4f;
    m_startNode = g_aigAIFilterGlobalObject.GetClosestAStarPathNode(start, startDir);
    if (!m_startNode) {
        DebugMsg("SetupAStarPathWalk: Could not find closest path node to start pos (%f,%f,%f), start dir (%f,%f,%f)\n",
                 start.x, start.y, start.z, startDir.x, startDir.y, startDir.z);
        return false;
    }
    CAIFilterRealVector3 direction(endDir);
    if (m_arbitraryPointType == 4)
        direction.x = direction.y = direction.z = 0.0f;
    CPathNode* node = g_aigAIFilterGlobalObject.GetClosestAStarPathNode(end, direction);
    if (!node) {
        DebugMsg("SetupAStarPathWalk: Could not find closest path node to end pos (%f,%f,%f), end dir (%f,%f,%f)\n",
                 end.x, end.y, end.z, endDir.x, endDir.y, endDir.z);
        return false;
    }
    m_endNode = 0;
    GetNextPathNode(m_startNode, node);
    if (!m_nextNode) {
        DebugMsg("SetupAStartPathWalk: Could not compute AStar path from node (%f,%f,%f), to node (%f,%f,%f)\n",
                 m_startNode->m_position.x, m_startNode->m_position.y, m_startNode->m_position.z,
                 node->m_position.x, node->m_position.y, node->m_position.z);
        return false;
    }
    if (m_nextNode) {
        m_walkArrived = false;
        MoveTo(m_nextNode->m_position.x, m_nextNode->m_position.y, m_nextNode->m_position.z);
    } else {
        m_walkArrived = true;
        MoveTo(m_walkDestination);
    }
    if (engage) {
        m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYReal(m_moveTarget);
        m_parameters.m_closing = false;
        m_parameters.m_retried = false;
        m_nextRepath = g_aigAIFilterGlobalObject.m_time + 1.0f;
        m_parameters.m_nextCheck = g_aigAIFilterGlobalObject.m_time + 0.3f;
        EngageObstacleAvoidance(false, 0.0f, 0.0f, 0.0f);
    }
    return true;
}

bool CAIObject::SetupAStarPathWalkForPatrol(const CAIFilterRealVector3& point) {
    CAIFilterRealVector3 direction;
    CAIFilterRealVector3 back;
    m_startNode = 0;
    m_endNode = 0;
    m_nextNode = 0;
    float z = m_arbitraryPoint.z;
    float y = m_arbitraryPoint.y;
    float x = m_arbitraryPoint.x;
    m_moveTarget.x = x;
    m_moveTarget.y = y;
    m_moveTarget.z = z;
    m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYZReal(m_moveTarget);
    m_parameters.m_closing = false;
    m_parameters.m_retried = false;
    m_parameters.m_moveMode = 0;
    CSearchNode* node = (CSearchNode*)m_searchNodes.head;
    while (node) {
        m_searchNodes.RemoveElement(node);
        delete node;
        node = (CSearchNode*)m_searchNodes.head;
    }
    m_arbitraryPointType = (EMovePointType)9;
    CAIFilterRealVector3 patrol(point);
    m_arbitraryPoint.x = patrol.x;
    m_arbitraryPoint.y = patrol.y;
    m_arbitraryPoint.z = patrol.z;
    switch (m_arbitraryPointType) {
    case 0:
    case 1:
    case 2:
    default:
        if (m_target && m_unknown6d8) {
            float tz = m_target->m_position.z;
            float ty = m_target->m_position.y;
            float tx = m_target->m_position.x;
            m_arbitraryPoint.x = tx;
            m_arbitraryPoint.y = ty;
            m_arbitraryPoint.z = tz;
        } else {
            float tz = m_unknown150.z;
            float ty = m_unknown150.y;
            float tx = m_unknown150.x;
            m_arbitraryPoint.x = tx;
            m_arbitraryPoint.y = ty;
            m_arbitraryPoint.z = tz;
        }
        m_unknown2e0->x = m_arbitraryPoint.x;
        m_unknown2e0->y = m_arbitraryPoint.y;
        m_unknown2e0->z = m_arbitraryPoint.z;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    }
    direction.x = m_arbitraryPoint.x - m_position.x;
    direction.y = m_arbitraryPoint.y - m_position.y;
    direction.z = m_arbitraryPoint.z - m_position.z;
    float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (length != 0.0f) {
        direction.x *= 1.0f / length;
        direction.y *= 1.0f / length;
        direction.z *= 1.0f / length;
    }
    back.x = -1.0f * direction.x;
    back.y = -1.0f * direction.y;
    back.z = -1.0f * direction.z;
    if (!SetupAStarPathWalk(direction, back, true))
        return false;
    return true;
}

bool CAIObject::StartAStarPathWalk() {
    CAIFilterRealVector3 zero;
    CAIFilterRealVector3 direction;
    m_parameters.m_moveMode = 0;
    m_startNode = 0;
    m_endNode = 0;
    m_nextNode = 0;
    float z = m_arbitraryPoint.z;
    float y = m_arbitraryPoint.y;
    float x = m_arbitraryPoint.x;
    m_moveTarget.x = x;
    m_moveTarget.y = y;
    m_moveTarget.z = z;
    m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYZReal(m_moveTarget);
    m_parameters.m_closing = false;
    m_parameters.m_retried = false;
    m_parameters.m_moveMode = 0;
    CSearchNode* node = (CSearchNode*)m_searchNodes.head;
    while (node) {
        m_searchNodes.RemoveElement(node);
        delete node;
        node = (CSearchNode*)m_searchNodes.head;
    }
    if (m_unknown2e0) {
        m_arbitraryPoint.x = m_unknown2e0->x;
        m_arbitraryPoint.y = m_unknown2e0->y;
        m_arbitraryPoint.z = m_unknown2e0->z;
    }
    switch (m_arbitraryPointType) {
    case 0:
    case 1:
    case 2:
    default:
        if (m_target && m_unknown6d8) {
            float tz = m_target->m_position.z;
            float ty = m_target->m_position.y;
            float tx = m_target->m_position.x;
            m_arbitraryPoint.x = tx;
            m_arbitraryPoint.y = ty;
            m_arbitraryPoint.z = tz;
        } else {
            float tz = m_unknown150.z;
            float ty = m_unknown150.y;
            float tx = m_unknown150.x;
            m_arbitraryPoint.x = tx;
            m_arbitraryPoint.y = ty;
            m_arbitraryPoint.z = tz;
        }
        m_unknown2e0->x = m_arbitraryPoint.x;
        m_unknown2e0->y = m_arbitraryPoint.y;
        m_unknown2e0->z = m_arbitraryPoint.z;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    }
    zero.x = zero.y = zero.z = 0.0f;
    direction.x = m_position.x - m_arbitraryPoint.x;
    direction.y = m_position.y - m_arbitraryPoint.y;
    direction.z = m_position.z - m_arbitraryPoint.z;
    float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (length != 0.0f) {
        direction.x *= 1.0f / length;
        direction.y *= 1.0f / length;
        direction.z *= 1.0f / length;
    }
    if (!SetupAStarPathWalk(zero, direction, true)) {
        m_parameters.m_moveMode = 0;
        return false;
    }
    m_parameters.m_moveMode = 2;
    return true;
}

void CAIObject::UpdateAStarPathWalk() {
    CAIFilterRealPosition position;
    Copy(position, m_position);
    position.z += 0.4f;
    if (m_followObject) {
        float z = m_followObject->m_position.z;
        float y = m_followObject->m_position.y;
        float x = m_followObject->m_position.x;
        m_walkDestination.x = x;
        m_walkDestination.y = y;
        m_walkDestination.z = z;
        m_walkDestination.z += 0.4f;
    } else if (g_aigAIFilterGlobalObject.m_time > m_parameters.m_nextCheck) {
        switch (m_arbitraryPointType) {
        case 0:
        case 1:
        case 2:
        default:
            if (m_target && m_unknown6d8) {
                float tz = m_target->m_position.z;
                float ty = m_target->m_position.y;
                float tx = m_target->m_position.x;
                m_arbitraryPoint.x = tx;
                m_arbitraryPoint.y = ty;
                m_arbitraryPoint.z = tz;
            } else {
                float tz = m_unknown150.z;
                float ty = m_unknown150.y;
                float tx = m_unknown150.x;
                m_arbitraryPoint.x = tx;
                m_arbitraryPoint.y = ty;
                m_arbitraryPoint.z = tz;
            }
            m_unknown2e0->x = m_arbitraryPoint.x;
            m_unknown2e0->y = m_arbitraryPoint.y;
            m_unknown2e0->z = m_arbitraryPoint.z;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
            break;
        }
        float z = m_arbitraryPoint.z;
        float y = m_arbitraryPoint.y;
        float x = m_arbitraryPoint.x;
        m_walkDestination.x = x;
        m_walkDestination.y = y;
        m_walkDestination.z = z;
        m_walkDestination.z += 0.4f;
    }
    CAIFilterRealVector3 direction;
    direction.x = position.x - m_walkDestination.x;
    direction.y = position.y - m_walkDestination.y;
    direction.z = position.z - m_walkDestination.z;
    float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (length != 0.0f) {
        direction.x *= 1.0f / length;
        direction.y *= 1.0f / length;
        direction.z *= 1.0f / length;
    }
    if (m_startNode && m_endNode && !m_walkArrived) {
        CAIFilterGlobal* global = &g_aigAIFilterGlobalObject;
        if (!(global->m_time < m_parameters.m_nextCheck)) {
            CPathNode* node = global->GetClosestAStarPathNode(m_walkDestination, direction);
            if (!node)
                node = m_endNode;
            if (node != m_endNode && m_startNode != node)
                GetNextPathNode(m_startNode, node);
            else if (m_startNode == node)
                m_endNode = node;
            m_parameters.m_nextCheck = 0.3f + global->m_time;
        }
        if (m_startNode == m_endNode) {
            MoveTo(m_walkDestination);
        } else {
            if (m_nextNode && !m_nextNode->m_enabled)
                GetNextPathNode(m_startNode, 0);
            if (m_nextNode) {
                CPathNode* start = m_startNode;
                CAIFilterRealPosition from;
                Copy(from, start->m_position.x, start->m_position.y, start->m_position.z);
                MoveTo(m_nextNode->m_position.x, m_nextNode->m_position.y, m_nextNode->m_position.z);
                const CAIFilterRealPosition* f = &from;
                float sx = m_moveTarget.x - f->x;
                float sy = m_moveTarget.y - f->y;
                float sz = m_moveTarget.z - f->z;
                float px = m_position.x - m_moveTarget.x;
                float py = m_position.y - m_moveTarget.y;
                float pz = m_position.z - m_moveTarget.z;
                float distance = m_position.GetDistanceSquaredXYReal(m_moveTarget);
                if (distance <= 0.25f || (distance < 4.0f && px * sx + py * sy + pz * sz > 0.0f)) {
                    m_startNode = m_nextNode;
                    bool last = m_nextNode == m_endNode;
                    GetNextPathNode(m_startNode, m_endNode);
                    if (m_nextNode) {
                        MoveTo(m_nextNode->m_position.x, m_nextNode->m_position.y, m_nextNode->m_position.z);
                    } else {
                        m_walkArrived = true;
                        MoveTo(m_walkDestination);
                        if (!last)
                            BSObjectTriggerEvent(m_filter->m_script, 193, 0, 0, true);
                    }
                    m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYReal(m_moveTarget);
                    m_parameters.m_closing = false;
                    m_parameters.m_retried = false;
                    return;
                }
                if (m_parameters.m_closing) {
                    if (distance > m_parameters.m_distanceSquared) {
                        if (!m_parameters.m_retried) {
                            m_startNode = m_nextNode;
                            GetNextPathNode(m_startNode, m_endNode);
                            if (m_nextNode) {
                                MoveTo(m_nextNode->m_position.x, m_nextNode->m_position.y, m_nextNode->m_position.z);
                            } else {
                                MoveTo(m_walkDestination);
                                BSObjectTriggerEvent(m_filter->m_script, 193, 0, 0, true);
                            }
                            m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYReal(m_moveTarget);
                            m_parameters.m_closing = false;
                            m_parameters.m_retried = true;
                        } else {
                            MoveTo(m_walkDestination);
                            BSObjectTriggerEvent(m_filter->m_script, 193, 0, 0, true);
                        }
                    }
                } else if (distance < m_parameters.m_distanceSquared) {
                    m_parameters.m_closing = true;
                }
                m_parameters.m_distanceSquared = distance;
            } else if (global->m_time >= m_nextRepath) {
                CPathNode* node = g_aigAIFilterGlobalObject.GetClosestAStarPathNode(m_walkDestination, direction);
                CAIFilterRealVector3 zero;
                zero.x = zero.y = zero.z = 0.0f;
                m_startNode = g_aigAIFilterGlobalObject.GetClosestAStarPathNode(position, zero);
                if (!m_startNode || !node) {
                    MoveTo(m_walkDestination);
                    BSObjectTriggerEvent(m_filter->m_script, 193, 0, 0, true);
                } else {
                    m_endNode = 0;
                    GetNextPathNode(m_startNode, node);
                    if (m_nextNode) {
                        MoveTo(m_nextNode->m_position.x, m_nextNode->m_position.y, m_nextNode->m_position.z);
                    } else {
                        MoveTo(m_walkDestination);
                        BSObjectTriggerEvent(m_filter->m_script, 193, 0, 0, true);
                    }
                    m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYReal(m_moveTarget);
                    m_parameters.m_closing = false;
                    m_parameters.m_retried = false;
                }
                m_nextRepath = 1.0f + global->m_time;
            }
        }
    } else if (!m_walkArrived && g_aigAIFilterGlobalObject.m_time >= m_nextRepath) {
        CAIFilterGlobal* global = &g_aigAIFilterGlobalObject;
        {
            CPathNode* node = global->GetClosestAStarPathNode(m_walkDestination, direction);
            CAIFilterRealVector3 zero;
            zero.x = zero.y = zero.z = 0.0f;
            m_startNode = g_aigAIFilterGlobalObject.GetClosestAStarPathNode(position, zero);
            if (!m_startNode || !node) {
                MoveTo(m_walkDestination);
            } else {
                m_endNode = 0;
                GetNextPathNode(m_startNode, node);
                if (m_nextNode) {
                    MoveTo(m_nextNode->m_position.x, m_nextNode->m_position.y, m_nextNode->m_position.z);
                } else {
                    MoveTo(m_walkDestination);
                    m_startNode = 0;
                    m_endNode = 0;
                }
                m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYReal(m_moveTarget);
                m_parameters.m_closing = false;
                m_parameters.m_retried = false;
            }
            m_nextRepath = 1.0f + global->m_time;
        }
    } else {
        MoveTo(m_walkDestination);
    }
}

void CAIObject::WalkAStarPath() {
    UpdateAStarPathWalk();
    float distance;
    if (m_arbitraryPointType == 4)
        distance = m_position.GetDistanceXYZReal(m_walkDestination);
    else
        distance = m_position.GetDistanceXYReal(m_walkDestination);
    if (distance - m_walkStopDistance < 0.5f) {
        m_walkArrived = true;
        BSObjectTriggerEvent(m_filter->m_script, 152, 0, 0, false);
    }
}

CSearchNode* CAIObject::AddChildrenToSearchNodeQueue(CSearchNode* parent, const CPathNode* goal,
                                                     CSearchNodeQueue& queue, CSearchNodeList& list) {
    CPathNode* node = parent->m_node;
    unsigned short* child = node->m_children;
    unsigned short* end = child + node->m_childCount;
    for (; child < end; child++) {
        CPathNode* next = g_aigAIFilterGlobalObject.GetAStarPathNodeByIndex(*child);
        if (!(next->m_enabled))
            continue;
        if (parent->m_next && parent->m_next->m_node == next)
            continue;
        CSearchNode* search = new CSearchNode;
        CSearchNode* existing = search->Setup(parent, next, goal);
        if (existing && !IsOpen(existing)) {
            if (search->m_total < existing->m_total) {
                search->m_node->m_searchNode = search;
                queue.ReplaceElement(existing, search);
                delete existing;
            } else {
                delete search;
            }
        } else if (existing) {
            delete search;
        } else if (goal == next) {
            return search;
        } else {
            queue.Insert(search);
        }
    }
    return 0;
}

void CAIObject::CleanupAStarPathWalk() {
    CSearchNode* node = (CSearchNode*)m_searchNodes.head;
    while (node) {
        m_searchNodes.RemoveElement(node);
        delete node;
        node = (CSearchNode*)m_searchNodes.head;
    }
}

CPathNode* CAIObject::GetNextPathNode(CPathNode* start, CPathNode* end) {
    CSearchNode* first = (CSearchNode*)m_searchNodes.head;
    if (end == m_endNode && first) {
        m_searchNodes.RemoveElement(first);
        delete first;
        CSearchNode* head = (CSearchNode*)m_searchNodes.head;
        if (head)
            m_nextNode = head->m_node;
        else
            m_nextNode = 0;
        return m_nextNode;
    }
    if (end)
        m_endNode = end;
    bool found = ComputeAStarPath(start, m_endNode, 100.0f, *(CSearchNodeQueue*)SPR_BEGIN,
                                  *(CSearchNodeList*)&m_searchNodes);
    first = (CSearchNode*)m_searchNodes.head;
    CSearchNode* next = (CSearchNode*)first->next;
    if (next) {
        CAIFilterRealVector3 to;
        CAIFilterRealVector3 from;
        float z = m_position.z;
        float y = m_position.y;
        float x = m_position.x;
        from.x = x;
        from.y = y;
        from.z = z;
        from.z += 0.4f;
        CPathNode* node = next->m_node;
        float ny;
        float nz = node->m_position.z;
        ny = node->m_position.y;
        float nx = node->m_position.x;
        to.x = nx;
        to.y = ny;
        to.z = nz;
        to.z += 0.4f;
        if (!CAIFilterGlobal::CheckCollisionLineToEnvironment(from, to, m_filter)) {
            m_searchNodes.RemoveElement(first);
            delete first;
            m_nextNode = next->m_node;
            return m_nextNode;
        }
    }
    m_nextNode = first->m_node;
    if (found)
        return m_nextNode;
    return 0;
}

bool CAIObject::ComputeAStarPath(CPathNode* start, const CPathNode* goal, float maxCost,
                                 CSearchNodeQueue& queue, CSearchNodeList& list) {
    queue.m_count = 1;
    CSearchNode* node;
    CSearchNode* found = 0;
    while (!list.IsEmpty()) {
        CSearchNode* node = (CSearchNode*)list.head;
        list.RemoveElement(node);
        delete node;
    }
    if (start == goal) {
        found = new CSearchNode;
        found->Setup(0, start, goal);
    } else {
        CSearchNode* node = new CSearchNode;
        node->Setup(0, start, goal);
        queue.Insert(node);
        float limit = 0.25f * maxCost;
        while (queue.m_count > 1) {
            CSearchNode* best = queue.PopFirst();
            if (best->m_total > maxCost && best->m_cost > limit) {
                delete best;
                break;
            }
            best->m_open = true;
            list.AddElementAtEnd(best);
            found = AddChildrenToSearchNodeQueue(best, goal, queue, list);
            if (found)
                break;
        }
        queue.Clear();
    }
    bool result = found != 0;
    if (found) {
        if (!IsOpen(found))
            found->m_open = true;
        list.AddElementAtEnd(found);
    } else {
        CSearchNode* nearestNode = 0;
        float distance;
        float nearest = 0.0f;
        for (CSearchNode* node = (CSearchNode*)list.head; node; node = (CSearchNode*)node->next) {
            distance = node->m_estimate;
            if (!nearestNode || distance < nearest) {
                nearestNode = node;
                nearest = distance;
            }
        }
        found = nearestNode;
    }
    if (found) {
        for (node = found; node; node = node->m_next) {
            node->m_node->m_searchNode = 0;
            node->m_open = !node->m_open;
        }
        CSearchNode* cur = (CSearchNode*)list.head;
        while (cur) {
            node = (CSearchNode*)cur->next;
            list.RemoveElement(cur);
            if (cur->m_open) {
                cur->m_open = !cur->m_open;
                delete cur;
            }
            cur = node;
        }
        for (node = found; node; node = node->m_next)
            list.AddElementAtBeginning(node);
    }
    return result;
}

CCoverPoint* CAIObject::StoreClosestCoverPoint() {
    const CAIFilterRealPosition* threat;
    if (m_target)
        threat = &m_target->m_position;
    else
        threat = 0;
    CAIFilterRealVector3 position;
    float z = m_position.z;
    float y = m_position.y;
    float x = m_position.x;
    position.x = x;
    position.y = y;
    position.z = z;
    position.z += 0.5f;
    float range = 0.5f * m_parameters.m_sightDistance;
    range *= range;
    MathFunRandomI64(0, 1);
    COVERPOINT_WALK_MODE mode;
    m_coverPoint = g_aigAIFilterGlobalObject.GetClosestUsableCoverPoint(
        m_filter->m_user->GetProximityData()->leaf, position, threat, &mode, &m_coverType, &m_coverPosition, range,
        this);
    if (m_coverPoint) {
        if (!m_coverPoint->FlagAsOccupied(m_coverType))
            BSObjectTriggerEvent(m_filter->m_script, 62, 0, 0, false);
        const CAIFilterRealVector3& peek = m_coverPoint->GetPeekLocation();
        float pz = peek.z;
        float py = peek.y;
        float px = peek.x;
        m_peekLocation.x = px;
        m_peekLocation.y = py;
        m_peekLocation.z = pz;
        return m_coverPoint;
    }
    return 0;
}

void CAIObject::ChooseCoverPoint(ECoverPointSelectionType type, const ISceneNode* node, float radius,
                                 float range) {
    CAIObject* const self = this;
    float z;
    float y;
    float x;
    float distance;
    const CAIFilterRealPosition* from;
    int t = type;
    CAIFilterRealVector3 position;
    CVector3 nodePosition;
    if (node) {
        from = (const CAIFilterRealPosition*)&nodePosition;
        node->GetPosition(*(CVector3*)from);
    } else if (self->m_target) {
        from = &self->m_target->m_position;
    } else {
        from = 0;
    }
    z = m_position.z;
    y = m_position.y;
    x = m_position.x;
    position.x = x;
    position.y = y;
    position.z = z;
    position.z += 0.5f;
    float half = 0.5f * radius;
    distance = half * half;
    range *= range;
    m_chosenCoverPoint = Select(self, position, from, t, distance, range);
}

void CAIObject::SetCoverPoint(int index, bool flag) {
    if (m_coverPoint) {
        m_flags1a8 &= ~2;
        if (m_coverPoint) {
            m_coverPoint->FlagAsUnoccupied(m_coverType);
            m_coverPoint = 0;
            m_parameters.m_moveMode = 0;
            m_atCoverPoint = false;
        }
    }
    m_atCoverPoint = false;
    m_checkCover = flag;
    if (index >= 0) {
        m_coverPoint = g_aigAIFilterGlobalObject.GetCoverPointByIndex(index);
        if (m_coverPoint) {
            CAIFilterRealVector3 position;
            m_coverType = m_coverPoint->GetAvailablePeekPosition();
            m_coverPoint->GetModifiedPosition(position, m_coverType);
            if (!m_coverPoint->FlagAsOccupied(m_coverType))
                BSObjectTriggerEvent(m_filter->m_script, 62, 0, 0, false);
            const CAIFilterRealVector3& peek = m_coverPoint->GetPeekLocation();
            float pz = peek.z;
            float py = peek.y;
            float px = peek.x;
            m_peekLocation.x = px;
            m_peekLocation.y = py;
            m_peekLocation.z = pz;
            if (m_position.GetDistanceXYZReal(position) < 0.3f)
                m_atCoverPoint = true;
        }
    }
}

bool CAIObject::StartCoverPointWalk(bool commit) {
    CAIFilterRealVector3 zero;
    m_atCoverPoint = false;
    m_parameters.m_moveMode = 0;
    m_startNode = 0;
    m_endNode = 0;
    m_nextNode = 0;
    float z = m_arbitraryPoint.z;
    float y = m_arbitraryPoint.y;
    float x = m_arbitraryPoint.x;
    m_moveTarget.x = x;
    m_moveTarget.y = y;
    m_moveTarget.z = z;
    m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYZReal(m_moveTarget);
    m_parameters.m_closing = false;
    m_parameters.m_retried = false;
    m_parameters.m_moveMode = 0;
    CSearchNode* node = (CSearchNode*)m_searchNodes.head;
    while (node) {
        m_searchNodes.RemoveElement(node);
        delete node;
        node = (CSearchNode*)m_searchNodes.head;
    }
    m_coverPoint->GetModifiedPosition(m_arbitraryPoint, m_coverType);
    float pz = m_arbitraryPoint.z;
    float py = m_arbitraryPoint.y;
    float px = m_arbitraryPoint.x;
    m_coverPosition.x = px;
    m_coverPosition.y = py;
    m_coverPosition.z = pz;
    zero.x = zero.y = zero.z = 0.0f;
    CoverPointObjectView* object = m_coverPoint->m_object;
    CMatrix matrix;
    object->orientation.GetMatrix(matrix);
    CAIFilterRealVector3 direction;
    matrix.GetFront((CVector3&)direction);
    direction.x *= -1.0f;
    direction.y *= -1.0f;
    direction.z *= -1.0f;
    m_arbitraryPointType = 0;
    bool result = true;
    if (!SetupAStarPathWalk(zero, direction, false)) {
        result = false;
        float tz = m_arbitraryPoint.z;
        float ty = m_arbitraryPoint.y;
        float tx = m_arbitraryPoint.x;
        m_moveTarget.x = tx;
        m_moveTarget.y = ty;
        m_moveTarget.z = tz;
    }
    if (commit) {
        CommitCoverPointWalkToStored();
    } else {
        m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYReal(m_moveTarget);
        m_parameters.m_closing = false;
        m_parameters.m_retried = false;
        m_nextRepath = 1.0f + g_aigAIFilterGlobalObject.m_time;
        m_parameters.m_nextCheck = 0.3f + g_aigAIFilterGlobalObject.m_time;
        m_unknown2e4 = false;
        if (m_unknown2e4) {
            m_obstacleAvoidance.PrepareForAvoidance(m_moveTarget);
            m_unknown67c = 0.0f;
        }
    }
    if (!m_coverPoint->FlagAsOccupied(m_coverType))
        BSObjectTriggerEvent(m_filter->m_script, 62, 0, 0, false);
    return result;
}

void CAIObject::CommitCoverPointWalkToStored() {
    m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYReal(m_moveTarget);
    m_parameters.m_closing = false;
    m_parameters.m_retried = false;
    m_nextRepath = 1.0f + g_aigAIFilterGlobalObject.m_time;
    m_parameters.m_nextCheck = 0.3f + g_aigAIFilterGlobalObject.m_time;
    m_unknown2e4 = false;
    if (m_unknown2e4) {
        m_obstacleAvoidance.PrepareForAvoidance(m_moveTarget);
        m_unknown67c = 0.0f;
    }
    m_parameters.m_moveMode = 9;
    m_filter->SetMoveTarget(m_moveTarget);
    m_parameters.m_state &= ~7;
}

void CAIObject::StartCoverPointWalkToStored(bool walk) {
    StartCoverPointWalk(walk);
}

void CAIObject::CheckCoverpointUsefulness() {
    if (m_checkCover) {
        if (!m_coverPoint) {
            BSObjectTriggerEvent(m_filter->m_script, 62, 0, 0, true);
        } else if (!(g_aigAIFilterGlobalObject.m_time < m_nextCoverCheck)) {
            m_nextCoverCheck = 0.2f + g_aigAIFilterGlobalObject.m_time;
            if (m_target) {
                CAIFilterRealVector3 position;
                m_coverPoint->GetModifiedPosition(position, m_coverType);
                if (!m_coverPoint->ProvidesCover(position, &m_target->m_position, this))
                    BSObjectTriggerEvent(m_filter->m_script, 62, 0, 0, true);
            }
        }
    }
}

void CAIObject::WalkToCoverPoint() {
    if (!(g_aigAIFilterGlobalObject.m_time < m_parameters.m_nextCheck)) {
        m_parameters.m_nextCheck = 0.1f + g_aigAIFilterGlobalObject.m_time;
        CheckCoverpointUsefulness();
        if (!m_coverPoint)
            return;
    }
    UpdateAStarPathWalk();
    if (!m_coverPoint)
        return;
    float distance = m_position.GetDistanceXYZReal(m_coverPosition);
    CoverPointObjectView* object = m_coverPoint->m_object;
    CMatrix matrix;
    object->orientation.GetMatrix(matrix);
    CAIFilterRealVector3 front;
    matrix.GetFront((CVector3&)front);
    CAIFilterRealVector3 facing = m_left;
    float dx = m_coverPosition.x - m_position.x;
    float dy = m_coverPosition.y - m_position.y;
    float dz = m_coverPosition.z - m_position.z;
    float length = sqrtf(dx * dx + dy * dy + dz * dz);
    if (length != 0.0f) {
        float inverse = 1.0f / length;
        dx *= inverse;
        dy *= inverse;
        dz *= inverse;
    }
    if (!(m_parameters.m_state & 2) && MathFunCloseToZero(distance - 4.9f, 0.3f)) {
        if (MathFunCloseToZero(distance - 4.9f - 0.6f, 0.3f)) {
            m_parameters.m_state |= 2;
        } else if (dx * front.x + dy * front.y + dz * front.z > 0.01f) {
            if (facing.x * dx + facing.y * dy + facing.z * dz > 0.7071f) {
                if (PathCost(((CSearchNode*)m_searchNodes.head)) < 1.25f * distance) {
                    CAIFilterRealVector3 to = m_coverPosition;
                    CAIFilterRealVector3 from = m_position;
                    to.z += 0.5f;
                    from.z += 0.5f;
                    if (!CAIFilterGlobal::CheckCollisionLineToEnvironment(from, to, (CAIFilterObject*)m_filter)) {
                        if (m_coverType & 0xc0)
                            BSObjectTriggerEvent(m_filter->m_script, 58, (void*)m_coverType, 0, false);
                        else
                            BSObjectTriggerEvent(m_filter->m_script, 57, (void*)m_coverType, 0, false);
                        m_walkArrived = true;
                        m_atCoverPoint = true;
                        m_parameters.m_state |= 2;
                        m_coverPoint->GetModifiedPosition(m_coverPosition, m_coverType);
                        float z = m_coverPosition.z;
                        float y = m_coverPosition.y;
                        float x = m_coverPosition.x;
                        m_moveTarget.x = x;
                        m_moveTarget.y = y;
                        m_moveTarget.z = z;
                        m_filter->SetMoveTarget(m_moveTarget);
                    }
                }
            }
        }
    }
    if (!(m_parameters.m_state & 4) && MathFunCloseToZero(distance - 0.8f, 0.2f)) {
        if (MathFunCloseToZero(distance - 0.8f - 0.4f, 0.2f)) {
            m_parameters.m_state |= 4;
        } else if (front.x * dx + front.y * dy + front.z * dz > 0.01f) {
            if (m_coverType & 0xc0)
                BSObjectTriggerEvent(m_filter->m_script, 60, (void*)m_coverType, 0, false);
            else
                BSObjectTriggerEvent(m_filter->m_script, 59, (void*)m_coverType, 0, false);
            m_walkArrived = true;
            m_atCoverPoint = true;
            m_parameters.m_state |= 4;
            m_coverPoint->GetModifiedPosition(m_coverPosition, m_coverType);
            float z = m_coverPosition.z;
            float y = m_coverPosition.y;
            float x = m_coverPosition.x;
            m_moveTarget.x = x;
            m_moveTarget.y = y;
            m_moveTarget.z = z;
            m_filter->SetMoveTarget(m_moveTarget);
        }
    }
    if (!(m_parameters.m_state & 1) && distance < 0.3f) {
        if (dx * front.x + dy * front.y + dz * front.z > 0.01f) {
            m_atCoverPoint = true;
            BSObjectTriggerEvent(m_filter->m_script, 56, (void*)m_coverType, 0, true);
            m_parameters.m_state |= 1;
        }
    }
}

void CAIObject::WalkToCoverPointDirect() {
    if (!(g_aigAIFilterGlobalObject.m_time < m_parameters.m_nextCheck)) {
        m_parameters.m_nextCheck = 0.1f + g_aigAIFilterGlobalObject.m_time;
        CheckCoverpointUsefulness();
    }
    float distance = m_position.GetDistanceSquaredXYZReal(m_moveTarget);
    if (!(m_parameters.m_state & 2) && MathFunCloseToZero(distance - 24.01f, 0.09f)) {
        if (m_coverType & 0xc0)
            BSObjectTriggerEvent(m_filter->m_script, 58, (void*)m_coverType, 0, false);
        else
            BSObjectTriggerEvent(m_filter->m_script, 57, (void*)m_coverType, 0, false);
        m_parameters.m_state |= 2;
    }
    if (!(m_parameters.m_state & 1) && distance < 0.09f) {
        m_atCoverPoint = true;
        BSObjectTriggerEvent(m_filter->m_script, 56, (void*)m_coverType, 0, true);
        m_parameters.m_state |= 1;
    }
}

void CAIObject::WalkToCoverPointIndirect() {
    if (!(g_aigAIFilterGlobalObject.m_time < m_parameters.m_nextCheck)) {
        m_parameters.m_nextCheck = 0.1f + g_aigAIFilterGlobalObject.m_time;
        CheckCoverpointUsefulness();
    }
    float distance = m_position.GetDistanceSquaredXYZReal(m_moveTarget);
    if (!(m_parameters.m_state & 4) && distance < 0.040000003f) {
        if (m_coverType & 0xc0)
            BSObjectTriggerEvent(m_filter->m_script, 60, (void*)m_coverType, 0, false);
        else
            BSObjectTriggerEvent(m_filter->m_script, 59, (void*)m_coverType, 0, false);
        m_parameters.m_state |= 4;
        m_parameters.m_moveMode = 3;
        m_coverPoint->GetModifiedPosition(m_moveTarget, m_coverType);
        m_filter->SetMoveTarget(m_moveTarget);
    }
}

void CAIObject::SetupArbitraryPointUpdate(EMovePointType type, BS_STRUCT_Vector_struct* vector, float value) {
    m_arbitraryPointType = type;
    m_walkStopDistance = value;
    m_unknown2e0 = (CAIFilterRealPosition*)vector;
}

void CAIObject::StartWalkToArbitraryPoint(CAIFilterRealPosition& point) {
    m_parameters.m_moveMode = 0;
    m_startNode = 0;
    m_endNode = 0;
    m_nextNode = 0;
    float z = m_arbitraryPoint.z;
    float y = m_arbitraryPoint.y;
    float x = m_arbitraryPoint.x;
    m_moveTarget.x = x;
    m_moveTarget.y = y;
    m_moveTarget.z = z;
    m_parameters.m_distanceSquared = m_position.GetDistanceSquaredXYZReal(m_moveTarget);
    m_parameters.m_closing = false;
    m_parameters.m_retried = false;
    m_parameters.m_moveMode = 0;
    CSearchNode* node = (CSearchNode*)m_searchNodes.head;
    while (node) {
        m_searchNodes.RemoveElement(node);
        delete node;
        node = (CSearchNode*)m_searchNodes.head;
    }
    m_parameters.m_moveMode = 8;
    float pz = point.z;
    float py = point.y;
    float px = point.x;
    m_arbitraryPoint.x = px;
    m_arbitraryPoint.y = py;
    m_arbitraryPoint.z = pz;
    float tz = m_arbitraryPoint.z;
    float ty = m_arbitraryPoint.y;
    float tx = m_arbitraryPoint.x;
    m_moveTarget.x = tx;
    m_moveTarget.y = ty;
    m_moveTarget.z = tz;
    m_filter->SetMoveTarget(m_moveTarget);
}

void CAIObject::WalkToArbitraryPoint() {
    if (g_aigAIFilterGlobalObject.m_time < m_parameters.m_nextCheck) {
        switch (m_arbitraryPointType) {
        case 0:
        case 1:
        case 2:
        default:
            if (m_target && m_unknown6d8) {
                float z = m_target->m_position.z;
                float y = m_target->m_position.y;
                float x = m_target->m_position.x;
                m_arbitraryPoint.x = x;
                m_arbitraryPoint.y = y;
                m_arbitraryPoint.z = z;
            } else {
                float z = m_unknown150.z;
                float y = m_unknown150.y;
                float x = m_unknown150.x;
                m_arbitraryPoint.x = x;
                m_arbitraryPoint.y = y;
                m_arbitraryPoint.z = z;
            }
            m_unknown2e0->x = m_arbitraryPoint.x;
            m_unknown2e0->y = m_arbitraryPoint.y;
            m_unknown2e0->z = m_arbitraryPoint.z;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
            break;
        }
        float z = m_arbitraryPoint.z;
        float y = m_arbitraryPoint.y;
        float x = m_arbitraryPoint.x;
        m_moveTarget.x = x;
        m_moveTarget.y = y;
        m_moveTarget.z = z;
    } else {
        m_parameters.m_nextCheck = g_aigAIFilterGlobalObject.m_time + 0.1f;
    }
    float distance;
    if (m_arbitraryPointType == 4)
        distance = m_position.GetDistanceXYZReal(m_moveTarget);
    else
        distance = m_position.GetDistanceXYReal(m_moveTarget);
    if (distance - m_walkStopDistance < 0.5f)
        BSObjectTriggerEvent(m_filter->m_script, 152, 0, 0, false);
}

void CAIObject::EngageObstacleAvoidance(bool engage, float, float, float distance) {
    m_unknown2e4 = engage;
    if (m_unknown2e4) {
        m_obstacleAvoidance.PrepareForAvoidance(m_moveTarget);
        m_unknown67c = distance * distance;
    }
}

void CAIObject::ProcessObstacleAvoidance() {
    float z = m_moveTarget.z;
    float y = m_moveTarget.y;
    float x = m_moveTarget.x;
    m_obstacleAvoidance.m_unknown368.x = x;
    m_obstacleAvoidance.m_unknown368.y = y;
    m_obstacleAvoidance.m_unknown368.z = z;
    m_obstacleAvoidance.RunEnvironmentCollisionChecks();
    m_obstacleAvoidance.DetermineNewObjectivePosition(m_unknown688);
}

void CAIObject::SetupFieldOfViewModeObject(CAIObject* object, float distance, float angle) {
    m_seekObject = object;
    if (distance <= 0.001f) {
        printf("Warning: SFOVMO - Vision distance is zero, changing to default\n");
        distance = 50.0f;
    }
    m_visionDistance = distance;
    if (angle <= 0.001f)
        angle = 90.0f;
    m_fovAngle = 0.017453292f * angle;
}

void CAIObject::SetupFieldOfViewModeList(aistatus_match* list, int count, float distance, float angle) {
    memcpy(m_list, list, count * sizeof(aistatus_match));
    m_listCount = count;
    m_listObject = 0;
    if (distance <= 0.001f) {
        printf("Warning: SFOVML - Vision distance is zero, changing to default\n");
        distance = 50.0f;
    }
    m_listDistance = distance;
    if (angle <= 0.001f)
        angle = 90.0f;
    m_listAngle = 0.017453292f * angle;
}

void CAIObject::SetupFieldOfViewCorpse(float distance, float angle) {
    if (distance <= 0.001f) {
        printf("Warning: SFOVC - Vision distance is zero, changing to default\n");
        distance = 50.0f;
    }
    m_corpseDistance = distance;
    if (angle <= 0.001f) {
        printf("Warning: FOV is zero, changing to default\n");
        angle = 90.0f;
    }
    m_corpseAngle = 0.017453292f * angle;
}

CAIObject* CAIObject::CheckFieldOfViewModeObject() {
    float distance;
    float angle;
    CAIObject* object = m_seekObject;
    angle = m_fovAngle;
    distance = m_visionDistance;
    if (object->m_unknown730)
        distance *= 0.5f;
    if (object->IsCrouching())
        distance *= 0.75f;
    if (IsObjectInFieldOfView(object->m_position, distance, angle, object->IsCrouching())) {
        if (m_seekObject == m_target) {
            float z = m_seekObject->m_position.z;
            float y = m_seekObject->m_position.y;
            float x = m_seekObject->m_position.x;
            m_unknown150.x = x;
            m_unknown150.y = y;
            m_unknown150.z = z;
            m_unknown6d8 = 1;
            m_unknown731 = 1;
        }
        return m_seekObject;
    }
    return 0;
}

CAIObject* CAIObject::CheckFieldOfViewModeList() {
    CAIObject* start = m_listObject;
    CAIObject* object = Search2(this, GetListStart(), start ? start : GetListStart());
    if (!object)
        return 0;
    float distance;
    float angle;
    angle = m_listAngle;
    distance = m_listDistance;
    if (object->m_unknown730)
        distance *= 0.5f;
    if (object->IsCrouching())
        distance *= 0.75f;
    CAIObject* result;
    if (IsObjectInFieldOfView(object->m_position, distance, angle, object->IsCrouching()))
        result = object;
    else if (object == start)
        result = 0;
    else
        result = 0;
    return result;
}

inline int CAIStatus::GetVarValue(aistatus_var var) const {
    int value = 0;
    switch (var) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 8:
    case 13:
        value = m_values[var];
        break;
    case 6:
        value = s_paioAttacker->ComputeStatusVisibility(s_paioTarget);
        break;
    case 7:
        value = s_paioAttacker->ComputeStatusDistance(s_paioTarget);
        break;
    case 9:
        value = s_paioAttacker->ComputeStatusThreatValue(s_paioTarget);
        break;
    case 10:
        value = s_paioAttacker->ComputeStatusLOSValue(s_paioTarget);
        break;
    case 11:
        value = s_paioAttacker->ComputeStatusExponentialDistance(s_paioTarget);
        break;
    case 12:
        value = s_paioAttacker->ComputeStatusIsEnemy(s_paioTarget);
        break;
    }
    return value;
}

inline int CAIObject::GetAIStatusVar(aistatus_var var) const {
    return m_status.GetVarValue(var);
}

CAIObject* CAIObject::CheckFieldOfViewCorpse() {
    for (CAIObject* object = g_paioAIObjectListStart; object; object = object->m_next) {
        if (object->GetAIStatusVar((aistatus_var)13)) {
            float distance;
            float angle;
            angle = m_corpseAngle;
            distance = m_corpseDistance;
            if (object->m_unknown730)
                distance *= 0.5f;
            if (object->IsCrouching())
                distance *= 0.75f;
            if (IsObjectInFieldOfView(object->m_position, distance, angle, object->IsCrouching()))
                return object;
        }
    }
    return 0;
}

bool CAIObject::IsObjectInFieldOfView(CAIFilterRealPosition& position, float distance, float angle, bool low) {
    if (angle <= 0.001f)
        angle = 1.5707964f;
    if (distance <= 0.001f) {
        printf("Warning: IOIFOV - Vision distance is zero, changing to default\n");
        distance = 50.0f;
    }
    if ((m_flags & 8) == 8)
        return false;
    float range = distance;
    if (range <= 0.001f) {
        printf("Warning: IOIVD - Vision distance is zero, changing to default\n");
        range = 50.0f;
    }
    if (!(m_position.GetDistanceXYZReal(position) <= range))
        return false;
    CAIFilterRealVector3 look;
    CAIFilterRealVector3 eye;
    m_filter->GetLookDirection(look, eye);
    CAIFilterRealVector3 target;
    float z = position.z;
    float y = position.y;
    float x = position.x;
    target.x = x;
    target.y = y;
    target.z = z;
    target.z += 0.8f;
    CAIFilterRealVector3 direction(target);
    direction.x -= eye.x;
    direction.y -= eye.y;
    direction.z -= eye.z;
    direction.Normalize();
    look.Normalize();
    float dot = direction.x * look.x + direction.y * look.y + direction.z * look.z;
    if (dot < (float)cos(angle))
        return false;
    float standing[2] = {0.8f, 1.2f};
    float crouching[2] = {0.8f, 0.1f};
    int count = 2;
    float* heights = standing;
    if (low) {
        count = 2;
        heights = crouching;
    }
    for (int i = 0; i < count; i++) {
        float tz = position.z;
        float ty = position.y;
        float tx = position.x;
        target.x = tx;
        target.y = ty;
        target.z = tz;
        target.z += heights[i];
        if (!CAIFilterGlobal::CheckVisionLineToEnvironment(eye, target, m_filter))
            return true;
    }
    return false;
}

void CAIObject::SetupLineOfSightModeObject(CAIObject* object, float distance) {
    m_seekObject = object;
    if (distance <= 0.001f) {
        printf("Warning: SLOSMO - Vision distance is zero, changing to default\n");
        distance = 50.0f;
    }
    m_visionDistance = distance;
}

void CAIObject::SetupLineOfSightModeList(aistatus_match* matches, int count, float distance) {
    memcpy(m_list, matches, count * sizeof(aistatus_match));
    m_listCount = count;
    m_listObject = 0;
    if (distance <= 0.001f) {
        printf("Warning: SLOSML - Vision distance is zero, changing to default\n");
        distance = 50.0f;
    }
    m_listDistance = distance;
}

inline bool CAIObject::IsTargetInLineOfSight(float distance) {
    if (m_coverPoint && m_atCoverPoint) {
        bool visible = IsObjectInLineOfSightFromEye(m_target->m_position, distance, m_target->IsCrouching());
        return visible || IsThreatInLineOfSight(distance);
    }
    return IsThreatInLineOfSight(distance);
}

CAIObject* CAIObject::CheckLineOfSightModeObject() {
    CAIObject* object = m_seekObject;
    if (!object)
        return 0;
    bool visible;
    if (object == m_target) {
        visible = IsTargetInLineOfSight(m_visionDistance);
        if (visible) {
            float z = m_seekObject->m_position.z;
            float y = m_seekObject->m_position.y;
            float x = m_seekObject->m_position.x;
            m_unknown150.x = x;
            m_unknown150.y = y;
            m_unknown150.z = z;
            m_unknown6d8 = 1;
            m_unknown731 = 1;
        } else {
            m_unknown6d8 = 0;
        }
    } else {
        float distance = m_visionDistance;
        if (object->m_unknown730)
            distance *= 0.5f;
        if (object->IsCrouching())
            distance *= 0.75f;
        visible = IsObjectInLineOfSight(object->m_position, distance, object->IsCrouching());
    }
    if (visible)
        return m_seekObject;
    return 0;
}

CAIObject* CAIObject::CheckLineOfSightModeList() {
    CAIObject* start = m_listObject;
    CAIObject* object = FindListObject();
    if (!object)
        return 0;
    float distance = m_listDistance;
    if (object->m_unknown730)
        distance *= 0.5f;
    if (object->IsCrouching())
        distance *= 0.75f;
    CAIObject* result;
    if (IsObjectInLineOfSight(object->m_position, distance, object->IsCrouching()))
        result = object;
    else if (object == start)
        result = 0;
    else
        result = 0;
    return result;
}

bool CAIObject::IsObjectInLineOfSight(CAIFilterRealPosition& position, float distance, bool low) {
    if ((m_flags & 8) == 8)
        return false;
    float range = distance;
    if (range <= 0.001f) {
        printf("Warning: IOIVD - Vision distance is zero, changing to default\n");
        range = 50.0f;
    }
    if (!(m_position.GetDistanceXYZReal(position) <= range))
        return false;
    CAIFilterRealVector3 unused;
    CAIFilterRealVector3 eye;
    m_filter->GetLookDirection(unused, eye);
    float standing[2] = {0.8f, 1.2f};
    float crouching[2] = {0.8f, 0.1f};
    int count = 2;
    float* heights = standing;
    if (low) {
        count = 2;
        heights = crouching;
    }
    for (int i = 0; i < count; i++) {
        CAIFilterRealPosition target;
        target = position;
        target.z += heights[i];
        if (!CAIFilterGlobal::CheckVisionLineToEnvironment(eye, target, m_filter))
            return true;
    }
    return false;
}

inline bool CAIObject::IsObjectInLineOfSightFromEye(CAIFilterRealPosition& position, float distance, bool low) {
    if ((m_flags & 8) == 8)
        return false;
    float range = distance;
    if (range <= 0.001f) {
        printf("Warning: IOIVD - Vision distance is zero, changing to default\n");
        range = 50.0f;
    }
    if (!(m_position.GetDistanceXYZReal(position) <= range))
        return false;
    float standing[2] = {0.8f, 1.2f};
    float crouching[2] = {0.8f, 0.1f};
    int count = 2;
    float* heights = standing;
    if (low) {
        count = 2;
        heights = crouching;
    }
    for (int i = 0; i < count; i++) {
        CAIFilterRealVector3 target;
        float y;
        float z = position.z;
        y = position.y;
        float x = position.x;
        target.x = x;
        target.y = y;
        target.z = z;
        target.z += heights[i];
        if (!CAIFilterGlobal::CheckVisionLineToEnvironment(m_peekLocation, target, m_filter))
            return true;
    }
    return false;
}

void CAIObject::SetupVisionSeekingMode(CAIObject* object, CAIFilterRealPosition& position, float distance) {
    m_seekPosition = position;
    m_seekObject = object;
    if (distance <= 0.001f) {
        printf("Warning: SVSM - Vision distance is zero, changing to default\n");
        distance = 50.0f;
    }
    m_visionDistance = distance;
    CAIFilterRealVector3 eye;
    float z = m_position.z;
    float y = m_position.y;
    float x = m_position.x;
    eye.x = x;
    eye.y = y;
    eye.z = z;
    eye.z += 1.5f;
    const CAIFilterRealPosition* e = &eye;
    m_seekDirection.x = position.x - e->x;
    m_seekDirection.y = position.y - e->y;
    m_seekDirection.z = position.z - e->z;
    m_seekDirection.z = 0.0f;
    float sideways = m_seekDirection.x;
    m_seekDirection.x = m_seekDirection.y;
    m_seekDirection.y = -sideways;
    float length = sqrtf(m_seekDirection.x * m_seekDirection.x + m_seekDirection.y * m_seekDirection.y +
                         m_seekDirection.z * m_seekDirection.z);
    if (length != 0.0f) {
        m_seekDirection.x *= 1.0f / length;
        m_seekDirection.y *= 1.0f / length;
        m_seekDirection.z *= 1.0f / length;
    }
    m_seekSideways = -0.25f;
    m_seekUp = -0.75f;
}

CAIObject* CAIObject::CheckVisionSeekingMode() {
    for (int i = 0; i < 2; i++) {
        CAIFilterRealVector3 eye;
        CAIFilterRealPosition target;
        m_seekSideways = MathFunRandomRealSigned(-0.25f, 0.25f);
        m_seekUp = MathFunRandomRealSigned(-0.75f, 0.75f);
        target.x = m_seekSideways * m_seekDirection.x + m_seekPosition.x;
        target.y = m_seekSideways * m_seekDirection.y + m_seekPosition.y;
        target.z = m_seekUp + m_seekPosition.z;
        float z = m_position.z;
        float y = m_position.y;
        float x = m_position.x;
        eye.x = x;
        eye.y = y;
        eye.z = z;
        eye.z += 1.5f;
        if (!CAIFilterGlobal::CheckVisionLineToEnvironment(eye, target, m_filter)) {
            float distance = m_visionDistance;
            if (distance <= 0.001f) {
                printf("Warning: IOIVD - Vision distance is zero, changing to default\n");
                distance = 50.0f;
            }
            if (m_position.GetDistanceXYZReal(m_seekPosition) <= distance)
                return m_seekObject;
        }
    }
    return 0;
}

bool CAIObject::IsObjectReachable(const CAIFilterRealPosition& target) {
    CAIFilterRealPosition from((const CVector3&)m_position);
    from.z += 0.4f;
    float z = target.z;                         // the copy in the original's load order (decision (cu))
    float y = target.y;
    CAIFilterRealPosition to(target.x, y, z);
    to.z += 0.4f;
    return !CAIFilterGlobal::CheckCollisionLineToEnvironment(from, to, m_filter);
}

/* inferred: the square root taken in place (as sqrtf) */
inline void SqrtInPlace(float& x)
{
    const double _half = .5;
    const double _three = 3.0;
    volatile float y;
    if (x > 0.0f)
    {
        double guess = __frsqrte((double)x);
        guess = _half*guess*(_three - guess*guess*x);
        guess = _half*guess*(_three - guess*guess*x);
        guess = _half*guess*(_three - guess*guess*x);
        y = (float)(x*guess);
        x = y;
    }
}

void CAIObject::PropagateSoundToAllObjects(const CAIFilterSoundInfo& info, CAIObject* object) {
    for (; object; object = object->m_next) {
        if (info.m_source == object->m_filter)
            continue;
        float range = object->m_parameters.m_hearing * info.m_volume;
        float dx = object->m_position.x - info.x;
        float dy = object->m_position.y - info.y;
        float dz = object->m_position.z - info.z;
        float distance = dx * dx + dy * dy + dz * dz;
        if (distance < range * range) {
            SoundEventView* event = (SoundEventView*)BSEventGetEventMemoryBlock(sizeof(SoundEventView));
            event->x = info.x;
            event->y = info.y;
            event->z = info.z;
            event->type = info.m_type;
            SqrtInPlace(distance);
            event->volume = info.m_volume * (1.0f / distance);
            event->notSound51 = info.m_sound != 51;
            event->value = info.m_value2c;
            if (info.m_source && !(AreEnemyTeams(object->m_team, info.m_source->m_aiObject->m_team) ? 15 : 0))
                event->status = 0;
            else
                event->status = info.m_status;
            unsigned short sound = info.m_sound;
            int delay = MathFunRandomReal(10.0f, 60.0f);
            BSRegisterTimerEvent(delay, sound, object->m_filter->m_script, event, (ETimerReplaceMethod)1);
        }
    }
}

TriggerObject_struct* CAIObject::ChooseMMGPoint() {
    TriggerObject_struct* trigger;
    TriggerObject_struct* chosen = 0;
    float best = 25.0f;
    for (trigger = g_pTriggerObjects; trigger != g_pTriggerObjects + g_pNumTriggers; trigger++) {
        /* the tests read the core through the trigger (its register order) */
        if (trigger->core->type == 5 && trigger->core->crc == 0x5b607813 && !(trigger->flags & 1)) {
            MOH_core_Struct* core = trigger->core;
            CAIFilterRealPosition position;
            float y;
            float z = core->position[2];
            y = core->position[1];
            float x = core->position[0];
            position.x = x;
            position.y = y;
            position.z = z;
            CMatrix matrix;
            core->rotation.GetMatrix(matrix);
            CVector3 forward;
            forward = matrix.GetRow(1);
            forward.Normalize();
            if (m_target) {
                CVector3 delta;
                delta.d.v[0] = m_target->m_position.x - position.x;
                delta.d.v[1] = m_target->m_position.y - position.y;
                delta.d.v[2] = m_target->m_position.z - position.z;
                delta.Normalize();
                if (delta.Dot(forward) < 0.866f)
                    continue;
            }
            CAIObject* object;
            bool occupied = false;
            for (object = g_paioAIObjectListStart; object; object = object->m_next) {
                if (object != this && (!object->m_team || object->m_team != m_team) &&
                    position.GetDistanceXYZReal(object->m_position) < 5.0f) {
                    occupied = true;
                    break;
                }
            }
            if (!occupied) {
                float distance = m_position.GetDistanceXYZReal(position);
                if (distance < best) {
                    chosen = trigger;
                    best = distance;
                }
            }
        }
    }
    return chosen;
}

bool CAIObject::ShouldILeaveMMG(TriggerObject_struct* trigger) {
    if (m_target && m_unknown6d8) {
        MOH_core_Struct* core = trigger->core;
        CAIFilterRealPosition position;
        float x;
        float y;
        float z;
        z = core->position[2];
        y = core->position[1];
        x = core->position[0];
        position.x = x;
        position.y = y;
        position.z = z;
        CMatrix matrix;
        core->rotation.GetMatrix(matrix);
        CVector3 forward;
        forward = matrix.GetRow(1);
        forward.Normalize();
        CVector3 delta;
        delta.d.v[0] = m_target->m_position.x - position.x;
        delta.d.v[1] = m_target->m_position.y - position.y;
        delta.d.v[2] = m_target->m_position.z - position.z;
        delta.Normalize();
        if (delta.Dot(forward) < 0.866f)
            return true;
    }
    return false;
}

__declspec(weak) bool CAIObject::IsPlayer() const {
    return false;
}

__declspec(weak) bool CAIObject::IsCrouching() const {
    return false;
}
