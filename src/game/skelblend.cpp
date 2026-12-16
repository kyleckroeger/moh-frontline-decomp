// skelblend.cpp (0x80069c80), the whole file: _unpack_skel_frame and
// BlendSkelFrames. _unpack_skel_frame unpacks one weighted motion frame: it
// copies and byte-swaps the packed header's position, bend, rotation, height
// and angle, splits each between the output frame and the weighted frame
// according to the frame's flags (mirroring the sideways values), then builds
// the bone values from the base pose plus the packed deltas. BlendSkelFrames
// unpacks the first weighted frame of the list into the output frame, then
// blends every further frame into it: each is unpacked into a local frame, the
// position is interpolated by the frame's weight, every bone's three short
// values by the weight in 1/4096 steps (scaled by 4095 and truncated), and the
// orientation angle through OrientLerpAngle. The functions, CharFrame_t,
// AnimMotFrameList_t and AnimMotWeightFrame_t are named by the symbols; the
// packed layouts, the frame layout (bone count +0, position +8, rotation +24,
// angle +40, bend +44, bone values +56 pointing at storage of 80 triples from
// +64; 16-byte aligned, from the stack frame), the list layout (count +0,
// 80-byte weighted frames from +8, weight at +4 of each), the flag meanings and
// the helpers are inferred. The file compiles with -inline auto,deferred; the
// definitions are written last to first, and the compiler emits them in reverse.

/* inferred: swaps a short's bytes through a byte buffer (the shape seen in
   propdat.cpp and skeleton.cpp) */
inline void ChangeEndian(short& value) {
    unsigned char bytes[2];
    *reinterpret_cast<short*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = c;
    value = *reinterpret_cast<short*>(bytes);
}

/* inferred: three packed shorts (a position, angle or bone delta) */
struct SkelShorts_t {
    short v[3];

    void EndianSwap() {
        ChangeEndian(v[0]);
        ChangeEndian(v[1]);
        ChangeEndian(v[2]);
    }
};

/* inferred: a short read from the motion data, byte-swapped in place */
union SkelSwapShort_t {
    short value;
    unsigned char bytes[2];

    void Swap() {
        unsigned char c = bytes[0];
        bytes[0] = bytes[1];
        bytes[1] = c;
    }
};

/* inferred: the packed frame header in the motion data */
struct SkelFrameHeader_t {
    unsigned char count;
    unsigned char unknown01;
    short angle;
    SkelShorts_t position;
    short height;
    unsigned char unknown0c[2];
    SkelShorts_t bend;
    SkelShorts_t rotation;
    unsigned char data[1];
};

#include "game/AnimMotFrame.h"

extern "C" void OrientLerpAngle(int*, int, int, float);
/* inferred: stores the frame's bone count and hands it back */
static inline unsigned int SetBoneCount(CharFrame_t* frame, unsigned int count) {
    frame->m_count = count;
    return count;
}

static void _unpack_skel_frame(CharFrame_t* frame, AnimMotWeightFrame_t* weight);
void BlendValues(CharFrame_t* out, CharFrame_t* frame, float weight);

extern "C" void BlendSkelFrames(CharFrame_t* out, AnimMotFrameList_t* list) {
    CharFrame_t frame;
    unsigned int i;
    unsigned int count;
    float weight;
    float z;
    float y;
    float x;

    count = list->m_count;
    if (count == 0)
        return;
    frame.m_orients = frame.m_storage;
    _unpack_skel_frame(out, &list->m_frames[0]);
    for (i = 1; i < count; i++) {
        weight = list->m_frames[i].m_blendWeight;
        _unpack_skel_frame(&frame, &list->m_frames[i]);
        x = out->m_pos.d.v[0];
        y = out->m_pos.d.v[1];
        z = out->m_pos.d.v[2];
        out->m_pos.d.v[0] = weight * (frame.m_pos.d.v[0] - x) + x;
        out->m_pos.d.v[1] = weight * (frame.m_pos.d.v[1] - y) + y;
        out->m_pos.d.v[2] = weight * (frame.m_pos.d.v[2] - z) + z;
        BlendValues(out, &frame, weight);
        OrientLerpAngle(&out->m_rot, frame.m_rot, out->m_rot, weight);
    }
}

static void _unpack_skel_frame(CharFrame_t* frame, AnimMotWeightFrame_t* weight) {
    SkelShorts_t position;
    SkelShorts_t bend;
    SkelShorts_t rotation;
    SkelShorts_t value;
    SkelShorts_t delta;
    SkelSwapShort_t height;
    SkelSwapShort_t angle;
    SkelFrameHeader_t* header = (SkelFrameHeader_t*)weight->m_frame;
    unsigned int flags = weight->m_flags;
    AnimCompressedData_t* ref = weight->m_data;
    unsigned int n = 0;
    unsigned char noangle = flags & 2;
    unsigned char noposition = flags & 4;
    unsigned char noheight = flags & 8;
    unsigned char hasbend = flags & 16;
    unsigned char mirrored = flags & 1;
    unsigned int count = SetBoneCount(frame, header->count);
    unsigned char* data;
    unsigned int i;
    unsigned int j;
    unsigned int g;

    position = header->position;
    bend = header->bend;
    rotation = header->rotation;
    position.EndianSwap();
    height.value = header->height;
    height.Swap();
    bend.EndianSwap();
    rotation.EndianSwap();
    angle.value = header->angle;
    angle.Swap();
    if (count > 80)
        count = 80;
    data = header->data;
    if (noposition) {
        frame->m_pos.d.v[0] = 0.0f;
        frame->m_pos.d.v[1] = 0.0f;
        frame->m_pos.d.v[2] = 0.0f;
        weight->m_pos.d.v[0] = position.v[0] / 4096.0f * (mirrored ? -1 : 1);
        weight->m_pos.d.v[1] = position.v[1] / 4096.0f;
    } else {
        float y = position.v[1] / 4096.0f;
        frame->m_pos.d.v[0] = position.v[0] / 4096.0f * (mirrored ? -1 : 1);
        frame->m_pos.d.v[1] = y;
        frame->m_pos.d.v[2] = 0.0f;
    }
    if (noheight) {
        weight->m_pos.d.v[2] = position.v[2] / 4096.0f;
        frame->m_pos.d.v[2] = height.value / 4096.0f;
    } else {
        frame->m_pos.d.v[2] = (position.v[2] + height.value) / 4096.0f;
    }
    if (hasbend) {
        weight->m_orient.x = bend.v[0] << 8;
        weight->m_orient.y = bend.v[1] << 8;
        weight->m_orient.z = bend.v[2] << 8;
        weight->m_floatPos.d.v[0] = rotation.v[0] / 4096.0f;
        weight->m_floatPos.d.v[1] = rotation.v[1] / 4096.0f;
        weight->m_floatPos.d.v[2] = rotation.v[2] / 4096.0f;
    } else {
        weight->m_orient.z = 0;
        weight->m_orient.y = 0;
        weight->m_orient.x = 0;
        weight->m_floatPos.d.v[0] = 0.0f;
        weight->m_floatPos.d.v[1] = 0.0f;
        weight->m_floatPos.d.v[2] = 0.0f;
    }
    frame->m_orients[0].a = 0;
    frame->m_orients[0].b = 0;
    frame->m_orients[0].c = 0;
    for (i = 1; i < count; i++) {
        value = *(SkelShorts_t*)&ref->table->entries[i];
        value.EndianSwap();
        frame->m_orients[i].a = value.v[0];
        frame->m_orients[i].b = value.v[1];
        frame->m_orients[i].c = value.v[2];
    }
    for (g = 0; g < ref->pairs->count; g++) {
        j = ref->pairs->entries[g].a;
        unsigned int end = j + ref->pairs->entries[g].b;

        for (; j < end; j++) {
            delta = ((SkelShorts_t*)data)[n];
            delta.EndianSwap();
            frame->m_orients[j].a += delta.v[0];
            frame->m_orients[j].b += delta.v[1];
            frame->m_orients[j].c += delta.v[2];
            n++;
        }
    }
    if (noangle) {
        weight->m_rot = angle.value << 8;
        frame->m_rot = 0;
    } else {
        frame->m_rot = -angle.value << 8;
    }
    frame->m_floatPos.d.v[0] = rotation.v[0] / 4096.0f;
    frame->m_floatPos.d.v[1] = rotation.v[1] / 4096.0f;
    frame->m_floatPos.d.v[2] = rotation.v[2] / 4096.0f;
    {
        int sign = mirrored ? -1 : 1;
        frame->m_floatPos.d.v[0] = sign * frame->m_floatPos.d.v[0];
    }
    frame->m_floatOrient[0] = bend.v[0] << 8;
    frame->m_floatOrient[1] = (bend.v[1] * (mirrored ? -1 : 1)) << 8;
    frame->m_floatOrient[2] = (bend.v[2] * (mirrored ? -1 : 1)) << 8;
}

// Inferred: moves each bone's values towards the frame's by the weight. BlendSkelFrames expands it; its constants stand
// in the original's .sdata2 where this function was compiled before the linker dropped it.
void BlendValues(CharFrame_t* out, CharFrame_t* frame, float weight) {
    int count;
    int fixed;
    CharOrient3_t* from;
    CharOrient3_t* to;
    fixed = (int)(4095.0f * weight);
    count = out->m_count;
    from = frame->m_orients;
    to = out->m_orients;
    for (int j = count; j != 0; j--) {
        to->a = to->a + ((short)(from->a - to->a) * fixed >> 12);
        to->b = to->b + ((short)(from->b - to->b) * fixed >> 12);
        to->c = to->c + ((short)(from->c - to->c) * fixed >> 12);
        to++;
        from++;
    }
}
