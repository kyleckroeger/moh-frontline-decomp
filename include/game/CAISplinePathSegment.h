// CAISplinePathSegment: one cubic segment of an AI spline path (the next segment, the parameter step and the four
// coefficient vectors; expanded to a point or a derivative, searched for the closest parameter); shared by every file
// that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: the members and the inline Set (no symbol;
// declared inline here and defined by AISplinePath_generate.cpp, z3).
#ifndef GAME_CAISPLINEPATHSEGMENT_H
#define GAME_CAISPLINEPATHSEGMENT_H

#include "game/CVector3.h"

class CAIFilterRealVector3;

class CAISplinePathSegment {
public:
    CAISplinePathSegment();
    ~CAISplinePathSegment();
    float GetClosestParameter(float, const CAIFilterRealVector3&);
    void ExpandDerivative(float, CVector3&);
    void Expand(float, CVector3&);
    inline void Set(float step, const CVector3& a, const CVector3& b, const CVector3& c, const CVector3& d);

    CAISplinePathSegment* m_next;
    float m_step;
    CVector3 m_coefficients[4];             // +0x08
};

#endif
