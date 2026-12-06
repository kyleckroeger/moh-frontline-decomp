// CCDBObject: the weak TestCollision defaults (no collision) for triangles,
// planes, points, world volumes and CDB objects. The names come from the
// mangled symbols; the class is a non-virtual view and the result type (bool)
// is inferred. They are inline in the original (weak symbols), so they are
// defined __declspec(weak). The rest of the file is not part of this unit.
class CCollision;
class CTriangle;
class CPlane;
class CWorldVolume;

#include "game/CVector3.h"

class CCDBObject {
public:
    int TestCollision(const CTriangle&, CCollision&, bool) const;
    int TestCollision(const CPlane&, CCollision&, bool) const;
    int TestCollision(CVector3, CCollision&, bool) const;
    int TestCollision(const CWorldVolume&, CCollision&, bool) const;
    int TestCollision(const CCDBObject&, CCollision&, bool) const;
};

__declspec(weak) int CCDBObject::TestCollision(const CTriangle&, CCollision&, bool) const {
    return false;
}

__declspec(weak) int CCDBObject::TestCollision(const CPlane&, CCollision&, bool) const {
    return false;
}

__declspec(weak) int CCDBObject::TestCollision(CVector3, CCollision&, bool) const {
    return false;
}

__declspec(weak) int CCDBObject::TestCollision(const CWorldVolume&, CCollision&, bool) const {
    return false;
}

__declspec(weak) int CCDBObject::TestCollision(const CCDBObject&, CCollision&, bool) const {
    return false;
}
