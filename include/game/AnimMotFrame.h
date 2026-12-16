// The anim library's weighted motion frames and the character frame they blend into (animmot.cpp fills the list, skelblend.cpp and
// animmorph.cpp read it, dmcluster.cpp walks the skeleton with the result).
//
// From the original: the type names (mangled names) and _AnimMot_FrameList's size (8 + 24 * 80 bytes). Inferred: the members. What the
// three views of a weighted frame decided together: +0x04 is the blend weight (animmot turns it into running shares; the two
// readers blend by it), +0x44 the animation's compressed data (animmot copies it from the channel's animation record, whose +4 it is
// in AnimFile.h), +0x48 the packed frame (AnimFileGetFrame): a skeleton frame's header, or a morph frame's counted entries.
#ifndef GAME_ANIMMOTFRAME_H
#define GAME_ANIMMOTFRAME_H

#include "game/CVector3.h"
#include "game/AnimFile.h"

struct SkelFrameHeader_t;

struct CharOrient3_t {
    short a;
    short b;
    short c;
};

// A character's unpacked frame (skelblend.cpp); 16-byte aligned, from its stack frame there.
struct CharFrame_t {
    int m_count;                    // bones, at most 80
    int unknown04;
    CVector3 m_pos;                 // +0x08
    CVector3 m_floatPos;            // +0x18: the floating bone's position
    int m_rot;                      // +0x28: in 1/256 of a 16-bit angle
    int m_floatOrient[3];           // the floating bone's orientation
    CharOrient3_t* m_orients;       // +0x38: one per bone
    int unknown3c;
    CharOrient3_t m_storage[80];
} __attribute__((aligned(16)));

// The floating bone's orientation (three words, copied member-wise).
struct Orient3View {
    int x;
    int y;
    int z;
};

// 80 bytes.
struct AnimMotWeightFrame_t {
    AnimMotWeightFrame_t() {}

    float m_weight;
    float m_blendWeight;
    unsigned char m_flags;          // 1 mirrored; the part the frame carries itself: 2 turn, 4 x and y, 8 z, 16 the floating bone
    unsigned char m_channel;
    unsigned char unknown0a[2];
    int m_rot;
    CVector3 m_pos;
    CVector3 m_floatPos;
    Orient3View m_orient;
    void* m_file;
    unsigned short m_frameIndex;
    unsigned char unknown42[2];
    AnimCompressedData_t* m_data;
    void* m_frame;
    unsigned char unknown4c[4];
};

struct AnimMotFrameList_t {
    unsigned short m_count;
    unsigned short m_max;
    unsigned char unknown04[4];
    AnimMotWeightFrame_t m_frames[24];
};

#endif
