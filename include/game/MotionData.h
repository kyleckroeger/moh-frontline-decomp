// A motion data file (.mvd: the key frames of an animated static object, loaded from the
// repository by CStaticObjectFactory, staticobjfactory.cpp): the on-disc structs, shared by the
// loader's swap (staticobjfactory_patchmvd.cpp, PatchUpMVDFile) and the readers (CHierObject's
// SwapOut in hierobject.cpp and static_obj_type.cpp) (research/notes/disc-formats.md).
//
// Byte order: little-endian on the disc. PatchUpMVDFile swaps it once after loading: the tick
// count, the key count and the transform flag (not the word at +0), then each key's position
// (three floats) and rotation (CQuaternion::EndianSwap). A file with the transform flag set
// stores per-key position deltas; the same pass turns them into running sums.
//
// Stored offsets: none. Every field is 32 bits, so the layout is the same on the PC.
//
// Layout: MotionData 16 bytes, then `count` MotionKeys of 32 bytes (a 16-byte CVector3 and a
// CQuaternion).
//
// Names from the symbols: MotionData (GetMotionData, PatchUpMVDFile, SwapOut). MotionKey and the
// field names are inferred.
#ifndef GAME_MOTIONDATA_H
#define GAME_MOTIONDATA_H

#include "game/CVector3.h"
#include "game/CQuaternion.h"

struct MotionKey {
    CVector3 m_position;
    CQuaternion m_rotation;
};

struct MotionData {
    unsigned char unknown00[4];
    int ticks;      // +4: key frames (SwapOut's m_keyFrames)
    int count;      // +8: keys
    int transform;  // +12: nonzero = positions stored as deltas
    MotionKey keys[1];  // +16, `count` of them
};

#endif
