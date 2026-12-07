// A fragment of matrix.cpp (0x8008f1e8): CMatrix::Orthonormalize (Gram-Schmidt
// on the rows: right normalized, forward made orthogonal to it, up to both,
// each normalized; the position row is left alone), Transpose (in place),
// Inverse (the general inverse of an affine matrix: the 3x3 determinant
// accumulated from its positive and negative terms, nothing done when it is
// zero or below 1e-15 relative to their difference, then the scaled adjoint
// and the translation through it; the constants are entries of the file's
// .sdata2 pool), FastInverse (the transpose of the rotation and the
// translation through it, with the last column 0, 0, 0, 1), TransformToLocal
// (the point relative to the matrix position through the paired-single
// helper PSTransformToLocal, with w set to 1), TransformVector and
// TransformPoint, which pass the result, the matrix and the vector to the
// paired-single helpers PSTransformVector and PSTransformPoint, and Transform
// (a point to homogeneous coordinates, in C). CMatrix, CVector3 and the
// helpers are named by the mangled symbols. CMatrix is the shared game/CMatrix.h
// (rows right, front, up, pos); Transpose walks the rows as a 4x4 float array.
// The rest of the file is not part of this unit.

// CVector3 is the shared game/CVector3.h (its copy constructor copies the
// 8-byte-aligned base, see research/notes/cvector3-header-variants.md). Sub,
// Scale, Dot, Length and Normalize are the original's CVector3 members (Sub
// and Scale write into this, as the weak copies at 800a4dac and 800a4cec do).
#include <math.h>

#include "game/CVector4.h"

void PSTransformToLocal(float*, const float*, const float*);
void PSTransformVector(float*, const float*, const float*);
void PSTransformPoint(float*, const float*, const float*);

#include "game/CMatrix.h"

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
    right.x = rightRow.x; right.y = rightRow.y; right.z = rightRow.z;
    front.x = f.x; front.y = f.y; front.z = f.z;
    up.x = u.x; up.y = u.y; up.z = u.z;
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

void CMatrix::Inverse(const CMatrix& in) {
    float positive = 0.0f;
    float negative = 0.0f;
    float temp;
    temp = in.right.x * in.front.y * in.up.z;
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    temp = in.right.y * in.front.z * in.up.x;
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    temp = in.right.z * in.front.x * in.up.y;
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    temp = -in.right.z * in.front.y * in.up.x;
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    temp = -in.right.y * in.front.x * in.up.z;
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    temp = -in.right.x * in.front.z * in.up.y;
    if (temp > 0.0f)
        positive += temp;
    else
        negative += temp;
    float det = positive + negative;
    if (det == 0.0 || (float)__fabs(det / (positive - negative)) < 1e-15f)
        return;
    {
        det = 1.0f / det;
        right.x = det * (in.front.y * in.up.z - in.front.z * in.up.y);
        right.y = det * -(in.right.y * in.up.z - in.right.z * in.up.y);
        right.z = det * (in.right.y * in.front.z - in.right.z * in.front.y);
        right.w = 0.0f;
        front.x = det * -(in.front.x * in.up.z - in.front.z * in.up.x);
        front.y = det * (in.right.x * in.up.z - in.right.z * in.up.x);
        front.z = det * -(in.right.x * in.front.z - in.right.z * in.front.x);
        front.w = 0.0f;
        up.x = det * (in.front.x * in.up.y - in.front.y * in.up.x);
        up.y = det * -(in.right.x * in.up.y - in.right.y * in.up.x);
        up.z = det * (in.right.x * in.front.y - in.right.y * in.front.x);
        up.w = 0.0f;
        pos.x = -(in.pos.x * right.x + in.pos.y * front.x + in.pos.z * up.x);
        pos.y = -(in.pos.x * right.y + in.pos.y * front.y + in.pos.z * up.y);
        pos.z = -(in.pos.x * right.z + in.pos.y * front.z + in.pos.z * up.z);
        pos.w = 1.0f;
    }
}

void CMatrix::FastInverse(const CMatrix& src) {
    CVector3 r = src.right;
    CVector3 u = src.front;
    CVector3 f = src.up;
    CVector3 p = src.pos;
    right.x = src.right.x;
    right.y = src.front.x;
    right.z = src.up.x;
    right.w = 0.0f;
    front.x = src.right.y;
    front.y = src.front.y;
    front.z = src.up.y;
    front.w = 0.0f;
    up.x = src.right.z;
    up.y = src.front.z;
    up.z = src.up.z;
    up.w = 0.0f;
    pos.x = -(p.x * r.x + p.y * r.y + p.z * r.z);
    pos.y = -(p.x * u.x + p.y * u.y + p.z * u.z);
    pos.z = -(p.x * f.x + p.y * f.y + p.z * f.z);
    pos.w = 1.0f;
}

CVector3 CMatrix::TransformToLocal(CVector3 v) const {
    CVector3 result;
    CVector3 delta;
    delta.z = v.z - pos.z;
    delta.y = v.y - pos.y;
    delta.x = v.x - pos.x;
    PSTransformToLocal(&result.x, &right.x, &delta.x);
    result.w = 1.0f;
    return result;
}

void CMatrix::TransformVector(CVector3& result, CVector3 v) const {
    PSTransformVector(&result.x, &right.x, &v.x);
}

void CMatrix::TransformPoint(CVector3& result, CVector3 v) const {
    PSTransformPoint(&result.x, &right.x, &v.x);
}

void CMatrix::Transform(CVector4& result, CVector3 v) const {
    result.x = v.x * right.x + v.y * front.x + v.z * up.x + pos.x;
    result.y = v.x * right.y + v.y * front.y + v.z * up.y + pos.y;
    result.z = v.x * right.z + v.y * front.z + v.z * up.z + pos.z;
    result.w = v.x * right.w + v.y * front.w + v.z * up.w + pos.w;
}
