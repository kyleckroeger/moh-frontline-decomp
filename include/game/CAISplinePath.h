// CAISplinePath: one AI spline path (its cubic segments and its id), kept by CAISplinePathManager; shared by every
// file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the member functions (mangled names). Inferred: the size (12 bytes, the stride of
// the manager's path array), the members and their names (m_segments and m_lastIndex from GenerateTestSplinePath,
// which sets them, decision (c); m_id from the id lookups).
#ifndef GAME_CAISPLINEPATH_H
#define GAME_CAISPLINEPATH_H

class CAISplinePathManager;
class CAISplinePathSegment;
class CVector3;
// A path point of the level file (AIFilter.cpp swaps it).
struct _aifilter_simple_v3 {
    float x;
    float y;
    float z;
};

class CAISplinePath {
public:
    CAISplinePath();
    ~CAISplinePath();
    void GenerateTestSplinePath(const CAISplinePathManager&, unsigned long, const _aifilter_simple_v3*, bool);
    // Inferred inlines (no symbols); defined by the files that use them (player_weapon; bsbifunc.cpp Expand).
    inline void Expand(float t, CVector3& out);
    inline void ExpandDerivative(float t, CVector3& out);

    CAISplinePathSegment* m_segments;       // +0x0
    unsigned long m_lastIndex;              // +0x4: the last segment's index
    unsigned long m_id;                     // +0x8
};

#endif
