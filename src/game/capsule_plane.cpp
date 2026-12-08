// A fragment of capsule.cpp (0x800c555c): CVolCapsule's extents (the axis end
// points, each grown by the radius plus the contact epsilon, give the minimum
// and maximum per axis), its TestVisibility (always visible) and triangle
// test (no collision), then its plane test.
// When both axis end points lie on the same side of the plane beyond the
// radius, the plane is tested against a sphere of the capsule's radius at the
// end point nearer to it; otherwise the capsule straddles the plane: the
// collision's result is raised to 3 when asked, and 3 is returned. Then the
// line test: a degenerate axis tests the line against a sphere at the axis
// start; otherwise the file-local FindIntersection (defined at the end) gives
// up to two line parameters, the nearest one in [0, 1] (none: -1) is the hit
// time.
// A miss raises the result to 1. A hit stores the time and the point on the
// line; a fiber line (the collision's line flag) is a contact (2), otherwise
// the hit point is compared with the line's end (2 within the squared
// contact epsilon, else 3). A contact adds the direction from the nearest axis
// point, the hit point and the negated distance to the end. The file name is
// this project's; the original record is capsule.cpp. The classes and
// functions are named by the mangled symbols; the members, the plane distance
// helper, the vector helpers and copies (one double at a time), the
// squared-distance compare and the result codes are inferred (as in
// capsule_dispatch.cpp).
#include <math.h>

class CMatrix;
class CDrawContext;
class IVolume;

// Inferred: CVector3 as four floats overlaid with two doubles (its copies
// move doubleword pairs).


#include "game/CVector3.h"

// Inferred: the line's start and end (as in fiber_ivolume.cpp) with the
// projection of a point.
#include "game/CLine3.h"


// Inferred contact record view: two vectors, the separation, an index and
// an object.
#include "game/SClsnContact.h"


extern const float CONTACT_EPSILON;
extern const float CONTACT_EPSILON_SQRD;
class CTriangle;

#include "game/CPlane.h"

class CVolBox;
class CVolSphere;
class CVolCapsule;
class CVolFiber;
class CCDBObject;
class CWorldVolume;
class CAnimatedVolume;

#include "game/CCollision.h"


#include "game/IVolume.h"


#include "game/CCSGVolume.h"


#include "game/CVolSphere.h"


#include "game/CCDBObject.h"


#include "game/CVolFiber.h"


#include "game/CWorldVolume.h"


#include "game/CVolCapsule.h"


#include "game/CAnimatedVolume.h"

void CVolCapsule::GetExtents(CVector3& min, CVector3& max) const {
    float radius = m_radius + CONTACT_EPSILON;
    {
        CVector3 start = m_line.m_start;
        CVector3 s;
        s.d.v[0] = start.d.v[0] - radius;
        s.d.v[1] = start.d.v[1] - radius;
        s.d.v[2] = start.d.v[2] - radius;
        CVector3 end = m_line.m_end;
        CVector3 e;
        e.d.v[0] = end.d.v[0] - radius;
        e.d.v[1] = end.d.v[1] - radius;
        e.d.v[2] = end.d.v[2] - radius;
        min.d.v[0] = s.d.v[0] < e.d.v[0] ? s.d.v[0] : e.d.v[0];
        min.d.v[1] = s.d.v[1] < e.d.v[1] ? s.d.v[1] : e.d.v[1];
        min.d.v[2] = s.d.v[2] < e.d.v[2] ? s.d.v[2] : e.d.v[2];
    }
    {
        CVector3 start = m_line.m_start;
        CVector3 s;
        s.d.v[0] = start.d.v[0] + radius;
        s.d.v[1] = start.d.v[1] + radius;
        s.d.v[2] = start.d.v[2] + radius;
        CVector3 end = m_line.m_end;
        CVector3 e;
        e.d.v[0] = end.d.v[0] + radius;
        e.d.v[1] = end.d.v[1] + radius;
        e.d.v[2] = end.d.v[2] + radius;
        max.d.v[0] = s.d.v[0] > e.d.v[0] ? s.d.v[0] : e.d.v[0];
        max.d.v[1] = s.d.v[1] > e.d.v[1] ? s.d.v[1] : e.d.v[1];
        max.d.v[2] = s.d.v[2] > e.d.v[2] ? s.d.v[2] : e.d.v[2];
    }
}

bool CVolCapsule::TestVisibility(CDrawContext&) const {
    return true;
}

int CVolCapsule::TestCollision(const CTriangle&, CCollision&, bool) const {
    return 0;
}

int CVolCapsule::TestCollision(const CPlane& plane, CCollision& collision, bool flag) const {
    CVector3 start = m_line.m_start;
    CVector3 end = m_line.m_end;
    float startDist = start.d.v[0] * plane.m_normal.d.v[0] + start.d.v[1] * plane.m_normal.d.v[1] + start.d.v[2] * plane.m_normal.d.v[2] - plane.m_d;
    float endDist = end.d.v[0] * plane.m_normal.d.v[0] + end.d.v[1] * plane.m_normal.d.v[1] + end.d.v[2] * plane.m_normal.d.v[2] - plane.m_d;
    if (startDist * endDist > m_radius * m_radius) {
        float absEnd = fabs(endDist);
        float absStart = fabs(startDist);
        if (absStart <= absEnd) {
            CVolSphere sphere(start, m_radius);
            return sphere.TestCollision(plane, collision, flag);
        }
        CVolSphere sphere(end, m_radius);
        return sphere.TestCollision(plane, collision, flag);
    }
    if (flag && collision.m_result < 3)
        collision.m_result = 3;
    return 3;
}

static int FindIntersection(const CLine3& line, const CVolCapsule& capsule, float* afT);

inline int CompareSqrd(float distSq) {
    if (-distSq > CONTACT_EPSILON_SQRD)
        return 1;
    if (distSq > CONTACT_EPSILON_SQRD)
        return 3;
    return 2;
}

int CVolCapsule::TestCollision(const CLine3& line, CCollision& collision, bool flag) const {
    CVector3 point;
    CVector3 delta;
    CVector3 nearest;
    if (m_line.IsDegenerate()) {
        CVolSphere sphere(m_line.GetStart(), m_radius);
        return sphere.TestCollision(line, collision, flag);
    }
    float afT[2];
    float t;
    switch (FindIntersection(line, *this, afT)) {
    case 0:
        t = -1.0f;
        break;
    case 1:
        t = afT[0];
        break;
    case 2:
        if (afT[0] < afT[1] && afT[0] >= 0.0f)
            t = afT[0];
        else
            t = afT[1];
        break;
    }
    if (t < 0.0f || t > 1.0f) {
        if (flag && collision.m_result < 1)
            collision.m_result = 1;
        return 1;
    }
    collision.m_scale = t;
    point.Scale(line.GetDirection(), t);
    point += line.GetStart();
    int result;
    if (collision.m_scaleTime) {
        t = 0.0f;
        result = 2;
    } else {
        const CVector3& end = line.GetEnd();
        delta.d.v[0] = point.d.v[0] - end.d.v[0];
        delta.d.v[1] = point.d.v[1] - end.d.v[1];
        delta.d.v[2] = point.d.v[2] - end.d.v[2];
        t = delta.LengthSq();
        result = CompareSqrd(t);
        if (result != 2)
            result = 3;
    }
    if (flag) {
        if (result > collision.m_result)
            collision.m_result = result;
        if (result == 2) {
            float s;
            m_line.GetProjection(point, nearest, s);
            if (s < 0.0f)
                nearest = m_line.GetStart();
            else if (s > 1.0f)
                nearest = m_line.GetEnd();
            delta.d.v[0] = point.d.v[0] - nearest.d.v[0];
            delta.d.v[1] = point.d.v[1] - nearest.d.v[1];
            delta.d.v[2] = point.d.v[2] - nearest.d.v[2];
            delta.Normalize();
            SClsnContact contact;
            contact.m_depth = -sqrtf(t);
            contact.m_normal = delta;
            contact.m_position = point;
            contact.m_tri = 0;
            contact.m_object = 0;
            collision.AddContact(contact);
        }
    }
    return result;
}

// FindIntersection (file-local): the line against the capsule in the frame of
// an orthonormal basis (kU, kV, kW) whose kW is the capsule's unit axis; up to
// two line parameters in afT, scaled back by the line direction's length.
// The algorithm appears to follow Wild Magic's line-capsule intersection (inferred); the helpers below are inferred, each
// for a register or stack-slot detail of the original (research/notes/
// findintersection-row66.md): Sqrt puts sqrtf one inline level deeper (spill
// slot order), NormalizeLength keeps this form's colouring, LengthSqXY
// accumulates fA in one register, SquareTo and FAbs (double) number the radius
// load and fabs(kD.z) as the original does, BasisU makes fUx an inline local.
static inline float Sqrt(float x) { return sqrtf(x); }
static inline float NormalizeLength(CVector3& v) {
    float length = Sqrt(v.LengthSq());
    if (length != 0.0f) {
        v.d.v[0] *= 1.0f / length;
        v.d.v[1] *= 1.0f / length;
        v.d.v[2] *= 1.0f / length;
    }
    return length;
}
static inline float LengthSqXY(const CVector3& v) { float f = v.d.v[0] * v.d.v[0]; f += v.d.v[1] * v.d.v[1]; return f; }
static inline void SquareTo(float& fOut, float fX) { fOut = fX * fX; }
static inline double FAbs(float v) { return fabs(v); }
static inline void BasisU(CVector3& kU, const CVector3& kW, float& fInvLength) {
    float fy = FAbs(kW.d.v[1]);
    float fx = FAbs(kW.d.v[0]);
    float fUx;
    if (fx >= fy) {
        fInvLength = 1.0f / sqrtf(kW.d.v[0] * kW.d.v[0] + kW.d.v[2] * kW.d.v[2]);
        fUx = fInvLength * -kW.d.v[2];
        kU.d.v[1] = 0.0f;
        kU.d.v[2] = fInvLength * kW.d.v[0];
    } else {
        fInvLength = 1.0f / sqrtf(kW.d.v[1] * kW.d.v[1] + kW.d.v[2] * kW.d.v[2]);
        fUx = 0.0f;
        kU.d.v[1] = fInvLength * kW.d.v[2];
        kU.d.v[2] = fInvLength * -kW.d.v[1];
    }
    kU.d.v[0] = fUx;
}
static int FindIntersection(const CLine3& line, const CVolCapsule& capsule, float* afT) {
    CVector3 origin = line.m_start;
    CVector3 direction = line.m_dir;
    CVector3 kW = capsule.m_line.m_dir;
    float fWLength = NormalizeLength(kW);

    CVector3 kU;
    float fInvLength;
    BasisU(kU, kW, fInvLength);
    CVector3 kV;
    kV.d.v[0] = kW.d.v[1] * kU.d.v[2] - kW.d.v[2] * kU.d.v[1];
    kV.d.v[1] = kW.d.v[2] * kU.d.v[0] - kW.d.v[0] * kU.d.v[2];
    kV.d.v[2] = kW.d.v[0] * kU.d.v[1] - kW.d.v[1] * kU.d.v[0];

    CVector3 kD(kU.Dot(direction), kV.Dot(direction), kW.Dot(direction));
    float fDLength = NormalizeLength(kD);
    float fInvDLength = 1.0f / fDLength;

    CVector3 kDiff;
    CVector3 cOrigin = capsule.m_line.m_start;
    kDiff.d.v[0] = origin.d.v[0] - cOrigin.d.v[0];
    kDiff.d.v[1] = origin.d.v[1] - cOrigin.d.v[1];
    kDiff.d.v[2] = origin.d.v[2] - cOrigin.d.v[2];
    float fInv, fA, fB, fPz, fC, fDiscr, fRoot, fT, fTmp;
    fPz = kW.d.v[0] * kDiff.d.v[0] + kW.d.v[1] * kDiff.d.v[1] + kW.d.v[2] * kDiff.d.v[2];
    CVector3 kP(kU.Dot(kDiff), kV.Dot(kDiff), fPz);
    float fRadiusSqr;
    SquareTo(fRadiusSqr, capsule.m_radius);

    if ((float)FAbs(kD.d.v[2]) >= 1.0f - 1e-05f) {
        fDiscr = fRadiusSqr - (kP.d.v[1] * kP.d.v[1] + kP.d.v[0] * kP.d.v[0]);
        if (fDiscr >= 0.0f) {
            fRoot = Sqrt(fDiscr);
            afT[0] = fInvDLength * -(fRoot + fPz);
            afT[1] = fInvDLength * (fRoot + (fWLength - fPz));
            return 2;
        }
        return 0;
    }

    fA = LengthSqXY(kD);
    fC = kP.d.v[1] * kP.d.v[1] + kP.d.v[0] * kP.d.v[0];
    fB = kP.d.v[1] * kD.d.v[1] + kP.d.v[0] * kD.d.v[0];
    fC -= fRadiusSqr;
    fDiscr = fB * fB - fA * fC;
    if (fDiscr < 0.0f)
        return 0;

    int iQuantity = 0;

    if (fDiscr > 1e-05f) {
        fRoot = Sqrt(fDiscr);
        fInv = 1.0f / fA;
        fT = (-fB - fRoot) * fInv;
        fTmp = fPz + fT * kD.d.v[2];
        if (0.0f <= fTmp && fTmp <= fWLength)
            afT[iQuantity++] = fT * fInvDLength;

        fT = (-fB + fRoot) * fInv;
        fTmp = fPz + fT * kD.d.v[2];
        if (0.0f <= fTmp && fTmp <= fWLength)
            afT[iQuantity++] = fT * fInvDLength;

        if (iQuantity == 2)
            return 2;
    } else {
        fT = -fB / fA;
        fTmp = fPz + fT * kD.d.v[2];
        if (0.0f <= fTmp && fTmp <= fWLength) {
            afT[0] = fT * fInvDLength;
            return 1;
        }
    }

    fB += fPz * kD.d.v[2];
    fC += fPz * fPz;
    fDiscr = fB * fB - fC;
    if (fDiscr > 1e-05f) {
        fRoot = Sqrt(fDiscr);
        fT = -fB - fRoot;
        fTmp = fPz + fT * kD.d.v[2];
        if (fTmp <= 0.0f) {
            afT[iQuantity++] = fT * fInvDLength;
            if (iQuantity == 2)
                return 2;
        }

        fT = -fB + fRoot;
        fTmp = fPz + fT * kD.d.v[2];
        if (fTmp <= 0.0f) {
            afT[iQuantity++] = fT * fInvDLength;
            if (iQuantity == 2)
                return 2;
        }
    } else if (fDiscr >= 0.0f) {
        fT = -fB;
        fTmp = fPz + fT * kD.d.v[2];
        if (fTmp <= 0.0f) {
            afT[iQuantity++] = fT * fInvDLength;
            if (iQuantity == 2)
                return 2;
        }
    }

    fB -= fWLength * kD.d.v[2];
    fC += fWLength * (fWLength - 2.0f * fPz);
    fDiscr = fB * fB - fC;
    if (fDiscr > 1e-05f) {
        fRoot = Sqrt(fDiscr);
        fT = -fB - fRoot;
        fTmp = fPz + fT * kD.d.v[2];
        if (fTmp >= fWLength) {
            afT[iQuantity++] = fT * fInvDLength;
            if (iQuantity == 2)
                return 2;
        }

        fT = -fB + fRoot;
        fTmp = fPz + fT * kD.d.v[2];
        if (fTmp >= fWLength) {
            afT[iQuantity++] = fT * fInvDLength;
            if (iQuantity == 2)
                return 2;
        }
    } else if (fDiscr >= 0.0f) {
        fT = -fB;
        fTmp = fPz + fT * kD.d.v[2];
        if (fTmp >= fWLength) {
            afT[iQuantity++] = fT * fInvDLength;
            if (iQuantity == 2)
                return 2;
        }
    }

    return iQuantity;
}
