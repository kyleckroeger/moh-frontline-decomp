// CAIFilterGlobal: the AI's global state (frame count and time, spline paths, A* path nodes, cover points), the global
// g_aigAIFilterGlobalObject; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the member functions' mangled names (their parameter types) and the size (24 bytes, the
// g_aigAIFilterGlobalObject symbol). Inferred, not in any mangled name: static vs non-static, the result types (each
// from the fragment that defines the function), the members and their names (AIFilter_global's for m_frame/m_time;
// m_largestObjectSize is what mainloop_game passes to CAnimObjFactory::SetLargestObjectSize, and the static
// initialiser's three stores into it are object sizes).
#ifndef GAME_CAIFILTERGLOBAL_H
#define GAME_CAIFILTERGLOBAL_H

class CAIFilterRealPosition;
class CAIFilterRealVector3;
class CAIFilterObject;
class CAIFilterSoundInfo;
class CAIObject;
class CAISplinePath;
class CAISplinePathManager;
class CCoverPoint;
class CPathNode;
class CPathNodeList;
class IVolume;
struct _PropBSPLeaf;
struct BPDPolyPath;
struct BPDPathFindingNode;

#ifndef GAME_COVERPOINT_ENUMS
#define GAME_COVERPOINT_ENUMS
enum COVERPOINT_WALK_MODE {};
enum COVERPOINT_TYPE {};
enum ECoverPointSelectionType {};
#endif
#ifndef GAME_DWI_OBJECT_CRC_ENUM
#define GAME_DWI_OBJECT_CRC_ENUM
enum DWI_OBJECT_CRC_ENUM {};
#endif

class CAIFilterGlobal {
public:
    // Inferred (no symbol): AIFilter.cpp's static initialiser inlines it, three stores to m_largestObjectSize included.
    CAIFilterGlobal() {
        m_largestObjectSize = 0x44b0;
        m_largestObjectSize = 0x44d0;
        m_frame = 0;
        m_time = 0.0f;
        m_splines = 0;
        m_pathNodes = 0;
        m_largestObjectSize = 0x4ca0;
    }
    ~CAIFilterGlobal();

    static float GetCollisionDistLineToEnvironment(const CAIFilterRealPosition&, const CAIFilterRealPosition&,
                                                   CAIFilterObject*, float);
    static bool CheckCollisionLineToEnvironment(const CAIFilterRealPosition&, const CAIFilterRealPosition&,
                                                CAIFilterObject*);
    static bool CheckVisionLineToEnvironment(const CAIFilterRealPosition&, const CAIFilterRealPosition&,
                                             CAIFilterObject*);
    CCoverPoint* GetClosestWaypointByType(const _PropBSPLeaf*, const CAIFilterRealPosition&, DWI_OBJECT_CRC_ENUM, bool,
                                          float) const;
    CCoverPoint* ChooseCoverPointByType(const _PropBSPLeaf*, const CAIFilterRealPosition&, const CAIFilterRealPosition*,
                                        ECoverPointSelectionType, float, float, CAIObject*) const;
    CCoverPoint* GetClosestUsableCoverPoint(const _PropBSPLeaf*, const CAIFilterRealPosition&,
                                            const CAIFilterRealPosition*, COVERPOINT_WALK_MODE*, COVERPOINT_TYPE*,
                                            CAIFilterRealPosition*, float, CAIObject*) const;
    int GetCoverPointIndex(CCoverPoint*) const;
    CCoverPoint* GetCoverPointByIndex(int) const;
    void InvalidateCoverPointByID(int);
    void DisableCollidingAStarPathNodes(const IVolume*);
    void EnableAllAStarPathNodes();
    CPathNode* GetClosestAStarPathNode(const CAIFilterRealPosition&, const CAIFilterRealVector3&) const;
    CPathNode* GetAStarPathNodeByIndex(int) const;
    void CreateAStarPathNodeList(void*, BPDPathFindingNode*, int);
    CAISplinePath* GetSplinePath(unsigned long, bool) const;
    void ResetSplinePathManager(void*, BPDPolyPath*, int);
    void CreateSplinePathManager(void*, BPDPolyPath*, int);
    static void PropagateSoundToAllObjects(const CAIFilterSoundInfo&);
    void UpdateToGlobals();
    void UpdateFromGlobals(float);

    static float s_rNextSoundPropagateTime;

    int m_frame;                                // +0x00
    float m_time;
    unsigned char unknown08[4];
    CAISplinePathManager* m_splines;            // +0x0c
    CPathNodeList* m_pathNodes;                 // +0x10
    int m_largestObjectSize;                    // +0x14
};

extern CAIFilterGlobal g_aigAIFilterGlobalObject;

#endif
