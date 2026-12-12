// A fragment of AIFilter.cpp (0x8005c570): MechanicCollisionChecker::Visit
// (false for the skipped node; nodes whose collision id is -1, 16 or 22, or
// also 15 or 17 when the second flag is set, are ignored; otherwise the
// node's world volume is tested with the checker's fiber, and a hit keeps the
// nearer scaled distance when a distance is set and returns the first flag).
// The file name is this project's; the original record is AIFilter.cpp, after
// AIFilter_linechecks.cpp. The views are those of AIFilter_linechecks.cpp,
// except that the checker's destructor (weak in the original, inline there)
// is declared without a body, first, here: Visit is the checker's only
// other virtual, so it would otherwise be the key function and this unit
// would emit the checker's global virtual table. Then
// CAIFilterGlobal::GetClosestWaypointByType (0x8005c6b8): walks the leaf's
// waypoints of a type (and, when asked, the level's type-5 triggers of that
// name hash) and returns the nearest in x/y within the distance among those
// whose height is within 2 units of the position's. The walk's inlines and
// the leaf's waypoint list are inferred (the shape of AIFilter_astar's
// cover-point walk). The 0.0f and 2.0f constants are items of the file's
// .sdata2 pool.
class CBullet;
class CCollision;
class CDrawContext;
class CLight;
class CMatrix;



#include "game/CVector3.h"

/* inferred: a 16-byte, 8-aligned position (copied as two doubles) */
#include "game/CAIFilterRealPosition.h"


#include "game/CLine3.h"







/* ISceneNode's virtuals in table order (slots 20 to 216). They are the weak
   inline defaults of Moh2.cpp in the original; their bodies are not repeated
   here, so they are declared without one. */
#include "game/ISceneNode.h"


class CVolFiber;
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CCDBObject;
class CAnimatedVolume;
class CWorldVolume;

/* IVolume's virtuals in table order up to the fiber test. */
#include "game/IVolume.h"


#include "game/CVolFiber.h"


#include "game/CCollision.h"


#include "game/IVisitor.h"

class MechanicCollisionChecker : public dwi::IVisitor<ISceneNode> {
public:
    MechanicCollisionChecker(const CVolFiber& fiber, float distance, ISceneNode* skip, bool flag60, bool flag61)
        : m_fiber(fiber), data60(flag60), data61(flag61), m_distance(distance), m_nearest(distance), m_skip(skip) {}
    virtual ~MechanicCollisionChecker();
    virtual bool Visit(ISceneNode&);

    unsigned char unknown04[12];
    CVolFiber m_fiber;
    bool data60;
    bool data61;
    float m_distance;
    float m_nearest;
    ISceneNode* m_skip;
};

#include "game/CScene.h"


extern CScene g_scene;

#include "game/BSGO_Basic.h"


/* inferred: the filter's object (+12) and its script object (+12) */
#include "game/BSObject.h"


#include "game/CAIFilterObject.h"



bool MechanicCollisionChecker::Visit(ISceneNode& node) {
    if (&node == m_skip)
        return false;
    CCollision collision;
    EClsnId id = node.GetCollisionId();
    bool test = false;
    if (id != -1 && id != 16 && id != 22)
        test = true;
    if (data61)
        test &= id != 15 && id != 17;
    if (test) {
        IVolume* volume = (IVolume*)node.GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        if (volume && volume->TestCollision(m_fiber, collision, false) != 1) {
            if (m_distance > 0.0f) {
                float distance = m_distance * collision.m_scale;
                if (distance < m_nearest)
                    m_nearest = distance;
            }
            return data60;
        }
    }
    return false;
}

#include "game/CAIFilterGlobal.h"
#include "game/BPDRecords.h"
#include "game/TriggerObject_struct.h"
#include "game/PropBSP.h"

bool MathFunCloseToZero(float, float);

/* inferred: the waypoint's position as a local (indexed, so it stays in memory) */
class CAIFilterRealPositionView {
public:
    float& operator[](int i) { return ((float*)this)[i]; }
    float x;
    float y;
    float z;
};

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

CCoverPoint* CAIFilterGlobal::GetClosestWaypointByType(const _PropBSPLeaf* leaf, const CAIFilterRealPosition& position,
                                                       DWI_OBJECT_CRC_ENUM type, bool all, float distance) const {
    int index = -1;
    TriggerObject_struct* waypoint = NextWaypoint(leaf, index, 0, type, all);
    float nearest = distance;
    TriggerObject_struct* closest = 0;
    while (waypoint) {
        // the copy written out (named-copy rule): loads z, y, x, stores x, y, z
        CAIFilterRealPositionView point;
        float z = waypoint->core->position[2];
        float y = waypoint->core->position[1];
        float x = waypoint->core->position[0];
        point.x = x;
        point.y = y;
        point.z = z;
        if (MathFunCloseToZero(point[2] - position.z, 2.0f)) {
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
