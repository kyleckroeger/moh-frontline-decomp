// game/AnimRuntime.h: the anim library's run-time records (animwgt, animseq, animchan, animst; the objects that own
// them embed them, CAnimated at +4). The loaded file's records are game/AnimFile.h (dB4); these live in game memory
// only. Shared by every file that uses them (PortReadiness step 3.3).
//
// Named by the mangled symbols: AnimWgtInfo_t, AnimSeqAnimInfo_t, AnimSeqFrameList_t, AnimChannel_t (its weak empty
// constructor __ct__13AnimChannel_tFv), AnimObjHdr_t, AnimStInfo_t. Inferred: AnimStState_t (the state slot's name),
// every member, and the sizes, from the code:
// - AnimWgtInfo_t, 24 bytes: animwgt (_AnimWgt_TypeStructSize gives the parameter blocks' sizes, 8 and 16; the
//   record itself is 24, the state slot's stride less the weight's offset).
// - AnimSeqAnimInfo_t, 0x30 bytes: animseq (defining file); the two frames and the blend between them by their use
//   in animmot (decision (l)).
// - AnimChannel_t, 0x88 bytes: animchan's names (defining file), animmot's for the fields animchan only clears.
// - AnimObjHdr_t, 12 bytes: the channel owner (animchan), kind at +0 (animchan, animtran_quickscan), the object type's
//   animation set at +2 (animtran_quickscan; animst reads it as the database id), the channel count and the
//   angle each started channel takes (animmot reads the channel's as an angle).
// - AnimStInfo_t, 420 bytes: four 104-byte state slots (animst strides 0x68, the weight at +0x50) and one word.
#ifndef GAME_ANIMRUNTIME_H
#define GAME_ANIMRUNTIME_H

#include "game/CVector3.h"
#include "game/GamePtr32.h"

// The weight's parameter blocks (animwgt): which one is in use depends on the type.
struct AnimWgtLinearParams_t {
    float start;
    unsigned int frames;
};

struct AnimWgtLinearInAndOutParams_t {
    float start;
    float end;
    int hold;
    signed char steps;
    signed char remaining;
    signed char state;
};

// 24 bytes: the state slot (stride 0x68) ends with it. The in-and-out block (16 bytes) is copied into `params` and
// so runs 4 bytes past the record, into the word that follows it in its owner (a state slot's first word, the
// channel's +0x4c), which nothing else uses.
struct AnimWgtInfo_t {
    float weight;
    float target;
    int type;
    unsigned char params[12];
};

struct AnimSeqFrameList_t {
    unsigned char framerate;
    unsigned char field01[3];
    GAME_PTR32(unsigned char) data;     // the compressed frames: this is AnimFile.h's AnimEmotAnimation_t
    unsigned short opcodes[1];
};

struct AnimSeqAnimInfo_t {
    AnimSeqFrameList_t* list;
    float rate;
    float life;
    float time;
    unsigned short frame0;      // +0x10: the current frame
    unsigned short frame1;      // the next frame
    float lerp;                 // between them
    unsigned short position;
    unsigned short frames;
    unsigned short framesParsed;
    unsigned char flags;
    unsigned char loopDepth;
    struct {
        unsigned short position;
        unsigned short count;
        float life;
    } loops[2];
};

struct AnimChannel_t {
    AnimChannel_t() {}

    unsigned char field00;
    unsigned char status;
    short anim;
    unsigned short fileNum;
    unsigned char field06[2];
    void* file;
    unsigned char flags;
    unsigned char field0d;
    unsigned short state;
    long angle;                 // +0x10: the owner's angle when the animation started (animchan)
    int rot;
    int rotScale;
    unsigned char field1c[4];
    CVector3 pos;               // +0x20
    float scale;
    AnimWgtInfo_t weight;       // +0x34
    unsigned char field4c[4];   // the end of the in-and-out weight block
    float delay;                // +0x50
    float speed;
    AnimSeqAnimInfo_t seq;      // +0x58
};

struct AnimObjHdr_t {
    unsigned short kind;
    unsigned short set;
    unsigned short count;
    unsigned char field06[2];
    long angle;                 // copied into each channel it starts (animchan)
};

struct AnimStState_t {
    unsigned char field00[4];   // the end of the previous slot's in-and-out weight block
    unsigned short state;
    unsigned short status;
    unsigned short flags;
    unsigned char field0A[2];
    float delay;
    unsigned char userMemory[64];
    AnimWgtInfo_t weight;       // +0x50
};

struct AnimStInfo_t {
    AnimStState_t states[4];
    unsigned char field1a0[4];
};

#endif
