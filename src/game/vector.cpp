// CVector3::Constrain and CVector2::Rotate (CVector3 is game/CVector3.h; the
// target's share is built with the original's Scale and Add; CVector2 is a
// minimal inferred view). Constrain turns this vector toward
// target (both unit length) until the cosine of the angle between them reaches
// cosLimit, by spherical interpolation; Rotate turns a 2D vector by a 24-bit
// fixed-point angle.
extern "C" {
double acos(double);
double sin(double);
}
void MathSinCos(long, float*, float*);

#include "game/CVector3.h"

class CVector2 {
public:
    float x;
    float y;

    void Rotate(const CVector2& source, long angle);
};

void CVector3::Constrain(const CVector3& target, float cosLimit) {
    float cosAngle = x * target.x + y * target.y + z * target.z;

    if (cosAngle < cosLimit) {
        float limit = acos(cosLimit);
        float angle = acos(cosAngle);
        float sinAngle = sin(angle);
        float targetWeight = (float)sin(angle - limit) / sinAngle;
        float selfWeight = (float)sin(limit) / sinAngle;

        *this *= selfWeight;
        CVector3 t;
        t.Scale(target, targetWeight);
        Add(t);
    }
}

void CVector2::Rotate(const CVector2& source, long angle) {
    float sx = source.x;
    float sy = source.y;
    float s;
    float c;

    MathSinCos(angle, &s, &c);
    x = c * sx - s * sy;
    y = c * sy + s * sx;
}
