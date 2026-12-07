// dwi::IVisitor: the scene's visitor interface (CScene::VisitAllStaticObjects / VisitAllNodesInVolume call Visit on
// each node and stop when it returns true); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the template argument (__vt__Q23dwi22IVisitor<10ISceneNode>, weak; the weak
// destructor at 0x8001c030), the visitors' Visit overrides (MechanicCollisionChecker, CExplosion, CImpact).
// Inferred: Visit's result type. bool: the caller tests it (scene_visit.cpp) and the overrides return one
// (AIFilter_visit.cpp's MechanicCollisionChecker::Visit); the views that said void only declare it.
#ifndef GAME_IVISITOR_H
#define GAME_IVISITOR_H

namespace dwi {
template <class T>
class IVisitor {
public:
    virtual ~IVisitor() {}
    virtual bool Visit(T&) = 0;
};
}

#endif
