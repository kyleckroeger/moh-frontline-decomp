// AIFilter.cpp, the whole file (0x8005a410-0x8005de58): the layer between the game's objects and the AI. A CAIFilterObject
// belongs to a game-side doodad (soldier, tank or player) and owns the CAIObject that thinks for it: every frame it
// copies the game object's state into the AI object, lets that update, and copies the results back. CAIFilterGlobal is
// what the AI asks about the level: lines of sight and collision, waypoints, cover points, A* path nodes, spline paths
// and sounds.
//
// The source is in reverse image order (deferred inlining): the derived filters' destructors expand
// ~CAIFilterObject, which comes after them in the image.
//
// From the original: the classes, functions and global objects (mangled names, RTTI names, symbols). Inferred: the
// members and their names, the result types, the inline helpers, and the AI object classes below (members by offset,
// sizes from the allocations; AIObject.cpp has the fuller CAIObject).
extern "C" {
#include <math.h>
}

class CAIObject;
class CCollision;
class CDrawContext;
class CPathNode;
class CPathNodeList;
struct aistatus_match;
struct BPDPathFindingNode;

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CLine3.h"
#include "game/ISceneNode.h"
#include "game/IVolume.h"
#include "game/CVolFiber.h"
#include "game/CCollision.h"
#include "game/IVisitor.h"
#include "game/CScene.h"
#include "game/DwiContainers.h"
#include "game/CAnimObject.h"
#include "game/CPlayerObject.h"
#include "game/CSoldierObject.h"
#include "game/CTankObject.h"
#include "game/CWeapon.h"
#include "game/BPDRecords.h"
#include "game/PropBSP.h"
#include "game/BSObject.h"
#include "game/BSGO_Basic.h"
#include "game/BSGO_Player.h"
#include "game/BSGO_Soldier.h"
#include "game/BSGO_Tank.h"
#include "game/TriggerObject_struct.h"
#include "game/CPathNode.h"
#include "game/CSearchNode.h"
#include "game/CAISplinePath.h"
#include "game/CAISplinePathManager.h"
#include "game/CAIPlayerDoodad.h"
#include "game/CAISoldierDoodad.h"
#include "game/CAITankDoodad.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CAIFilterRealVector3.h"
#include "game/CAIFilterObject.h"
#include "game/CAIFilterSoldierObject.h"
#include "game/CAIFilterPlayerObject.h"
#include "game/CAIFilterGlobal.h"

struct _aifilter_simple_v3 {
    float x;
    float y;
    float z;
};

// Inferred: a sound's source and priority.
class CAIFilterSoundInfo {
public:
    int source;
    unsigned char unknown04[20];
    unsigned short priority;
};

// A sound heard lately (the name from the fast_vec<NoiseInfo> destructor; the members inferred).
struct NoiseInfo {
    unsigned int source;
    unsigned short priority;
    float time;
};

// A direction as Euler angles; the members inferred.
class CAIFilterRealEulerDirection {
public:
    void CalculateAngleDiff(const CAIFilterRealPosition&, const CAIFilterRealPosition&, float*, float*) const;

    float pitch;
    float roll;
    float yaw;
};

class CPathNodeList {
public:
    CPathNodeList(void*, BPDPathFindingNode*, int);
    void DisableCollidingNodes(const IVolume*);
    void EnableAll();
    CPathNode* GetClosestNode(const CAIFilterRealPosition&, const CAIFilterRealVector3&) const;
    CPathNode* GetPathNodeByID(int) const;
    CPathNode* GreedySearchAwayFromPoint(const CAIFilterRealPosition&, const CAIFilterRealPosition&, float) const;

    unsigned char unknown00[8];
};

// A cover point is its trigger-table entry.
class CCoverPoint {
public:
    void Invalidate();
    COVERPOINT_TYPE GetAvailablePeekPosition() const;
    void GetModifiedPosition(CAIFilterRealVector3&, COVERPOINT_TYPE) const;
    bool ProvidesCover(const CAIFilterRealPosition&, const CAIFilterRealPosition*, const CAIObject*) const;
    COVERPOINT_WALK_MODE CheckLineCollision(const CAIFilterRealPosition&, const CAIFilterRealPosition&,
                                            CAIFilterRealPosition*) const;
};

class CAIObject {
public:
    virtual ~CAIObject();
    virtual void PreUpdate();
    virtual void Update(float);
    virtual bool IsCrouching() const;
    virtual bool IsPlayer() const;

    static CAIObject* GetGlobalListStart();
    static void ResetGlobalList();
    static void PropagateSoundToAllObjects(const CAIFilterSoundInfo&, CAIObject*);
    void SetLocation(CAIFilterRealPosition&);
    void SetLocation(float, float, float);
    void SetCoordinateAxisDirection(CAIFilterRealVector3&, CAIFilterRealVector3&, CAIFilterRealVector3&);
    void SetCoordinateAxisDirection(float, float, float, float, float, float, float, float, float);
    bool IsObjectInFieldOfView(CAIFilterRealPosition&, float, float, bool);
    bool ShouldILeaveMMG(TriggerObject_struct*);
    TriggerObject_struct* ChooseMMGPoint();

    CAIObject* m_next;
    CAIFilterObject* m_filter;
    float m_unknown00c;
    unsigned char unknown010[4];
    unsigned char m_team;                       // +0x014
    unsigned char m_unknown015;
    short m_unknown016;
    CAIFilterRealPosition m_location;           // +0x018
    CAIFilterRealPosition m_previousLocation;
    CAIFilterRealPosition m_destination;
    float m_yawChange;                          // +0x048
    bool m_changeYaw;
    unsigned char unknown04d[3];
    CVector3 m_moveTarget;                      // +0x050
    unsigned char unknown060[64];
    float m_speed;                              // +0x0a0
    unsigned char unknown0a4[4];
    float m_velocity[3];                        // +0x0a8
    unsigned char unknown0b4[4];
    float m_bulletSpeed;                        // +0x0b8
    float m_bulletTime;
    unsigned char unknown0c0[4];
    CAIObject* m_target;                        // +0x0c4
    CVector3 m_unknown0c8;
    unsigned char unknown0d8[24];
    CVector3 m_aimPoint;                        // +0x0f0
    unsigned char unknown100[168];
    unsigned int m_flags;                       // +0x1a8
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
    int m_moveMode;                             // +0x218
    unsigned char unknown21c[200];
    bool m_avoidObstacles;                      // +0x2e4
    unsigned char unknown2e5[931];
    CVector3 m_avoidanceTarget;                 // +0x688
    unsigned char unknown698[80];
    float m_fovAngle;                           // +0x6e8
    unsigned char unknown6ec[60];
    int m_aimMode;                              // +0x728
    unsigned char unknown72c[4];
    bool m_unknown730;
    unsigned char unknown731[7];
};

class CAISoldierObject : public CAIObject {
public:
    CAISoldierObject(void*);
    static void* operator new(unsigned long, void*);
    void SetUpperLocation(CAIFilterRealPosition&);
    CAIObject* ChooseTarget(CAIObject*, float);
    void SetupTargetMatchList(aifilter_target_mode, aistatus_match*, int);
    void ResetTargetMatchList(aifilter_target_mode);

    float m_aimOffset[3];                       // +0x738
    unsigned char unknown744[36];
    float m_health;                             // +0x768
    float m_maxHealth;
    aifilter_target_mode m_targetMode;          // +0x770
    unsigned char unknown774[84];
};

class CAITankObject : public CAIObject {
public:
    CAITankObject(void*);
    static void* operator new(unsigned long, void*);
    CAIObject* ChooseTarget(CAIObject*, float);
    void SetupTargetMatchList(aifilter_target_mode, aistatus_match*, int);
    void ResetTargetMatchList(aifilter_target_mode);

    float m_health;                             // +0x738
    float m_maxHealth;
    aifilter_target_mode m_targetMode;          // +0x740
    unsigned char unknown744[100];
};

class CAIPlayerObject : public CAIObject {
public:
    CAIPlayerObject(void*);

    float m_health;                             // +0x738
    float m_maxHealth;
};

// The tank's filter. It is constructed in place in its owner (AITankDoodad.cpp), with the AI object's memory right
// after it, and never deleted, so the empty operator delete is inferred.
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

// Tests every static object against a fiber. Inferred: the members; m_hitResult is what Visit returns on a hit (true stops
// the walk), m_vision also lets collision ids 15 and 17 pass, and a positive m_distance keeps the nearest hit's distance.
class MechanicCollisionChecker : public dwi::IVisitor<ISceneNode> {
public:
    MechanicCollisionChecker(const CVolFiber& fiber, float distance, ISceneNode* skip, bool hitResult = false,
                             bool vision = false)
        : m_fiber(fiber), m_hitResult(hitResult), m_vision(vision), m_distance(distance), m_nearest(distance),
          m_skip(skip) {}
    virtual ~MechanicCollisionChecker() {}
    virtual bool Visit(ISceneNode&);

    unsigned char unknown04[12];
    CVolFiber m_fiber;
    bool m_hitResult;
    bool m_vision;
    float m_distance;
    float m_nearest;
    ISceneNode* m_skip;
};

extern CScene g_scene;

int GetFrameCount();
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
float MathFunAtan2F(float, float);
void MathFunRotateAboutZ(float*, float*, float);
float MathFunNormalizeAngleNegativePiToPi(float);
bool MathFunCloseToZero(float, float);

CAIFilterGlobal g_aigAIFilterGlobalObject;
static NoiseInfo recent_sounds_mem[16];  // the storage of recent_sounds
static dwi::fast_vec<NoiseInfo> recent_sounds(recent_sounds_mem, 16, 0);
float CAIFilterGlobal::s_rNextSoundPropagateTime;

// Inferred: the look matrix's forward row and position (each through a by-value vector temporary).
inline void SetLookVectors(const CMatrix& look, CAIFilterRealVector3& forward, CAIFilterRealVector3& up) {
    forward = look.front;
    up = look.pos;
}

// Weak in the original, as the next two: the headers only declare them.
__declspec(weak) void CAIFilterSoldierObject::GetLookDirection(CAIFilterRealVector3& forward, CAIFilterRealVector3& up) {
    CAISoldierDoodad* doodad = (CAISoldierDoodad*)m_gameObject;
    CMatrix look;
    doodad->m_soldier->GetLookMatrix(look);
    SetLookVectors(look, forward, up);
}

__declspec(weak) void CAIFilterSoldierObject::SetMoveTarget(const CAIFilterRealPosition& target) {
    ((CAISoldierDoodad*)m_gameObject)->m_soldier->SetMoveTarget((const CVector3&)target);
}

__declspec(weak) void CAIFilterTankObject::GetLookDirection(CAIFilterRealVector3& forward, CAIFilterRealVector3& up) {
    CAITankDoodad* doodad = (CAITankDoodad*)m_gameObject;
    CMatrix look;
    doodad->m_tank->GetLookMatrix(look);
    SetLookVectors(look, forward, up);
}

CAIFilterGlobal::~CAIFilterGlobal() {
}

void CAIFilterGlobal::UpdateFromGlobals(float frames) {
    m_frame = GetFrameCount();
    m_time += 0.016666668f * frames;
}

void CAIFilterGlobal::UpdateToGlobals() {
}

// Drops the sounds older than a second, ignores a sound whose source was already heard at the same or a higher priority,
// keeps the list below 15 by dropping the oldest, then tells every AI object.
void CAIFilterGlobal::PropagateSoundToAllObjects(const CAIFilterSoundInfo& info) {
    NoiseInfo noise;
    noise.source = info.source;
    float now = g_aigAIFilterGlobalObject.m_time;
    noise.priority = info.priority;
    noise.time = now;
    NoiseInfo* it = recent_sounds.begin();
    while (it != recent_sounds.end()) {
        if (now - it->time > 1.0f)
            recent_sounds.erase(it);
        else
            it++;
    }
    bool skip = false;
    for (it = recent_sounds.begin(); it != recent_sounds.end(); it++) {
        if (it->source == noise.source)
            break;
    }
    if (it != recent_sounds.end()) {
        if (noise.priority <= it->priority)
            skip = true;
        else
            recent_sounds.erase(it);
    }
    if (!skip) {
        while (recent_sounds.size() >= 15) {
            NoiseInfo* oldest = recent_sounds.begin();
            for (it = oldest + 1; it != recent_sounds.end(); it++) {
                if (it->time < oldest->time)
                    oldest = it;
            }
            recent_sounds.erase(oldest);
        }
        CAIObject* list = CAIObject::GetGlobalListStart();
        CAIObject::PropagateSoundToAllObjects(info, list);
        recent_sounds.push_back(noise);
        s_rNextSoundPropagateTime = 1.0f + g_aigAIFilterGlobalObject.m_time;
    }
}

inline void ChangeEndian(int& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
#endif
}

inline void SwapPoint(_aifilter_simple_v3* point) {
    ChangeEndian(*reinterpret_cast<int*>(&point->x));
    ChangeEndian(*reinterpret_cast<int*>(&point->y));
    ChangeEndian(*reinterpret_cast<int*>(&point->z));
}

// Relocates each path's points, swaps their bytes in place and generates the splines.
void CAIFilterGlobal::CreateSplinePathManager(void* base, BPDPolyPath* paths, int count) {
    if (count) {
        m_splines = new CAISplinePathManager(count);
        m_splines->AllocateGenerateBuffers();
        int i;
        BPDPolyPath* p = paths;
        for (i = 0; i < count; i++, p++) {
            p->points = GAME_FROM_ADDR32(_aifilter_simple_v3, GAME_ADDR32(base) + GAME_ADDR32(p->points));
            for (int j = 0; j < p->count; j++) {
                SwapPoint(&p->points[j]);
            }
            m_splines->GenerateSplinePath(i, p->id, p->count, p->points);
        }
        m_splines->FreeGenerateBuffers();
    }
}

void CAIFilterGlobal::ResetSplinePathManager(void*, BPDPolyPath*, int) {
    CSearchNode::Reset();
    recent_sounds.clear();
    CAIObject::ResetGlobalList();
}

// Inferred inline: the path with an id (the one after the last if none has it).
inline CAISplinePath* CAISplinePathManager::GetPath(unsigned long id) {
    unsigned long i;
    for (i = 0; i < m_count; i++) {
        if (id == m_paths[i].m_id)
            break;
    }
    return &m_paths[i];
}

// The alternate set's ids are 0x1000000 higher.
CAISplinePath* CAIFilterGlobal::GetSplinePath(unsigned long id, bool alternate) const {
    if (alternate)
        id += 0x1000000;
    return m_splines->GetPath(id);
}

void CAIFilterGlobal::CreateAStarPathNodeList(void* memory, BPDPathFindingNode* nodes, int count) {
    if (count)
        m_pathNodes = new CPathNodeList(memory, nodes, count);
}

CPathNode* CAIFilterGlobal::GetAStarPathNodeByIndex(int index) const {
    CPathNode* node = 0;
    if (m_pathNodes)
        node = m_pathNodes->GetPathNodeByID(index);
    return node;
}

CPathNode* CAIFilterGlobal::GetClosestAStarPathNode(const CAIFilterRealPosition& position,
                                                     const CAIFilterRealVector3& direction) const {
    return m_pathNodes->GetClosestNode(position, direction);
}

void CAIFilterGlobal::EnableAllAStarPathNodes() {
    m_pathNodes->EnableAll();
}

void CAIFilterGlobal::DisableCollidingAStarPathNodes(const IVolume* volume) {
    m_pathNodes->DisableCollidingNodes(volume);
}

// Inferred inline: the next cover-point waypoint (type 5, CRC 0x9101c906)
// from a trigger entry on; the cover point is the trigger entry itself.
static inline CCoverPoint* FindCoverPoint(TriggerObject_struct* trigger) {
    TriggerObject_struct* end = g_pTriggerObjects + g_pNumTriggers;
    for (; trigger < end; trigger++) {
        if (trigger->core->type == 5 && trigger->core->crc == 0x9101c906)
            return (CCoverPoint*)trigger;
    }
    return 0;
}

// Inferred inline: the same search from the entry after a given one.
static inline CCoverPoint* FindNextCoverPoint(TriggerObject_struct* trigger) {
    TriggerObject_struct* end = g_pTriggerObjects + g_pNumTriggers;
    for (trigger++; trigger < end; trigger++) {
        if (trigger->core->type == 5 && trigger->core->crc == 0x9101c906)
            return (CCoverPoint*)trigger;
    }
    return 0;
}

// Inferred inline: the cover point at a position of the walk through a leaf:
// its own cover points first, then the level's cover points from the start.
static inline CCoverPoint* CoverPointAt(const _PropBSPLeaf* leaf, int& index, CCoverPoint* previous) {
    if (index < leaf->coverCount)
        return (CCoverPoint*)&g_pTriggerObjects[leaf->covers[index]];
    if (index == leaf->coverCount)
        return FindCoverPoint(g_pTriggerObjects);
    return FindNextCoverPoint((TriggerObject_struct*)previous);
}

// Inferred inline: advances the walk (the index starts at -1).
static inline CCoverPoint* NextCoverPoint(const _PropBSPLeaf* leaf, int& index, CCoverPoint* previous) {
    index++;
    return CoverPointAt(leaf, index, previous);
}

// Every cover point with the id.
void CAIFilterGlobal::InvalidateCoverPointByID(int id) {
    for (CCoverPoint* point = FindCoverPoint(g_pTriggerObjects); point;
         point = FindCoverPoint((TriggerObject_struct*)point + 1)) {
        if (((TriggerObject_struct*)point)->core->field38 == id)
            point->Invalidate();
    }
}

CCoverPoint* CAIFilterGlobal::GetCoverPointByIndex(int index) const {
    TriggerObject_struct* point = g_pTriggerObjects;
    point += index;
    return (CCoverPoint*)point;
}

int CAIFilterGlobal::GetCoverPointIndex(CCoverPoint* point) const {
    return (TriggerObject_struct*)point - g_pTriggerObjects;
}

// The closest cover point within the range (squared, in x/y) that has a free peek position, belongs to no team or the AI's,
// covers from the threat if there is one and, when a walk mode is asked for, can be walked to.
CCoverPoint* CAIFilterGlobal::GetClosestUsableCoverPoint(const _PropBSPLeaf* leaf, const CAIFilterRealPosition& from,
                                                         const CAIFilterRealPosition* threat, COVERPOINT_WALK_MODE* walkMode,
                                                         COVERPOINT_TYPE* type, CAIFilterRealPosition* walkPosition,
                                                         float range, CAIObject* ai) const {
    float distance;
    float closest;
    float dy;
    float dx;
    unsigned char team = ai ? ai->m_team : 0;
    int index = -1;
    CCoverPoint* point = 0;
    point = NextCoverPoint(leaf, index, point);
    point = FindCoverPoint(g_pTriggerObjects); // the original discards the walk's first entry too
    closest = range;
    CCoverPoint* best = 0;
    for (; point; point = NextCoverPoint(leaf, index, point)) {
        COVERPOINT_TYPE peek = point->GetAvailablePeekPosition();
        unsigned char owner = ((TriggerObject_struct*)point)->core->state.team;
        if (peek && (owner == 0 || owner == team)) {
            CAIFilterRealVector3 position;
            point->GetModifiedPosition(position, peek);
            dx = position.x - from.x;
            dy = position.y - from.y;
            distance = dx * dx + dy * dy;
            if (distance < closest) {
                bool covered = threat ? point->ProvidesCover(position, threat, 0) : true;
                if (covered) {
                    if (walkMode) {
                        COVERPOINT_WALK_MODE mode = point->CheckLineCollision(position, from, walkPosition);
                        if (mode) {
                            *walkMode = mode;
                            closest = distance;
                            best = point;
                            *type = peek;
                        }
                    } else {
                        closest = distance;
                        best = point;
                    }
                }
            }
        }
    }
    return best;
}

static inline bool IsBesideAndCloser(float dot, float distance, float toThreat, float threatDistance) {
    bool result;
    unsigned char inside;
    inside = result = false;
    if (fabs(dot) < 0.38f && distance < toThreat)
        inside = true;
    if (inside && threatDistance < distance)
        result = true;
    return result;
}

static inline bool IsBesideAndNearer(float dot, float distance, float toThreat, float threatDistance) {
    bool result;
    unsigned char inside;
    inside = result = false;
    if (fabs(dot) < 0.38f && distance < toThreat)
        inside = true;
    if (inside && distance < threatDistance)
        result = true;
    return result;
}

static inline float DistanceSquared(const CAIFilterRealPosition& a, const CAIFilterRealPosition& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

static inline void GetDistanceSquared(float& out, const CAIFilterRealPosition& a, const CAIFilterRealPosition& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    out = dx * dx + dy * dy + dz * dz;
}

// Inferred inlines: the threat delta. The self-assignments of the by-value parameters are no-ops (no code); they keep
// each argument as a temporary instead of substituting it at its use, which is the original's load order (decision (eh)).
static inline void Sub(float& out, float a, float b) {
    b = b; // no-op: keeps the argument as an inline temp
    out = a - b;
}

static inline void Delta(float& dx, float& dy, float& dz, float ey, float ex, float ez,
                         const CAIFilterRealPosition& o) {
    ey = ey; // no-ops: keep the arguments as inline temps
    ex = ex;
    ez = ez;
    Sub(dy, ey, o.y);
    Sub(dx, ex, o.x);
    Sub(dz, ez, o.z);
}

// The closest cover point whose direction fits the selection type (in front: 0, 1; beside: 2, 3; behind: 4, 5; any: 6;
// nearer or farther than the threat), under the same conditions; none when the threat is within 6 units.
CCoverPoint* CAIFilterGlobal::ChooseCoverPointByType(const _PropBSPLeaf* leaf, const CAIFilterRealPosition& from,
                                                     const CAIFilterRealPosition* threat, ECoverPointSelectionType selection,
                                                     float range, float threatRange, CAIObject* ai) const {
    unsigned char team = ai ? ai->m_team : 0;
    const CAIFilterRealPosition& origin = from;
    const CAIFilterRealPosition& enemy = *threat;
    float threatDistance;
    float distance;
    float dx;
    float dy;
    float dz;
    float closest;
    Delta(dx, dy, dz, enemy.y, enemy.x, enemy.z, origin);
    threatDistance = dx * dx + dy * dy + dz * dz;
    if (threatDistance < 36.0f)
        return 0;
    float length = sqrtf(threatDistance);
    if (length != 0.0f) {
        float inverse = 1.0f / length;
        dx *= inverse;
        dy *= inverse;
        dz *= inverse;
    }
    int index = -1;
    CCoverPoint* point = NextCoverPoint(leaf, index, 0);
    closest = range;
    CCoverPoint* best = 0;
    for (; point; point = NextCoverPoint(leaf, index, point)) {
        COVERPOINT_TYPE peek = point->GetAvailablePeekPosition();
        unsigned char owner = ((TriggerObject_struct*)point)->core->state.team;
        if (peek && (owner == 0 || owner == team)) {
            CAIFilterRealVector3 position;
            point->GetModifiedPosition(position, peek);
            float toThreat = DistanceSquared(enemy, position);
            if (toThreat < threatRange) {
                GetDistanceSquared(distance, origin, position);
                if (distance < closest && distance < toThreat) {
                    CAIFilterRealVector3 direction;
                    direction.x = position.x - origin.x;
                    direction.y = position.y - origin.y;
                    direction.z = position.z - origin.z;
                    direction.Normalize();
                    float dot = dx * direction.x + dy * direction.y + dz * direction.z;
                    bool ok;
                    switch (selection) {
                    case 0:
                        ok = false;
                        if (dot > 0.38f && toThreat < distance && distance < threatDistance)
                            ok = true;
                        break;
                    case 1:
                        ok = false;
                        if (dot > 0.38f && distance < toThreat && distance < threatDistance)
                            ok = true;
                        break;
                    case 2:
                        ok = IsBesideAndCloser(dot, distance, toThreat, threatDistance);
                        break;
                    case 3:
                        ok = IsBesideAndNearer(dot, distance, toThreat, threatDistance);
                        break;
                    case 5:
                        ok = false;
                        if (dot < -0.38f && distance < toThreat && distance < threatDistance)
                            ok = true;
                        break;
                    case 4:
                        ok = false;
                        if (dot < -0.38f && distance < toThreat && threatDistance < distance)
                            ok = true;
                        break;
                    case 6:
                        ok = true;
                        break;
                    default:
                        ok = false;
                        break;
                    }
                    if (ok) {
                        bool covered = threat ? point->ProvidesCover(position, threat, ai) : true;
                        if (covered) {
                            closest = distance;
                            best = point;
                        }
                    }
                }
            }
        }
    }
    return best;
}

// The A* path node found by a greedy search away from a scene node.
bool CAIFilterObject::FindRunAwayPoint(const ISceneNode* node, float distance, CAIFilterRealPosition* point) {
    CAIObject* object = m_aiObject;
    CAIFilterRealPosition away;
    CVector3 position;
    node->GetPosition(position);
    away.x = position.d.v[0];
    away.y = position.d.v[1];
    away.z = position.d.v[2];
    CPathNode* found = g_aigAIFilterGlobalObject.m_pathNodes->GreedySearchAwayFromPoint(object->m_location, away, distance);
    if (found) {
        // the copy written out (decision (k)): the node's position is not a CAIFilterRealPosition
        float y;
        float z = found->m_position.z;
        y = found->m_position.y;
        point->x = found->m_position.x;
        point->y = y;
        point->z = z;
        return true;
    }
    return false;
}

// Inferred inlines: the waypoint walk through a leaf (the index starts at -1): the leaf's own waypoints (the
// +0x24 list, counted at +0x04) whose name hash is the type, then, at the end of the list and when asked, the
// level's type-5 triggers of that hash from the start, or after the previous one. One trigger variable holds
// the scan and the result (its register is the original's).
static inline TriggerObject_struct* FindWaypoint(TriggerObject_struct* trigger, DWI_OBJECT_CRC_ENUM type) {
    for (; trigger < g_pTriggerObjects + g_pNumTriggers; trigger++) {
        if (trigger->core->type == 5 && trigger->core->crc == type)
            return trigger;
    }
    return 0;
}

static inline TriggerObject_struct* FindNextWaypoint(TriggerObject_struct* trigger, DWI_OBJECT_CRC_ENUM type) {
    for (trigger++; trigger < g_pTriggerObjects + g_pNumTriggers; trigger++) {
        if (trigger->core->type == 5 && trigger->core->crc == type)
            return trigger;
    }
    return 0;
}

static inline TriggerObject_struct* WaypointAt(const _PropBSPLeaf* leaf, int& index, TriggerObject_struct* previous,
                                               DWI_OBJECT_CRC_ENUM type, bool all) {
    TriggerObject_struct* trigger;
    for (; index < leaf->field04; index++) {
        trigger = &g_pTriggerObjects[GAME_FROM_ADDR32(unsigned short, leaf->field24)[index]];
        if (trigger->core->crc == type)
            return trigger;
    }
    if (index == leaf->field04) {
        trigger = 0;
        if (all)
            trigger = FindWaypoint(g_pTriggerObjects, type);
        return trigger;
    }
    trigger = FindNextWaypoint(previous, type);
    return trigger;
}

static inline TriggerObject_struct* NextWaypoint(const _PropBSPLeaf* leaf, int& index, TriggerObject_struct* previous,
                                                 DWI_OBJECT_CRC_ENUM type, bool all) {
    index++;
    return WaypointAt(leaf, index, previous, type, all);
}

// The nearest waypoint of a type (in x/y) among those within 2 units of the position's height.
CCoverPoint* CAIFilterGlobal::GetClosestWaypointByType(const _PropBSPLeaf* leaf, const CAIFilterRealPosition& position,
                                                       DWI_OBJECT_CRC_ENUM type, bool all, float distance) const {
    int index = -1;
    TriggerObject_struct* waypoint = NextWaypoint(leaf, index, 0, type, all);
    float nearest = distance;
    TriggerObject_struct* closest = 0;
    while (waypoint) {
        CAIFilterRealPosition point;
        float z = waypoint->core->position[2];
        float y = waypoint->core->position[1];
        float x = waypoint->core->position[0];
        point.x = x;
        point.y = y;
        point.z = z;
        if (MathFunCloseToZero(((float*)&point)[2] - position.z, 2.0f)) {
            float dy = point.y - position.y;
            float dx = point.x;
            dx -= position.x;
            float squared = dx * dx + dy * dy;
            if (squared < nearest) {
                nearest = squared;
                closest = waypoint;
            }
        }
        waypoint = NextWaypoint(leaf, index, waypoint, type, all);
    }
    return (CCoverPoint*)closest;
}

// Nodes with collision id -1, 16 or 22 (and 15 or 17 for vision) are passed over.
bool MechanicCollisionChecker::Visit(ISceneNode& node) {
    if (&node == m_skip)
        return false;
    CCollision collision;
    EClsnId id = node.GetCollisionId();
    bool test = false;
    if (id != -1 && id != 16 && id != 22)
        test = true;
    if (m_vision)
        test &= id != 15 && id != 17;
    if (test) {
        IVolume* volume = (IVolume*)node.GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        if (volume && volume->TestCollision(m_fiber, collision, false) != 1) {
            if (m_distance > 0.0f) {
                float distance = m_distance * collision.m_scale;
                if (distance < m_nearest)
                    m_nearest = distance;
            }
            return m_hitResult;
        }
    }
    return false;
}

// The next three test a line from start to end against the world, then (if that does not hit) against every static object
// but the filter's own. The positions are read as CVector3s (copied as two doubles).
bool CAIFilterGlobal::CheckVisionLineToEnvironment(const CAIFilterRealPosition& start,
                                                   const CAIFilterRealPosition& end, CAIFilterObject* filter) {
    ISceneNode* worldObject = g_scene.m_world;
    int result = 1;
    CLine3 line(*(const CVector3*)&start, *(const CVector3*)&end);
    CCollision collision;
    CVolFiber fiber(line);
    IVolume* world = (IVolume*)worldObject->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
    if (world) {
        collision.m_scaleTime = false;
        result = world->TestCollision(line, collision, false);
    }
    bool hit = result != 1;
    if (!hit) {
        ISceneNode* skip = 0;
        if (filter)
            skip = filter->m_script->basic->GetSceneNode();
        MechanicCollisionChecker checker(fiber, -1.0f, skip, true, true);
        hit = g_scene.VisitAllStaticObjects(checker);
    }
    return hit;
}

bool CAIFilterGlobal::CheckCollisionLineToEnvironment(const CAIFilterRealPosition& start,
                                                      const CAIFilterRealPosition& end, CAIFilterObject* filter) {
    ISceneNode* worldObject = g_scene.m_world;
    int result = 1;
    CLine3 line(*(const CVector3*)&start, *(const CVector3*)&end);
    CCollision collision;
    CVolFiber fiber(line);
    IVolume* world = (IVolume*)worldObject->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
    if (world)
        result = world->TestCollision(fiber, collision, false);
    bool hit = result != 1;
    if (!hit) {
        ISceneNode* skip = 0;
        if (filter)
            skip = filter->m_script->basic->GetSceneNode();
        MechanicCollisionChecker checker(fiber, -1.0f, skip, true, false);
        hit = g_scene.VisitAllStaticObjects(checker);
    }
    return hit;
}

// The distance to the nearest hit, -1 without one; `distance` is the line's length.
float CAIFilterGlobal::GetCollisionDistLineToEnvironment(const CAIFilterRealPosition& start,
                                                         const CAIFilterRealPosition& end, CAIFilterObject* filter,
                                                         float distance) {
    CLine3 line(*(const CVector3*)&start, *(const CVector3*)&end);
    CCollision collision;
    ISceneNode* worldObject = g_scene.m_world;
    int result = 1;
    CVolFiber fiber(line);
    IVolume* world = (IVolume*)worldObject->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
    if (world)
        result = world->TestCollision(fiber, collision, true);
    bool hit = result != 1;
    if (hit)
        distance *= collision.m_scale;
    ISceneNode* skip = 0;
    if (filter)
        skip = filter->m_script->basic->GetSceneNode();
    MechanicCollisionChecker checker(fiber, distance, skip);
    g_scene.VisitAllStaticObjects(checker);
    if (checker.m_nearest < distance) {
        distance = checker.m_nearest;
        hit = true;
    }
    if (hit)
        return distance;
    return -1.0f;
}

CAIFilterObject::~CAIFilterObject() {
}

void* CAIFilterObject::ChooseTarget(float) {
    return 0;
}

void CAIFilterObject::SetTargetMode(aifilter_target_mode) {
}

void CAIFilterObject::ResetTargetMatchList(aifilter_target_mode) {
}

void CAIFilterObject::SetupTargetMatchList(aifilter_target_mode, aistatus_match*, int) {
}

void CAIFilterObject::LinkGameObject(void* object) {
    m_gameObject = object;
}

// Inferred result type: the target's script object.
void* CAIFilterObject::GetTargetScript() const {
    CAIObject* target = m_aiObject->m_target;
    if (target)
        return target->m_filter->m_script;
    return 0;
}

// The AI object is constructed right after the filter, 16-byte aligned, in the memory the owner reserves for both.
CAIFilterSoldierObject::CAIFilterSoldierObject() {
    char* place = (char*)(this + 1);
    if ((unsigned long)place & 15)
        place = (char*)((unsigned long)place & ~15) + 16;
    m_aiObject = new (place) CAISoldierObject(this);
}

CAIFilterSoldierObject::~CAIFilterSoldierObject() {
    delete m_aiObject;
}

void* CAIFilterSoldierObject::operator new(unsigned long, void* place) {
    return place;
}

// The script objects, then the AI values from the soldier's script properties.
void CAIFilterSoldierObject::SetOneTimeVars() {
    CAISoldierDoodad* doodad = (CAISoldierDoodad*)m_gameObject;
    CAISoldierObject* ai = (CAISoldierObject*)m_aiObject;
    m_script = doodad->GetSceneNode()->GetScriptObject();
    m_user = m_script->basic;
    MOH_enemy_Struct* props = (MOH_enemy_Struct*)doodad->m_soldier->GetScriptObject()->triggerObject->core;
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
    ai->m_team = props->core.state.team;
    ai->m_unknown015 = 4;
    ai->m_unknown016 = props->core.field38;
    ai->m_maxHealth = props->health;
    ai->m_health = ai->m_maxHealth;
    UpdateFromGameObject();
}

// The current weapon's bullet speed, and how to aim with a weapon of its type (9 without one).
void CAIFilterSoldierObject::UpdateManualUpdateVars() {
    CAISoldierDoodad* doodad = (CAISoldierDoodad*)m_gameObject;
    CAISoldierObject* ai = (CAISoldierObject*)m_aiObject;
    CWeapon* weapon = doodad->m_soldier->m_weapons[doodad->m_soldier->m_currentWeapon];
    float speed = 1.0f;
    if (weapon)
        speed = weapon->GetBulletSpeed();
    ai->m_bulletSpeed = speed;
    ai->m_bulletTime = 1.0f / ai->m_bulletSpeed;
    weapon = doodad->m_soldier->m_weapons[doodad->m_soldier->m_currentWeapon];
    int type;
    if (!weapon) {
        type = 9;
    } else {
        switch (weapon->m_type) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 14:
        case 15:
        case 16:
        case 20:
        case 21:
        case 24:
        case 25:
        case 26:
        case 27:
        case 29:
        case 35:
        case 36:
        case 37:
        case 39:
        default:
            type = 1;
            break;
        case 10:
        case 11:
        case 12:
        case 13:
        case 28:
            type = 2;
            break;
        case 30:
        case 31:
        case 32:
            type = 5;
            break;
        case 17:
        case 18:
        case 19:
        case 22:
        case 23:
            type = 4;
            break;
        case 33:
        case 34:
        case 40:
            type = 6;
            break;
        case 38:
            type = 8;
            break;
        }
    }
    ai->m_aimMode = type;
}

void* CAIFilterSoldierObject::ChooseTarget(float time) {
    CAISoldierObject* soldier = (CAISoldierObject*)m_aiObject;
    CAIObject* target = soldier->ChooseTarget(CAIObject::GetGlobalListStart(), time);
    return target ? target->m_filter->m_script : 0;
}

void CAIFilterSoldierObject::SetTargetMode(aifilter_target_mode mode) {
    CAISoldierObject* soldier = (CAISoldierObject*)m_aiObject;
    soldier->m_targetMode = mode;
    soldier->ResetTargetMatchList(mode);
}

void CAIFilterSoldierObject::ResetTargetMatchList(aifilter_target_mode mode) {
    ((CAISoldierObject*)m_aiObject)->ResetTargetMatchList(mode);
}

void CAIFilterSoldierObject::SetupTargetMatchList(aifilter_target_mode mode, aistatus_match* list, int count) {
    ((CAISoldierObject*)m_aiObject)->SetupTargetMatchList(mode, list, count);
}

void CAIFilterSoldierObject::PreUpdate() {
    UpdateFromGameObject();
    m_aiObject->PreUpdate();
}

void CAIFilterSoldierObject::Update(float time) {
    CAIObject* object = m_aiObject;
    object->Update(time);
    UpdateToGameObject(time);
    object->m_unknown00c = g_aigAIFilterGlobalObject.m_time;
}

// The axes are fetched a second time with the results unused, as in the original.
void CAIFilterSoldierObject::UpdateFromGameObject() {
    {
        CAISoldierObject* ai = (CAISoldierObject*)m_aiObject;
        ai->m_previousFlags = ai->m_flags;
        ai->m_flags &= 3;
    }
    CAISoldierDoodad* game = (CAISoldierDoodad*)m_gameObject;
    CAISoldierObject* ai = (CAISoldierObject*)m_aiObject;
    CVector3 rightward;
    CVector3 forward;
    CVector3 upward;
    CVector3 position;
    CVector3 other;
    game->m_soldier->GetPosition(position);
    ai->SetLocation((CAIFilterRealPosition&)position);
    game->m_soldier->GetRightward(rightward);
    game->m_soldier->GetForward(forward);
    game->m_soldier->GetUpward(upward);
    ai->SetCoordinateAxisDirection((CAIFilterRealVector3&)rightward, (CAIFilterRealVector3&)forward,
                                   (CAIFilterRealVector3&)upward);
    const CAIFilterRealPosition& location = ai->m_location;
    CAIFilterRealPosition& previous = ai->m_previousLocation;
    float* velocity = ai->m_velocity;
    velocity[0] = location.x - previous.x;
    velocity[1] = location.y - previous.y;
    velocity[2] = location.z - previous.z;
    float z = location.z;
    float y = location.y;
    float x = location.x;
    previous.x = x;
    previous.y = y;
    previous.z = z;
    ai->m_speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1] + velocity[2] * velocity[2]);
    CVector3 upper(game->m_soldier->m_aimMatrix.pos);
    position = upper;
    ai->SetUpperLocation((CAIFilterRealPosition&)position);
    game->m_soldier->GetRightward(rightward);
    game->m_soldier->GetForward(forward);
    game->m_soldier->GetUpward(upward);
    BSGO_Soldier* basic = static_cast<BSGO_Soldier*>(m_user);
    ai->m_health = basic->m_health;
    other = game->m_soldier->m_aimOffset;
    position = other;
    ai->m_aimOffset[0] = other.d.v[0];
    ai->m_aimOffset[1] = other.d.v[1];
    ai->m_aimOffset[2] = other.d.v[2];
}

// With flag 2 the soldier is sent to the destination by a velocity that gets there within this step, and turned.
void CAIFilterSoldierObject::UpdateToGameObject(float time) {
    {
        CAISoldierDoodad* game = (CAISoldierDoodad*)m_gameObject;
        CAISoldierObject* ai = (CAISoldierObject*)m_aiObject;
        game->m_flags = ai->m_flags;
        game->m_previousFlags = ai->m_previousFlags;
    }
    CAISoldierDoodad* game = (CAISoldierDoodad*)m_gameObject;
    CAISoldierObject* ai = (CAISoldierObject*)m_aiObject;
    if (ai->m_flags & 2) {
        ai->m_flags &= ~2;
        float z = ai->m_destination.z;
        float y = ai->m_destination.y;
        float x = ai->m_destination.x;
        ai->m_location.x = x;
        ai->m_location.y = y;
        ai->m_location.z = z;
        CVector3 position;
        game->m_soldier->GetPosition(position);
        ai->m_location.z = position.d.v[2];
        float scale = 1.0f / time;
        position.d.v[0] = ai->m_location.x - position.d.v[0];
        position.d.v[1] = ai->m_location.y - position.d.v[1];
        position.d.v[2] = ai->m_location.z - position.d.v[2];
        position.d.v[0] *= scale;
        position.d.v[1] *= scale;
        position.d.v[2] *= scale;
        CVector3 velocity(position);
        game->m_soldier->m_velocity = velocity;
        if (ai->m_changeYaw)
            game->m_soldier->SetYaw(ai->m_yawChange + game->m_soldier->GetYaw());
    }
    if (ai->m_moveMode != 0 && ai->m_moveMode != 5) {
        if (ai->m_avoidObstacles)
            game->m_soldier->SetMoveTarget(ai->m_avoidanceTarget);
        else
            game->m_soldier->SetMoveTarget(ai->m_moveTarget);
    } else if ((ai->m_unknown1b0 & 2) == 2) {
        game->m_soldier->SetMoveTarget(ai->m_aimPoint);
    }
}

// Weak in the original; CAnimObject.h only declares it.
__declspec(weak) CVector3 CAnimObject::GetWorldLinearVelocity() const {
    return m_velocity;
}

CAIFilterTankObject::CAIFilterTankObject() {
    char* place = (char*)(this + 1);
    if ((unsigned long)place & 15)
        place = (char*)((unsigned long)place & ~15) + 16;
    m_aiObject = new (place) CAITankObject(this);
}

CAIFilterTankObject::~CAIFilterTankObject() {
    delete m_aiObject;
}

void* CAIFilterTankObject::operator new(unsigned long, void* place) {
    return place;
}

void CAIFilterTankObject::SetOneTimeVars() {
    CAITankDoodad* doodad = (CAITankDoodad*)m_gameObject;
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
    ai->m_team = props->core.state.team;
    ai->m_unknown015 = 7;
    ai->m_unknown016 = props->core.field38;
    ai->m_maxHealth = props->health;
    ai->m_health = ai->m_maxHealth;
    ai->m_aimMode = 7;
    UpdateFromGameObject();
}

void CAIFilterTankObject::UpdateManualUpdateVars() {
}

void* CAIFilterTankObject::ChooseTarget(float time) {
    CAITankObject* tank = (CAITankObject*)m_aiObject;
    CAIObject* target = tank->ChooseTarget(CAIObject::GetGlobalListStart(), time);
    return target ? target->m_filter->m_script : 0;
}

void CAIFilterTankObject::SetTargetMode(aifilter_target_mode mode) {
    ((CAITankObject*)m_aiObject)->m_targetMode = mode;
}

void CAIFilterTankObject::ResetTargetMatchList(aifilter_target_mode mode) {
    ((CAITankObject*)m_aiObject)->ResetTargetMatchList(mode);
}

void CAIFilterTankObject::SetupTargetMatchList(aifilter_target_mode mode, aistatus_match* list, int count) {
    ((CAITankObject*)m_aiObject)->SetupTargetMatchList(mode, list, count);
}

void CAIFilterTankObject::PreUpdate() {
    UpdateFromGameObject();
    m_aiObject->PreUpdate();
}

inline bool HasMoveGoal(CAITankObject* ai) {
    if (ai->m_target && (ai->m_unknown1b0 & 2) == 2)
        return true;
    return false;
}

void CAIFilterTankObject::Update(float time) {
    CAIObject* object = m_aiObject;
    object->Update(time);
    {
        CAITankDoodad* game = (CAITankDoodad*)m_gameObject;
        CAITankObject* ai = (CAITankObject*)m_aiObject;
        game->m_flags = ai->m_flags;
        game->m_previousFlags = ai->m_previousFlags;
    }
    CAITankDoodad* game = (CAITankDoodad*)m_gameObject;
    CAITankObject* ai = (CAITankObject*)m_aiObject;
    if (HasMoveGoal(ai)) {
        game->m_tank->m_aimTarget = ai->m_unknown0c8;
        game->m_tank->m_altAimTarget = ai->m_aimPoint;
    }
    object->m_unknown00c = g_aigAIFilterGlobalObject.m_time;
}

void CAIFilterTankObject::UpdateFromGameObject() {
    {
        CAITankObject* ai = (CAITankObject*)m_aiObject;
        ai->m_previousFlags = ai->m_flags;
        ai->m_flags &= 3;
    }
    CAITankDoodad* game = (CAITankDoodad*)m_gameObject;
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
    ai->SetCoordinateAxisDirection((CAIFilterRealVector3&)rightward, (CAIFilterRealVector3&)forward,
                                   (CAIFilterRealVector3&)upward);
    const CAIFilterRealPosition& location = ai->m_location;
    CAIFilterRealPosition& previous = ai->m_previousLocation;
    float* velocity = ai->m_velocity;
    velocity[0] = location.x - previous.x;
    velocity[1] = location.y - previous.y;
    velocity[2] = location.z - previous.z;
    float z = location.z;
    float y = location.y;
    float x = location.x;
    previous.x = x;
    previous.y = y;
    previous.z = z;
    ai->m_speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1] + velocity[2] * velocity[2]);
    BSGO_Tank* basic = static_cast<BSGO_Tank*>(m_user);
    ai->m_health = basic->m_health;
}

CAIFilterPlayerObject::CAIFilterPlayerObject() {
    m_aiObject = new CAIPlayerObject(this);
}

CAIFilterPlayerObject::~CAIFilterPlayerObject() {
    delete m_aiObject;
}

void CAIFilterPlayerObject::SetOneTimeVars() {
    CAIPlayerDoodad* doodad = (CAIPlayerDoodad*)m_gameObject;
    CAIPlayerObject* ai = (CAIPlayerObject*)m_aiObject;
    m_script = doodad->GetSceneNode()->GetScriptObject();
    m_user = m_script->basic;
    MOH_mechanic_Struct* props = (MOH_mechanic_Struct*)doodad->m_player->GetScriptObject()->triggerObject->core;
    ai->m_unknown214 = 10;
    ai->m_team = (char)props->core.state.team;
    ai->m_unknown015 = 5;
    ai->m_unknown016 = props->core.field38;
    ai->m_maxHealth = props->health;
    ai->m_health = ai->m_maxHealth;
    UpdateFromGameObject();
}

void CAIFilterPlayerObject::UpdateManualUpdateVars() {
}

void CAIFilterPlayerObject::PreUpdate() {
    UpdateFromGameObject();
    m_aiObject->PreUpdate();
}

// Every 0.2 s of filter time, each AI object that sees the player gets script event 225.
void CAIFilterPlayerObject::Update(float time) {
    CAIObject* object = m_aiObject;
    object->Update(time);
    if (g_aigAIFilterGlobalObject.m_time > m_nextCheck) {
        for (CAIObject* other = CAIObject::GetGlobalListStart(); other; other = other->m_next) {
            if (other != object) {
                float distance;
                float angle;
                angle = other->m_fovAngle;
                distance = 5.0f;
                if (object->m_unknown730)
                    distance *= 0.5f;
                if (object->IsCrouching())
                    distance *= 0.75f;
                if (other->IsObjectInFieldOfView(object->m_location, distance, angle, object->IsCrouching())) {
                    CAIObject* target = ((CAIPlayerObject*)object->m_filter->m_aiObject)->m_target;
                    BSObjectTriggerEvent(other->m_filter->m_script, 225, target ? target->m_filter->m_script : 0, 0,
                                         false);
                }
            }
        }
        m_nextCheck = 0.2f + g_aigAIFilterGlobalObject.m_time;
    }
    {
        CAIPlayerDoodad* game = (CAIPlayerDoodad*)m_gameObject;
        CAIPlayerObject* ai = (CAIPlayerObject*)m_aiObject;
        game->m_flags = ai->m_flags;
        game->m_previousFlags = ai->m_previousFlags;
    }
    object->m_unknown00c = g_aigAIFilterGlobalObject.m_time;
}

void CAIFilterPlayerObject::UpdateFromGameObject() {
    {
        CAIPlayerObject* ai = (CAIPlayerObject*)m_aiObject;
        ai->m_previousFlags = ai->m_flags;
        ai->m_flags &= 3;
    }
    CAIPlayerDoodad* game = (CAIPlayerDoodad*)m_gameObject;
    CAIPlayerObject* ai = (CAIPlayerObject*)m_aiObject;
    CVector3 position;
    CVector3 rightward;
    CVector3 forward;
    CVector3 upward;
    game->m_player->GetPosition(position);
    ai->SetLocation(position.d.v[0], position.d.v[1], position.d.v[2]);
    game->m_player->GetRightward(rightward);
    game->m_player->GetForward(forward);
    game->m_player->GetUpward(upward);
    ai->SetCoordinateAxisDirection(rightward.d.v[0], rightward.d.v[1], rightward.d.v[2], forward.d.v[0],
                                   forward.d.v[1], forward.d.v[2], upward.d.v[0], upward.d.v[1], upward.d.v[2]);
    const CAIFilterRealPosition& location = ai->m_location;
    CAIFilterRealPosition& previous = ai->m_previousLocation;
    float* velocity = ai->m_velocity;
    velocity[0] = location.x - previous.x;
    velocity[1] = location.y - previous.y;
    velocity[2] = location.z - previous.z;
    float z = location.z;
    float y = location.y;
    float x = location.x;
    previous.x = x;
    previous.y = y;
    previous.z = z;
    ai->m_speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1] + velocity[2] * velocity[2]);
    BSGO_Player* basic = static_cast<BSGO_Player*>(m_user);
    ai->m_health = basic->m_health;
}

float CAIFilterRealPosition::GetDistanceXYZReal(const CAIFilterRealPosition& other) const {
    float dx = x - other.x;
    float dy = y - other.y;
    float dz = z - other.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

float CAIFilterRealPosition::GetDistanceXYReal(const CAIFilterRealPosition& other) const {
    float dx = x - other.x;
    float dy = y - other.y;
    float dz = 0.0f;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

float CAIFilterRealPosition::GetDistanceSquaredXYZReal(const CAIFilterRealPosition& other) const {
    float dx = x - other.x;
    float dy = y - other.y;
    float dz = z - other.z;
    return dx * dx + dy * dy + dz * dz;
}

float CAIFilterRealPosition::GetDistanceSquaredXYReal(const CAIFilterRealPosition& other) const {
    float dx = x - other.x;
    float dy = y - other.y;
    return dx * dx + dy * dy;
}

void CAIFilterRealVector3::RotateAboutZ(float angle) {
    float s = sin(angle);
    float c = cos(angle);
    float oy = y;
    float ox = x;
    x = ox * c - oy * s;
    y = ox * s + oy * c;
}

void CAIFilterRealEulerDirection::CalculateAngleDiff(const CAIFilterRealPosition& from, const CAIFilterRealPosition& to,
                                                     float* yawDiff, float* pitchDiff) const {
    float delta[3];
    delta[0] = to.x - from.x;
    delta[1] = to.y - from.y;
    delta[2] = to.z - from.z;
    float yawTo = MathFunAtan2F(delta[0], delta[1]);
    MathFunRotateAboutZ(&delta[0], &delta[1], -yawTo);
    float pitchTo = MathFunAtan2F(-delta[2], delta[1]);
    *yawDiff = MathFunNormalizeAngleNegativePiToPi(yawTo - yaw);
    *pitchDiff = MathFunNormalizeAngleNegativePiToPi(pitchTo - pitch);
}

void CAIFilterObject::GetTargetGuessPosition(CAIFilterRealPosition& position) {
    position = CAIFilterRealPosition(m_aiObject->m_aimPoint);
}

void* CAIFilterObject::ChooseMMGPoint() {
    TriggerObject_struct* point = m_aiObject->ChooseMMGPoint();
    return point ? point->bsObject : 0;
}

bool CAIFilterObject::ShouldILeaveMMG(BSObject* script) {
    return m_aiObject->ShouldILeaveMMG(script->triggerObject);
}

inline void GetLookVectors(CAIPlayerDoodad* object, CAIFilterRealVector3& direction, CAIFilterRealVector3& position) {
    CVector3 forward;
    CVector3 location;

    object->m_player->GetForward(forward);
    object->m_player->GetPosition(location);
    direction = forward;
    position = location;
}

__declspec(weak) void CAIFilterPlayerObject::GetLookDirection(CAIFilterRealVector3& direction, CAIFilterRealVector3& position) {
    GetLookVectors((CAIPlayerDoodad*)m_gameObject, direction, position);
}
