// A fragment of AIFilter.cpp (0x8005c17c): the static
// CAIFilterGlobal::CheckCollisionLineToEnvironment and
// CheckVisionLineToEnvironment. Each builds a line from the start to the end
// position and a fiber volume from it (as in AIFilter_collisiondist.cpp) and
// tests the world object's bounding volume (the collision check with the
// fiber; the vision check with the line, after clearing the collision's line
// flag bit). Only when that does not hit, every static object is visited with
// a MechanicCollisionChecker (flags 1,0 for collision and 1,1 for vision, a
// -1.0f distance, the filter's own scene node skipped); the result says
// whether anything was hit. The file name is this project's; the original
// record is AIFilter.cpp, after AIFilter_mechchecker_dtor.cpp. The views are
// those of AIFilter_collisiondist.cpp (the checker's constructor gains its two
// flags, which are bool; Visit returns bool; the collision's flag bit is an
// inferred one-bit field). CLine3 is 16-byte aligned: these functions
// realign their stack, MechanicCollisionChecker::Visit (AIFilter_visit.cpp,
// no line) does not. The inline
// destructors of the checker and the line and the visitor's weak table and
// destructor the compiler emits are weak duplicates, linked to the original
// copies. The -1.0f constant is an item of the file's .sdata2 pool.
class CBullet;
class CCollision;
class CDrawContext;
class CLight;
class CPlayerObject;
class CStaticObject;
class CMatrix;
struct CAIDoodad;

#include "game/CVector3.h"


/* the shared 16-byte AI position; CLine3 takes it as a CVector3 through a reference cast (copied as two
   doubles; pc-hazards.md) */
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


class CVolFiber : public IVolume {
public:
    CVolFiber(const CLine3&);
    CVolFiber(const CVolFiber&);
    virtual ~CVolFiber();

    unsigned char unknown04[12];
    CLine3 m_line;
};

#include "game/CCollision.h"


#include "game/IVisitor.h"

class MechanicCollisionChecker : public dwi::IVisitor<ISceneNode> {
public:
    MechanicCollisionChecker(const CVolFiber& fiber, float distance, ISceneNode* skip, bool flag60, bool flag61)
        : m_fiber(fiber), data60(flag60), data61(flag61), m_distance(distance), m_nearest(distance), m_skip(skip) {}
    virtual bool Visit(ISceneNode&);
    virtual ~MechanicCollisionChecker() {}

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


#include "game/CAIFilterGlobal.h"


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
