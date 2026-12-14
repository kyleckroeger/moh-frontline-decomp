// matrix.cpp, the start of the file (0x8008e9ec..0x800904e8): the paired-single helpers (asm functions, which the
// compiler emits first, in source order), then CMatrix's byte swap, conversions, inverses, transforms, projections,
// products, scales and the rotations about one axis. Compiled with -inline auto,deferred: the C++ functions are emitted
// in reverse source order. matrix_rotate.cpp and matrix.cpp hold the rest of the file
// (research/notes/merge-matrix.md).
//
// CMatrix, CVector3 and the helpers are named by the mangled symbols; CMatrix is the shared game/CMatrix.h (rows
// right, front, up, pos). Angles are radians, scaled to MathSinCos's fixed-point units (2^24 / 2pi); the long overloads
// take 1/65536 turns in the top 24 bits. Constants are entries of the file's .sdata2 pool. The byte-order helpers are
// the inlined ones described in propdat.cpp (inferred).
#include <math.h>
#include "game/CMatrix.h"
#include "game/CVector4.h"
#include "game/CVector3.h"

extern "C" double atan2(double, double);
extern "C" double asin(double);

inline void ChangeEndian(short& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[2];
    *reinterpret_cast<short*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = c;
    value = *reinterpret_cast<short*>(bytes);
#endif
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

inline void ChangeEndian(unsigned short& value) {
    ChangeEndian(*reinterpret_cast<short*>(&value));
}

template <class T> inline void ChangeEndian(T& value) {
    ChangeEndian(*reinterpret_cast<int*>(&value));
}

void PSMultMatrix(float*, const float*, const float*);
void PSTransformPoint(float*, const float*, const float*);
void PSTransformVector(float*, const float*, const float*);
void PSTransformToLocal(float*, const float*, const float*);
extern "C" void C_MTXFrustum(float (*)[4], float, float, float, float, float, float);

void MathSinCos(long, float*, float*);

void CMatrix::RotateX(float angle) {
    float s;
    float c;
    MathSinCos((long)(2670176.8f * -angle), &s, &c);
    float a0 = front.d.v[0];
    float b0 = up.d.v[0];
    front.d.v[0] = c * a0 + s * b0;
    float a1 = front.d.v[1];
    float b1 = up.d.v[1];
    front.d.v[1] = c * a1 + s * b1;
    float a2 = front.d.v[2];
    float b2 = up.d.v[2];
    front.d.v[2] = c * a2 + s * b2;
    float a3 = front.d.v[3];
    float b3 = up.d.v[3];
    front.d.v[3] = c * a3 + s * b3;
    up.d.v[0] = -s * a0 + c * b0;
    up.d.v[1] = -s * a1 + c * b1;
    up.d.v[2] = -s * a2 + c * b2;
    up.d.v[3] = -s * a3 + c * b3;
}

void CMatrix::RotateY(float angle) {
    float s;
    float c;
    MathSinCos((long)(2670176.8f * -angle), &s, &c);
    float a0 = right.d.v[0];
    float b0 = up.d.v[0];
    right.d.v[0] = c * a0 + -s * b0;
    float a1 = right.d.v[1];
    float b1 = up.d.v[1];
    right.d.v[1] = c * a1 + -s * b1;
    float a2 = right.d.v[2];
    float b2 = up.d.v[2];
    right.d.v[2] = c * a2 + -s * b2;
    float a3 = right.d.v[3];
    float b3 = up.d.v[3];
    right.d.v[3] = c * a3 + -s * b3;
    up.d.v[0] = s * a0 + c * b0;
    up.d.v[1] = s * a1 + c * b1;
    up.d.v[2] = s * a2 + c * b2;
    up.d.v[3] = s * a3 + c * b3;
}

void CMatrix::RotateZ(float angle) {
    float s;
    float c;
    MathSinCos((long)(2670176.8f * -angle), &s, &c);
    float a0 = right.d.v[0];
    float b0 = front.d.v[0];
    right.d.v[0] = c * a0 + s * b0;
    float a1 = right.d.v[1];
    float b1 = front.d.v[1];
    right.d.v[1] = c * a1 + s * b1;
    float a2 = right.d.v[2];
    float b2 = front.d.v[2];
    right.d.v[2] = c * a2 + s * b2;
    float a3 = right.d.v[3];
    float b3 = front.d.v[3];
    right.d.v[3] = c * a3 + s * b3;
    front.d.v[0] = -s * a0 + c * b0;
    front.d.v[1] = -s * a1 + c * b1;
    front.d.v[2] = -s * a2 + c * b2;
    front.d.v[3] = -s * a3 + c * b3;
}

void CMatrix::RotateX(long angle) {
    float radians = (float)(angle >> 8);
    radians *= 9.5825199e-05f;
    RotateX(radians);
}

void CMatrix::RotateY(long angle) {
    float radians = (float)(angle >> 8);
    radians *= 9.5825199e-05f;
    RotateY(radians);
}

void CMatrix::RotateZ(long angle) {
    float radians = (float)(angle >> 8);
    radians *= 9.5825199e-05f;
    RotateZ(radians);
}

void CMatrix::Scale(CVector3 scale) {
    for (int i = 0; i < 4; i++) {
        ((float(*)[4])&right)[i][0] *= scale.d.v[0];
        ((float(*)[4])&right)[i][1] *= scale.d.v[1];
        ((float(*)[4])&right)[i][2] *= scale.d.v[2];
    }
}

void CMatrix::Scale(float scale) {
    for (int i = 0; i < 4; i++) {
        ((float(*)[4])&right)[i][0] *= scale;
        ((float(*)[4])&right)[i][1] *= scale;
        ((float(*)[4])&right)[i][2] *= scale;
    }
}

void CMatrix::Multiply(const CMatrix& a, const CMatrix& b) {
    PSMultMatrix(&right.d.v[0], &a.right.d.v[0], &b.right.d.v[0]);
}

void CMatrix::Perspective(float x, float y, float n, float) {
    C_MTXFrustum((float (*)[4])&right, y * n, -y * n, -x * n, x * n, n, 1000.0f);
}

void CMatrix::Orthographic(float w, float h, float n, float f) {
    float depth = 1.0f / (f - n);
    Ident();
    right.d.v[0] = 1.0f / w;
    front.d.v[1] = 1.0f / h;
    up.d.v[2] = 2.0f * depth;
    pos.d.v[2] = depth * (f + n);
    pos.d.v[3] = 0.0f;
}

void CMatrix::Transform(CVector4& result, CVector3 v) const {
    result.x = v.d.v[0] * right.d.v[0] + v.d.v[1] * front.d.v[0] + v.d.v[2] * up.d.v[0] + pos.d.v[0];
    result.y = v.d.v[0] * right.d.v[1] + v.d.v[1] * front.d.v[1] + v.d.v[2] * up.d.v[1] + pos.d.v[1];
    result.z = v.d.v[0] * right.d.v[2] + v.d.v[1] * front.d.v[2] + v.d.v[2] * up.d.v[2] + pos.d.v[2];
    result.w = v.d.v[0] * right.d.v[3] + v.d.v[1] * front.d.v[3] + v.d.v[2] * up.d.v[3] + pos.d.v[3];
}

void CMatrix::TransformPoint(CVector3& result, CVector3 v) const {
    PSTransformPoint(&result.d.v[0], &right.d.v[0], &v.d.v[0]);
}

void CMatrix::TransformVector(CVector3& result, CVector3 v) const {
    PSTransformVector(&result.d.v[0], &right.d.v[0], &v.d.v[0]);
}

CVector3 CMatrix::TransformToLocal(CVector3 v) const {
    CVector3 result;
    CVector3 delta;
    delta.d.v[2] = v.d.v[2] - pos.d.v[2];
    delta.d.v[1] = v.d.v[1] - pos.d.v[1];
    delta.d.v[0] = v.d.v[0] - pos.d.v[0];
    PSTransformToLocal(&result.d.v[0], &right.d.v[0], &delta.d.v[0]);
    result.d.v[3] = 1.0f;
    return result;
}

void CMatrix::FastInverse(const CMatrix& src) {
    CVector3 r = src.right;
    CVector3 u = src.front;
    CVector3 f = src.up;
    CVector3 p = src.pos;
    right.d.v[0] = src.right.d.v[0];
    right.d.v[1] = src.front.d.v[0];
    right.d.v[2] = src.up.d.v[0];
    right.d.v[3] = 0.0f;
    front.d.v[0] = src.right.d.v[1];
    front.d.v[1] = src.front.d.v[1];
    front.d.v[2] = src.up.d.v[1];
    front.d.v[3] = 0.0f;
    up.d.v[0] = src.right.d.v[2];
    up.d.v[1] = src.front.d.v[2];
    up.d.v[2] = src.up.d.v[2];
    up.d.v[3] = 0.0f;
    pos.d.v[0] = -(p.d.v[0] * r.d.v[0] + p.d.v[1] * r.d.v[1] + p.d.v[2] * r.d.v[2]);
    pos.d.v[1] = -(p.d.v[0] * u.d.v[0] + p.d.v[1] * u.d.v[1] + p.d.v[2] * u.d.v[2]);
    pos.d.v[2] = -(p.d.v[0] * f.d.v[0] + p.d.v[1] * f.d.v[1] + p.d.v[2] * f.d.v[2]);
    pos.d.v[3] = 1.0f;
}

void CMatrix::Inverse(const CMatrix& in) {
    float positive = 0.0f;
    float negative = 0.0f;
    float temp;
    temp = in.right.d.v[0] * in.front.d.v[1] * in.up.d.v[2];
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    temp = in.right.d.v[1] * in.front.d.v[2] * in.up.d.v[0];
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    temp = in.right.d.v[2] * in.front.d.v[0] * in.up.d.v[1];
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    temp = -in.right.d.v[2] * in.front.d.v[1] * in.up.d.v[0];
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    temp = -in.right.d.v[1] * in.front.d.v[0] * in.up.d.v[2];
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    temp = -in.right.d.v[0] * in.front.d.v[2] * in.up.d.v[1];
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    float det = positive + negative;
    if (det == 0.0 || (float)__fabs(det / (positive - negative)) < 1e-15f)
        return;
    {
        det = 1.0f / det;
        right.d.v[0] = det * (in.front.d.v[1] * in.up.d.v[2] - in.front.d.v[2] * in.up.d.v[1]);
        right.d.v[1] = det * -(in.right.d.v[1] * in.up.d.v[2] - in.right.d.v[2] * in.up.d.v[1]);
        right.d.v[2] = det * (in.right.d.v[1] * in.front.d.v[2] - in.right.d.v[2] * in.front.d.v[1]);
        right.d.v[3] = 0.0f;
        front.d.v[0] = det * -(in.front.d.v[0] * in.up.d.v[2] - in.front.d.v[2] * in.up.d.v[0]);
        front.d.v[1] = det * (in.right.d.v[0] * in.up.d.v[2] - in.right.d.v[2] * in.up.d.v[0]);
        front.d.v[2] = det * -(in.right.d.v[0] * in.front.d.v[2] - in.right.d.v[2] * in.front.d.v[0]);
        front.d.v[3] = 0.0f;
        up.d.v[0] = det * (in.front.d.v[0] * in.up.d.v[1] - in.front.d.v[1] * in.up.d.v[0]);
        up.d.v[1] = det * -(in.right.d.v[0] * in.up.d.v[1] - in.right.d.v[1] * in.up.d.v[0]);
        up.d.v[2] = det * (in.right.d.v[0] * in.front.d.v[1] - in.right.d.v[1] * in.front.d.v[0]);
        up.d.v[3] = 0.0f;
        pos.d.v[0] = -(in.pos.d.v[0] * right.d.v[0] + in.pos.d.v[1] * front.d.v[0] + in.pos.d.v[2] * up.d.v[0]);
        pos.d.v[1] = -(in.pos.d.v[0] * right.d.v[1] + in.pos.d.v[1] * front.d.v[1] + in.pos.d.v[2] * up.d.v[1]);
        pos.d.v[2] = -(in.pos.d.v[0] * right.d.v[2] + in.pos.d.v[1] * front.d.v[2] + in.pos.d.v[2] * up.d.v[2]);
        pos.d.v[3] = 1.0f;
    }
}

void CMatrix::Transpose() {
    float (*m)[4] = (float (*)[4])&right;
    for (int i = 1; i < 4; i++) {
        for (int j = 0; j < i; j++) {
            float t = m[i][j];
            m[i][j] = m[j][i];
            m[j][i] = t;
        }
    }
}

void CMatrix::Orthonormalize() {
    CVector3 forward = front;
    CVector3 upRow = up;
    CVector3 rightRow = right;
    rightRow.Normalize();
    CVector3 t;
    t.Scale(rightRow, forward.Dot(rightRow));
    CVector3 f;
    f.Sub(forward, t);
    f.Normalize();
    CVector3 u;
    t.Scale(rightRow, upRow.Dot(rightRow));
    u.Sub(upRow, t);
    t.Scale(f, upRow.Dot(f));
    u.Sub(u, t);
    u.Normalize();
    right.d.v[0] = rightRow.d.v[0]; right.d.v[1] = rightRow.d.v[1]; right.d.v[2] = rightRow.d.v[2];
    front.d.v[0] = f.d.v[0]; front.d.v[1] = f.d.v[1]; front.d.v[2] = f.d.v[2];
    up.d.v[0] = u.d.v[0]; up.d.v[1] = u.d.v[1]; up.d.v[2] = u.d.v[2];
}

void CMatrix::Ident() {
    register CMatrix* mtx = this;
    register float c_zero = 0.0f;
    register float c_one = 1.0f;
    register float c_01;
    register float c_10;

    asm {
        psq_st c_zero, 8(mtx), 0, 0
        ps_merge01 c_01, c_zero, c_one
        psq_st c_zero, 24(mtx), 0, 0
        ps_merge10 c_10, c_one, c_zero
        psq_st c_zero, 32(mtx), 0, 0
        psq_st c_zero, 48(mtx), 0, 0
        psq_st c_01, 16(mtx), 0, 0
        psq_st c_10, 0(mtx), 0, 0
        psq_st c_10, 40(mtx), 0, 0
        psq_st c_01, 56(mtx), 0, 0
        nop
    }
}

void CMatrix::ToEulerXYZ(float& x, float& y, float& z) const {
    if (right.d.v[2] < 1.0f) {
        if (right.d.v[2] > -1.0f) {
            x = asin(-front.d.v[2]);
            y = atan2(-right.d.v[2], up.d.v[2]);
            z = atan2(right.d.v[1], right.d.v[0]);
        } else {
            x = -1.5707964f;
            y = -(float)atan2(front.d.v[0], front.d.v[1]);
            z = 0.0f;
        }
    } else {
        x = 1.5707964f;
        y = atan2(front.d.v[0], front.d.v[1]);
        z = 0.0f;
    }
}

void CMatrix::ToEulerXZY(float& x, float& y, float& z) const {
    if (right.d.v[1] < 1.0f) {
        if (right.d.v[1] > -1.0f) {
            y = atan2(-right.d.v[2], right.d.v[0]);
            z = asin(right.d.v[1]);
            x = atan2(-up.d.v[1], front.d.v[1]);
        } else {
            x = -(float)atan2(front.d.v[2], up.d.v[2]);
            z = -1.5707964f;
            y = 0.0f;
        }
    } else {
        x = atan2(front.d.v[2], up.d.v[2]);
        z = 1.5707964f;
        y = 0.0f;
    }
}

void CMatrix::TibToMOHFL() {
    right.d.v[0] = -right.d.v[0];
    right.d.v[1] = -right.d.v[1];
    right.d.v[2] = -right.d.v[2];
    for (int i = 0; i < 3; i++) {
        float t = ((float(*)[4])&right)[1][i];
        ((float(*)[4])&right)[1][i] = ((float(*)[4])&right)[2][i];
        ((float(*)[4])&right)[2][i] = t;
    }
}

void CMatrix::GetGAMECUBEMatrix34(float (&out)[3][4]) const {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 4; j++)
            out[i][j] = ((float(*)[4])&right)[j][i];
    }
}

void CMatrix::EndianSwap() {
    ChangeEndian(right.d.v[0]);
    ChangeEndian(front.d.v[0]);
    ChangeEndian(up.d.v[0]);
    ChangeEndian(pos.d.v[0]);
    ChangeEndian(right.d.v[1]);
    ChangeEndian(front.d.v[1]);
    ChangeEndian(up.d.v[1]);
    ChangeEndian(pos.d.v[1]);
    ChangeEndian(right.d.v[2]);
    ChangeEndian(front.d.v[2]);
    ChangeEndian(up.d.v[2]);
    ChangeEndian(pos.d.v[2]);
    ChangeEndian(right.d.v[3]);
    ChangeEndian(front.d.v[3]);
    ChangeEndian(up.d.v[3]);
    ChangeEndian(pos.d.v[3]);
}

asm void PSMultMatrix(register float* dst, register const float* a, register const float* b) {
    nofralloc
    psq_l f0,0(a),0,0
    psq_l f8,0(b),0,0
    ps_muls0 f16,f8,f0
    psq_l f9,16(b),0,0
    psq_l f10,32(b),0,0
    ps_madds1 f16,f9,f0,f16
    psq_l f1,8(a),0,0
    psq_l f11,48(b),0,0
    ps_madds0 f16,f10,f1,f16
    ps_madds1 f16,f11,f1,f16
    psq_st f16,0(dst),0,0
    psq_l f2,16(a),0,0
    psq_l f3,24(a),0,0
    ps_muls0 f17,f8,f2
    ps_madds1 f17,f9,f2,f17
    ps_madds0 f17,f10,f3,f17
    ps_madds1 f17,f11,f3,f17
    psq_st f17,16(dst),0,0
    psq_l f4,32(a),0,0
    psq_l f5,40(a),0,0
    ps_muls0 f18,f8,f4
    ps_madds1 f18,f9,f4,f18
    ps_madds0 f18,f10,f5,f18
    ps_madds1 f18,f11,f5,f18
    psq_st f18,32(dst),0,0
    psq_l f6,48(a),0,0
    psq_l f7,56(a),0,0
    ps_muls0 f19,f8,f6
    ps_madds1 f19,f9,f6,f19
    ps_madds0 f19,f10,f7,f19
    ps_madds1 f19,f11,f7,f19
    psq_st f19,48(dst),0,0
    psq_l f12,8(b),0,0
    ps_muls0 f16,f12,f0
    psq_l f13,24(b),0,0
    psq_l f14,40(b),0,0
    ps_madds1 f16,f13,f0,f16
    psq_l f15,56(b),0,0
    ps_madds0 f16,f14,f1,f16
    ps_madds1 f16,f15,f1,f16
    psq_st f16,8(dst),0,0
    ps_muls0 f17,f12,f2
    ps_madds1 f17,f13,f2,f17
    ps_madds0 f17,f14,f3,f17
    ps_madds1 f17,f15,f3,f17
    psq_st f17,24(dst),0,0
    ps_muls0 f18,f12,f4
    ps_madds1 f18,f13,f4,f18
    ps_madds0 f18,f14,f5,f18
    ps_madds1 f18,f15,f5,f18
    psq_st f18,40(dst),0,0
    ps_muls0 f19,f12,f6
    ps_madds1 f19,f13,f6,f19
    ps_madds0 f19,f14,f7,f19
    ps_madds1 f19,f15,f7,f19
    psq_st f19,56(dst),0,0
    blr
}

asm void PSTransformPoint(register float* dst, register const float* m, register const float* v) {
    nofralloc
    psq_l f0,0(m),0,0
    psq_l f2,16(m),0,0
    psq_l f4,32(m),0,0
    psq_l f6,48(m),0,0
    lfs f1,8(m)
    lfs f3,24(m)
    lfs f5,40(m)
    lfs f7,56(m)
    psq_l f8,0(v),0,0
    ps_merge11 f9,f8,f8
    ps_merge00 f8,f8,f8
    lfs f10,8(v)
    ps_muls0 f11,f0,f8
    ps_madds1 f11,f2,f9,f11
    ps_madds0 f11,f4,f10,f11
    ps_add f11,f6,f11
    fmuls f12,f1,f8
    fmadds f12,f3,f9,f12
    fmadds f12,f5,f10,f12
    fadds f12,f7,f12
    psq_st f11,0(dst),0,0
    stfs f12,8(dst)
    blr
}

asm void PSTransformVector(register float* dst, register const float* m, register const float* v) {
    nofralloc
    psq_l f0,0(m),0,0
    psq_l f2,16(m),0,0
    psq_l f4,32(m),0,0
    lfs f1,8(m)
    lfs f3,24(m)
    lfs f5,40(m)
    psq_l f8,0(v),0,0
    ps_merge11 f9,f8,f8
    ps_merge00 f8,f8,f8
    lfs f10,8(v)
    ps_muls0 f11,f0,f8
    ps_madds1 f11,f2,f9,f11
    ps_madds0 f11,f4,f10,f11
    fmuls f12,f1,f8
    fmadds f12,f3,f9,f12
    fmadds f12,f5,f10,f12
    psq_st f11,0(dst),0,0
    stfs f12,8(dst)
    blr
}

asm void PSTransformToLocal(register float* dst, register const float* m, register const float* v) {
    nofralloc
    psq_l f0,0(m),0,0
    psq_l f2,16(m),0,0
    psq_l f4,32(m),0,0
    lfs f1,8(m)
    lfs f3,24(m)
    lfs f5,40(m)
    ps_merge10 f8,f0,f0
    ps_merge10 f9,f2,f2
    ps_merge01 f0,f0,f9
    ps_merge01 f2,f8,f2
    ps_mr f8,f1
    ps_merge01 f1,f4,f1
    ps_merge01 f4,f8,f4
    ps_merge10 f8,f4,f4
    ps_merge10 f9,f3,f3
    ps_merge01 f4,f4,f9
    ps_merge01 f3,f8,f3
    psq_l f8,0(v),0,0
    ps_merge11 f9,f8,f8
    ps_merge00 f8,f8,f8
    lfs f10,8(v)
    ps_muls0 f11,f0,f8
    ps_madds1 f11,f2,f9,f11
    ps_madds0 f11,f4,f10,f11
    fmuls f12,f1,f8
    fmadds f12,f3,f9,f12
    fmadds f12,f5,f10,f12
    psq_st f11,0(dst),0,0
    stfs f12,8(dst)
    blr
}
