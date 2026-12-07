// A fragment of static_obj.cpp (0x800b1bd0): CStaticObject's world and local
// bounding-volume getters (the volume pointers kept for type 3 and for types
// 0 to 2, none for other types) and setters for types 3 and 0 (the world
// setter transforms a new volume by the object's transform unless it is the
// other world volume, and for type 0 calls two of the object's virtual
// functions). CStaticObject, ISceneNode, IVolume, CMatrix and EVolumeType are
// named by the mangled symbols; the members and the object's virtual slots
// (+88, +92) are inferred, and IVolume's first slots are as in
// animated_volume_dispatch.cpp. The rest of the file is not part of this unit.
#include "game/CMatrix.h"


#include "game/IVolume.h"


#include "game/ISceneNode.h"


#include "game/CStaticObject.h"

IVolume* CStaticObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return m_worldVolume3;
    case 0:
    case 1:
    case 2:
        return m_worldVolume;
    case 4:
        return 0;
    }
    return 0;
}

IVolume* CStaticObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return m_localVolume3;
    case 0:
    case 1:
    case 2:
        return m_localVolume;
    case 4:
        return 0;
    }
    return 0;
}

void CStaticObject::SetWorldBoundingVolume(ISceneNode::EVolumeType type, IVolume* volume) {
    switch (type) {
    case 3:
        if (volume != m_worldVolume)
            volume->TransformedCopy(*volume, m_matrix);
        m_worldVolume3 = volume;
        break;
    case 0:
        if (volume != m_worldVolume3)
            volume->TransformedCopy(*volume, m_matrix);
        m_worldVolume = volume;
        if (GetCollisionId() == -1)
            SetCollisionId((EClsnId)0);
        break;
    case 4:
        break;
    }
}

void CStaticObject::SetLocalBoundingVolume(ISceneNode::EVolumeType type, IVolume* volume) {
    switch (type) {
    case 3:
        m_localVolume3 = volume;
        break;
    case 0:
        m_localVolume = volume;
        break;
    case 4:
        break;
    }
}
