// matrix.cpp, the end of the file (0x80090660..0x80090c84): CMatrix's translations, row setters and builders, operator=,
// InitClass and the static initialisation of s_TempMat and _Mat_Unit. The file is in three units: this one,
// matrix_ps.cpp (its start) and matrix_rotate.cpp (CMatrix::Rotate, between them); research/notes/merge-matrix.md says
// what keeps them apart. Compiled with -inline auto,deferred: functions are emitted in reverse source order.
//
// CMatrix, CVector3, s_TempMat, _Mat_Unit, _Mat_Data and s_ClassInit are named by the symbols; _Mat_Data's type is
// inferred. Constants are entries of the file's .sdata2 pool. Angles are radians, scaled to MathSinCos's fixed-point
// units (2^24 / 2pi).
#include "game/CMatrix.h"
#include "game/CVector3.h"

void MathSinCos(long, float*, float*);
extern "C" void* memcpy(void*, const void*, unsigned long);

// Ident as in matrix_ps.cpp, which defines it; the builders inline it.
inline void CMatrix::Ident() {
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

// The file's .data: the identity matrix InitClass copies into _Mat_Unit (a file static
// in the original; its type is not in any symbol, CMatrix has constructors, so a float
// array view of the 4x4 rows).
static float _Mat_Data[4][4] = {
    {1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 1.0f},
};

bool CMatrix::s_ClassInit;

CMatrix CMatrix::s_TempMat;
static CMatrix _Mat_Unit(true);

void CMatrix::InitClass() {
    memcpy(&_Mat_Unit, &_Mat_Data, sizeof(CMatrix));
    s_ClassInit = true;
}

CMatrix& CMatrix::operator=(const CMatrix& m) {
    register CMatrix* dst = this;
    register const CMatrix* src = &m;
    register float r0;
    register float r1;
    register float r2;
    register float r3;

    asm {
        psq_l r0, 0(src), 0, 0
        psq_l r1, 8(src), 0, 0
        psq_l r2, 16(src), 0, 0
        psq_l r3, 24(src), 0, 0
        psq_st r0, 0(dst), 0, 0
        psq_st r1, 8(dst), 0, 0
        psq_st r2, 16(dst), 0, 0
        psq_st r3, 24(dst), 0, 0
        psq_l r0, 32(src), 0, 0
        psq_l r1, 40(src), 0, 0
        psq_l r2, 48(src), 0, 0
        psq_l r3, 56(src), 0, 0
        psq_st r0, 32(dst), 0, 0
        psq_st r1, 40(dst), 0, 0
        psq_st r2, 48(dst), 0, 0
        psq_st r3, 56(dst), 0, 0
    }
    return *this;
}

void CMatrix::BuildScale(float scale) {
    Ident();
    up.d.v[2] = scale;
    front.d.v[1] = scale;
    right.d.v[0] = scale;
}

void CMatrix::BuildScale(CVector3 scale) {
    Ident();
    right.d.v[0] = scale.d.v[0];
    front.d.v[1] = scale.d.v[1];
    up.d.v[2] = scale.d.v[2];
}

void CMatrix::BuildRot(CVector3 axis, float angle) {
    float s;
    float c;
    MathSinCos(2670176.8f * angle, &s, &c);
    float t = 1.0f - c;
    float tx = t * axis.d.v[0];
    float ty = t * axis.d.v[1];
    float tz = t * axis.d.v[2];
    float txx = tx * axis.d.v[0];
    float txy = t * axis.d.v[0];
    txy *= axis.d.v[1];
    float txz = tx * axis.d.v[2];
    float sy = s * axis.d.v[1];
    float tyy = ty * axis.d.v[1];
    float tyz = t * axis.d.v[1];
    tyz *= axis.d.v[2];
    float sx = s * axis.d.v[0];
    float sz = s * axis.d.v[2];
    float tzz = tz * axis.d.v[2];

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

void CMatrix::BuildRotX(float angle) {
    float s;
    float c;
    MathSinCos(2670176.8f * angle, &s, &c);
    Ident();
    front.d.v[1] = c;
    front.d.v[2] = s;
    up.d.v[1] = -s;
    up.d.v[2] = c;
}

void CMatrix::BuildRotZ(float angle) {
    float s;
    float c;
    MathSinCos(2670176.8f * angle, &s, &c);
    Ident();
    right.d.v[0] = c;
    right.d.v[1] = s;
    front.d.v[0] = -s;
    front.d.v[1] = c;
}

void CMatrix::BuildTrans(CVector3 v) {
    Ident();
    CVector3 p = v;
    float x = p.d.v[0];
    float y = p.d.v[1];
    float z = p.d.v[2];
    pos.d.v[0] = x;
    pos.d.v[1] = y;
    pos.d.v[2] = z;
}

void CMatrix::SetRight(CVector3 v) {
    right.d.v[0] = v.d.v[0];
    right.d.v[1] = v.d.v[1];
    right.d.v[2] = v.d.v[2];
}

void CMatrix::SetFront(CVector3 v) {
    front.d.v[0] = v.d.v[0];
    front.d.v[1] = v.d.v[1];
    front.d.v[2] = v.d.v[2];
}

void CMatrix::SetUp(CVector3 v) {
    up.d.v[0] = v.d.v[0];
    up.d.v[1] = v.d.v[1];
    up.d.v[2] = v.d.v[2];
}

void CMatrix::SetPos(CVector3 v) {
    pos.d.v[0] = v.d.v[0];
    pos.d.v[1] = v.d.v[1];
    pos.d.v[2] = v.d.v[2];
}

void CMatrix::PreTranslate(CVector3 v) {
    pos.d.v[0] += right.d.v[0] * v.d.v[0] + front.d.v[0] * v.d.v[1] + up.d.v[0] * v.d.v[2];
    pos.d.v[1] += right.d.v[1] * v.d.v[0] + front.d.v[1] * v.d.v[1] + up.d.v[1] * v.d.v[2];
    pos.d.v[2] += right.d.v[2] * v.d.v[0] + front.d.v[2] * v.d.v[1] + up.d.v[2] * v.d.v[2];
}

void CMatrix::Translate(CVector3 v) {
    pos.d.v[0] += v.d.v[0];
    pos.d.v[1] += v.d.v[1];
    pos.d.v[2] += v.d.v[2];
}
