// A fragment of static_obj.cpp (0x800afbf8): CStaticObject's GetCollisionId (the id at +476) and IsVisible (always
// true), on the shared CStaticObject.h. The classes
// and functions are named by the symbols. The rest of the file is in other
// units.
#include "game/CStaticObject.h"

EClsnId CStaticObject::GetCollisionId() const {
    return m_collisionId;
}

bool CStaticObject::IsVisible(CDrawContext&) const {
    return true;
}
