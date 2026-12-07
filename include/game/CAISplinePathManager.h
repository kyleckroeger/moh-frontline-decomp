// CAISplinePathManager: the level's AI spline paths (g_aigAIFilterGlobalObject.m_splines) and the buffers used while
// generating them; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the member functions (mangled names). Inferred: the size (24 bytes, the
// constructor's stores), the members and their names (AISplinePath_generate's, which fills the buffers).
#ifndef GAME_CAISPLINEPATHMANAGER_H
#define GAME_CAISPLINEPATHMANAGER_H

class CAISplinePath;
class CVector3;
struct _aifilter_simple_v3;

class CAISplinePathManager {
public:
    CAISplinePathManager(unsigned long);
    void AllocateGenerateBuffers();
    void FreeGenerateBuffers();
    void GenerateSplinePath(unsigned long, unsigned long, unsigned long, const _aifilter_simple_v3*);
    // Inferred inline (no symbol): the path with an id (the one after the last if none has it). Defined by the files
    // that use it (AIFilter_astar, bsbifunc_death, bsbifunc_mpprompt), after CAISplinePath.h.
    inline CAISplinePath* GetPath(unsigned long id);

    unsigned long m_count;                  // +0x00
    CAISplinePath* m_paths;                 // +0x04
    CVector3* m_points;                     // +0x08: generation buffers
    float* m_diagonals;
    CVector3* m_deltas;
    CVector3* m_derivatives;                // +0x14
};

#endif
