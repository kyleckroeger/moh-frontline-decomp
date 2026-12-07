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
    right.d.v[0] = rightRow.d.v[0]; right.d.v[1] = rightRow.d.v[1]; right.d.v[2] = rightRow.d.v[2];
    front.d.v[0] = f.d.v[0]; front.d.v[1] = f.d.v[1]; front.d.v[2] = f.d.v[2];
    up.d.v[0] = u.d.v[0]; up.d.v[1] = u.d.v[1]; up.d.v[2] = u.d.v[2];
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

void CMatrix::TransformVector(CVector3& result, CVector3 v) const {
    PSTransformVector(&result.d.v[0], &right.d.v[0], &v.d.v[0]);
}

void CMatrix::TransformPoint(CVector3& result, CVector3 v) const {
    PSTransformPoint(&result.d.v[0], &right.d.v[0], &v.d.v[0]);
}

void CMatrix::Transform(CVector4& result, CVector3 v) const {
    result.x = v.d.v[0] * right.d.v[0] + v.d.v[1] * front.d.v[0] + v.d.v[2] * up.d.v[0] + pos.d.v[0];
    result.y = v.d.v[0] * right.d.v[1] + v.d.v[1] * front.d.v[1] + v.d.v[2] * up.d.v[1] + pos.d.v[1];
    result.z = v.d.v[0] * right.d.v[2] + v.d.v[1] * front.d.v[2] + v.d.v[2] * up.d.v[2] + pos.d.v[2];
    result.w = v.d.v[0] * right.d.v[3] + v.d.v[1] * front.d.v[3] + v.d.v[2] * up.d.v[3] + pos.d.v[3];
}
