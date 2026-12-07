// A fragment of scene.cpp (0x800db458): CScene::VisitAllNodesInVolume walks
// the scene's node list (optionally skipping world objects), tests each node's
// world bounding volume of the given type against the query volume (or, for a
// node without one, its position), and hands every node that is not reported
// as no collision (a result other than 1, as in AIFilter.cpp) to the visitor;
// it stops and returns true as soon as the visitor does.
// VisitAllStaticObjects hands every static object (the scene's static list)
// to the visitor the same way. IncludeCollision orders the two nodes by
// address, finds their entry in the scene's collision-exclusion vector (+280)
// and, when there is one, sets bit 0x10 of the flag byte at +916 of each node
// that is a player, then erases the entry (the later entries copied down).
// ExcludeCollision, when one node is a player and the other a hierarchy
// object with collision id 23 that is flagged (bits 0x40, 0x20 or 0x04 of
// +480) or in a state other than 0 or 1 (+260), sends the player's script
// event 43 with a 24-byte event block (value 0x7fffffff, 0 with the
// invincibility cheat, the first byte of g_cheats); it then adds the ordered
// pair with the priority as a float unless the pair is already excluded. The
// motion test (CStaticObject::IsMoving) and the event-block view are inferred.
// The exclusion search and match test are inline helpers whose names
// (FindExclusion, Matches) are inferred, as are the fast_vec begin, end and
// erase members. The file name is this
// project's. CScene, ISceneNode, IVolume, CCollision and dwi::IVisitor are
// named by the mangled symbols; the views (node list head and link, the
// visitor's bool result, the int collision result) and the parameter names
// are inferred. The rest of the file is not part of this unit.
class CCollision;
class CMatrix;
class CDrawContext;
class CTriangle;
class CPlane;
class CLine3;
class CWorldVolume;
class CAnimatedVolume;
class CVolFiber;
class CCDBObject;
class CVolCapsule;
class CVolSphere;
class CVolBox;
class CBullet;
class CPlayerObject;
class CHierObject;
class BSObject;

void* BSEventGetEventMemoryBlock(unsigned int);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

#include "game/Cheats.h"


/* inferred view: the event block sent with event 43 */
struct ExclusionEventView {
    int m_value0;
    int m_value4;
    int m_value8;
    int m_valuec;
    unsigned char unknown10[8];
};

#include "game/CVector3.h"

#include "game/CCollision.h"


#include "game/IVolume.h"


#include "game/ISceneNode.h"


namespace dwi {
template <class T>
class IVisitor {
public:
    virtual ~IVisitor();
    virtual bool Visit(T&) = 0;
};
}

/* inferred view: static objects are chained through +44 */
#include "game/CStaticObject.h"


// CHierObject has no shared header yet: a hierarchy object is a CStaticObject (its state +0x104 and flag bits
// +0x1e0 are CStaticObject's; IsFollowingPath is CStaticObject's inline, weak copy at 0x8009b944).
class CHierObject : public CStaticObject {
};

#include "game/CPlayerObject.h"


#include "game/DwiContainers.h"

#include "game/CScene.h"

// The exclusion match test and search are inline members (no symbol; names inferred), defined here, where the
// original's ExcludeCollision/IncludeCollision inline them (decision (z3)).
inline bool CScene::SExclusionEntry::Matches(const ISceneNode* first, const ISceneNode* second) const {
    bool match = m_first == first && m_second == second;
    return match;
}

inline CScene::SExclusionEntry* CScene::FindExclusion(const ISceneNode* first, const ISceneNode* second) {
    SExclusionEntry* entry = m_exclusions.begin();
    SExclusionEntry* last = m_exclusions.end();
    for (; entry != last; entry++) {
        if (entry->Matches(first, second))
            break;
    }
    return entry;
}


void CScene::ExcludeCollision(const ISceneNode& a, const ISceneNode& b, int priority) {
    const ISceneNode* player;
    const ISceneNode* first;
    const ISceneNode* second;
    float value;
    if (&a < &b) {
        first = &a;
        second = &b;
    } else {
        first = &b;
        second = &a;
    }
    value = priority;
    player = (const ISceneNode*)(a.AsPlayerObject() ? a.AsPlayerObject() : b.AsPlayerObject());
    if (player) {
        const CHierObject* other = b.AsHierObject() ? b.AsHierObject() : a.AsHierObject();
        if (other && other->GetCollisionId() == 23) {
            if (other->IsMoving() || other->IsFollowingPath()) {
                ExclusionEventView* event = (ExclusionEventView*)BSEventGetEventMemoryBlock(24);
                event->m_valuec = 0;
                event->m_value4 = 0x7fffffff;
                event->m_value0 = 0;
                event->m_value8 = 0;
                if (g_cheats.m_invincible)
                    event->m_value4 = 0;
                BSObjectTriggerEvent(player->GetScriptObject(), 43, event, 0, false);
            }
        }
    }
    SExclusionEntry* entry = FindExclusion(first, second);
    if (entry == m_exclusions.end()) {
        SExclusionEntry* added = &m_exclusions.m_data[m_exclusions.m_size++];
        added->m_first = first;
        added->m_second = second;
        added->m_value = value;
    }
}

void CScene::IncludeCollision(const ISceneNode& a, const ISceneNode& b) {
    const ISceneNode* first;
    const ISceneNode* second;
    if (&a < &b) {
        first = &a;
        second = &b;
    } else {
        first = &b;
        second = &a;
    }
    SExclusionEntry* entry = FindExclusion(first, second);
    if (entry != m_exclusions.end()) {
        CPlayerObject* player0 = (CPlayerObject*)entry->m_first->AsPlayerObject();
        CPlayerObject* player1 = (CPlayerObject*)entry->m_second->AsPlayerObject();
        if (player0)
            player0->m_collided = 1;
        if (player1)
            player1->m_collided = 1;
        m_exclusions.erase(entry);
    }
}

bool CScene::VisitAllStaticObjects(dwi::IVisitor<ISceneNode>& visitor) {
    for (CStaticObject* object = m_staticHead; object; object = object->m_next) {
        if (visitor.Visit(*object))
            return true;
    }
    return false;
}

bool CScene::VisitAllNodesInVolume(dwi::IVisitor<ISceneNode>& visitor, const IVolume& volume,
                                   ISceneNode::EVolumeType type, bool skipWorld) {
    for (ISceneNode* node = m_head; node; node = node->m_sceneNext) {
        if (skipWorld && node->AsWorldObject())
            continue;
        CCollision collision;
        const IVolume* bounds = node->GetWorldBoundingVolume(type);
        bool hit;
        if (bounds) {
            hit = volume.TestCollision(*bounds, collision, false) != 1;
        } else {
            CVector3 position;
            node->GetPosition(position);
            hit = volume.TestCollision(position, collision, false) != 1;
        }
        if (hit && visitor.Visit(*node))
            return true;
    }
    return false;
}
