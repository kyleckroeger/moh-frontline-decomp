// capsule.cpp, the whole file (0x800c555c..0x800c74c8): CVolCapsule, a capsule volume (an axis line and a radius). The
// file is compiled with -inline auto,deferred and RTTI: functions are emitted in reverse source order, so the source
// runs from the end of the image to its start. The destructor is the class's key function, so the file owns its
// virtual table and RTTI records.
//
// Collision tests return 1 (apart), 2 (touching, within CONTACT_EPSILON) or 3 (overlapping); when asked, they raise
// the collision's result to that and add a contact when touching. Tests that another volume implements reverse the
// collision's order and let that volume test this one.
//
// The classes and functions are named by the mangled symbols. Members, the vector helpers, the contact record and the
// result codes' meaning are inferred.
#include <math.h>
#include "game/CVector3.h"
#include "game/CLine3.h"
#include "game/SClsnContact.h"
#include "game/CPlane.h"
#include "game/CCollision.h"
#include "game/IVolume.h"
#include "game/CCSGVolume.h"
#include "game/CVolSphere.h"
#include "game/CCDBObject.h"
#include "game/CVolFiber.h"
#include "game/CWorldVolume.h"
#include "game/CVolCapsule.h"
#include "game/CAnimatedVolume.h"
#include "game/CVolBox.h"
#include "game/CMatrix.h"

class CDrawContext;
class CTriangle;

extern const float CONTACT_EPSILON;
extern const float CONTACT_EPSILON_SQRD;

static int FindIntersection(const CLine3& line, const CVolCapsule& capsule, float* afT);

inline int CompareSqrd(float distSq) {
    if (-distSq > CONTACT_EPSILON_SQRD)
        return 1;
    if (distSq > CONTACT_EPSILON_SQRD)
        return 3;
    return 2;
}

// FindIntersection's helpers (inferred; each reproduces a register or stack-slot detail of the original,
// research/notes/findintersection-row66.md).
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

class CPlane;

inline int Compare(float separation) {
    if (separation > CONTACT_EPSILON)
        return 1;
    if (separation < -CONTACT_EPSILON)
        return 3;
    return 2;
}

/* inferred: the sphere centre returned through an inline, whose returned
   copy is the dead copy at the bottom of the original frame */
inline CVector3 SphereCenter(const CVolSphere& s) { return s.GetCenter(); }

class CCollision;

class CLine3;
class CCSGVolume;

CVolCapsule::~CVolCapsule() {
}

IVolume* CVolCapsule::Create() const {
    return new CVolCapsule;
}

// The other capsule with its axis end points transformed by the matrix.
void CVolCapsule::TransformedCopy(const IVolume& volume, const CMatrix& matrix) {
    const CVolCapsule& other = (const CVolCapsule&)volume;
    CVector3 start;
    CVector3 end;

    m_radius = other.m_radius;
    m_line = other.m_line;
    matrix.TransformPoint(start, other.m_line.m_start);
    matrix.TransformPoint(end, other.m_line.m_end);
    m_line.SetSE(start, end);
}

int CVolCapsule::TestCollision(const IVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolCapsule::TestCollision(const CVolBox& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

// As the point test, with the sphere's radius taken off the separation too.
int CVolCapsule::TestCollision(const CVolSphere& other, CCollision& collision, bool flag) const {
    float t;
    CVector3 nearest;
    CVector3 point = SphereCenter(other);
    m_line.GetProjection(point, nearest, t);
    if (t < 0.0f) {
        t = 0.0f;
        nearest = m_line.GetStart();
    } else if (t > 1.0f) {
        t = 1.0f;
        nearest = m_line.GetEnd();
    }
    CVector3 direction;
    direction.d.v[0] = point.d.v[0] - nearest.d.v[0];
    direction.d.v[1] = point.d.v[1] - nearest.d.v[1];
    direction.d.v[2] = point.d.v[2] - nearest.d.v[2];
    float lengthSq = direction.LengthSq();
    float separation = sqrtf(lengthSq) - m_radius - other.GetRadius();
    int result;
    if (separation > CONTACT_EPSILON)
        result = 1;
    else if (separation < -CONTACT_EPSILON)
        result = 3;
    else
        result = 2;
    if (flag) {
        if (result > collision.m_result)
            collision.m_result = result;
        if (result == 2) {
            direction.Unitize();
            SClsnContact contact;
            contact.m_depth = separation;
            float radius = m_radius;
            float x = radius * direction.d.v[0];
            float y = radius * direction.d.v[1];
            float z = radius * direction.d.v[2];
            contact.m_position.d.v[0] = nearest.d.v[0] + x;
            contact.m_position.d.v[1] = nearest.d.v[1] + y;
            contact.m_position.d.v[2] = nearest.d.v[2] + z;
            contact.m_normal = direction;
            contact.m_tri = 0;
            contact.m_object = 0;
            collision.AddContact(contact);
        }
    }
    return result;
}

// The other axis is projected on this one at both ends. When it lies wholly past this axis's end or start, the
// separation is the nearer end's distance along the axis, otherwise the segments' distance less the radii.
int CVolCapsule::TestCollision(const CVolCapsule& other, CCollision& collision, bool flag) const {
    float radii = m_radius + other.m_radius;
    float radiiSq = radii * radii;
    CLine3 otherAxis = other.m_line;
    bool alongAxis = true;
    bool pastEnd = false;
    CVector3 p0;
    CVector3 p1;
    float t0;
    float t1;
    m_line.GetProjection(otherAxis.m_start, p0, t0);
    m_line.GetProjection(otherAxis.m_end, p1, t1);
    float s;
    float t;
    float distSq;
    m_line.GetSquaredDistanceBetweenSegments(other.m_line, s, t, &distSq);
    float length = m_line.GetLength();
    if (distSq <= radiiSq + CONTACT_EPSILON) {
        float separation;
        if (t0 > 1.0f + CONTACT_EPSILON && t1 > 1.0f + CONTACT_EPSILON) {
            float a = (t0 - 1.0f) * length;
            float b = (t1 - 1.0f) * length;
            separation = a > b ? b : a;
            pastEnd = true;
        } else if (t0 < -CONTACT_EPSILON && t1 < -CONTACT_EPSILON) {
            float a = -t0 * length;
            float b = -t1 * length;
            separation = a > b ? b : a;
        } else {
            float otherRadius = other.m_radius;
            separation = sqrtf(distSq) - (m_radius + otherRadius);
            alongAxis = false;
        }
        int result = Compare(separation);
        if (flag && result != 1) {
            CVector3 normal;
            CVector3 point;
            if (alongAxis) {
                normal = m_line.GetDirection();
                if (pastEnd) {
                    normal *= -1.0f;
                    point = m_line.GetStart();
                } else {
                    point = m_line.GetEnd();
                }
            } else {
                normal = otherAxis.GetStart();
                normal.d.v[0] -= p0.d.v[0];
                normal.d.v[1] -= p0.d.v[1];
                normal.d.v[2] -= p0.d.v[2];
                normal.Normalize();
                point.Scale(normal, m_radius);
                point += p0;
            }
            if (result > collision.m_result)
                collision.m_result = result;
            if (result == 2) {
                SClsnContact contact;
                contact.m_depth = separation;
                contact.m_position = point;
                contact.m_normal = normal;
                contact.m_tri = 0;
                contact.m_object = 0;
                collision.AddContact(contact);
            }
        }
        return result;
    }
    return 1;
}

int CVolCapsule::TestCollision(const CCDBObject& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolCapsule::TestCollision(const CVolFiber& other, CCollision& collision, bool flag) const {
    const CLine3& line = other.GetLine();
    collision.m_scaleTime = 1;
    return TestCollision(line, collision, flag);
}

int CVolCapsule::TestCollision(const CAnimatedVolume& other, CCollision& collision, bool flag) const {
    return TestCollision((const CVolSphere&)other, collision, flag);
}

int CVolCapsule::TestCollision(const CCSGVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CVolCapsule::TestCollision(const CWorldVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

// The point projected on the axis, clamped to its ends; the separation is the distance less the radius.
int CVolCapsule::TestCollision(CVector3 point, CCollision& collision, bool flag) const {
    float t;
    CVector3 nearest;
    m_line.GetProjection(point, nearest, t);
    if (t < 0.0f) {
        t = 0.0f;
        nearest = m_line.GetStart();
    } else if (t > 1.0f) {
        t = 1.0f;
        nearest = m_line.GetEnd();
    }
    CVector3 direction;
    direction.d.v[0] = point.d.v[0] - nearest.d.v[0];
    direction.d.v[1] = point.d.v[1] - nearest.d.v[1];
    direction.d.v[2] = point.d.v[2] - nearest.d.v[2];
    float lengthSq = direction.LengthSq();
    float separation = sqrtf(lengthSq) - m_radius;
    int result;
    if (separation > CONTACT_EPSILON)
        result = 1;
    else if (separation < -CONTACT_EPSILON)
        result = 3;
    else
        result = 2;
    if (flag) {
        if (result > collision.m_result)
            collision.m_result = result;
        if (result == 2) {
            direction.Unitize();
            SClsnContact contact;
            contact.m_depth = separation;
            float radius = m_radius;
            float x = radius * direction.d.v[0];
            float y = radius * direction.d.v[1];
            float z = radius * direction.d.v[2];
            contact.m_position.d.v[0] = nearest.d.v[0] + x;
            contact.m_position.d.v[1] = nearest.d.v[1] + y;
            contact.m_position.d.v[2] = nearest.d.v[2] + z;
            contact.m_normal = direction;
            contact.m_tri = 0;
            contact.m_object = 0;
            collision.AddContact(contact);
        }
    }
    return result;
}

// The line against the capsule in the frame of an orthonormal basis (kU, kV, kW) whose kW is the capsule's unit axis;
// up to two line parameters in afT, scaled back by the line direction's length. The algorithm appears to follow Wild
// Magic's line-capsule intersection (inferred).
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

int CVolCapsule::TestCollision(const CTriangle&, CCollision&, bool) const {
    return 0;
}

bool CVolCapsule::TestVisibility(CDrawContext&) const {
    return true;
}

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
