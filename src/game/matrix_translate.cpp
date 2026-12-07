// A fragment of matrix.cpp; the file name is this project's. CMatrix
// translations, row setters and builders: Translate adds a vector to the
// position, PreTranslate adds it rotated by the matrix rows; position, up,
// front and right copy a vector's three coordinates into the matrix rows.
// BuildTrans/BuildRotZ/BuildRotX reset the matrix to identity and set the
// translation or a Z/X rotation (angle scaled to MathSinCos's fixed-point
// units). BuildRot builds the rotation about an arbitrary unit axis (the
// standard axis-angle matrix, t = 1 - cos). CMatrix and CVector3 are named by
// the mangled symbols; the row layout (right, front, up, position, 16 bytes
// each) is inferred from the offsets. Ident is the paired-single routine of
// matrix_endian, inlined here (inferred from the identical store sequence).
// The rest of the file is not part of this unit.
#include "game/CVector3.h"

void MathSinCos(long, float*, float*);

#include "game/CMatrix.h"


void CMatrix::Translate(CVector3 v) {
    pos.d.v[0] += v.d.v[0];
    pos.d.v[1] += v.d.v[1];
    pos.d.v[2] += v.d.v[2];
}

void CMatrix::PreTranslate(CVector3 v) {
    pos.d.v[0] += right.d.v[0] * v.d.v[0] + front.d.v[0] * v.d.v[1] + up.d.v[0] * v.d.v[2];
    pos.d.v[1] += right.d.v[1] * v.d.v[0] + front.d.v[1] * v.d.v[1] + up.d.v[1] * v.d.v[2];
    pos.d.v[2] += right.d.v[2] * v.d.v[0] + front.d.v[2] * v.d.v[1] + up.d.v[2] * v.d.v[2];
}

void CMatrix::SetPos(CVector3 v) {
    pos.d.v[0] = v.d.v[0];
    pos.d.v[1] = v.d.v[1];
    pos.d.v[2] = v.d.v[2];
}

void CMatrix::SetUp(CVector3 v) {
    up.d.v[0] = v.d.v[0];
    up.d.v[1] = v.d.v[1];
    up.d.v[2] = v.d.v[2];
}

void CMatrix::SetFront(CVector3 v) {
    front.d.v[0] = v.d.v[0];
    front.d.v[1] = v.d.v[1];
    front.d.v[2] = v.d.v[2];
}

void CMatrix::SetRight(CVector3 v) {
    right.d.v[0] = v.d.v[0];
    right.d.v[1] = v.d.v[1];
    right.d.v[2] = v.d.v[2];
}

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
