/* CStaticObjectFactory::PatchUpMVDFile (a fragment of staticobjfactory.cpp):
   byte-swap a loaded motion data file in place (the header's count, a word
   at +4 and the relative flag, then each frame's position and rotation); a
   relative file then turns its per-frame position deltas into running sums.
   MotionData is the shared on-disc struct (game/MotionData.h), CVector3 and
   CQuaternion the shared headers; the vector's swap is a file-local inline.
   ChangeEndian is the byte-swap helper as in AnimObjFactory.cpp.
   The relative pass copies each frame's rotation through a local and stores
   it back before the position (the original reloads and stores all four
   rotation words). */
inline void ChangeEndian(int& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
#endif
}

inline void EndianSwap(float& value, bool) {
    ChangeEndian(*reinterpret_cast<int*>(&value));
}

#include "game/CVector3.h"

/* inferred: the vector's byte swap, inline (no CVector3::EndianSwap symbol) */
inline void EndianSwap(CVector3& v) {
    EndianSwap(v.x, true);
    EndianSwap(v.y, true);
    EndianSwap(v.z, true);
}

#include "game/MotionData.h"

class CStaticObjectFactory {
public:
    static void PatchUpMVDFile(MotionData*);
};

void CStaticObjectFactory::PatchUpMVDFile(MotionData* data) {
    ChangeEndian(data->count);
    ChangeEndian(data->ticks);
    ChangeEndian(data->transform);
    for (int i = 0; i < data->count; i++) {
        EndianSwap(data->keys[i].m_position);
        data->keys[i].m_rotation.EndianSwap();
    }
    if (data->transform) {
        CVector3 sum(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < data->count; i++) {
            sum += data->keys[i].m_position;
            CQuaternion q(data->keys[i].m_rotation);
            data->keys[i].m_rotation = q;
            data->keys[i].m_position = sum;
        }
    }
}
