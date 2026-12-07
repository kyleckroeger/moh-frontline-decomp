// animmot.cpp (0x800656b8): the motion blending of the weight frames. AnimMotCalcFloatingBone, AnimMotCalcAnimPos and
// AnimMotCalcAnimRot blend the floating bone (frames flagged 16: position and
// orientation), the position (frames flagged 4 or 8, bits 2/3 of the frame's
// byte at +8, for x/y and z) and the rotation (flagged 2). When a frame's
// channel state is the given state, or either is 0xffff, the result is marked
// changed; frames are only used when forced or so marked. A channel flagged 1
// (position) or 8 (rotation) is restarted (position cleared / base angle from
// the object and rotation cleared, the flag swapped for 2 / 16); one flagged
// 4 / 32 loses its three flags. A frame followed by a frame of the same channel
// is interpolated with it (or towards 0 when the channel is flagged 2 / 16) by
// the channel's factor, and the pair consumed. Position: the change of the
// channel's position is scaled by the channel's scale, its x/y turned by the
// channel's angle, and blended into the result by the frame's share of the
// running weight. Rotation: the change of the channel's rotation, scaled by
// its 8.24 fixed-point factor, is blended the same way. The result is stored
// when changed, and whether it changed is returned.
// AnimMotCreateWeightList fills the file's static frame list: for each active
// channel with no blend time pending, two frames (the channel's frames A and B,
// weighted by its state weight times the blend factor and its complement) when
// their weight is not zero, then turns the weights into running shares.
// The functions and AnimMotWeightFrame_t, AnimChannel_t (136 bytes), CVector3,
// CVector2, AnimStInfo_t, _AnimMot_FrameList, OrientLerpAngle and Orient3Lerp
// are named by the symbols; the members, the frame list view (its type name,
// AnimMotFrameListView, is this project's; the channels and their owner are
// the shared game/AnimRuntime.h) and
// the parameter meanings are inferred. The file ends with the static
// initialisation of the frame list (its 24 weight frames built through their
// constructor by __construct_array) and the weak, empty AnimMotWeightFrame_t
// constructor emitted after it.
/* inferred: CVector3 is copied as two doubles (16 bytes, 8-aligned) */
#include "game/CVector3.h"




#include "game/CVector2.h"


/* inferred: a 136-byte channel */
struct AnimMotChannelDataView {
    unsigned char unknown00[4];
    int m_value;
};

#include "game/AnimRuntime.h"

/* inferred: a 12-byte orientation (three words, copied member-wise) */
struct Orient3View {
    int x;
    int y;
    int z;
};

/* inferred: an 80-byte weight frame */
struct AnimMotWeightFrame_t {
    AnimMotWeightFrame_t() {}

    float m_weight;
    float m_blendWeight;
    unsigned char m_flags;
    unsigned char m_channel;
    unsigned char unknown0a[2];
    int m_rot;
    CVector3 m_pos;
    CVector3 m_floatPos;
    Orient3View m_orient;
    void* m_file;
    unsigned short m_frameIndex;
    unsigned char unknown42[2];
    int m_value44;
    void* m_frame;
    unsigned char unknown4c[4];
};

struct AnimMotFrameListView {
    unsigned short m_count;
    unsigned short m_max;
    unsigned char unknown04[4];
    AnimMotWeightFrame_t frames[24];
};

struct AnimStInfo_t;

extern "C" {
float AnimStGetStateWeight(AnimStInfo_t*, unsigned short);
void* AnimFileGetFrame(void*, unsigned short);
}

/* static in the original file */
static AnimMotFrameListView _AnimMot_FrameList;

extern "C" void OrientLerpAngle(int*, int, int, float);
extern "C" void Orient3Lerp(Orient3View*, const Orient3View*, const Orient3View*, float);

extern "C" bool AnimMotCalcFloatingBone(void* object, AnimChannel_t* channels, AnimMotFrameListView* list, CVector3* outPos,
                                        Orient3View* outOrient, unsigned short state, bool force) {
    CVector3 pos;
    CVector3 result;
    Orient3View orient;
    Orient3View resultOrient;
    int i;
    AnimMotWeightFrame_t* frame;
    bool changed;
    result.d.v[2] = 0.0f;
    result.d.v[1] = 0.0f;
    result.d.v[0] = 0.0f;
    float total = 0.0f;
    changed = false;
    for (i = 0; i < list->m_count; i++) {
        frame = (AnimMotWeightFrame_t*)((char*)list + 8 + i * 80);
        if (!(frame->m_flags & 16))
            continue;
        int index = frame->m_channel;
        bool use = force;
        if (state == channels[index].state || channels[index].state == 0xffff || state == 0xffff) {
            changed = true;
            use = true;
        }
        if (use != true)
            continue;
        int next = i + 1;
        if (next < list->m_count && list->frames[next].m_channel == index) {
            AnimMotWeightFrame_t* other = &list->frames[next];
            float lerp = channels[index].seq.lerp;
            pos.Lerp(other->m_floatPos, frame->m_floatPos, lerp);
            Orient3Lerp(&orient, &frame->m_orient, &other->m_orient, lerp);
            i++;
        } else {
            pos = frame->m_floatPos;
            orient = frame->m_orient;
        }
        total += frame->m_weight;
        float t = frame->m_weight / total;
        result.Lerp(result, pos, t);
        Orient3Lerp(&resultOrient, &orient, &resultOrient, t);
    }
    if (changed) {
        *outPos = result;
        *outOrient = resultOrient;
    }
    return changed;
}

/* 8.24 fixed-point product. CW holds back a function that calls a class's
   inline members until the next file-scope inline definition (or the end of
   the file), so this definition sits between the functions that use CVector3
   and keeps them in the original order. */
static inline int FixedMul(int a, int b) {
    return (int)(((long long)a * b) >> 24);
}

extern "C" bool AnimMotCalcAnimPos(void* object, AnimChannel_t* channels, AnimMotFrameListView* list, CVector3* out,
                                   unsigned short state, bool force) {
    CVector3 delta;
    CVector3 pos;
    CVector3 result;
    AnimChannel_t* channel;
    int i;
    AnimMotWeightFrame_t* frame;
    bool changed;
    result.d.v[2] = 0.0f;
    result.d.v[1] = 0.0f;
    result.d.v[0] = 0.0f;
    float total = 0.0f;
    changed = false;
    for (i = 0; i < list->m_count; i++) {
        frame = (AnimMotWeightFrame_t*)((char*)list + 8 + i * 80);
        if (!(frame->m_flags & 4) && !(frame->m_flags & 8))
            continue;
        bool use = force;
        int index = frame->m_channel;
        channel = &channels[index];
        if (channels[index].state == state || channel->state == 0xffff || state == 0xffff) {
            changed = true;
            use = true;
        }
        if (use != true)
            continue;
        if (channel->seq.flag1E & 1) {
            channel->pos.d.v[2] = 0.0f;
            channel->pos.d.v[1] = 0.0f;
            channel->pos.d.v[0] = 0.0f;
            channel->seq.flag1E &= ~1;
            channel->seq.flag1E |= 2;
        }
        if (channel->seq.flag1E & 4)
            channel->seq.flag1E &= ~7;
        int next = i + 1;
        if (next < list->m_count && list->frames[next].m_channel == index) {
            AnimMotWeightFrame_t* other = &list->frames[next];
            if (!(channel->seq.flag1E & 2)) {
                pos.Lerp(other->m_pos, frame->m_pos, channel->seq.lerp);
            } else {
                pos.d.v[0] = channel->seq.lerp * frame->m_pos.d.v[0];
                pos.d.v[1] = channel->seq.lerp * frame->m_pos.d.v[1];
                pos.d.v[2] = channel->seq.lerp * frame->m_pos.d.v[2];
            }
            i++;
        } else {
            pos = frame->m_pos;
        }
        if (!(frame->m_flags & 4)) {
            pos.d.v[0] = 0.0f;
            pos.d.v[1] = 0.0f;
        }
        if (!(frame->m_flags & 8))
            pos.d.v[2] = 0.0f;
        delta = pos;
        delta -= channel->pos;
        channel->pos += delta;
        delta *= channel->scale;
        CVector2 flat;
        flat.x = delta.d.v[0];
        flat.y = delta.d.v[1];
        flat.Rotate(flat, channel->angle);
        total += frame->m_weight;
        float t = frame->m_weight / total;
        delta.d.v[0] = flat.x;
        delta.d.v[1] = flat.y;
        result.Lerp(result, delta, t);
    }
    if (changed)
        *out = result;
    return changed;
}

extern "C" bool AnimMotCalcAnimRot(AnimObjHdr_t* object, AnimChannel_t* channels, AnimMotFrameListView* list,
                                   int* out, unsigned short state, bool force) {
    int rot;
    int angle = 0;
    float total = 0.0f;
    AnimChannel_t* channel;
    int i;
    AnimMotWeightFrame_t* frame;
    bool changed;
    changed = false;
    for (i = 0; i < list->m_count; i++) {
        frame = (AnimMotWeightFrame_t*)((char*)list + 8 + i * 80);
        if (!(frame->m_flags & 2))
            continue;
        int index = frame->m_channel;
        channel = &channels[index];
        bool use = force;
        if (channels[index].state == state || channel->state == 0xffff || state == 0xffff) {
            changed = true;
            use = true;
        }
        if (use != true)
            continue;
        if (channel->seq.flag1E & 8) {
            channel->angle = object->angle;
            channel->rot = 0;
            channel->seq.flag1E &= ~8;
            channel->seq.flag1E |= 16;
        }
        if (channel->seq.flag1E & 32)
            channel->seq.flag1E &= ~0x38;
        int next = i + 1;
        if (next < list->m_count && list->frames[next].m_channel == index) {
            if (!(channel->seq.flag1E & 16))
                OrientLerpAngle(&rot, frame->m_rot, list->frames[next].m_rot, channel->seq.lerp);
            else
                OrientLerpAngle(&rot, frame->m_rot, 0, channel->seq.lerp);
            i++;
        } else {
            rot = frame->m_rot;
        }
        int delta = rot - channel->rot;
        channel->rot = channel->rot + delta;
        total += frame->m_weight;
        OrientLerpAngle(&angle, FixedMul(delta, channel->rotScale), angle, frame->m_weight / total);
    }
    if (changed)
        *out = angle;
    return changed;
}

extern "C" AnimMotFrameListView* AnimMotCreateWeightList(AnimObjHdr_t* header, AnimChannel_t* channels,
                                                       AnimStInfo_t* states) {
    int i;
    AnimMotFrameListView* list;
    unsigned short count;
    list = &_AnimMot_FrameList;
    list->m_max = 24;
    count = 0;
    for (i = 0; i < header->count; i++) {
        AnimChannel_t* channel = &channels[i];
        if (count >= list->m_max)
            break;
        if (channel->status && channel->delay == 0.0f) {
            float weight = AnimStGetStateWeight(states, channel->state);
            weight *= channel->weight.weight;
            list->frames[count].m_weight = weight;
            list->frames[count].m_blendWeight = weight * channel->seq.lerp;
            if (list->frames[count].m_blendWeight != 0.0f) {
                list->frames[count].m_frame = AnimFileGetFrame(channel->file, channel->seq.frame1);
                list->frames[count].m_file = channel->file;
                list->frames[count].m_frameIndex = channel->seq.frame1;
                list->frames[count].m_value44 = ((AnimMotChannelDataView*)channel->seq.list)->m_value;
                list->frames[count].m_flags = channel->flags;
                list->frames[count].m_channel = i;
                count++;
            }
            if (count < list->m_max) {
                list->frames[count].m_weight = weight;
                list->frames[count].m_blendWeight = weight * (1.0f - channel->seq.lerp);
                if (list->frames[count].m_blendWeight != 0.0f) {
                    list->frames[count].m_frame = AnimFileGetFrame(channel->file, channel->seq.frame0);
                    list->frames[count].m_file = channel->file;
                    list->frames[count].m_frameIndex = channel->seq.frame0;
                    list->frames[count].m_value44 = ((AnimMotChannelDataView*)channel->seq.list)->m_value;
                    list->frames[count].m_flags = channel->flags;
                    list->frames[count].m_channel = i;
                    count++;
                }
            }
        }
    }
    list->m_count = count;
    float total = list->frames[0].m_blendWeight;
    list->frames[0].m_blendWeight = 1.0f;
    for (int j = 1; j < count; j++) {
        total += list->frames[j].m_blendWeight;
        list->frames[j].m_blendWeight = list->frames[j].m_blendWeight / total;
    }
    return list;
}
