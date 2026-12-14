// CCDBTriangle: a collision-database triangle as a collision primitive (its three vertices; tested against the
// volumes and lines); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: the result types and the members (48
// bytes: the three vertices, separate members: with an array the constructor calls the array constructor helper).
#ifndef GAME_CCDBTRIANGLE_H
#define GAME_CCDBTRIANGLE_H

#include "game/CVector3.h"

class CVolSphere;
class CVolCapsule;
class CVolBox;
class CAnimatedVolume;
class CLine3;
class CCollision;
struct CDBTri;

class CCDBTriangle {
public:
    CCDBTriangle(const CDBTri&);
    int TestCollision(const CVolSphere&, CCollision&, const CDBTri*, bool) const;
    int TestCollision(const CVolCapsule&, CCollision&, const CDBTri*, bool) const;
    int TestCollision(const CAnimatedVolume&, CCollision&, const CDBTri*, bool) const;
    int TestCollision(const CLine3&, CCollision&, const CDBTri*, bool) const;
    int TestCollision(const CVolBox&, CCollision&, const CDBTri*, bool) const;
    CVector3 GetNearestPoint(CVector3, float*, float*) const;

    CVector3 m_v0;
    CVector3 m_v1;
    CVector3 m_v2;
};

#endif
