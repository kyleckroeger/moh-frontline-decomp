// mB 2026-12-06: promoted scratch/loop4/on4/fi/fi_best194.cpp (266 -> 194, blind 0): named fx/fy, 1.0f / sqrtf in one expression, fInvLength-first products, recomputed sqrtf(fB * fB - (kD.d.c.x * kD.d.c.x + kD.d.c.y * kD.d.c.y) * fC) argument. On the shared CVector3.h it is 208 (with a file-local NormalizeLength of this view's form; 513 with the header's Normalize): own view kept.
// mN3 loop12 2026-12-07: 194 -> 137: kP.x*kP.x + kP.y*kP.y written y first (removes the one conflicting edge), kU.x through a named local fUx copied into kU after the branches, kP.z as the named local fPz (declared between fA and fB, its dot spelled out: through Dot it stays the inline's temp). Notes: research/drafts/notes/FindIntersection.800c5cb4.md.
// mS loop13 2026-12-07: 137 -> 63: the vertical branch uses fDiscr/fRoot (not fA/fB); no named fA in the general branch (kD.x*kD.x + kD.y*kD.y written at each of its three uses: its CSE temp is numbered late, so fA is coloured after fB/fC); declaration order fInv, fB, fPz, fC, ...; sqrtf(fDiscr) (same code); fB -= fWLength * kD.z (operand order). Notes: research/drafts/notes/FindIntersection.800c5cb4.md.
// mS2 loop13 2026-12-07: 63 -> 11: kU block in an inline BasisU(kU, kW, fInvLength) (fy/fx/fUx its locals: fUx coloured first) with kV.x spelling kW.z as d.c.z (the post-join kW.z reload becomes an IR CSE temp); Sqrt(x) wrapper for the four roots and in Normalize (sqrtf spill-slot order = inline depth order); FAbs(float) returning double for fy/fx/fabs(kD.z) (one vreg for fabs+frsp); SquareTo(fRadiusSqr, m_radius) out-reference (radius load numbered above the fabs); fB and the fA sums y-term first. Notes: research/drafts/notes/FindIntersection.800c5cb4.md.
// A fragment of capsule.cpp (0x800c568c): CVolCapsule's TestVisibility
// (always visible) and triangle test (no collision), then its plane test.
// When both axis end points lie on the same side of the plane beyond the
// radius, the plane is tested against a sphere of the capsule's radius at the
// end point nearer to it; otherwise the capsule straddles the plane: the
// collision's result is raised to 3 when asked, and 3 is returned. The file
// name is this project's; the original record is capsule.cpp. The classes and
// functions are named by the mangled symbols; the members, the plane distance
// helper and the result codes are inferred (as in capsule_dispatch.cpp).
#include <math.h>

class CMatrix;
class CDrawContext;
class IVolume;

// Inferred: CVector3 as four floats overlaid with two doubles (its copies
// move doubleword pairs).
static inline float Sqrt(float x) { return sqrtf(x); }
union CVector3Data {
    double pair[2];
    float v[4];
    struct { float x, y, z, w; } c;
};

class CVector3 {
public:
    CVector3() {}
    CVector3(const CVector3& o) {
        d.pair[0] = o.d.pair[0];
        d.pair[1] = o.d.pair[1];
    }
    CVector3(float x, float y, float z) {
        d.v[0] = x;
        d.v[1] = y;
        d.v[2] = z;
    }
    void Scale(const CVector3& v, float k) {
        d.v[0] = k * v.d.c.x;
        d.v[1] = k * v.d.v[1];
        d.v[2] = k * v.d.v[2];
    }
    CVector3& operator+=(const CVector3& o) {
        d.v[0] += o.d.v[0];
        d.v[1] += o.d.v[1];
        d.v[2] += o.d.v[2];
        return *this;
    }
    float Dot(const CVector3& o) const { return d.v[0] * o.d.v[0] + d.c.y * o.d.v[1] + d.c.z * o.d.c.z; }
    float LengthSq() const { return d.c.x * d.v[0] + d.c.y * d.c.y + d.c.z * d.c.z; }
    float Normalize() {
        float length = Sqrt(LengthSq());
        if (length != 0.0f) {
            d.c.x *= 1.0f / length;
            d.c.y *= 1.0f / length;
            d.c.z *= 1.0f / length;
        }
        return length;
    }

    CVector3Data d;
} __attribute__((aligned(8)));

// Inferred: the line's start and end (as in fiber_ivolume.cpp) with the
// projection of a point.
class CLine3 {
public:
    bool IsDegenerate() const;
    void GetProjection(CVector3, CVector3&, float&) const;
    CVector3 GetStart() const { return m_start; }
    CVector3 GetEnd() const { return m_end; }
    CVector3 GetDirection() const { return m_dir; }

    CVector3 m_start;
    CVector3 m_end;
    CVector3 m_dir;
};

// Inferred contact record view: two vectors, the separation, an index and
// an object.
struct SClsnContact {
    CVector3 m_vector0;
    CVector3 m_vector1;
    float m_separation;
    int m_index;
    const IVolume* m_object;
} __attribute__((aligned(16)));

extern const float CONTACT_EPSILON;
extern const float CONTACT_EPSILON_SQRD;
class CTriangle;

class CPlane {
public:
    float Dist(const CVector3& v) const {
        return v.d.v[0] * m_normal.d.v[0] + v.d.v[1] * m_normal.d.v[1] + v.d.v[2] * m_normal.d.v[2] - m_d;
    }

    CVector3 m_normal;
    float m_d;
};
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CVolFiber;
class CCDBObject;
class CWorldVolume;
class CAnimatedVolume;

class CCollision {
public:
    void SwapOrder();
    void AddContact(const SClsnContact&);

    unsigned char unknown00[12];
    float m_time;
    unsigned char m_line : 1;
    unsigned char unknown10 : 7;
    unsigned char unknown11[3];
    int m_result;
};

class IVolume {
public:
    virtual ~IVolume();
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
};

class CCSGVolume : public IVolume {};

class CVolSphere : public IVolume {
public:
    CVolSphere(const CVector3& center, float radius) {
        m_radius = radius;
        m_center = center;
    }
    virtual ~CVolSphere();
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

    unsigned char unknown04[8];
    float m_radius;
    CVector3 m_center;} __attribute__((aligned(16)));

class CCDBObject : public IVolume {
public:
};

class CVolFiber : public IVolume {
public:
    const CLine3& GetLine() const;
};

class CWorldVolume : public IVolume {
public:
};

class CVolCapsule : public IVolume {
public:
    virtual ~CVolCapsule();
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
    int TestCollision(const CCSGVolume&, CCollision&, bool) const;
    bool TestVisibility(CDrawContext&) const;

    unsigned char unknown04[8];
    float m_radius;
    CLine3 m_axis;
};

class CAnimatedVolume : public CVolSphere {
public:
};

bool CVolCapsule::TestVisibility(CDrawContext&) const {
    return true;
}

int CVolCapsule::TestCollision(const CTriangle&, CCollision&, bool) const {
    return 0;
}

int CVolCapsule::TestCollision(const CPlane& plane, CCollision& collision, bool flag) const {
    CVector3 start = m_axis.m_start;
    CVector3 end = m_axis.m_end;
    float startDist = plane.Dist(start);
    float endDist = plane.Dist(end);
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
    if (m_axis.IsDegenerate()) {
        CVolSphere sphere(m_axis.GetStart(), m_radius);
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
    collision.m_time = t;
    point.Scale(line.GetDirection(), t);
    point += line.GetStart();
    int result;
    if (collision.m_line) {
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
            m_axis.GetProjection(point, nearest, s);
            if (s < 0.0f)
                nearest = m_axis.GetStart();
            else if (s > 1.0f)
                nearest = m_axis.GetEnd();
            delta.d.v[0] = point.d.v[0] - nearest.d.v[0];
            delta.d.v[1] = point.d.v[1] - nearest.d.c.y;
            delta.d.v[2] = point.d.v[2] - nearest.d.v[2];
            delta.Normalize();
            SClsnContact contact;
            contact.m_separation = -sqrtf(t);
            contact.m_vector0 = delta;
            contact.m_vector1 = point;
            contact.m_index = 0;
            contact.m_object = 0;
            collision.AddContact(contact);
        }
    }
    return result;
}

static inline void SquareTo(float& fOut, float fX) { fOut = fX * fX; }
static inline double FAbs(float v) { return fabs(v); }
static inline void BasisU(CVector3& kU, const CVector3& kW, float& fInvLength) {
    float fy = FAbs(kW.d.c.y);
    float fx = FAbs(kW.d.c.x);
    float fUx;
    if (fx >= fy) {
        fInvLength = 1.0f / sqrtf(kW.d.c.x * kW.d.c.x + kW.d.c.z * kW.d.c.z);
        fUx = fInvLength * -kW.d.c.z;
        kU.d.c.y = 0.0f;
        kU.d.c.z = fInvLength * kW.d.c.x;
    } else {
        fInvLength = 1.0f / sqrtf(kW.d.c.y * kW.d.c.y + kW.d.c.z * kW.d.c.z);
        fUx = 0.0f;
        kU.d.c.y = fInvLength * kW.d.c.z;
        kU.d.c.z = fInvLength * -kW.d.c.y;
    }
    kU.d.v[0] = fUx;
}
static int FindIntersection(const CLine3& line, const CVolCapsule& capsule, float* afT) {
    CVector3 origin = line.m_start;
    CVector3 direction = line.m_dir;
    CVector3 kW = capsule.m_axis.m_dir;
    float fWLength = kW.Normalize();

    CVector3 kU;
    float fInvLength;
    BasisU(kU, kW, fInvLength);
    CVector3 kV;
    kV.d.c.x = kW.d.c.y * kU.d.c.z - kW.d.c.z * kU.d.c.y;
    kV.d.c.y = kW.d.c.z * kU.d.c.x - kW.d.c.x * kU.d.c.z;
    kV.d.c.z = kW.d.c.x * kU.d.c.y - kW.d.c.y * kU.d.c.x;

    CVector3 kD(kU.Dot(direction), kV.Dot(direction), kW.Dot(direction));
    float fDLength = kD.Normalize();
    float fInvDLength = 1.0f / fDLength;

    CVector3 kDiff;
    CVector3 cOrigin = capsule.m_axis.m_start;
    kDiff.d.c.x = origin.d.c.x - cOrigin.d.v[0];
    kDiff.d.c.y = origin.d.c.y - cOrigin.d.c.y;
    kDiff.d.c.z = origin.d.c.z - cOrigin.d.c.z;
    float fInv, fB, fPz, fC, fDiscr, fRoot, fT, fTmp;
    fPz = kW.d.v[0] * kDiff.d.v[0] + kW.d.c.y * kDiff.d.v[1] + kW.d.c.z * kDiff.d.c.z;
    CVector3 kP(kU.Dot(kDiff), kV.Dot(kDiff), fPz);
    float fRadiusSqr;
    SquareTo(fRadiusSqr, capsule.m_radius);


    if ((float)FAbs(kD.d.c.z) >= 1.0f - 1e-05f) {
        fDiscr = fRadiusSqr - (kP.d.c.y * kP.d.c.y + kP.d.c.x * kP.d.c.x);
        if (fDiscr >= 0.0f) {
            fRoot = Sqrt(fDiscr);
            afT[0] = fInvDLength * -(fRoot + fPz);
            afT[1] = fInvDLength * (fRoot + (fWLength - fPz));
            return 2;
        }
        return 0;
    }

    fB = kP.d.c.y * kD.d.c.y + kP.d.c.x * kD.d.c.x;
    fC = kP.d.c.x * kP.d.c.x + kP.d.c.y * kP.d.c.y;
    fC -= fRadiusSqr;
    fDiscr = fB * fB - (kD.d.c.y * kD.d.c.y + kD.d.c.x * kD.d.c.x) * fC;
    if (fDiscr < 0.0f)
        return 0;

    int iQuantity = 0;

    if (fDiscr > 1e-05f) {
        fRoot = Sqrt(fDiscr);
        fInv = 1.0f / (kD.d.c.y * kD.d.c.y + kD.d.c.x * kD.d.c.x);
        fT = (-fB - fRoot) * fInv;
        fTmp = fPz + fT * kD.d.v[2];
        if (0.0f <= fTmp && fTmp <= fWLength)
            afT[iQuantity++] = fT * fInvDLength;

        fT = (-fB + fRoot) * fInv;
        fTmp = fPz + fT * kD.d.c.z;
        if (0.0f <= fTmp && fTmp <= fWLength)
            afT[iQuantity++] = fT * fInvDLength;

        if (iQuantity == 2)
            return 2;
    } else {
        fT = -fB / (kD.d.c.y * kD.d.c.y + kD.d.c.x * kD.d.c.x);
        fTmp = fPz + fT * kD.d.c.z;
        if (0.0f <= fTmp && fTmp <= fWLength) {
            afT[0] = fT * fInvDLength;
            return 1;
        }
    }

    fB += fPz * kD.d.c.z;
    fC += fPz * fPz;
    fDiscr = fB * fB - fC;
    if (fDiscr > 1e-05f) {
        fRoot = Sqrt(fDiscr);
        fT = -fB - fRoot;
        fTmp = fPz + fT * kD.d.c.z;
        if (fTmp <= 0.0f) {
            afT[iQuantity++] = fT * fInvDLength;
            if (iQuantity == 2)
                return 2;
        }

        fT = -fB + fRoot;
        fTmp = fPz + fT * kD.d.c.z;
        if (fTmp <= 0.0f) {
            afT[iQuantity++] = fT * fInvDLength;
            if (iQuantity == 2)
                return 2;
        }
    } else if (fDiscr >= 0.0f) {
        fT = -fB;
        fTmp = fPz + fT * kD.d.c.z;
        if (fTmp <= 0.0f) {
            afT[iQuantity++] = fT * fInvDLength;
            if (iQuantity == 2)
                return 2;
        }
    }

    fB -= fWLength * kD.d.c.z;
    fC += fWLength * (fWLength - 2.0f * fPz);
    fDiscr = fB * fB - fC;
    if (fDiscr > 1e-05f) {
        fRoot = Sqrt(fDiscr);
        fT = -fB - fRoot;
        fTmp = fPz + fT * kD.d.c.z;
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
        fTmp = fPz + fT * kD.d.c.z;
        if (fTmp >= fWLength) {
            afT[iQuantity++] = fT * fInvDLength;
            if (iQuantity == 2)
                return 2;
        }
    }

    return iQuantity;
}
