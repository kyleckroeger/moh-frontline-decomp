// A fragment of AIFilter.cpp (0x8005bea4): the static
// CAIFilterGlobal::GetCollisionDistLineToEnvironment. A line from the start to
// the end position (CLine3's inline constructor through SetSE, as in
// fiber_dtor.cpp) becomes a fiber volume and is tested against the world
// object's bounding volume (a hit scales the distance by the collision's t);
// then every static object is visited with a MechanicCollisionChecker that
// skips the filter's own scene node (through its script object) and keeps
// the nearest distance. The result is the distance when anything was hit,
// otherwise -1.0f. The file name is this project's; the original record is
// AIFilter.cpp, between AIFilter_caifilterobject_dtor.cpp and
// AIFilter_mechchecker_dtor.cpp. The classes, the template and the functions
// are named by the mangled symbols; the scene-node and volume virtuals are
// declared in table order; the positions (the shared 16-byte CAIFilterRealPosition)
// are read as CVector3s through reference casts (copied as double pairs), CLine3 as
// 16-byte aligned (the function realigns its stack; see AIFilter_linechecks.cpp), and the members, the
// checker's constructor and the owner chain from the filter are inferred.
// BSGO_Basic's three words precede its table pointer, as in
// thrown_obj_ctor.cpp. CLine3 has an inline (weak) destructor: the original's
// exception table covers the line. The checker's and the line's inline
// destructors and the visitor's weak table and destructor the compiler emits
// are weak duplicates, linked to the
// original copies (the checker's in AIFilter_mechchecker_dtor.cpp). The -1.0f
// constant is an item of the file's .sdata2 pool.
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
    MechanicCollisionChecker(const CVolFiber& fiber, float distance, ISceneNode* skip)
        : m_fiber(fiber), data60(0), data61(0), m_distance(distance), m_nearest(distance), m_skip(skip) {}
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
