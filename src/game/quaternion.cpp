// quaternion.cpp, the whole file (0x80091420..0x80091e64): CQuaternion. The file is compiled with
// -inline deferred,auto: functions are emitted in reverse source order, so the source runs from the end of the
// image to its start, and Rotate(v) inlines Rotate(out, v), SetFromMatrix Normalize.
//
// CQuaternion, CMatrix and CVector3 are named by the mangled symbols; the scalar-first member layout is inferred
// from the order of EndianSwap. The byte-swap helpers are the inlined ones of propdat.cpp (names inferred).
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"

extern "C" double acos(double);
extern "C" double sin(double);

void CQuaternion::Set(float nx, float ny, float nz, float nw) {
    x = nx;
    y = ny;
    z = nz;
    w = nw;
}

void CQuaternion::Normalize() {
    float len = sqrtf(x * x + y * y + z * z + w * w);
    float inv = 1.0f / len;
    x *= inv;
    y *= inv;
    z *= inv;
    w *= inv;
}

// Builds the rotation matrix; the products are written 2*a*b, which the compiler shares as doubled factors.
void CQuaternion::GetMatrix(CMatrix& mtx) const {
    float xx = 2.0f * x * x;
    float yy = 2.0f * y * y;
    float zz = 2.0f * z * z;
    float xy = 2.0f * x * y;
    float xz = 2.0f * x * z;
    float yz = 2.0f * y * z;
    float wx = 2.0f * w * x;
    float wy = 2.0f * w * y;
    float wz = 2.0f * w * z;
    mtx.right.d.v[0] = 1.0f - (yy + zz);
    mtx.right.d.v[1] = xy - wz;
    mtx.right.d.v[2] = xz + wy;
    mtx.right.d.v[3] = 0.0f;
    mtx.front.d.v[0] = xy + wz;
    mtx.front.d.v[1] = 1.0f - (xx + zz);
    mtx.front.d.v[2] = yz - wx;
    mtx.front.d.v[3] = 0.0f;
    mtx.up.d.v[0] = xz - wy;
    mtx.up.d.v[1] = yz + wx;
    mtx.up.d.v[2] = 1.0f - (xx + yy);
    mtx.up.d.v[3] = 0.0f;
    mtx.pos.d.v[0] = 0.0f;
    mtx.pos.d.v[1] = 0.0f;
    mtx.pos.d.v[2] = 0.0f;
    mtx.pos.d.v[3] = 1.0f;
}

// The usual trace / largest-diagonal method, with a next-index table and component pointers, then normalised.
void CQuaternion::SetFromMatrix(const CMatrix& mtx) {
    float tr = mtx.right.d.v[0] + mtx.front.d.v[1] + mtx.up.d.v[2];
    if (tr > 0.0f) {
        float s = sqrtf(tr + 1.0f);
        w = s * 0.5f;
        s = 0.5f / s;
        x = s * (mtx.up.d.v[1] - mtx.front.d.v[2]);
        y = s * (mtx.right.d.v[2] - mtx.up.d.v[0]);
        z = s * (mtx.front.d.v[0] - mtx.right.d.v[1]);
    } else {
        static const int next[3] = {1, 2, 0};
        int i = 0;
        if (mtx.front.d.v[1] > mtx.right.d.v[0]) {
            i = 1;
        }
        if (mtx.up.d.v[2] > ((const float (*)[4])&mtx.right)[i][i]) {
            i = 2;
        }
        int j = next[i];
        int k = next[j];
        float s = sqrtf(((const float (*)[4])&mtx.right)[i][i] - ((const float (*)[4])&mtx.right)[j][j] - ((const float (*)[4])&mtx.right)[k][k] + 1.0f);
        float* q[3] = {&x, &y, &z};
        *q[i] = s * 0.5f;
        s = 0.5f / s;
        *q[j] = s * (((const float (*)[4])&mtx.right)[j][i] + ((const float (*)[4])&mtx.right)[i][j]);
        *q[k] = s * (((const float (*)[4])&mtx.right)[k][i] + ((const float (*)[4])&mtx.right)[i][k]);
        w = s * (((const float (*)[4])&mtx.right)[k][j] - ((const float (*)[4])&mtx.right)[j][k]);
    }
    Normalize();
}

// Interpolates along the shorter arc, with a linear blend when the two are nearly equal.
void CQuaternion::Slerp(CQuaternion from, CQuaternion to, float t) {
    float cosom, omega, sinom, scale0, scale1;
    cosom = to.x * from.x + to.y * from.y + to.z * from.z + to.w * from.w;
    if (cosom < 0.0f) {
        cosom = -cosom;
        x = -from.x;
        y = -from.y;
        z = -from.z;
        w = -from.w;
    } else {
        x = from.x;
        y = from.y;
        z = from.z;
        w = from.w;
    }
    if (1.0f - cosom > 0.0005f) {
        omega = acos(cosom);
        sinom = sin(omega);
        scale0 = (float)sin((1.0f - t) * omega) / sinom;
        scale1 = (float)sin(t * omega) / sinom;
    } else {
        scale0 = 1.0f - t;
        scale1 = t;
    }
    x = scale0 * to.x + scale1 * x;
    y = scale0 * to.y + scale1 * y;
    z = scale0 * to.z + scale1 * z;
    w = scale0 * to.w + scale1 * w;
}

// Inferred value-returning product helper.
inline float Mul(float a, float b) { float r = a; r *= b; return r; }

// The Hamilton product this * q, through local copies of both operands' components; the vector part accumulates the
// cross product, then this's vector scaled by q.w, then q's vector scaled by w.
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

// v times the rotation matrix, whose elements are built from doubled products.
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

void CQuaternion::EndianSwap() {
    ::EndianSwap(x, true);
    ::EndianSwap(y, true);
    ::EndianSwap(z, true);
    ::EndianSwap(w, true);
}
