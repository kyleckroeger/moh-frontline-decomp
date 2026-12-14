// matrix.cpp, one function (0x800904e8): CMatrix::Rotate builds the rotation about a unit axis and multiplies the matrix
// by it. The original inlines CMatrix::BuildRot here. BuildRot's matched form (matrix.cpp) has more statements than the
// compiler inlines by itself, and the copy written out below gives the original's registers only where CMatrix::Ident's
// definition is not visible, so the function is a unit of its own (research/notes/merge-matrix.md).
//
// CMatrix is named by the mangled symbols; the helpers are inferred. Constants are entries of the file's .sdata2 pool.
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
