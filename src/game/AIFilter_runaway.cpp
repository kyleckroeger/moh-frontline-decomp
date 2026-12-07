// A fragment of AIFilter.cpp (0x8005c9c8): CAIFilterObject::FindRunAwayPoint
// searches the A* path nodes greedily away from a scene node's position,
// starting at the AI object's position, and stores the found node's
// position. The classes and functions are named by the symbols; the scene
// node's GetPosition slot follows the ISceneNode views
// (bsbifunc_soundbank.cpp); the position's inline assignment (its copy
// order from the code), the path node list at +16 of the global filter and the AI object's
// position (+24 of the object at +8) are inferred, as are the result types
// (found or not; the node's position first). The rest of the file is in
// other units.
#include "game/CVector3.h"

class CMatrix;
class CDrawContext;
class CCollision;

#include "game/ISceneNode.h"


#include "game/CAIFilterRealPosition.h"


/* inferred: a path node, its position first */
class CPathNode {
public:
    CAIFilterRealPosition m_position;
};

class CPathNodeList {
public:
    CPathNode* GreedySearchAwayFromPoint(const CAIFilterRealPosition&, const CAIFilterRealPosition&, float) const;
};

#include "game/CAIFilterGlobal.h"



/* inferred: the AI object, its position at +24 */
struct CAIObject {
    unsigned char unknown00[24];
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
