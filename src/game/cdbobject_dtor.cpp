// A fragment of cdbobject.cpp (0x800712e0): the CCDBObject destructor, which is the
// class's key function, so this unit also owns the file's CCDBObject virtual table and
// RTTI records (.data, .sdata, .rodata, .sdata2), as the original file did. The rest
// of cdbobject.cpp stays in its other fragments until they can merge into one unit
// (a stepping stone, accepted 2026-11-13: docs/Remaining.md).
//
// The file name is this project's; the original record is cdbobject.cpp, and the
// destructor follows cdbobject_csg.cpp. IVolume and CCDBObject are the shared
// game/IVolume.h and game/CCDBObject.h. The inline virtuals the table brings (IVolume's
// destructor and defaults, CCDBObject's five weak TestCollision copies, which another
// cdbobject.cpp fragment places) and IVolume's weak table are weak duplicates, linked to
// the original copies.
#include "game/CVector3.h"

#include "game/CCDBObject.h"

CCDBObject::~CCDBObject() {
}
