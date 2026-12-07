// CAnimated: the animated mesh behind the game's animated objects (base of CAnimSkinned and CAnimMorph), shared by
// every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__9CAnimated (0x801838a8): the destructor, UpdateAnimation, Draw, ExtractRotation,
// ExtractTranslation, SetRotation, BindSkeleton, AsAnimMorph and AsAnimSkinned. The destructor, ExtractRotation,
// ExtractTranslation, SetRotation, AsAnimMorph and AsAnimSkinned are weak (inline here); every other member is out of
// line in animated.cpp (0x80060c50..0x800615c0). Member functions and parameter types from the mangled names; the
// anim library's record names (AnimObjHdr_t at +4, AnimChannel_t, AnimStInfo_t at +0x890) from the mangled names
// of its callbacks (_AnimStGetFreeSlotIndex, CAnimCallbacks::*_cb).
//
// Inferred, not in any mangled name: the result types (animated.cpp; ExtractRotation/ExtractTranslation are bool:
// anim_obj.cpp's CAnimObject::UpdateAnimation tests their results as a byte), the data members, named as animated.cpp (the
// class's own file) names them where it isn't a placeholder: the channel header (a short at +4, the animation set
// at +6), the extracted rotation at +0xc (CAnimSkinned::SetRotation), the 16 channels, the state machine (kept as
// bytes), the motion weight list, flags and alpha, the DM render record (+0xa40, with its geometry state at +0xa54)
// and cluster record (+0xca0) of game/DMRender.h, the mesh, the skeleton (+0xcb4: what Soldier_object and
// Soldier_object_bone called the soldier's "emitter table"), the owning object, its root record and two byte flags
// (+0xcc0: lip-synch refusal while set, copied from the animation data's first flag bit by CAnimSkinned: a bool
// there would add a normalisation).
// 16-byte aligned through the render record's matrices: 0xcd0 bytes (CAnimSkinned's members start at +0xcd0).
#ifndef GAME_CANIMATED_H
#define GAME_CANIMATED_H

#include "game/DMRender.h"

class CTexture;
class CDrawContext;
class CAnimObject;
class CAnimMorph;
class CAnimSkinned;
struct CharOrient3_t;

// The anim library's channel record (0x88 bytes; its constructor __ct__13AnimChannel_tFv is a weak empty copy, so
// inline here). Its fields are not typed here yet.
struct AnimChannel_t {
    AnimChannel_t() {}

    unsigned char unknown00[136];
};

// Inferred (animated.cpp): the animation object's root record, its translation at +8 and orientation at +0x38.
struct AnimRootView {
    unsigned char unknown00[8];
    float x;
    float y;
    float z;
    unsigned char unknown14[36];
    CharOrient3_t* m_orient;
};

class CAnimated {
public:
    virtual ~CAnimated() {}
    virtual void UpdateAnimation(float);
    virtual void Draw(CDrawContext&);
    virtual bool ExtractRotation(long*) { return false; }
    virtual bool ExtractTranslation(CVector3*) { return false; }
    virtual void SetRotation(long) {}
    virtual void BindSkeleton(CharSkel_t*);
    virtual CAnimMorph* AsAnimMorph() { return 0; }
    virtual CAnimSkinned* AsAnimSkinned() { return 0; }

    void SetAnimSpeed(unsigned char, float);
    void AdjustRootTrans(CVector3);
    void SetGeomNodeState(long, long);
    void BindSleeveTexture(CTexture*);
    void BindTexture(CTexture*, char);
    void BindMesh(CDMesh*);
    int FinishAnimationState(unsigned short);
    long SetAnimationState(unsigned short, float, unsigned short&, long, void*);
    bool ValidState(unsigned short);
    void Init(CAnimObject*, unsigned short);
    static void InitClass();

    unsigned short m_header;                // +0x04: start of the AnimObjHdr_t
    unsigned short m_animSet;               // passed to GetStateCallbackID
    unsigned char unknown0008[4];
    long m_rotation;                        // +0x0c
    AnimChannel_t m_channels[16];           // +0x10
    unsigned char m_stateMachine[420];      // +0x890: AnimStInfo_t
    void* m_weightList;                     // +0xa34
    unsigned int m_flags;
    unsigned char m_alpha;
    unsigned char unknown0a3d[3];
    DMRenderObject_T m_render;              // +0xa40
    DMClusterObject_T m_cluster;            // +0xca0
    CDMesh* m_mesh;                         // +0xcb0
    CharSkel_t* m_skeleton;
    CAnimObject* m_animObject;
    AnimRootView* m_root;
    unsigned char m_lipSyncLock;            // +0xcc0
    unsigned char m_stateFlag;
};

#endif
