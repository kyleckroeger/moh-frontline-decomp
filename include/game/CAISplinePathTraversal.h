// CAISplinePathTraversal: a walk along a CAISplinePath (CStaticObject holds two at +0x88 and +0xb0),
// shared by every file that uses it (PortReadiness step 3.3).
//
// Evidence: the mangled names of its members (__ct__, __dt__, PrepareForTraversalForward,
// SetupNextSegmentForward, MakeModifiedNextPoint, ContinueTraversalForwardAStar); 0x28 bytes, as
// the CStaticObject views leave for it. Inferred: the members, from the AISplinePath fragments'
// view (state, parameter, segment index, path, segment, the point).
#ifndef GAME_CAISPLINEPATHTRAVERSAL_H
#define GAME_CAISPLINEPATHTRAVERSAL_H

#include "game/CVector3.h"

class CAISplinePath;
class CAISplinePathSegment;
class CAIFilterObject;
class CAIFilterRealPosition;

class CAISplinePathTraversal {
public:
    CAISplinePathTraversal();
    ~CAISplinePathTraversal();
    void PrepareForTraversalForward(CAISplinePath*, bool, CAIFilterObject*);
    void SetupNextSegmentForward(const CAIFilterRealPosition&);
    void MakeModifiedNextPoint();
    void ContinueTraversalForwardAStar(CAIFilterObject*);
    void GetFinalPointForward(CAIFilterRealPosition*);
    void GetNextPointForward(const CAIFilterRealPosition&, CAIFilterRealPosition*, CAIFilterObject*);

    // Inferred inline (no symbol); defined by AISplinePath.cpp, which uses it.
    inline bool IsPointReached(const CAIFilterRealPosition&);

    int m_state;
    float m_t;
    float m_distance;
    int m_index;
    CAISplinePath* m_path;
    CAISplinePathSegment* m_segment;
    CVector3 m_point;
};

#endif
