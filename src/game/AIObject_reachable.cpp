// A fragment of AIObject.cpp (0x800480a4): CAIObject::IsObjectReachable
// reports whether the line from the AI object's position to the target, both
// raised by 0.4, is clear of the environment. The classes and functions are
// named by the mangled symbols; the members are inferred from offsets. The
// object's position is the game's CVector3 (copied as a doubleword pair) and
// is converted through an inferred inline constructor (as in
// AIFilter_queries.cpp, now CAIFilterRealVector3.h's); the target's copy is
// written out through the (fff) constructor, z and y read first (decision
// (cu)). The rest of the file is in other units.


#include "game/CVector3.h"

#include "game/CAIFilterRealVector3.h"

class CAIFilterObject;

#include "game/CAIFilterGlobal.h"


class CAIObject {
public:
    bool IsObjectReachable(const CAIFilterRealPosition&);

    unsigned char unknown00[8];
    CAIFilterObject* m_filter;
    unsigned char unknown0c[12];
    CVector3 m_position;
};

bool CAIObject::IsObjectReachable(const CAIFilterRealPosition& target) {
    CAIFilterRealPosition from(m_position);
    from.z += 0.4f;
    float z = target.z;                         // the copy in the original's load order (decision (cu))
    float y = target.y;
    CAIFilterRealPosition to(target.x, y, z);
    to.z += 0.4f;
    return !CAIFilterGlobal::CheckCollisionLineToEnvironment(from, to, m_filter);
}
