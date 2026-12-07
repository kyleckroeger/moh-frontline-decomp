// CAIDoodad: the AI's handle on a scene object (CAISoldierDoodad.h has the soldier's, which lives inside
// CSoldierObject at +0x30e0), shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__9CAIDoodad and __vt__16CAISoldierDoodad (destructor, GetSceneNode, FireAtCurrentTarget,
// FireMMGAtCurrentTarget). Out of line: both constructors and destructors, CAIDoodad::Init (AIDoodad.cpp),
// CAISoldierDoodad's Fire overrides, Update, PreUpdate, CleanUp and Init(CSoldierObject*) (AISoldierDoodad.cpp).
// Weak in the original (inline there), only declared here, as their placing fragments define them
// __declspec(weak): both GetSceneNode (AIDoodad.cpp, AISoldierDoodad.cpp) and CAIDoodad's empty Fire defaults
// (bsbifunc_obstacle.cpp).
//
// Inferred, not in any mangled name: the result types (GetSceneNode's ISceneNode*, as AIDoodad.cpp has it) and the
// data. +4 is the doodad's AI filter (`CAIFilterObject* filter` in most views; the soldier's is a
// CAIFilterSoldierObject); the constructor points the four words at +0x10 at the four 12-byte stores after them
// (AIDoodad.cpp's names). CAIDoodad is 0x50 bytes; CAISoldierDoodad adds its soldier (+0x50), 0x54.
#ifndef GAME_CAIDOODAD_H
#define GAME_CAIDOODAD_H

class ISceneNode;
class CStaticObject;
class CAIFilterObject;

class CAIDoodad {
public:
    virtual ~CAIDoodad();
    virtual ISceneNode* GetSceneNode() const;
    virtual void FireAtCurrentTarget(float);
    virtual void FireMMGAtCurrentTarget(CStaticObject*);
    CAIDoodad();
    void Init();

    CAIFilterObject* m_filter;                  // +0x04
    unsigned int m_flags;                       // +0x08: the AI's state flags this frame (the AI filters' views)
    unsigned int m_previousFlags;               // +0x0c: and last frame's
    void* data10;
    void* data14;
    void* data18;
    void* data1c;
    unsigned char m_storage0[12];               // +0x20
    unsigned char m_storage1[12];
    unsigned char m_storage2[12];
    unsigned char m_storage3[12];
};

#endif
