// CStaticObjectFactory: creates and recycles the level's static objects and looks up their meshes and motion data;
// shared by every file that uses it (PortReadiness step 3.3). It has only static members.
//
// From the original: the name and the functions (mangled names). Inferred: that they are static (no object is ever
// passed) and the result types (staticobjfactory.cpp, _helmet and _patchmvd, which define them).
#ifndef GAME_CSTATICOBJECTFACTORY_H
#define GAME_CSTATICOBJECTFACTORY_H

class CStaticObject;
class CStaticMesh;
struct MotionData;

class CStaticObjectFactory {
public:
    static void Init();
    static void Reset();
    static CStaticObject* AllocateStaticObject(int, int);
    static void DeallocateStaticObject(CStaticObject*);
    static CStaticMesh* GetStaticMesh(int, int);
    static MotionData* GetMotionData(int, int);
    static bool DoesHelmetTypeStopBullets(int);
    static void PatchUpMVDFile(MotionData*);
};

#endif
