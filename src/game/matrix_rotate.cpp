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
// Rotate (0x800904e8) builds the rotation about a unit axis and multiplies the
// matrix by it. The original inlines its own copy of CMatrix::BuildRot there, with
// the products in another order than the out-of-line function
// (matrix_translate.cpp), so the copy is written out here as inferred inlines.
void MathSinCos(long, float*, float*);
void PSMultMatrix(float*, const float*, const float*);
extern "C" void* memcpy(void*, const void*, unsigned long);

#include "game/CMatrix.h"

extern CMatrix _Mat_Unit;
extern const CMatrix _Mat_Data;

inline void CMatrix::InitClass() {
    memcpy(&_Mat_Unit, &_Mat_Data, sizeof(CMatrix));
    s_ClassInit = true;
}

inline void CMatrix::Multiply(const CMatrix& a, const CMatrix& b) {
    PSMultMatrix(&right.d.v[0], &a.right.d.v[0], &b.right.d.v[0]);
}

// The standard axis-angle matrix, t = 1 - cos. The self-assignments here and in
// RotSin are no-ops (no code): they keep the value as a temporary of its own. The
// declaration and statement order are the ones that give the original's registers.
inline void RotRows(CMatrix* m, const CVector3& axis, float c, float s, float x) {
    x = (float)x; // no-op
    float txy;
    float txz;
    float tyz;
    float tyy;
    float y;
    float tz;
    float sx;
    float txx;
    float one;
    float sz;
    float ty;
    float t;
    float tzz;
    float tx;
    one = 1.0f;
    one = (float)one; // no-op
    y = axis.d.v[1];
    t = one - c;
    tz = t * axis.d.v[2];
    tx = t * x;
    ty = t * y;
    txx = tx * x;
    txy = tx * y;
    sz = s * axis.d.v[2];
    tyy = ty * y;
    m->right.d.v[1] = txy + sz;
    m->right.d.v[3] = 0.0f;
    m->front.d.v[3] = 0.0f;
    txz = tx * axis.d.v[2];
    m->right.d.v[0] = txx + c;
    m->front.d.v[1] = tyy + c;
    tzz = tz * axis.d.v[2];
    m->right.d.v[2] = txz - s * y;
    m->front.d.v[0] = txy - sz;
    m->up.d.v[3] = 0.0f;
    tyz = ty * axis.d.v[2];
    m->pos.d.v[0] = 0.0f;
    sx = s * x;
    m->front.d.v[2] = tyz + sx;
    m->up.d.v[2] = tzz + c;
    m->up.d.v[0] = txz + s * y;
    m->up.d.v[1] = tyz - sx;
    m->pos.d.v[1] = 0.0f;
    m->pos.d.v[2] = 0.0f;
    m->pos.d.v[3] = one;
}

inline void RotSin(CMatrix* m, const CVector3& axis, float c, float s) {
    s = (float)s; // no-op
    RotRows(m, axis, c, s, axis.d.v[0]);
}

inline void RotBuild(CMatrix* m, CVector3 axis, float angle) {
    float s;
    float c;
    MathSinCos(2670176.8f * angle, &s, &c);
    RotSin(m, axis, c, s);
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
