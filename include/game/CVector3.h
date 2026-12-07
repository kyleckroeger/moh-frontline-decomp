// CVector3: the game's 3D vector, shared by every file that uses it (PortReadiness step 3.3).
//
// Layout: four floats, 16 bytes, 8-byte aligned (230 of the 256 matched views say so; the
// rest don't state an alignment). Copies move it as two doubles (lfd/stfd pairs), as the
// copy constructor and assignment of most matched views do.
//
// Storage (question 17, ruled (B) 2026-12-07): the components live in a union member d
// (CVector3Data: double pair[2] / float v[4] / CVector3XYZW c), because the original's one
// out-of-line operator= (player.cpp's weak __as__) copies `d = other.d`. MWCC 1.3.2 can't
// reach the members of an anonymous struct, so plain x/y/z names can't sit beside the union.
// SPELLING RULE: members are spelled d.v[i] (x = d.v[0], y = d.v[1], z = d.v[2], w = d.v[3]),
// except Set, which stores through d.c.x/y/z. The spelling is not cosmetic under MWCC: element
// d.v[i] and member d.c.x schedule differently (plane_ctor needs Dot in d.v, box_sphere needs
// Set in d.c). A NEW inline here must have its spelling tested over every includer
// (one_unit), not picked by taste. Includers spell d.v[i]; d.c only where a unit needs it.
//
// Method bodies follow the original's weak copies where it has them, otherwise the most
// common form among the matched views. A fragment whose own
// view differs keeps it behind a guard until it is re-matched with this one; see
// research/tools/try_header.py and docs/PortReadiness.md.
#ifndef GAME_CVECTOR3_H
#define GAME_CVECTOR3_H

#include "game/msl_sqrtf.h"

struct CVector3XYZW {
    float x, y, z, w;
};

union CVector3Data {
    double pair[2];
    float v[4];
    CVector3XYZW c;
};

// Some views cast to this to copy a vector as two doubles.
struct CVector3Pair {
    double a;
    double b;
};

// The fields live in an 8-byte-aligned plain struct so that the copy constructor can copy
// them as one plain object (see the copy constructor). The base is this project's spelling:
// the original may have used a member or a typedef'd C struct to the same effect; it
// changes neither the layout nor any mangled name.
struct CVector3Base {
    CVector3Data d;
} __attribute__((aligned(8)));

class CVector3 : public CVector3Base {
public:
    // Bodies marked "original" are read from the weak copies the original image keeps
    // (inline functions the compiler didn't inline somewhere): Moh2RelGC.elf has
    // __as__, both constructors, Length, Normalize, Scale, Add, Sub, Abs, Cross and
    // DotDotDot of CVector3.
    CVector3() {}
    CVector3(float ax, float ay, float az) { Set(ax, ay, az); }                 // original (cost: see above)
    // A record's 3-float position (BPD core `position`); inferred from bsbifunc_dump and bsbifunc_mpprompt
    // (decision (i), 2026-12-06). View-only (no symbol).
    CVector3(const float (&v)[3]) { d.v[0] = v[0]; d.v[1] = v[1]; d.v[2] = v[2]; }
    // Inline costs (decision (al), 2026-12-07): under `-inline auto,deferred` with an inline budget CW
    // inlines a function only when its cost is at most 32; player.cpp (BeginUpdate) shows the (fff)
    // constructor and operator= out of line and the copies inlined. The (fff) constructor's body through
    // Set (cost 38; the direct stores cost 28) and operator= returning by value, as the original's one
    // out-of-line __as__ (player.cpp) does (cost 34; by reference 22), give exactly that set. Every
    // includer compiles the same code either way (header_change: 322 users, 53 relabelled).
    // The copy constructor copies the plain base: the compiler moves it as two doubles (lfd/stfd
    // pairs, as the weak __ct__ at 80074bd8 does) but schedules and colours the inlined copy
    // like an implicit one. A cast copy through CVector3Pair (the earlier form) or no copy constructor at all
    // each break a different group of matched units (research/notes/cvector3-header-variants.md).
    CVector3(const CVector3& other) : CVector3Base(other) {}                     // original
    // A CMatrix row (CMatrix.h, decision (al)): the same copy as the copy constructor.
    CVector3(const CVector3Base& other) : CVector3Base(other) {}
    // operator= copies the whole union as one object, as the original's __as__ does
    // (`d = other.d`: lfd, lfd, stfd, stfd where nothing else is scheduled between). The
    // earlier pair cast (`*(CVector3Pair*)this = ...`) gave lfd/stfd/lfd/stfd heap-to-heap
    // (GenerateTestSplinePath); every unit on this header compiles the same code either way.
    CVector3 operator=(const CVector3& other) {
        d = other.d;
        return *this;
    }
    // Assignment from a CMatrix row; the same copy as operator= (decision (al)).
    CVector3 operator=(const CVector3Base& other) {
        d = other.d;
        return *this;
    }

    void Set(float ax, float ay, float az) { d.c.x = ax; d.c.y = ay; d.c.z = az; }
    float LengthSq() const { return d.v[0] * d.v[0] + d.v[1] * d.v[1] + d.v[2] * d.v[2]; }
    float LengthSquared() const { return d.v[0] * d.v[0] + d.v[1] * d.v[1] + d.v[2] * d.v[2]; }
    float Length() const { return sqrtf(d.v[0] * d.v[0] + d.v[1] * d.v[1] + d.v[2] * d.v[2]); }               // original
    // original: returns the length; one divide, then three multiplies.
    float Normalize() {
        float length = Length();
        if (length != 0.0f) {
            float scale = 1.0f / length;
            d.v[0] *= scale;
            d.v[1] *= scale;
            d.v[2] *= scale;
        }
        return length;
    }
    float Dot(const CVector3& o) const { return d.v[0] * o.d.v[0] + d.v[1] * o.d.v[1] + d.v[2] * o.d.v[2]; }
    void Cross(const CVector3& a, const CVector3& b) {                         // original
        d.v[0] = a.d.v[1] * b.d.v[2] - a.d.v[2] * b.d.v[1];
        d.v[1] = a.d.v[2] * b.d.v[0] - a.d.v[0] * b.d.v[2];
        d.v[2] = a.d.v[0] * b.d.v[1] - a.d.v[1] * b.d.v[0];
    }
    // original: each component of this is one vector's dot product with v.
    void DotDotDot(const CVector3& a, const CVector3& b, const CVector3& c, const CVector3& v) {
        d.v[0] = a.d.v[0] * v.d.v[0] + a.d.v[1] * v.d.v[1] + a.d.v[2] * v.d.v[2];
        d.v[1] = b.d.v[0] * v.d.v[0] + b.d.v[1] * v.d.v[1] + b.d.v[2] * v.d.v[2];
        d.v[2] = c.d.v[0] * v.d.v[0] + c.d.v[1] * v.d.v[1] + c.d.v[2] * v.d.v[2];
    }
    void Abs(const CVector3& o) { d.v[0] = __fabs(o.d.v[0]); d.v[1] = __fabs(o.d.v[1]); d.v[2] = __fabs(o.d.v[2]); } // original
    // View-only (no symbol), inferred from projectilebullet (ruling 11): the (fff) constructor's sum.
    CVector3 operator+(const CVector3& o) const { return CVector3(d.v[0] + o.d.v[0], d.v[1] + o.d.v[1], d.v[2] + o.d.v[2]); }
    CVector3& operator+=(const CVector3& o) { d.v[0] += o.d.v[0]; d.v[1] += o.d.v[1]; d.v[2] += o.d.v[2]; return *this; }
    CVector3& operator-=(const CVector3& o) { d.v[0] -= o.d.v[0]; d.v[1] -= o.d.v[1]; d.v[2] -= o.d.v[2]; return *this; }
    CVector3& operator*=(float f) { d.v[0] *= f; d.v[1] *= f; d.v[2] *= f; return *this; }
    void Scale(const CVector3& o, float k) { d.v[0] = k * o.d.v[0]; d.v[1] = k * o.d.v[1]; d.v[2] = k * o.d.v[2]; } // original
    void Sub(const CVector3& a, const CVector3& b) { d.v[0] = a.d.v[0] - b.d.v[0]; d.v[1] = a.d.v[1] - b.d.v[1]; d.v[2] = a.d.v[2] - b.d.v[2]; } // original
    void Add(const CVector3& o) { d.v[0] += o.d.v[0]; d.v[1] += o.d.v[1]; d.v[2] += o.d.v[2]; }              // original
    // Not in the original's weak copies; impact_dtor's form (its constants keep the pool order only as arguments).
    void Add(float ax, float ay, float az) { d.v[0] += ax; d.v[1] += ay; d.v[2] += az; }
    void Sub(float ax, float ay, float az) { d.v[0] -= ax; d.v[1] -= ay; d.v[2] -= az; }
    // Not in the original's weak copies; Soldier_object_cleanup's (UpdateAnimation) form.
    void SetNegative(const CVector3& o) { d.v[0] = -o.d.v[0]; d.v[1] = -o.d.v[1]; d.v[2] = -o.d.v[2]; }
    // Not in the original's weak copies; cdbgeom_triangle_line's form. The length goes through Length() (one
    // inline level deeper than sqrtf(LengthSq())): thrownbullet's ConstrainVelocity orders its sqrtf `volatile`
    // stack slots by that nesting (hA15; every includer byte-exact, 4 relabelled).
    void Unitize() {
        float length = Length();
        if (length != 0.0f) {
            d.v[0] *= 1.0f / length;
            d.v[1] *= 1.0f / length;
            d.v[2] *= 1.0f / length;
        }
    }
    // View-only, declared inline and defined by AnimObjFactory (decision (z3); hC3's form).
    inline void EndianSwap();
    void Constrain(const CVector3&, float); // a real function (Constrain__8CVector3FRC8CVector3f)
    // View-only inlines (no symbol; ruling 11, 2026-12-06), each in the form and name of the unit that uses it.
    void Zero() { d.v[0] = d.v[1] = d.v[2] = 0.0f; }                                        // name inferred from player_transform
    float Dot(float ax, float ay, float az) const { return d.v[0] * ax + d.v[1] * ay + d.v[2] * az; } // name inferred from proxtrig_point
    bool IsZero() const {                                                    // name inferred from particlesystem_emit
        bool zero = (float)__fabs(LengthSq()) < 1e-6f;
        return zero;
    }
    void Lerp(const CVector3& a, const CVector3& b, float t) {              // name inferred from animmot
        float ax = a.d.v[0];
        d.v[0] = t * (b.d.v[0] - ax) + ax;
        float ay = a.d.v[1];
        d.v[1] = t * (b.d.v[1] - ay) + ay;
        float az = a.d.v[2];
        d.v[2] = t * (b.d.v[2] - az) + az;
    }
    float& operator[](int i) { return d.v[i]; }                            // inferred from box_pointdist, box_linedist
    const float& operator[](int i) const { return d.v[i]; }
} __attribute__((aligned(8)));

// Not in the original's weak copies; the form of every matched unit on this header that uses it.
inline CVector3 operator*(float k, const CVector3& v) { return CVector3(k * v.d.v[0], k * v.d.v[1], k * v.d.v[2]); }

#endif
