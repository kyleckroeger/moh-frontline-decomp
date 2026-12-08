// A fragment of matrix.cpp (0x8008fdc8): CMatrix::RotateZ/RotateY/RotateX,
// first the fixed-point overloads (the angle's top 24 bits are a fraction of
// a turn, 2pi/65536 per unit after the shift; the angle is converted and
// scaled, then the radian overload is inlined), then the radian overloads,
// which rotate the matrix in place about one axis. The angle is negated and
// scaled to MathSinCos's fixed-point units (2^24 / 2pi), as in BuildRotZ;
// each pair of affected rows is rebuilt column by column from the old
// values. CMatrix is named by the mangled symbols; the row layout is inferred
// from the offsets. This part of the file is compiled with deferred inlining
// (functions are emitted in reverse source order), so the radian overloads
// are defined first; the conversion's separate scaling statement is inferred.
// The constants are entries of the file's .sdata2 pool.
// Rotate's own BuildRot copy (ruling 2026-12-05: a per-function rewrite is accepted
// if the landed out-of-line CMatrix::BuildRot, src/game/matrix_translate.cpp, stays
// byte-exact; this draft no longer defines BuildRot). mW loop13 2026-12-07: a free
// inline RotBuild(CMatrix*, ...) instead of the member inline (21 -> 17), axis.x as
// a const local (non-const: 17; inert in the member form) and an unconstrained climb's
// declaration/statement order: 15, FPR colours only (the 1.0f constant f8, ty f6,
// s f5; nmap: STUCK on this graph). MulV is an inferred value-returning product helper.
void MathSinCos(long, float*, float*);
void PSMultMatrix(float*, const float*, const float*);
extern "C" void* memcpy(void*, const void*, unsigned long);

#include "game/CVector3.h"


class CMatrix;
extern CMatrix _Mat_Unit;
extern const CMatrix _Mat_Data;

#include "game/CMatrix.h"


inline void CMatrix::InitClass() {
    memcpy(&_Mat_Unit, &_Mat_Data, sizeof(CMatrix));
    s_ClassInit = true;
}

inline void CMatrix::Multiply(const CMatrix& a, const CMatrix& b) {
    PSMultMatrix(&right.d.v[0], &a.right.d.v[0], &b.right.d.v[0]);
}

inline float MulV(float a, float b) { return a * b; }

inline void RotBuild(CMatrix* m, CVector3 axis, float angle) {
    float tx;
    float t;
    float tyz;
    float s;
    float tyy;
    float tzz;
    float txz;
    float sy;
    float sx;
    float c;
    float sz;
    float tz;
    float ty;
    float txy;
    float txx;
    MathSinCos(2670176.8f * angle, &s, &c);
    const float ax = axis.d.v[0];
    t = 1.0f - c;
    tx = t * ax;
    ty = MulV(t, axis.d.v[1]);
    txx = tx * ax;
    txy = t * ax;
    txy *= axis.d.v[1];
    tyy = MulV(ty, axis.d.v[1]);
    txz = tx;
    txz *= axis.d.v[2];
    sy = s * axis.d.v[1];
    sx = s;
    sx *= ax;
    tyz = t * axis.d.v[1] * axis.d.v[2];
    tz = t;
    tz *= axis.d.v[2];
    sz = s;
    sz *= axis.d.v[2];
    tzz = MulV(tz, axis.d.v[2]);
    m->right.d.v[0] = txx + c;
    m->right.d.v[1] = txy + sz;
    m->right.d.v[2] = txz - sy;
    m->right.d.v[3] = 0.0f;
    m->front.d.v[0] = txy - sz;
    m->front.d.v[1] = tyy + c;
    m->front.d.v[2] = tyz + sx;
    m->front.d.v[3] = 0.0f;
    m->up.d.v[0] = txz + sy;
    m->up.d.v[1] = tyz - sx;
    m->up.d.v[2] = tzz + c;
    m->up.d.v[3] = 0.0f;
    m->pos.d.v[0] = 0.0f;
    m->pos.d.v[1] = 0.0f;
    m->pos.d.v[2] = 0.0f;
    m->pos.d.v[3] = 1.0f;
}
void CMatrix::Rotate(CVector3 axis, float angle) {
    CMatrix rot;
    RotBuild(&rot, axis, angle);
    Multiply(*this, rot);
}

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
