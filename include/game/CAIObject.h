// CAIObject: one AI-driven object (the AI-side state of a soldier, a tank or the player); its CAIFilter object links it to
// the game object. Shared by every file that uses it.
//
// From the original: the name, the functions and the virtual table's order. The size, 0x738 bytes, is where the derived
// classes' members start. Inferred: the result types, the members and their names (from AIObject.cpp, the filters in
// AIFilter.cpp and the script functions in bsbifunc.cpp) and the types named ...View.
#ifndef GAME_CAIOBJECT_H
#define GAME_CAIOBJECT_H

#include "game/CVector3.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CAIFilterRealVector3.h"
#include "game/CAIFilterRealEulerDirection.h"
#include "game/CAIFilterGlobal.h"
#include "game/CAIStatus.h"
#include "game/CAISplinePathTraversal.h"
#include "game/CSearchNode.h"
#include "game/CObstacleAvoidance.h"

class CAIFilterObject;
class CAIFilterSoundInfo;
class CAIObject;
class CAISplinePath;
class CCoverPoint;
class CPathNode;
class ISceneNode;
struct BSObject;
struct BS_STRUCT_Vector_struct;
struct TriggerObject_struct;

#ifndef GAME_CAIOBJECT_ENUMS
#define GAME_CAIOBJECT_ENUMS
enum EMovePointType {};
enum ECollisionTestDirection {};
#endif

/* inferred: the AI tuning parameters and the walk state, with their defaults */
class CAIObjectParameters {
public:
    CAIObjectParameters()
        : m_searchScale(0.4f), m_unknown04(0.08726646f), m_trackPeriod(2.0f), m_trackSpread(2.0f), m_unknown14(20.0f),
          m_sightDistance(30.0f), m_hearing(20.0f), m_moveMode(0), m_nextCheck(0.0f), m_state(0) {}
    ~CAIObjectParameters();

    float m_searchScale;
    float m_unknown04;
    float m_trackPeriod;
    float m_trackSpread;
    unsigned char unknown10[4];
    float m_unknown14;
    float m_sightDistance;
    unsigned char unknown1c[4];
    float m_hearing;
    int m_unknown24;                        // copied to the third status variable
    int m_moveMode;                         // +0x28: the walk in progress (0: none)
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

/* inferred: a second-order tracking filter (value, rate, two coefficients); AIObject.cpp, the only user, defines the
   inline functions */
struct CAIFilterTrackView {
    inline void Setup(float a, float b, const CAIFilterRealVector3& value, const CAIFilterRealVector3& rate);
    inline void Update(const CAIFilterTrackVector& target, const CAIFilterTrackVector& targetRate, float dt);
    inline void Update2(const CAIFilterTrackVector& target, const CAIFilterTrackVector& targetRate, float dt);

    CAIFilterTrackVector m_value;
    CAIFilterTrackVector m_rate;
    float m_a;
    float m_b;
};

class CAIObject {
public:
    CAIObject();
    virtual ~CAIObject();
    virtual void PreUpdate();
    virtual void Update(float);
    virtual bool IsCrouching() const;
    virtual bool IsPlayer() const;

    void Init();
    static void ResetGlobalList();
    static CAIObject* GetGlobalListStart();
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
    CAIObject* CheckVisionSeekingMode();
    void SetupVisionSeekingMode(CAIObject*, CAIFilterRealPosition&, float);
    bool IsObjectInLineOfSight(CAIFilterRealPosition&, float, bool);
    bool IsObjectInLineOfSightFromEye(CAIFilterRealPosition&, float, bool);
    bool IsTargetInLineOfSight(float);
    CAIObject* CheckLineOfSightModeList();
    CAIObject* CheckLineOfSightModeObject();
    void SetupLineOfSightModeList(aistatus_match*, int, float);
    void SetupLineOfSightModeObject(CAIObject*, float);
    bool IsObjectInFieldOfView(CAIFilterRealPosition&, float, float, bool);
    CAIObject* CheckFieldOfViewCorpse();
    int GetAIStatusVar(aistatus_var) const;
    int ComputeStatusIsEnemy(CAIObject*);
    int ComputeStatusLOSValue(CAIObject*);
    int ComputeStatusThreatValue(CAIObject*);
    int ComputeStatusExponentialDistance(CAIObject*);
    int ComputeStatusDistance(CAIObject*);
    int ComputeStatusVisibility(CAIObject*);
    CAIObject* CheckFieldOfViewModeList();
    CAIObject* CheckFieldOfViewModeObject();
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
    bool StartCoverPointWalkToStored(bool);
    void CommitCoverPointWalkToStored();
    void SetCoverPoint(int, bool);
    CCoverPoint* StoreClosestCoverPoint();
    CCoverPoint* ChooseCoverPoint(ECoverPointSelectionType, const ISceneNode*, float, float);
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
    /* inferred inline helpers; AIObject.cpp, the only user, defines them */
    inline CAIObject* FindListObject();
    inline CAIObject* SearchList(CAIObject* object, CAIObject* first);
    inline bool IsThreatInLineOfSight(float distance);
    inline bool CanSee(CAIObject* other, float distance);
    inline void MoveTo(const CAIFilterRealPosition& p);
    inline void MoveTo(float x, float y, float z);
    CVector3 GetVelocity() const { return (const CVector3&)m_velocity; }    // inferred from bsbifunc.cpp
    unsigned long GetStatusFlags() const { return m_statusFlags; }          // inferred from ObstacleAvoidance.cpp

    CAIObject* m_next;                      // +0x004: the next object of the global list
    CAIFilterObject* m_filter;
    float m_updateTime;                     // +0x00c: the global filter's time of the last update
    float m_targetTime;
    unsigned char m_team;                   // +0x014
    unsigned char m_kind;                   // 4 soldier, 5 player, 7 tank (AIFilter.cpp); the second status variable
    short m_propId;                         // the trigger record's (MOH_core_Struct)
    CAIFilterRealVector3 m_position;        // +0x018
    CAIFilterRealPosition m_previousPosition;
    CAIFilterRealVector3 m_snapPosition;    // +0x038: where the object is put at once (a script's snap, a cover point)
    float m_snapYaw;                        // +0x048
    bool m_snapTurn;                        // +0x04c: also turn by m_snapYaw
    unsigned char unknown04d[3];
    CAIFilterRealVector3 m_moveTarget;      // +0x050
    CAIFilterRealEulerDirection m_angles;   // +0x060
    unsigned char unknown06c[4];
    CAIFilterRealVector3 m_forward;         // +0x070
    CAIFilterRealVector3 m_left;
    CAIFilterRealVector3 m_up;
    float m_speed;                          // +0x0a0
    unsigned char unknown0a4[4];
    CAIFilterRealVector3 m_velocity;        // +0x0a8
    float m_bulletSpeed;                    // +0x0b8
    float m_bulletTime;                     // 1 / m_bulletSpeed
    bool m_nonAITarget;                     // +0x0c0: the target is a script object (SetNonAITarget)
    unsigned char unknown0c1[3];
    CAIObject* m_target;                    // +0x0c4
    CAIFilterTrackView m_positionFilter;    // +0x0c8
    CAIFilterRealPosition m_aimPoint;       // +0x0f0
    CAIFilterTrackView m_offsetFilter;      // +0x100
    CAIFilterTrackView m_velocityFilter;    // +0x128
    CAIFilterRealPosition m_lookPoint;      // +0x150: where the target was last seen, or a script's point
    float m_reactionTime;                   // +0x160
    unsigned char unknown164[4];
    CAIObjectVectorView m_unknown168;
    unsigned char unknown174[4];
    CAIObjectVectorView m_unknown178;
    unsigned char unknown184[36];
    unsigned int m_flags;                   // +0x1a8
    unsigned int m_previousFlags;
    unsigned long m_statusFlags;            // +0x1b0
    CAIStatus m_status;                     // +0x1b4
    int m_targetedCount;                    // +0x1ec: how many AI objects have this one as their target
    CAIObjectParameters m_parameters;       // +0x1f0
    CAISplinePathTraversal m_spline;        // +0x230
    CSearchNodeList m_searchNodes;
    CPathNode* m_startNode;                 // +0x264
    CPathNode* m_endNode;
    CPathNode* m_nextNode;
    CAIObject* m_followObject;              // +0x270
    unsigned char unknown274[4];
    CAIFilterRealPosition m_walkDestination;
    float m_nextRepath;                     // +0x288
    bool m_walkArrived;
    unsigned char unknown28d[3];
    CCoverPoint* m_coverPoint;              // +0x290
    COVERPOINT_TYPE m_coverType;
    CAIFilterRealVector3 m_coverPosition;
    CCoverPoint* m_chosenCoverPoint;        // +0x2a8
    bool m_checkCover;
    unsigned char unknown2ad[3];
    CAIFilterRealPosition m_peekLocation;
    bool m_atCoverPoint;                    // +0x2c0
    unsigned char unknown2c1[3];
    float m_nextCoverCheck;
    CAIFilterRealVector3 m_arbitraryPoint;  // +0x2c8
    int m_arbitraryPointType;
    float m_walkStopDistance;
    CAIFilterRealPosition* m_arbitraryPointOut; // +0x2e0: the script's vector, kept up to date
    bool m_avoidObstacles;
    unsigned char unknown2e5[3];
    CObstacleAvoidance m_obstacleAvoidance; // +0x2e8
    CAIFilterRealPosition m_avoidanceTarget; // +0x688
    CAIObject* m_listObject;
    CAIObject* m_seekObject;
    unsigned char unknown6a0[16];
    CAIFilterRealPosition m_seekPosition;
    CAIFilterRealPosition m_seekDirection;
    float m_seekSideways;
    float m_seekUp;
    bool m_targetSeen;                      // +0x6d8
    unsigned char unknown6d9[3];
    float m_listDistance;
    float m_visionDistance;
    float m_corpseDistance;
    float m_fovAngle;                       // +0x6e8
    float m_listAngle;
    float m_corpseAngle;
    aistatus_match m_list[4];
    int m_listCount;
    int m_aimMode;                          // +0x728
    int m_aimChoice;
    bool m_inShadow;                        // +0x730: seen from half the distance
    bool m_lookPointSet;
};

#endif
