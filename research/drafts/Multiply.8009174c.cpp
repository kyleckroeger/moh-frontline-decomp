// mB 2026-12-06 (2): statement order by line climb (scratch/loop9/bB/lclimb.py): 27 -> 26.
// mB 2026-12-06: onto CQuaternion.h: 27 unchanged.
// forms1 (2026-11-12): 28 -> 27 real lines with the compound-copy Mul on the three x*rtd terms
// (sweep2's grid; small value-returning inline, accepted 2026-11-12).
// The start of quaternion.cpp (0x80091420): CQuaternion::EndianSwap
// byte-swaps the vector part and then the scalar part; Rotate(out, v) rotates
// a vector by the quaternion's rotation matrix (elements built from doubled
// products, then applied as v times the matrix) and Rotate(v) rotates in
// place through a copy. CQuaternion and CVector3 are named by the mangled
// symbols; the member layout (scalar first) is inferred from the order of the
// swaps, and CVector3 is the 16-byte doubleword-copied view of
// matrix_translate.cpp. The conversion helpers are the inlined ones described
// in propdat.cpp (inferred). Rotate(v) inlines Rotate(out, v), which is
// emitted after it, so this file is compiled with deferred inlining and the
// functions are defined in reverse image order. The interpolation and matrix
// functions after them are not part of this unit.
inline void ChangeEndian(int& value) {
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
}

inline void EndianSwap(float& value, bool) {
    ChangeEndian(*reinterpret_cast<int*>(&value));
}

#include "game/CVector3.h"


#include "game/CQuaternion.h"

void CQuaternion::Rotate(CVector3& out, CVector3 v) {
    float xx = 2.0f * x * x;
    float yy = 2.0f * y * y;
    float zz = 2.0f * z * z;
    float xy = 2.0f * x * y;
    float xz = 2.0f * x * z;
    float yz = 2.0f * y * z;
    float wx = 2.0f * w * x;
    float wy = 2.0f * w * y;
    float wz = 2.0f * w * z;
    float m00 = 1.0f - (yy + zz);
    float m01 = xy - wz;
    float m02 = xz + wy;
    float m10 = xy + wz;
    float m11 = 1.0f - (xx + zz);
    float m12 = yz - wx;
    float m20 = xz - wy;
    float m21 = yz + wx;
    float m22 = 1.0f - (xx + yy);
    out.d.v[0] = m00 * v.d.v[0] + m10 * v.d.v[1] + m20 * v.d.v[2];
    out.d.v[1] = m01 * v.d.v[0] + m11 * v.d.v[1] + m21 * v.d.v[2];
    out.d.v[2] = m02 * v.d.v[0] + m12 * v.d.v[1] + m22 * v.d.v[2];
}

void CQuaternion::Rotate(CVector3& v) {
    Rotate(v, v);
}

void CQuaternion::EndianSwap() {
    ::EndianSwap(x, true);
    ::EndianSwap(y, true);
    ::EndianSwap(z, true);
    ::EndianSwap(w, true);
}

// Inferred: a value-returning product helper (its return temporary gives the
// original's register colouring for the three scaled vector terms).
inline float Mul(float a, float b) { float r = a; r *= b; return r; }
void CQuaternion::Multiply(CQuaternion q) {
    float const rtc = q.z;
    float ny = z * q.x - x * rtc;
    float nx = y * rtc - z * q.y;
    float nz = x * q.y - y * q.x;
    float const rtd = q.w;
    float bz = rtc * w;
    float az = Mul(z, rtd);
    float nw = w * rtd - (x * q.x + y * q.y + z * rtc);
    float by = q.y * w;
    float bx = q.x * w;
    float ay = Mul(y, rtd);
    float ax = Mul(x, rtd);
    w = nw;
    x = nx + ax + bx;
    y = ny + ay + by;
    z = nz + az + bz;
}
