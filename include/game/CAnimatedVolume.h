// CAnimatedVolume: a collision volume that follows an animated object's bones (a bounding sphere around up to 24
// boxes, one per collision bone); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the base (__RTTI__15CAnimatedVolume), the member functions and the table (mangled names,
// __vt__15CAnimatedVolume). Inferred: the members and their names (animated_volume.cpp, which defines the functions).
#ifndef GAME_CANIMATEDVOLUME_H
#define GAME_CANIMATEDVOLUME_H

#include "game/CVolSphere.h"
#include "game/CVolBox.h"

class CAnimObject;
class CMatrix;
class CVector3;
class CCollision;
class CCDBObject;
class CVolCapsule;
class CVolFiber;
class CWorldVolume;
class CLine3;
class CPlane;
class CTriangle;
class CCSGVolume;
struct CObjLocationCollisionData;
class CObjLocationCollisionMap;

class CAnimatedVolume : public CVolSphere {
public:
    CAnimatedVolume();
    virtual ~CAnimatedVolume();
    virtual IVolume* Create() const;
    virtual void TransformedCopy(const IVolume&, const CMatrix&);
    virtual int TestCollision(const IVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CVolBox&, CCollision&, bool) const;
    virtual int TestCollision(const CVolSphere&, CCollision&, bool) const;
    virtual int TestCollision(const CVolCapsule&, CCollision&, bool) const;
    virtual int TestCollision(const CCDBObject&, CCollision&, bool) const;
    virtual int TestCollision(const CVolFiber&, CCollision&, bool) const;
    virtual int TestCollision(const CAnimatedVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CWorldVolume&, CCollision&, bool) const;
    virtual int TestCollision(CVector3, CCollision&, bool) const;
    virtual int TestCollision(const CLine3&, CCollision&, bool) const;
    virtual int TestCollision(const CPlane&, CCollision&, bool) const;
    virtual int TestCollision(const CTriangle&, CCollision&, bool) const;
    virtual int TestCollision(const CCSGVolume&, CCollision&, bool) const;
    void Set(CObjLocationCollisionData*, CObjLocationCollisionMap*);
    // Inferred inlines (no symbols), defined by animated_volume.cpp (z3).
    inline void UpdateBox(int i, CMatrix* bones, const CMatrix& tm);
    inline void UpdateBoxes();

    bool m_valid;                           // +0x20: the boxes are current
    CObjLocationCollisionData* m_data;
    CObjLocationCollisionMap* m_map;
    CVolBox m_boxes[24];
    CAnimObject* m_object;                  // its animated object (bones and transform)
    unsigned char unknown7b4[12];
};

#endif
