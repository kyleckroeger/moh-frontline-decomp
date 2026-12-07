// CVector3: the game's 3D vector, shared by every file that uses it (PortReadiness step 3.3).
//
// Layout: four floats, 16 bytes, 8-byte aligned (230 of the 256 matched views say so; the
// rest don't state an alignment). Copies move it as two doubles (lfd/stfd pairs), as the
// copy constructor and assignment of most matched views do.
//
// The fields are plain x, y, z, w. Matched views also spell them d.v[i], d.c.x or c.x
// (a union around them); the original can't have: MWCC 1.3.2 can't reach the members of
// an anonymous struct at all, inside the class or outside, even with gcc_extensions on.
// Moving a file to this header rewrites those spellings.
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
    float x, y, z, w;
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
    CVector3(const float (&v)[3]) { x = v[0]; y = v[1]; z = v[2]; }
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
        *(CVector3Data*)this = *(const CVector3Data*)&other;
        return *this;
    }
    // Assignment from a CMatrix row; the same copy as operator= (decision (al)).
    CVector3 operator=(const CVector3Base& other) {
        *(CVector3Data*)this = *(const CVector3Data*)&other;
        return *this;
    }

    void Set(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    float LengthSq() const { return x * x + y * y + z * z; }
    float LengthSquared() const { return x * x + y * y + z * z; }
    float Length() const { return sqrtf(x * x + y * y + z * z); }               // original
    // original: returns the length; one divide, then three multiplies.
    float Normalize() {
        float length = Length();
        if (length != 0.0f) {
            float scale = 1.0f / length;
            x *= scale;
            y *= scale;
            z *= scale;
        }
        return length;
    }
    float Dot(const CVector3& o) const { return x * o.x + y * o.y + z * o.z; }
    void Cross(const CVector3& a, const CVector3& b) {                         // original
        x = a.y * b.z - a.z * b.y;
        y = a.z * b.x - a.x * b.z;
        z = a.x * b.y - a.y * b.x;
    }
    // original: each component of this is one vector's dot product with v.
    void DotDotDot(const CVector3& a, const CVector3& b, const CVector3& c, const CVector3& v) {
        x = a.x * v.x + a.y * v.y + a.z * v.z;
        y = b.x * v.x + b.y * v.y + b.z * v.z;
        z = c.x * v.x + c.y * v.y + c.z * v.z;
    }
    void Abs(const CVector3& o) { x = __fabs(o.x); y = __fabs(o.y); z = __fabs(o.z); } // original
    CVector3& operator+=(const CVector3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    CVector3& operator-=(const CVector3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    CVector3& operator*=(float f) { x *= f; y *= f; z *= f; return *this; }
    void Scale(const CVector3& o, float k) { x = k * o.x; y = k * o.y; z = k * o.z; } // original
    void Sub(const CVector3& a, const CVector3& b) { x = a.x - b.x; y = a.y - b.y; z = a.z - b.z; } // original
    void Add(const CVector3& o) { x += o.x; y += o.y; z += o.z; }              // original
    // Not in the original's weak copies; impact_dtor's form (its constants keep the pool order only as arguments).
    void Add(float ax, float ay, float az) { x += ax; y += ay; z += az; }
    void Sub(float ax, float ay, float az) { x -= ax; y -= ay; z -= az; }
    // Not in the original's weak copies; Soldier_object_cleanup's (UpdateAnimation) form.
    void SetNegative(const CVector3& o) { x = -o.x; y = -o.y; z = -o.z; }
    // Not in the original's weak copies; cdbgeom_triangle_line's form.
    void Unitize() {
        float length = sqrtf(LengthSq());
        if (length != 0.0f) {
            x *= 1.0f / length;
            y *= 1.0f / length;
            z *= 1.0f / length;
        }
    }
    void Constrain(const CVector3&, float); // a real function (Constrain__8CVector3FRC8CVector3f)
    // View-only inlines (no symbol; ruling 11, 2026-12-06), each in the form and name of the unit that uses it.
    void Zero() { x = y = z = 0.0f; }                                        // name inferred from player_transform
    float Dot(float ax, float ay, float az) const { return x * ax + y * ay + z * az; } // name inferred from proxtrig_point
    bool IsZero() const {                                                    // name inferred from particlesystem_emit
        bool zero = (float)__fabs(LengthSq()) < 1e-6f;
        return zero;
    }
    void Lerp(const CVector3& a, const CVector3& b, float t) {              // name inferred from animmot
        float ax = a.x;
        x = t * (b.x - ax) + ax;
        float ay = a.y;
        y = t * (b.y - ay) + ay;
        float az = a.z;
        z = t * (b.z - az) + az;
    }
    float& operator[](int i) { return (&x)[i]; }                            // inferred from box_pointdist, box_linedist
    const float& operator[](int i) const { return (&x)[i]; }
} __attribute__((aligned(8)));

// Not in the original's weak copies; the form of every matched unit on this header that uses it.
inline CVector3 operator*(float k, const CVector3& v) { return CVector3(k * v.x, k * v.y, k * v.z); }

#endif
