// A fragment of AIFilter.cpp (0x8005c9c8): CAIFilterObject::FindRunAwayPoint
// searches the A* path nodes greedily away from a scene node's position,
// starting at the AI object's position, and stores the found node's
// position. The classes and functions are named by the symbols; the scene
// node's GetPosition slot follows the ISceneNode views
// (bsbifunc_soundbank.cpp); the position's inline assignment (its copy
// order from the code), the path node list at +16 of the global filter and the AI object's
// position (+24 of the object at +8) are inferred, as are the result types
// (found or not; the node's position first). Then
// CAIFilterGlobal::ChooseCoverPointByType (0x8005ca88): returns the closest
// usable cover point (of no team or the AI's team, within the range and
// nearer than the threat range to the threat) whose direction from the
// position relative to the threat's direction fits the selection type (in
// front, behind, beside; closer or farther than the threat) and that gives
// cover from the threat when there is one; none when the threat is within
// 6 units. The cover-point walk is AIFilter_astar's; the views, the inline
// helpers, the AI object's team at +0x14 and the selection-type numbering are
// inferred. The rest of the file is in other units.
#include "game/CVector3.h"

class CMatrix;
class CDrawContext;
class CCollision;

#include "game/ISceneNode.h"


#include "game/CAIFilterRealPosition.h"


#include "game/CPathNode.h"

class CPathNodeList {
public:
    CPathNode* GreedySearchAwayFromPoint(const CAIFilterRealPosition&, const CAIFilterRealPosition&, float) const;
};

#include "game/CAIFilterGlobal.h"
#include <math.h>
#include "game/BPDRecords.h"
#include "game/TriggerObject_struct.h"
#include "game/PropBSP.h"



/* inferred: the AI object, its position at +24 */
struct CAIObject {
    unsigned char unknown00[20];
    unsigned char team;                        // +0x14
    unsigned char unknown15[3];
    CAIFilterRealPosition m_position;
};

#include "game/CAIFilterObject.h"


bool CAIFilterObject::FindRunAwayPoint(const ISceneNode* node, float distance, CAIFilterRealPosition* point) {
    CAIObject* object = m_aiObject;
    CAIFilterRealPosition away;
    CVector3 position;
    node->GetPosition(position);
    away.x = position.d.v[0];
    away.y = position.d.v[1];
    away.z = position.d.v[2];
    CPathNode* found = g_aigAIFilterGlobalObject.m_pathNodes->GreedySearchAwayFromPoint(object->m_position, away, distance);
    if (found) {
        // the copy written out at the call site (decision (k)): the header's inline operator= numbers its
        // registers differently here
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

class CAIFilterRealPositionView {
public:
    float x;
    float y;
    float z;
};

class CCoverPoint {
public:
    COVERPOINT_TYPE GetAvailablePeekPosition() const;
    void GetModifiedPosition(CAIFilterRealVector3&, COVERPOINT_TYPE) const;
    bool ProvidesCover(const CAIFilterRealPosition&, const CAIFilterRealPosition*, const CAIObject*) const;
    COVERPOINT_WALK_MODE CheckLineCollision(const CAIFilterRealPosition&, const CAIFilterRealPosition&, CAIFilterRealPosition*) const;
};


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

static inline float DistanceSquared(const CAIFilterRealPositionView& a, const CAIFilterRealPositionView& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

class DirectionView {
public:
    DirectionView(const CAIFilterRealPositionView& from, const CAIFilterRealPositionView& to)
        : x(to.x - from.x), y(to.y - from.y), z(to.z - from.z) {}
    void Normalize() {
        float length = sqrtf(x * x + y * y + z * z);
        if (length != 0.0f) {
            x *= 1.0f / length;
            y *= 1.0f / length;
            z *= 1.0f / length;
        }
    }
    float x;
    float y;
    float z;
};

static inline void GetDistanceSquared(float& out, const CAIFilterRealPositionView& a, const CAIFilterRealPositionView& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    out = dx * dx + dy * dy + dz * dz;
}
// Inferred inlines: the threat delta. The self-assignments of the by-value parameters are no-ops (no code);
// they keep each argument as an inline temp instead of substituting it at its use (decision (eh)): the enemy
// components are Delta's (created first, loaded first), each origin component is Sub's (created later, so
// numbered below the enemy loads and coloured after them).
static inline void Sub(float& out, float a, float b) {
    b = b; // no-op: keeps the argument as an inline temp
    out = a - b;
}
static inline void Delta(float& dx, float& dy, float& dz, float ey, float ex, float ez,
                         const CAIFilterRealPositionView& o) {
    ey = ey; // no-ops: keep the arguments as inline temps
    ex = ex;
    ez = ez;
    Sub(dy, ey, o.y);
    Sub(dx, ex, o.x);
    Sub(dz, ez, o.z);
}
CCoverPoint* CAIFilterGlobal::ChooseCoverPointByType(const _PropBSPLeaf* leaf, const CAIFilterRealPosition& from,
                                                     const CAIFilterRealPosition* threat, ECoverPointSelectionType selection,
                                                     float range, float threatRange, CAIObject* ai) const {
    unsigned char team = ai ? ai->team : 0;
    const CAIFilterRealPositionView& origin = (const CAIFilterRealPositionView&)from;
    const CAIFilterRealPositionView& enemy = *(const CAIFilterRealPositionView*)threat;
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
            CAIFilterRealPositionView position;
            point->GetModifiedPosition((CAIFilterRealVector3&)position, peek);
            float toThreat = DistanceSquared(enemy, position);
            if (toThreat < threatRange) {
                GetDistanceSquared(distance, origin, position);
                if (distance < closest && distance < toThreat) {
                    DirectionView direction(origin, position);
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
                        bool covered = threat ? point->ProvidesCover((const CAIFilterRealPosition&)position, threat, ai) : true;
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
