// CAnimSkinned: a skinned animated mesh (CAnimated subclass), shared by every file that uses it (PortReadiness step
// 3.3). CAnimObject holds one at +0x30.
//
// From the original: __vt__12CAnimSkinned (0x8018391c): the destructor, UpdateAnimation, Draw, ExtractRotation,
// ExtractTranslation, SetRotation, BindSkeleton and AsAnimSkinned overridden. AsAnimSkinned is weak but declared
// only: animskinned.cpp places its copy first, as CSoldierObject.h does for SetMood. Every other member is out of line in animskinned.cpp (0x80066a08..0x80066f68). Member functions and parameter types
// from the mangled names.
//
// Inferred, not in any mangled name: the result types (ExtractRotation/ExtractTranslation return int, as CAnimated's
// defaults; animskinned.cpp returned bool with the same code), CopyOffsets (a single-purpose inline of BindSkeleton,
// animskinned.cpp), and the data members as animskinned.cpp lays them out: its own frame from +0xcd0 (the constructor
// sets its first word, the joint count, to 80, and points CAnimated's m_root at it; its size is unknown, so the
// vector at +0xcd8 and the words after it are named by use), the bone offsets pointer (+0xd08, at the storage from
// +0xd10), the extraction flags, rotation and translation (+0xef0..+0xf08). 0xf10 bytes (16-aligned).
#ifndef GAME_CANIMSKINNED_H
#define GAME_CANIMSKINNED_H

#include "game/CAnimated.h"
#include "game/CharSkel.h"

struct CharFrame_t;

class CAnimSkinned : public CAnimated {
public:
    CAnimSkinned();
    virtual ~CAnimSkinned();
    virtual void UpdateAnimation(float);
    virtual void Draw(CDrawContext&);
    virtual bool ExtractRotation(long*);
    virtual bool ExtractTranslation(CVector3*);
    virtual void SetRotation(long);
    virtual void BindSkeleton(CharSkel_t*);
    virtual CAnimSkinned* AsAnimSkinned();   // weak: its copy is placed first by animskinned.cpp
    void UpdateSkeletonMatrices(CMatrix*, CVector3*, CVector3*);
    void Init(CAnimObject*, unsigned short, CharFrame_t*);
    static void InitClass();

    // Inferred single-purpose inline (animskinned.cpp's BindSkeleton): each bone's three default offsets scaled by 16.
    void CopyOffsets(CharSkel_t* skeleton) {
        for (unsigned int i = 0; i < skeleton->jointcount; i++) {
            m_boneOffsets[i][0] = skeleton->shorts[i].v[0] << 4;
            m_boneOffsets[i][1] = skeleton->shorts[i].v[1] << 4;
            m_boneOffsets[i][2] = skeleton->shorts[i].v[2] << 4;
        }
    }

    union {                                 // +0xcd0: the frame CAnimated's m_root points at by default
        unsigned char m_frame[8];
        int m_frameCount;
    };
    CVector3 m_offset;                      // +0xcd8
    CVector3 m_headOffset;                  // +0xce8 (Soldier_object_draw: the floating bone's offset)
    int m_value0cf8;                        // +0xcf8
    long m_headAngleX;                      // +0xcfc (Soldier_object_draw: the floating bone's rotation)
    long m_headAngleY;
    long m_headAngleZ;
    union {                                 // +0xd08
        short (*m_boneOffsets)[3];
        void* m_storagePtr;
    };
    unsigned char unknown0d0c[4];
    unsigned char m_storage[4];             // +0xd10
    unsigned char unknown0d14[476];
    unsigned long m_extractFlags;           // +0xef0
    long m_extractedRotation;
    CVector3 m_extractedTranslation;        // +0xef8
};

#endif
