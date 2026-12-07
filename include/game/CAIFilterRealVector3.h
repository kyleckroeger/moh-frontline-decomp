// CAIFilterRealVector3: an AI filter direction or offset (x, y, z), shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: RotateAboutZ is out of line (AIFilter.cpp). 16 bytes (the base's size; its fourth word is w
// here), 8-byte aligned: CAIObject keeps three of them 16 bytes apart (+0x70, +0x80, +0x90) and
// GetCoordinateAxisDirection/SetCoordinateAxisDirection
// copy each as two doubles (lfd, lfd, stfd, stfd), as the copy constructor and operator= below do (one
// CVector3Data copy; a CVector3Pair cast pairs them lfd/stfd instead).
//
// The base CAIFilterRealPosition (x, y, z) is inferred: no symbol shows it, but matched code passes these vectors
// where a const CAIFilterRealPosition& is expected (bsbifunc_coverpoint, AIObject_grenadeshot, CoverPoint_collision,
// AIObject_threat, AIObject_visionseek), as 8 of the 18 views declare it.
// Inferred, not in any mangled name: the member names (x, y, z, w, as the matched views spell them) and the
// inline operators and helpers, each in the form of the views that use it (view-only, ruling 11).
#ifndef GAME_CAIFILTERREALVECTOR3_H
#define GAME_CAIFILTERREALVECTOR3_H

#include "game/CVector3.h"
#include "game/CAIFilterRealPosition.h"

class CAIFilterRealVector3 : public CAIFilterRealPosition {
public:
    CAIFilterRealVector3() {}
    CAIFilterRealVector3(const CAIFilterRealVector3& o) { *(CVector3Data*)this = *(const CVector3Data*)&o; }
    CAIFilterRealVector3& operator=(const CAIFilterRealVector3& o) {
        *(CVector3Data*)this = *(const CVector3Data*)&o;
        return *this;
    }
    // From a game vector (by value, then x, y, z); inferred from AIFilter_soldier_movetarget, AIFilter_queries.
    CAIFilterRealVector3& operator=(CVector3 v) { x = v.d.v[0]; y = v.d.v[1]; z = v.d.v[2]; return *this; }
    CAIFilterRealVector3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
    CAIFilterRealVector3& operator+=(const CAIFilterRealVector3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    CAIFilterRealVector3& operator-=(const CAIFilterRealVector3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    CAIFilterRealVector3 operator*(float f) const {                    // inferred from ObstacleAvoidance
        CAIFilterRealVector3 r(*this);
        r *= f;
        return r;
    }
    void Normalize() {                                                   // inferred from AIObject_visionseek
        float length = sqrtf(x * x + y * y + z * z);
        if (length != 0.0f) {
            x *= 1.0f / length;
            y *= 1.0f / length;
            z *= 1.0f / length;
        }
    }
    float Dot(const CAIFilterRealVector3& v) const { return x * v.x + y * v.y + z * v.z; } // AIObject_visionseek
    void RotateAboutZ(float);
} __attribute__((aligned(8)));

// CAIFilterRealPosition's view-only inlines that need CVector3 or CAIFilterRealVector3 (declared in its header).
inline CAIFilterRealPosition::CAIFilterRealPosition(CVector3 v) : x(v.d.v[0]), y(v.d.v[1]), z(v.d.v[2]) {}
inline CAIFilterRealPosition& CAIFilterRealPosition::operator+=(const CAIFilterRealVector3& v) {
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
}
inline CAIFilterRealPosition CAIFilterRealPosition::operator+(const CAIFilterRealVector3& v) const {
    return CAIFilterRealPosition(x + v.x, y + v.y, z + v.z);
}
inline float CAIFilterRealPosition::GetDistance(const CAIFilterRealPosition& other) const {
    float dy;
    float dz;
    float dx;
    dx = x - other.x;
    dy = y - other.y;
    dz = z - other.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

#endif
