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

/* inferred: the base pose (triples after a short) and the delta groups
   (a count, then start/length byte pairs) */
struct SkelFrameRef_t {
    int unknown00;
    short* base;
    unsigned short* groups;
};

struct CharFrame_t {
    int m_count;
    int unknown04;
    float m_position[3];
    int unknown14;
    float m_rotation[3];
    int unknown24;
    int m_angle;
    int m_bend[3];
    short* m_values;
    int unknown3c;
    short m_storage[80 * 3];
} __attribute__((aligned(16)));

struct AnimMotWeightFrame_t {
    int unknown00;
    float m_weight;
    unsigned char m_flags;
    unsigned char unknown09[3];
    int m_angle;
    float m_position[3];
    int unknown1c;
    float m_rotation[3];
    int unknown2c;
    int m_bend[3];
    unsigned char unknown3c[8];
    SkelFrameRef_t* m_ref;
    SkelFrameHeader_t* m_header;
    int unknown4c;
};

/* inferred: the count, then the weighted frames */
struct AnimMotFrameList_t {
    unsigned short m_count;
    unsigned char unknown02[6];
    AnimMotWeightFrame_t m_frames[1];
};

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
    frame.m_values = frame.m_storage;
    _unpack_skel_frame(out, &list->m_frames[0]);
    for (i = 1; i < count; i++) {
        weight = list->m_frames[i].m_weight;
        _unpack_skel_frame(&frame, &list->m_frames[i]);
        x = out->m_position[0];
        y = out->m_position[1];
        z = out->m_position[2];
        out->m_position[0] = weight * (frame.m_position[0] - x) + x;
        out->m_position[1] = weight * (frame.m_position[1] - y) + y;
        out->m_position[2] = weight * (frame.m_position[2] - z) + z;
        BlendValues(out, &frame, weight);
        OrientLerpAngle(&out->m_angle, frame.m_angle, out->m_angle, weight);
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
    SkelFrameHeader_t* header = weight->m_header;
    unsigned int flags = weight->m_flags;
    SkelFrameRef_t* ref = weight->m_ref;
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
        frame->m_position[0] = 0.0f;
        frame->m_position[1] = 0.0f;
        frame->m_position[2] = 0.0f;
        weight->m_position[0] = position.v[0] / 4096.0f * (mirrored ? -1 : 1);
        weight->m_position[1] = position.v[1] / 4096.0f;
    } else {
        float y = position.v[1] / 4096.0f;
        frame->m_position[0] = position.v[0] / 4096.0f * (mirrored ? -1 : 1);
        frame->m_position[1] = y;
        frame->m_position[2] = 0.0f;
    }
    if (noheight) {
        weight->m_position[2] = position.v[2] / 4096.0f;
        frame->m_position[2] = height.value / 4096.0f;
    } else {
        frame->m_position[2] = (position.v[2] + height.value) / 4096.0f;
    }
    if (hasbend) {
        weight->m_bend[0] = bend.v[0] << 8;
        weight->m_bend[1] = bend.v[1] << 8;
        weight->m_bend[2] = bend.v[2] << 8;
        weight->m_rotation[0] = rotation.v[0] / 4096.0f;
        weight->m_rotation[1] = rotation.v[1] / 4096.0f;
        weight->m_rotation[2] = rotation.v[2] / 4096.0f;
    } else {
        weight->m_bend[2] = 0;
        weight->m_bend[1] = 0;
        weight->m_bend[0] = 0;
        weight->m_rotation[0] = 0.0f;
        weight->m_rotation[1] = 0.0f;
        weight->m_rotation[2] = 0.0f;
    }
    frame->m_values[0] = 0;
    frame->m_values[1] = 0;
    frame->m_values[2] = 0;
    for (i = 1; i < count; i++) {
        value = *(SkelShorts_t*)(ref->base + i * 3 + 1);
        value.EndianSwap();
        frame->m_values[i * 3] = value.v[0];
        frame->m_values[i * 3 + 1] = value.v[1];
        frame->m_values[i * 3 + 2] = value.v[2];
    }
    for (g = 0; g < ref->groups[0]; g++) {
        j = ((unsigned char*)ref->groups)[g * 2 + 2];
        unsigned int end = j + ((unsigned char*)ref->groups)[g * 2 + 3];

        for (; j < end; j++) {
            delta = ((SkelShorts_t*)data)[n];
            delta.EndianSwap();
            frame->m_values[j * 3] += delta.v[0];
            frame->m_values[j * 3 + 1] += delta.v[1];
            frame->m_values[j * 3 + 2] += delta.v[2];
            n++;
        }
    }
    if (noangle) {
        weight->m_angle = angle.value << 8;
        frame->m_angle = 0;
    } else {
        frame->m_angle = -angle.value << 8;
    }
    frame->m_rotation[0] = rotation.v[0] / 4096.0f;
    frame->m_rotation[1] = rotation.v[1] / 4096.0f;
    frame->m_rotation[2] = rotation.v[2] / 4096.0f;
    {
        int sign = mirrored ? -1 : 1;
        frame->m_rotation[0] = sign * frame->m_rotation[0];
    }
    frame->m_bend[0] = bend.v[0] << 8;
    frame->m_bend[1] = (bend.v[1] * (mirrored ? -1 : 1)) << 8;
    frame->m_bend[2] = (bend.v[2] * (mirrored ? -1 : 1)) << 8;
}

// Inferred: moves each bone's values towards the frame's by the weight. BlendSkelFrames expands it; its constants stand
// in the original's .sdata2 where this function was compiled before the linker dropped it.
void BlendValues(CharFrame_t* out, CharFrame_t* frame, float weight) {
    int count;
    int fixed;
    short* from;
    short* to;
    fixed = (int)(4095.0f * weight);
    count = out->m_count;
    from = frame->m_values;
    to = out->m_values;
    for (int j = count; j != 0; j--) {
        to[0] = to[0] + ((short)(from[0] - to[0]) * fixed >> 12);
        to[1] = to[1] + ((short)(from[1] - to[1]) * fixed >> 12);
        to[2] = to[2] + ((short)(from[2] - to[2]) * fixed >> 12);
        to += 3;
        from += 3;
    }
}
