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
// The inline BuildRot body below is the landed out-of-line CMatrix::BuildRot
// (src/game/matrix_translate.cpp) respelled so that it still compiles
// byte-exact out of line: BuildRot must stay as landed. With it, Rotate is 21
// lines off (the 1.0f constant's register and s's register). MulV is an inferred
// value-returning product helper.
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

inline void CMatrix::BuildRot(CVector3 axis, float angle) {
    float s;
    float c;
    float tyy;
    float txz;
    float tyz;
    float sy;
    MathSinCos(2670176.8f * angle, &s, &c);
    float t = 1.0f - c;
    float tx = t * axis.d.v[0];
    float ty = t * axis.d.v[1];
    float txy = t * axis.d.v[0];
    txy *= axis.d.v[1];
    txz = tx;
    txz *= axis.d.v[2];
    tyy = ty;
    tyy *= axis.d.v[1];
    tyz = t * axis.d.v[1];
    tyz *= axis.d.v[2];
    float tz = MulV(t, axis.d.v[2]);
    sy = s;
    sy *= axis.d.v[1];
    float txx = tx * axis.d.v[0];
    float sx = s * axis.d.v[0];
    float tzz = tz * axis.d.v[2];
    float sz = s;
    sz *= axis.d.v[2];


    right.d.v[0] = txx + c;
    right.d.v[1] = txy + sz;
    right.d.v[2] = txz - sy;
    right.d.v[3] = 0.0f;
    front.d.v[0] = txy - sz;
    front.d.v[1] = tyy + c;
    front.d.v[2] = tyz + sx;
    front.d.v[3] = 0.0f;
    up.d.v[0] = txz + sy;
    up.d.v[1] = tyz - sx;
    up.d.v[2] = tzz + c;
    up.d.v[3] = 0.0f;
    pos.d.v[0] = 0.0f;
    pos.d.v[1] = 0.0f;
    pos.d.v[2] = 0.0f;
    pos.d.v[3] = 1.0f;
}

void CMatrix::Rotate(CVector3 axis, float angle) {
    CMatrix rot;
    rot.BuildRot(axis, angle);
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
