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
// functions are defined in reverse image order. Multiply follows them; the
// interpolation and matrix functions after it are not part of this unit.
inline void ChangeEndian(int& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
#endif
}

inline void EndianSwap(float& value, bool) {
    ChangeEndian(*reinterpret_cast<int*>(&value));
}

#include "game/CVector3.h"


#include "game/CQuaternion.h"


// Multiply (emitted last, so defined first): the Hamilton product this * q,
// written through local copies of both operands' components (the declaration
// order and the separate scalar store are what give the original's registers
// and schedule); the vector part accumulates the cross product, then this's
// vector scaled by q.w, then q's vector scaled by w. Mul is an inferred
// value-returning product helper.
inline float Mul(float a, float b) { float r = a; r *= b; return r; }

void CQuaternion::Multiply(CQuaternion q) {
    float x1;
    float y1;
    float nz;
    float z1;
    float x2;
    float y2;
    float z2;
    float ax;
    float nx;
    float ny;
    float w1;
    float w2;
    float bx;
    float by;
    float bz;
    float ay;
    float az;
    x1 = x;
    y1 = y;
    z1 = z;
    x2 = q.x;
    y2 = q.y;
    w1 = w;
    z2 = q.z;
    w2 = q.w;
    w = w1 * w2 - (x1 * x2 + y1 * y2 + z1 * z2);
    nx = y1 * z2 - z1 * y2;
    ny = z1 * x2 - x1 * z2;
    nz = x1 * y2 - y1 * x2;
    bx = Mul(x2, w1);
    az = Mul(z1, w2);
    ax = x1;
    ax *= w2;
    by = Mul(y2, w1);
    nx += ax;
    bz = Mul(z2, w1);
    ay = Mul(y1, w2);
    nz += az;
    nz += bz;
    ny += ay;
    nx += bx;
    ny += by;
    x = nx;
    y = ny;
    z = nz;
}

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
